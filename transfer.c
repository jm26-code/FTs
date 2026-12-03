#include "transfer.h"
#include "error.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/sendfile.h>
#include <sys/stat.h>
#include <netdb.h>
#include <netinet/tcp.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>
#include <libgen.h>
#include <fcntl.h>
#include <errno.h>
#include <pthread.h>
#include <signal.h>

static int optval;
ssize_t hr_status; //Transferencia del header
char* full_path(FileHeader* header);

//------------------------------------------------------------------------
//                              SERVIDOR:
//------------------------------------------------------------------------
/*-- FUNCION DE RECEPCION DE ARCHIVOS --*/
int server_recv(int sockfd, FileHeader* header){

	int recv_status = 0;
	
	//Recibir el archivo
	char* buffer = NULL;
    int buffer_recepcion = BUF_SIZE;
	 setsockopt(sockfd, SOL_SOCKET, SO_RCVBUF, &buffer_recepcion, sizeof(buffer_recepcion));

	int file_fd = -1;
	
	//Configurar archivo
	char* path_name = full_path(header);
	if(path_name == NULL) {
		recv_status = PATH_NAME_ERROR;
		goto cleanup;
	}

    file_fd = open(path_name, O_WRONLY | O_CREAT | O_TRUNC, 0664);

	if(file_fd == -1){		
		recv_status = OPEN_REMOTE_FILE_WRITE_ERROR;   
		shutdown(sockfd, SHUT_RD); 
		goto cleanup; 
	}

	//Bucle de recepción
	uint64_t all_recv = 0; 
	buffer = (char*)malloc(BUF_SIZE);

	if(buffer == NULL){
		recv_status = MEMORY_ERROR;
		goto cleanup;
	}

    while(all_recv < header->filesize){
		//Calculamos como leer los datos
		uint64_t faltante = header->filesize - all_recv;
		size_t a_leer = (faltante < BUF_SIZE)? (size_t)faltante : BUF_SIZE; 
		
		ssize_t bytes_leidos = recv(sockfd, buffer, a_leer, MSG_WAITALL);

		if(bytes_leidos == -1){
			recv_status = READ_ERROR;
			goto cleanup;
		}else if(bytes_leidos == 0){
			recv_status = UNEXPECTED_CLOSURE;
			break;
		}
	
		//Escribir los datos de forma segura
        if(write(file_fd, buffer, bytes_leidos) == -1){
			recv_status = WRITE_ERROR;
			goto cleanup;
		}

        all_recv += bytes_leidos;
	printf("[Progreso]: %.2f%% (%lu / %lu bytes)\r", ((double)all_recv / header->filesize)*100, all_recv, header->filesize);
		fflush(stdout);
        
	}
	printf("\n"); //Salto de linea tras terminar.	

	cleanup:
	    if(buffer != NULL) free(buffer);
		if(path_name != NULL) free(path_name);
        if(file_fd >= 0) close(file_fd);

		return recv_status;
}


 /*-- FUNCION DE ENVÍO DE ARCHIVOS --*/ 
int server_send(int sockfd, FileHeader* header){
	//puts(header->destination_path);

	int send_status = 0;
	//Verificar existencia del archivo
	int file_fd = open(header->filename, O_RDONLY);
	if(file_fd == -1){
		return OPEN_REMOTE_FILE_READ_ERROR;
	}

	//Obtener su tamaño
	struct stat file_stat;
	if(fstat(file_fd, &file_stat) == -1){
		return FSTAT_ERROR;
	}
	header->filesize = file_stat.st_size;

	int buffer_envio = BUF_SIZE;
	setsockopt(sockfd, SOL_SOCKET, SO_SNDBUF, &buffer_envio, sizeof(buffer_envio));

	optval = 1;
	setsockopt(sockfd, IPPROTO_TCP, TCP_CORK, &optval, sizeof(optval));

	//Confirmar enviando nombre y tamaño del archivo
	send_struct(sockfd, header);

	off_t offset = 0;
	size_t bytes_restantes = header->filesize;
	ssize_t bytes_enviados = 0;

	while(bytes_restantes > 0){
	
		bytes_enviados = sendfile(sockfd, file_fd, &offset, bytes_restantes);

		if(bytes_enviados == -1){

			if(errno == EINTR || errno == EAGAIN){
				continue;
			}

			if(errno == EPIPE || errno == ECONNRESET){
				send_status = CLIENT_DISCONNECTED;	
			}else{
				send_status = CRITICAL_SENDFILE_ERROR;
			}

			//status = errno;
			goto cleanup;

		}else if(bytes_enviados == 0){
			//Cierre inesperado de archivo
			send_status = UNEXPECTED_CLOSURE;
			break;
		}
	
		bytes_restantes -= bytes_enviados;

		printf("[Bytes enviados en iteracion]: %ld\n", bytes_enviados);
	}

	optval = 0;
	setsockopt(sockfd, IPPROTO_TCP, TCP_CORK, &optval, sizeof(optval));

	//Operacion finalizada.
	cleanup:
	    if(file_fd >= 0) close(file_fd);
		
		return send_status;
}

