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
#include <semaphore.h>

typedef struct {
    t_query** queries_pendientes;
    int count;
    int capacity;
    pthread_mutex_t mutex;
} cola_queries_t;

extern cola_queries_t cola_queries;

extern char* puerto_escucha;

extern int puerto_escucha_num;
extern char* log_level;
extern char* algoritmo_planificacion;
extern char* tiempo_aging;
extern int servidor_master;

extern int contador_querys;

void conexiones_master();
void* aceptar_conexiones_master(void* arg);
void* manejar_master();
void* manejar_worker();
void registrar_worker(int socket_cliente);
int recibir_identificador(int socket_cliente);
t_query* recibir_query_del_control(int socket_cliente);
bool enviar_query_a_worker(t_query* query);

void enviar_a_worker_especifico(int worker_index, t_query* query);
int encontrar_worker_disponible();
void procesar_queries_pendientes();

#endif