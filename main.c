#include "server.h"
#include "parsing.h"
#include "client.h"
#include "error.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int status;
int main(int argc, char** argv){
	puts("-- FILE TRANSFER SERVER --");

	//Evaluar argumentos...
	AppConfig cfg;
	if(!arguments_parsing(argc, argv, &cfg)){
		print_usage(argv[0]);
		return EXIT_FAILURE;
	}

	if(cfg.mode == SERVER_MODE){
		//Iniciar servidor
		status = server();
		return status;
	}
	else if(cfg.mode == CLIENT_MODE){
		//Iniciar cliente
		status = client(argc, argv);
		printf("Fatal: %s\n", errMessage(status));
		return status;
	}

	return EXIT_SUCCESS;
}
