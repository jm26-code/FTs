
#include "error.h"
#include <stdio.h>
#include <unistd.h>

/* Funcion traductora de Codigos de Error */
char* errMessage(int code){
     char* message = NULL;
     switch (code){
        
          case SUCCESS: message = "Operacion exitosa!";
               break;   
          case GET_ADDR_ERROR: message = "Error en getaddrinfo";
               break;
          case SOCKET_ERROR: message = "Error al crear el socket";
               break;
          case CONNECT_ERROR: message = "Error de conexion.";
               break;
          case BIND_ERROR: message = "Error al enlazar el socket";
               break;
          case LISTEN_ERROR: message = "Error  en listen";
               break;
          case ACCEPT_ERROR: message = "Error en accept";
               break;
          case HEADER_NOT_SENT: message = "HeaderFile no enviado.";
               break;
          case HEADER_NOT_RECEIVED: message = "HeaderFile no recibido.";
               break;
          case PTHREAD_ERROR: message = "Error al crear el hilo: pthread_create failed!";
               break;
          case MEMORY_ERROR: message = "Error en malloc";
               break;
          case READ_ERROR: message = "Error de lectura.";
               break;
          case WRITE_ERROR: message = "Error al escribir en disco.";
               break;
          case OPEN_FILE_READ_ERROR: message = "No fue posible encontrar el nombre de archivo para lectura.";
               break;
          case OPEN_FILE_WRITE_ERROR: message = "No fue posible encontrar el directorio de archivo para escritura.";
               break;
          case OPEN_REMOTE_FILE_READ_ERROR: message = "Nombre de archivo remoto no válido!";
               break;
          case OPEN_REMOTE_FILE_WRITE_ERROR: message = "Nombre de directorio remoto no válido!";
               break;
          case PATH_NAME_ERROR: message = "No se pudo obtener nombre o ruta de archivo.";
               break;
          case UNEXPECTED_CLOSURE: message = "Conexion cerrada inesperadamente.";
               break;
          case TRANSFER_ERROR: message = "Error de carga o descarga [trasferencia].";
               break;
          case CRITICAL_SENDFILE_ERROR: message = "Error ctítico en sendfile().";
               break;
          case FSTAT_ERROR: message = "Error en fstat(): No fue posible obtener el tamaño de archivo.";
               break;
          case CLIENT_DISCONNECTED: message = "[INFO]: El cliente se desconectó durante la transferencia";
               break;
          case SERVER_CLOSED: message = "[INFO]: Canal de servidor cerrado.";
               break;
          default:
               message = "[INFO]: Valor no valido!";
    }

    return message;
}