//-------------------------------------------------------------------------
//                              CLIENTE:
//-------------------------------------------------------------------------

/*-- FUNCION DE DESCARGA DE ARCHIVOS --*/
int download(int sockfd, FileHeader* header){

	int down_status = 0;

	char* buffer = NULL;
	//Solicitud de archivo
	send_struct(sockfd, header); 

	int buffer_recepcion = BUF_SIZE;
	setsockopt(sockfd, SOL_SOCKET, SO_RCVBUF, &buffer_recepcion, sizeof(buffer_recepcion));

	//Recibir los matadatos de parate del servidor
	FileHeader* Header = recv_struct(sockfd);

	if(Header == NULL) {
		down_status = HEADER_NOT_RECEIVED;
		puts("Header not receive");
		return down_status;
	}

	else if(Header->transfer_status < 0){
		down_status = Header->transfer_status;	
		free(Header);
		return down_status;
	}

	int file_fd = -1;
	
	//Configuracion del archivo
	char* path_name = full_path(Header);
	if(path_name == NULL) {
		down_status = MEMORY_ERROR;
		goto cleanup;
	}
        
	file_fd = open(path_name, O_WRONLY | O_CREAT | O_TRUNC, 0664);

	if(file_fd == -1){
		down_status = OPEN_FILE_WRITE_ERROR;
		goto cleanup;
	}
        

	//Bucle de recepción
	uint64_t all_recv = 0; 
	buffer = malloc(BUF_SIZE);//buffer[BUF_SIZE];

	if(buffer == NULL){
		down_status = MEMORY_ERROR;
		goto cleanup;
	}

	printf("Descargando: %s (%lu bytes)...\n", Header->filename, Header->filesize);

    while(all_recv < Header->filesize){
		//Calculamos como leer los datos
		uint64_t faltante = Header->filesize - all_recv;
		size_t a_leer = (faltante < BUF_SIZE)? (size_t)faltante : BUF_SIZE; 
		
		ssize_t bytes_leidos = recv(sockfd, buffer, a_leer, MSG_WAITALL);

		if(bytes_leidos == -1){
			down_status = TRANSFER_ERROR;
			goto cleanup;
		}else if(bytes_leidos == 0){
			down_status = UNEXPECTED_CLOSURE;
			break;
		}
	
		//Escribir los datos de forma segura
        if(write(file_fd, buffer, bytes_leidos) == -1){
			down_status = WRITE_ERROR;
			goto cleanup;
		}

        all_recv += bytes_leidos;

		//Registro
		printf("[Progreso]: %.2f%% (%lu / %lu bytes)\r", ((double)all_recv / Header->filesize)*100, all_recv, Header->filesize);
		fflush(stdout);
        
	}
	printf("\n"); //Salto de linea tras terminar.

    //Informe final:
	if(all_recv == Header->filesize){
	      	printf("->Transmicion finalizada con éxito.\n->Archivo guardado como: %s\n", path_name);
	
	}else{
		fprintf(stderr, "Alerta: El archivo se descargó de manera incompleta.\n");
	}

	cleanup:
	    if(buffer != NULL) free(buffer);
		if(path_name != NULL) free(path_name);

		if(Header != NULL){
			if(Header->filename != NULL) free(Header->filename);
			if(Header->destination_path != NULL) free(Header->destination_path); 
			if(Header != NULL) free(Header);
		}
		if(file_fd >= 0) close(file_fd);

		return down_status;
}

/*-- FUNCION DE SUBIDA DE ARCHIVOS --*/
int upload(int sockfd, FileHeader* header){
	signal(SIGPIPE, SIG_IGN);

	int up_status = 0;
	//Enviar operacion, nombre y tamaño de archivo 	
	int file_fd = open(header->filename, O_RDONLY);
	if(file_fd == -1){
		up_status = OPEN_FILE_READ_ERROR;
		shutdown(sockfd, SHUT_RD);
		goto cleanup;
	}

	struct stat file_stat;
	if(fstat(file_fd, &file_stat) == -1){
		up_status = FSTAT_ERROR;
		goto cleanup;
	}
	header->filesize = file_stat.st_size;

	int buffer_envio = BUF_SIZE;
	setsockopt(sockfd, SOL_SOCKET, SO_SNDBUF, &buffer_envio, sizeof(buffer_envio));

	optval = 1;
	setsockopt(sockfd, IPPROTO_TCP, TCP_CORK, &optval, sizeof(optval));

	//Enviar nombre y tamaño del archivo
	send_struct(sockfd, header);
	
	off_t offset = 0;
	size_t bytes_restantes = header->filesize;
	ssize_t bytes_enviados = 0;

	while(bytes_restantes > 0){
	
		bytes_enviados = sendfile(sockfd, file_fd, &offset, bytes_restantes);

		if(bytes_enviados == -1){

			if(errno == EINTR || errno == EAGAIN){
				continue;
			}

			if(errno == EPIPE || errno == ECONNRESET){
				up_status = SERVER_CLOSED;	
			}else{
				up_status = CRITICAL_SENDFILE_ERROR;
			}

			goto cleanup;

		}else if(bytes_enviados == 0){
			//Cierre inesperado de archivo
			up_status = UNEXPECTED_CLOSURE;
			break;
		}
	
		bytes_restantes -= bytes_enviados;

		printf("[Bytes enviados]: %ld\n", bytes_enviados);
		fflush(stdout);
        
	}

	optval = 0;
	setsockopt(sockfd, IPPROTO_TCP, TCP_CORK, &optval, sizeof(optval));
	
	//Operacion finalizada.
	cleanup:
	    if(file_fd >= 0) close(file_fd);

		return up_status;
}

