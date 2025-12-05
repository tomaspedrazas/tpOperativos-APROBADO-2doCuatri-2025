#ifndef ESCUCHAR_WORKER_H
#define ESCUCHAR_WORKER_H

#include <utils_master.h>
#include <conexiones_master.h>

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
void recibir_read_data(int socket_cliente, char*** cadena, char*** file_tag);
void reenviar_error_a_control(int socket_control, query_error_t error_info);
void reenviar_finalizacion_ok_a_control(int socket_control, query_finalizado_ok_t finalizado_info);
void reenviar_read_data_a_control(int socket_control, int query_id, char** cadena, char** file_tag);

#endif