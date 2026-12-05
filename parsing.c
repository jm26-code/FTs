//Fnciones de paraseo
#include "parsing.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include "transfer.h"


//imprimir uso
void print_usage(const char* prog){
    fprintf(stderr, "Uso:\n");
    fprintf(stderr, "Servidor: %s -S\n", prog);
    fprintf(stderr, "Cliente: %s -C <-u | -d> <IP> <filename> [dir-destino].\n", prog);
}

//Vlidar IP
bool is_a_ip(const char* ip){
    struct in_addr ipv4;
    struct in6_addr ipv6;
    return (inet_pton(AF_INET, ip, &ipv4) == 1 || inet_pton(AF_INET6, ip, &ipv6));
}

//Argumentos de parseo
bool arguments_parsing(int argc, char** argv, AppConfig* cfg){
    //Inicializar a cero
    memset(cfg, 0, sizeof(AppConfig));
    cfg->mode = NO_MODE;

    int opt;
    bool defined_operation = false;

    while ((opt = getopt(argc, argv, "SCu:d:")) != -1){
        switch (opt) {
            case 'S':
                if(cfg->mode != NO_MODE) return false;
                cfg->mode = SERVER_MODE;
                break;
            case 'C':
                if(cfg->mode != NO_MODE) return false;
                cfg->mode = CLIENT_MODE;
                break;
            case 'u':
            case 'd':
                if(defined_operation) return false;
                defined_operation = true;
                cfg->header.operation = (opt == 'u')? UPLOAD : DOWNLOAD;
                cfg->server_ip = optarg;
                break;
            case '?':
                return false;
        }
    }

    //Argumentos posicionales
    int positional = argc - optind;

    if(cfg->mode == SERVER_MODE){
        return (!defined_operation && positional == 0);
    }
    if(cfg->mode == CLIENT_MODE){
        if(!defined_operation || !is_a_ip(cfg->server_ip)){
            fprintf(stderr, "Error: Debes indicar -u <IP> o -d <IP> con una ip válida.\n");
            return false;
        }
        if(positional < 1 || positional > 2){
            fprintf(stderr, "Error: Se reqiere <filename> y opcionalmente [dir-destino].\n");
            return false;
        }

        return true;
    }

    return false;
}