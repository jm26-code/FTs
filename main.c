#include "server.h"
#include "client.h"
#include "error.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int status;
int main(int argc, char** argv){
	puts("-- FILE TRANSFER SERVER --");

	if(argc == 1){
		fprintf(stderr, "Faltan argumentos\nUse: %s, luego <-C> o <-S>\n", argv[0]);
		return EXIT_FAILURE;
	}

	if(strcmp(argv[1], "-S") == 0){
		status = server();
		printf("Massage: %s\n", errMessage(status));
		return status;
	}

	else if(strcmp(argv[1], "-C") == 0){
		//Programa del cliente...
		status = client(argc, argv);
		return status;
	}
	else{
		printf("Parametro incorrecto. Use %s, luego '-S' o  '-C'.\n", argv[0]);
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}