//Configurar ruta de archivo
char* full_path(FileHeader *header){
	//Nombre de archivo
    char *File = basename(header->filename);
	size_t len = strlen(File) + 1;

    char *path_name = (char*)malloc(len);
	if(path_name == NULL) {
		return NULL;
	}

	strncpy(path_name, File, len);

	//Ruta en caso de fijarse, de lo contrario, se aloja en el directorio local.
	if(header->directory.set){
		char *dir = header->destination_path;
		len = snprintf(NULL, 0, "%s/%s", dir, File) + 1;

		char* ptr = (char*)realloc(path_name, len);
		if(ptr == NULL) {
			free(path_name);
			return NULL;
		}

		path_name = ptr;
		snprintf(path_name, len, "%s/%s", dir, File);
	}

	return path_name;
}

//-- EVIAR LA ESTRUCTURA --
void send_struct(int socket, FileHeader* header){

	//Calculando tamaño de texto...
    size_t text_len_name = strlen(header->filename) + 1;
    header->file_len = text_len_name;

	size_t text_len_path = 0;
	size_t p_byte = 0; //Tmaño condicional para el tipo de dato 'header->path_len'
	if(header->directory.set) {
		p_byte = sizeof(header->path_len);
		text_len_path = strlen(header->destination_path) + 1;
		header->path_len = text_len_path;
	}

    //Tamaño total
    int full_size = sizeof(int32_t) + sizeof(int) + sizeof(unsigned) + sizeof(uint64_t) + sizeof(size_t) + p_byte +  text_len_name + text_len_path;

    //Buffer temporal
    char* buffer = (char*)malloc(full_size);
	if(buffer == NULL) return;

    char* position = buffer;

    //Copiando la estructura...
	memcpy(position, &(header->transfer_status), sizeof(int32_t));
	position += sizeof(int32_t);

    memcpy(position, &(header->operation), sizeof(int));
    position += sizeof(int);

	memcpy(position, &(header->directory), sizeof(unsigned));
	position += sizeof(unsigned);

	memcpy(position, &(header->filesize), sizeof(uint64_t));
	position += sizeof(uint64_t);
    
    //Obtenemos los tamaños
    memcpy(position, &(header->file_len), sizeof(size_t));
    position += sizeof(size_t);

    //Guardamos el texto
    memcpy(position, header->filename, text_len_name);

	if(header->path_len > 0 && header->destination_path != NULL) {
	    position += text_len_name;
		memcpy(position, &(header->path_len), sizeof(size_t));
		position += sizeof(size_t);

		memcpy(position, header->destination_path, text_len_path);
	}

    //Enviando el bloque...
    send(socket, buffer, full_size, 0);

    //liberamos el buffer temporal
    free(buffer);
}

//-- RECIBIR LA ESTRUCTURA --
FileHeader* recv_struct(int socket){

	FileHeader* header = (FileHeader*)calloc(1, sizeof(FileHeader));
	if(header == NULL) return NULL;

	ssize_t hr = recv(socket, &(header->transfer_status), sizeof(int32_t), 0);
	if(hr <= 0){
		free(header);
		return NULL;
	}
	if(header->transfer_status != SUCCESS){
		return header;
	}

	recv(socket, &(header->operation), sizeof(int), 0);
	recv(socket, &(header->directory), sizeof(unsigned), 0);
	recv(socket, &(header->filesize), sizeof(uint64_t), 0);

    //En primer lugar, leemos los tamaños
    recv(socket, &(header->file_len), sizeof(size_t), 0);

    //Conocidos los tamños exactos, reservamos memoria para los textos.
    header->filename = (char*)malloc(header->file_len);
	recv(socket, header->filename, header->file_len, 0);

    //Recibimos el texto.
	if((header->directory.set)){
		recv(socket, &(header->path_len), sizeof(size_t), 0);

		header->destination_path = (char*)malloc(header->path_len);
		recv(socket, header->destination_path, header->path_len, 0);
	}

    return header;
}

