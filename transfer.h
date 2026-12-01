#ifndef TRANSFER_H
#define TRANSFER_H

#include <stdint.h>
#include <stddef.h>

#define BUF_SIZE (8 * 1024 * 1024)

typedef enum {
	UPLOAD,
	DOWNLOAD
} FileOption;

typedef struct {
	unsigned set : 1;
} Directory;

typedef struct __attribute__((packed)) {
	FileOption operation;
	Directory directory;
	char* filename;
	char* destination_path;
	uint64_t filesize;
	size_t file_len;
	size_t path_len;
	int32_t transfer_status;
} FileHeader;

void send_struct(int socket, FileHeader* header);
FileHeader* recv_struct(int socket);

/* Funciones del SERVIDOR */
int server_recv(int sockfd, FileHeader* header);
int server_send(int sockfd, FileHeader* header);

/* Fuciones del CLIENTE */
int download(int sockfd, FileHeader* header);
int upload(int sockfd, FileHeader* header);

#endif