//
#ifndef ERROR_H
#define ERROR_H

#include <stdint.h>

typedef enum {
    SUCCESS = 0, //Éxito
    GET_ADDR_ERROR = -1, //Error de traduccion DNS
    SOCKET_ERROR = -2,
    CONNECT_ERROR = -3, 
    BIND_ERROR = -4,
    LISTEN_ERROR = -5,
    ACCEPT_ERROR = -6,
    PTHREAD_ERROR = -8, //Eror al crear el hilo
    MEMORY_ERROR = -9,
    READ_ERROR = -10,
    WRITE_ERROR = -11,
    OPEN_FILE_READ_ERROR = -12,
    OPEN_FILE_WRITE_ERROR = -13,
    OPEN_REMOTE_FILE_READ_ERROR = -14,
    OPEN_REMOTE_FILE_WRITE_ERROR = -15,
    PATH_NAME_ERROR = -16,
    UNEXPECTED_CLOSURE = -17,
    CRITICAL_SENDFILE_ERROR = -18,
    TRANSFER_ERROR = -19,
    FSTAT_ERROR = -20,
    CLIENT_DISCONNECTED = -21,
    SERVER_CLOSED = -22,
    HEADER_NOT_SENT = -23,
    HEADER_NOT_RECEIVED = -24
} ErrorCode;

char* errMessage(int code);

#endif