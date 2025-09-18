
#ifndef CONEXIONES_H_
#define CONEXIONES_H_

#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>
#include <netdb.h>
#include <commons/log.h>
#include <commons/config.h>
#include <commons/collections/list.h>
#include <string.h>
#include <assert.h>
#include <utils/shared.h>

int iniciar_servidor(char *puerto);
int esperar_cliente(int socket_servidor, char* descripcion);
int conectar_a_servidor(char *ip, char *puerto, char* descripcion);
void cerrar_socket(int socket_fd);
#endif

