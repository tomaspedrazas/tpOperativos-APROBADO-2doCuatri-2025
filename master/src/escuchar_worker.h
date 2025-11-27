#ifndef ESCUCHAR_WORKER_H
#define ESCUCHAR_WORKER_H

#include <commons/log.h>
#include <commons/string.h>
#include <commons/config.h>
#include <commons/error.h>
#include <utils/shared.h>
#include <utils/conexiones.h>
#include <utils/mensajes.h>
#include <pthread.h>
#include <semaphore.h>
#include <utils_master.h>

typedef struct {
    int id_query;
    int pc_query;
    op_code codigo_error;
} query_error_t;

typedef struct {
    int id_query;
    int pc_query;
} query_finalizado_ok_t;

void* manejar_worker();
query_error_t recibir_error_query(int socket_cliente);
query_finalizado_ok_t recibir_finalizacion_query_ok(int socket_cliente);
char** recibir_read_data(int socket_cliente);

#endif