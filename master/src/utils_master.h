#ifndef UTILS_MASTER_H
#define UTILS_MASTER_H

#include <commons/log.h>
#include <commons/string.h>
#include <commons/config.h>
#include <commons/error.h>
#include <utils/shared.h>
#include <utils/conexiones.h>
#include <utils/mensajes.h>
#include <pthread.h>

extern char* puerto_escucha;

extern int puerto_escucha_num;
extern char* log_level;
extern char* algoritmo_planificacion;
extern char* tiempo_aging;
extern int servidor_master;

void conexiones_master();
void* aceptar_conexiones_master(void* arg);
void* manejar_master();
void* manejar_worker();
void registrar_worker(int socket_cliente);
int recibir_identificador(int socket_cliente);

#endif