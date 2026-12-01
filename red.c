/*-- CONFIGURAR OPCIONES DE RED --*/
#include "red.h"
#include "error.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/tcp.h>
#include <errno.h>
#include <pthread.h>
#include <signal.h>
#include <string.h>

//-------------------------------------------------------------------------------------
//-- SOCKETS SERVIDOR --
//-------------------------------------------------------------------------------------
static int optval;
static int status;
static int get_addr;

//-- SOCKETS SERVIDOR --
int sockServer(void){
	
	/*-- Configurando la estructura --*/
	struct addrinfo hints, *res;
	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_UNSPEC;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;

	if((get_addr = getaddrinfo(NULL, SERVER_PORT, &hints, &res)) != SUCCESS){
		return GET_ADDR_ERROR;
	}

	//Crear el SOCKET
	int sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    status = sockfd;

	if(sockfd == -1){
		status = SOCKET_ERROR;
        goto cleanup;
	}

	optval = 1;
	setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval));

	//Enlazar
	if(bind(status, res->ai_addr, res->ai_addrlen) == -1){	
		status = BIND_ERROR;
        goto cleanup;
	}

    //Escuchando conexiones...
	if(listen(sockfd, BACKLOG) == -1){
        status = LISTEN_ERROR;
	}

    cleanup:
        if(get_addr == SUCCESS) freeaddrinfo(res);
        if(status <= BIND_ERROR) close(sockfd);

    return status;
}
//
//-------------------------------------------------------------------------------------
/*-- SOCKET DEL CLIENTE --*/
//-------------------------------------------------------------------------------------
int sockClient(char* server_ip){

    int status;
    /*-- Configurando la estructura --*/
    struct addrinfo hints, *res;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    if((get_addr = getaddrinfo(server_ip, SERVER_PORT, &hints, &res)) != SUCCESS){
        status = GET_ADDR_ERROR;
        goto cleanup;       
    }

    //Crear el SOCKET    
    int sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    status = sockfd;

    if(status == -1){
        status = SOCKET_ERROR;
        goto cleanup; 
    }

    if(connect(sockfd, res->ai_addr, res->ai_addrlen) == -1){
        status = CONNECT_ERROR;   
    }
    
    cleanup:  
        printf("STATUS RED %d\n", status);
        if(get_addr == SUCCESS) freeaddrinfo(res);
        if(status == CONNECT_ERROR) close(sockfd);

    return status;
}
//

