#ifndef PARSING_H
#define PARSING_H

#include <stdbool.h>
#include "transfer.h"

typedef enum {
    NO_MODE,
    SERVER_MODE,
    CLIENT_MODE
}ExecutionMode;

typedef struct {
    ExecutionMode mode;
    const char* server_ip;
    FileHeader header;
}AppConfig;

void print_usage(const char* prog);
bool arguments_parsing(int argc, char** argv, AppConfig* cfg);

#endif