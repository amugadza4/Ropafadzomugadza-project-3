#ifndef SERVER_H
#define SERVER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <pthread.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include "list.h"

#define PORT 8888
#define BACKLOG 10
#define TRUE 1
#define FALSE 0

extern int chat_serv_sock_fd;
extern int numReaders;
extern pthread_mutex_t mutex;
extern pthread_mutex_t rw_lock;

extern const char *server_MOTD;

int get_server_socket();
int start_server(int serv_socket, int backlog);
int accept_client(int serv_sock);

void sigintHandler(int sig_num);

void *client_receive(void *arg);

#endif
