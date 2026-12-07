#include "client.h"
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
#include <string.h>

int status;
int returned;
int client(int arg_num, char** args){

	/* Condicion de inicio */    
	if(arg_num  < 5){
		fprintf(stderr, "Uso: %s -C -d <ip-address> <file-name>\n", args[0]);
		puts("O");
		fprintf(stderr, "Uso: %s -C -u <ip-address> <file-name>\n", args[0]);

		exit(EXIT_FAILURE);	
	}

	/*-- Configurando la estructura --*/    
    int sockfd = sockClient(args[3]);

	//Si no hay conexion, returnar el error al main program.
	if(sockfd < 0){
		status = sockfd;
		printf("Fatal: %s\n", errMessage(status));
		return status;
	}
        
	//-- Envio y recepción de datos por el SOCKET --
	
	//Configuracion de Metadatos y recepcion de datos
	FileHeader* header = (FileHeader*)calloc(1, sizeof(FileHeader));
	if(header == NULL) {
		status = MEMORY_ERROR;
		printf("Fatal: %s\n", errMessage(status));
		goto cleanup;
	}

	//Nombre de archivo a enviar o solicitar
	header->filename = args[4];

	//Configurar ruta de archivo
	header->destination_path = NULL;
	if(arg_num == 6){
		header->directory.set = 1;
		header->destination_path = args[5];
	}

	/* --OPERACIONES DE CONTROL --*/
	if(strcmp(args[2], "-u") == 0){
		header->operation = UPLOAD;
	}
	else if(strcmp(args[2], "-d") == 0){
		header->operation = DOWNLOAD;
	}

	switch (header->operation){

		case DOWNLOAD:  printf("Procesando descarga del archivo %s...\n", header->filename);
			    status = download(sockfd, header);
			    break;
		case UPLOAD: printf("Subiendo el archivo  %s al servidor..\n", header->filename);
			    status = upload(sockfd, header);
			    break;
		default:
			    printf("Opcion no válida. Uso: %s -u o -d\n", args[0]);
	}

	cleanup:
        returned = status;
	    if(recv(sockfd, &(status), sizeof(int32_t), 0) <= 0){
			shutdown(sockfd, SHUT_RD);
		}
		if(status > 0) status = returned;

		printf("[Message]: %s\n", errMessage(status)); 


	if(header != NULL) free(header);
	if(sockfd >= 0) close(sockfd);

	return status;

}

