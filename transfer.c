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

#define MAX_STR_LEN 4096 // Límite estándar de ruta en Linux (PATH_MAX)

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
	send_status = send_struct(sockfd, header);
	if(send_status < 0){
		return HEADER_NOT_SENT;
	}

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
	down_status = send_struct(sockfd, header); 
	if(down_status < 0){
		return HEADER_NOT_SENT;
	}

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
	up_status = send_struct(sockfd, header);
	if(up_status < 0){
		return HEADER_NOT_SENT;
	}
	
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
// Helper para garantizar que TCP envíe TODOS los bytes
static int send_all(int socket, const void *buf, size_t len) {
    const char *ptr = (const char *)buf;
    size_t total_sent = 0;

    while (total_sent < len) {
        ssize_t sent = send(socket, ptr + total_sent, len - total_sent, 0);
        if (sent <= 0) return -1; // Error o conexión cerrada
        total_sent += (size_t)sent;
    }
    return 0;
}

int send_struct(int socket, FileHeader *header) {
    if (header == NULL || header->filename == NULL) return -1;

    uint32_t text_len_name = (uint32_t)(strlen(header->filename) + 1);
    header->file_len = text_len_name;

    uint8_t has_dir = (header->directory.set && header->destination_path != NULL) ? 1 : 0;
    uint32_t text_len_path = has_dir ? (uint32_t)(strlen(header->destination_path) + 1) : 0;
    header->path_len = text_len_path;

    // Tamaño fijo para la cabecera base + cadenas variables
    size_t full_size = sizeof(int32_t)   // transfer_status
                     + sizeof(int32_t)   // operation
                     + sizeof(uint8_t)   // directory.set
                     + sizeof(uint64_t)  // filesize
                     + sizeof(uint32_t)  // file_len
                     + text_len_name
                     + (has_dir ? (sizeof(uint32_t) + text_len_path) : 0);

    char *buffer = malloc(full_size);
    if (buffer == NULL) return -1;

    char *pos = buffer;

    int32_t op = (int32_t)header->operation;

    memcpy(pos, &header->transfer_status, sizeof(int32_t)); pos += sizeof(int32_t);
    memcpy(pos, &op, sizeof(int32_t));                      pos += sizeof(int32_t);
    memcpy(pos, &has_dir, sizeof(uint8_t));                 pos += sizeof(uint8_t);
    memcpy(pos, &header->filesize, sizeof(uint64_t));       pos += sizeof(uint64_t);
    memcpy(pos, &text_len_name, sizeof(uint32_t));          pos += sizeof(uint32_t);
    memcpy(pos, header->filename, text_len_name);           pos += text_len_name;

    if (has_dir) {
        memcpy(pos, &text_len_path, sizeof(uint32_t));      pos += sizeof(uint32_t);
        memcpy(pos, header->destination_path, text_len_path);
    }

    int status = send_all(socket, buffer, full_size);
    free(buffer);
    return status;
}

//-- RECIBIR LA ESTRUCTURA --
// Helper para garantizar que TCP lea TODOS los bytes esperados
static int recv_all(int socket, void *buf, size_t len) {
    char *ptr = (char *)buf;
    size_t total_recv = 0;

    while (total_recv < len) {
        ssize_t r = recv(socket, ptr + total_recv, len - total_recv, 0);
        if (r <= 0) return -1; // Error o cliente desconectado
        total_recv += (size_t)r;
    }
    return 0;
}

// Helper de limpieza para evitar memory leaks si algo falla a mitad de camino
static void free_header(FileHeader *header) {
    if (header) {
        free(header->filename);
        free(header->destination_path);
        free(header);
    }
}

FileHeader* recv_struct(int socket) {
    FileHeader *header = calloc(1, sizeof(FileHeader));
    if (header == NULL) return NULL;

    // 1. Leer estado de transferencia
    if (recv_all(socket, &header->transfer_status, sizeof(int32_t)) < 0) {
        free(header);
        return NULL;
    }

    // Si el emisor reportó un error, no hay más payload que leer
    if (header->transfer_status != SUCCESS) {
        return header;
    }

    // 2. Leer campos fijos con tipos de ancho exacto (idénticos a send_struct)
    int32_t op = 0;
    uint8_t has_dir = 0;
    uint32_t name_len = 0;

    if (recv_all(socket, &op, sizeof(int32_t)) < 0 ||
        recv_all(socket, &has_dir, sizeof(uint8_t)) < 0 ||
        recv_all(socket, &header->filesize, sizeof(uint64_t)) < 0 ||
        recv_all(socket, &name_len, sizeof(uint32_t)) < 0) {
        free(header);
        return NULL;
    }

    header->operation = (FileOption)op;
    header->directory.set = has_dir ? 1 : 0;
    header->file_len = name_len;

    // 3. Validar longitud del filename antes de reservar memoria
    if (name_len == 0 || name_len > MAX_STR_LEN) {
        free(header);
        return NULL;
    }

    header->filename = malloc(name_len);
    if (header->filename == NULL ||
        recv_all(socket, header->filename, name_len) < 0) {
        free_header(header);
        return NULL;
    }
    header->filename[name_len - 1] = '\0'; // Garantizar fin de cadena seguro

    // 4. Leer directorio destino opcional si has_dir está activo
    if (header->directory.set) {
        uint32_t path_len = 0;
        if (recv_all(socket, &path_len, sizeof(uint32_t)) < 0 ||
            path_len == 0 || path_len > MAX_STR_LEN) {
            free_header(header);
            return NULL;
        }

        header->path_len = path_len;
        header->destination_path = malloc(path_len);
        if (header->destination_path == NULL ||
            recv_all(socket, header->destination_path, path_len) < 0) {
            free_header(header);
            return NULL;
        }
        header->destination_path[path_len - 1] = '\0';
    }

    return header;
}
