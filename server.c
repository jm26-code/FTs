#include "server.h"
#include "red.h"
#include "transfer.h"
#include "error.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <errno.h>
#include <signal.h>
#include <pthread.h>
#include <string.h>

static int server_fd;
static int status;
static volatile sig_atomic_t servidor_activo = 1;
pthread_mutex_t mtx = PTHREAD_MUTEX_INITIALIZER;

int thread(int* socket, void* threadFunc(void* arg));
void* attend_client(void* arg);
void manejador_sigint(int sig);

int server(void){

	/*-- SEÑALES --*/
	signal(SIGINT, manejador_sigint);
	signal(SIGPIPE, SIG_IGN);

	/*-- Configurando la estructura --*/
    server_fd = sockServer();
	if(server_fd < 0){
		status = server_fd;
		return status;
	}

	puts("--------------------------------------------------------------------------");
		printf("Servidor escuchando en el puerto %s...\n", SERVER_PORT);
		puts("--------------------------------------------------------------------------");
		fflush(stdout);
	int cliente = 0;

	/*-- BUCLE DEL SERVIDOR CONCURRENTE --*/
	while(servidor_activo){

        //Aceptar conecciones...	 
		int *client_fd = (int*)malloc(sizeof(int)); 
		if(client_fd == NULL){
			status = MEMORY_ERROR;
			printf("Fatal: %s\n", errMessage(status));
			continue;
		}

		*client_fd = accept(server_fd, NULL, NULL);
	
		//Manejamos errores en caso de interrupciones
		if(*client_fd == -1){
			if(!servidor_activo){
				free(client_fd);		

				break;
			}
			
			free(client_fd);
			continue;
		}

		puts("\n-------------------------------------------------------------------------");
		printf("Servidor atentiendo al cliente %d...\n", ++cliente);
		puts("--------------------------------------------------------------------------");
		fflush(stdout);

		//Creamos el hilo
        status = thread(client_fd, attend_client);
		if(status == PTHREAD_ERROR){
			printf("%s\n", errMessage(status));
		}
	
		//shutdown(*client_fd, SHUT_WR);
		sleep(1);
		printf("Esperando por cliente...");
		fflush(stdout);

	}

	return SUCCESS;
}

/*-- FUNCION DE INTERACIÓN CON EL CLIENTE --*/
void* attend_client(void *arg){

	int client_fd = *(int*)arg;
	free(arg);
	arg = NULL;


	//Recibir la estructura de peticion completa
	FileHeader* header = recv_struct(client_fd);

	if(header == NULL) {
		puts("Datos del archivo no recibidos.");
		shutdown(client_fd, SHUT_WR);
		return NULL;
	}
	
	//-- OPERACIONES DE CONTROL -- 
	int flag = header->operation;
	pthread_mutex_lock(&mtx);

	switch (flag){
		case UPLOAD: printf("Servidor recibiendo el archivo...\n");
			status = server_recv(client_fd, header);
			break;
		case DOWNLOAD: printf("Servidor enviando el archivo...\n");
			status = server_send(client_fd, header);
			break;
		default:
			printf("No se ha indicado ninguna operacion.\n");
	}

	if(status != SUCCESS) {
		printf("Failed: Status code %d\n", status);
		send(client_fd, &status, sizeof(int32_t), 0);
	}
	shutdown(client_fd, SHUT_WR);

	if(header->destination_path != NULL) free(header->destination_path);
	if(header->filename != NULL) free(header->filename); 
	if(header != NULL) free(header);

	pthread_mutex_unlock(&mtx);

	return NULL;
}

//------------------------------------------------------------------------------------
/*-- HILOS --*/
//-------------------------------------------------------------------------------------
int thread(int* socket, void* threadFunc(void* arg)){
    
    int sockfd = *socket;
    pthread_t id;
	int s;

    //Creamos el hilo
    s = pthread_create(&id, NULL, threadFunc, socket) != SUCCESS;
	if(s != 0)
    {
		s = PTHREAD_ERROR;
        free(socket);
        close(sockfd);
    }

    //Salimos de forma limpia
    s = pthread_detach(id);
	if(s != SUCCESS)
    {
        printf("Error at pthread_detach.");
    }

	return s;
}


//-------------------------------------------------------------------------------------
/*-- MANEJADOR DE SEÑALES --*/
//-------------------------------------------------------------------------------------
void manejador_sigint(int sig){
	printf("\n[Servidor]: Señal de apagado recibida. Cerrando conexiones de forma limpia...\n");
	
    servidor_activo = 0;

	close(server_fd);

	pthread_detach(pthread_self());

}
