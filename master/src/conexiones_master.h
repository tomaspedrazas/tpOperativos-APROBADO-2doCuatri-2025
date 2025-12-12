#ifndef CONEXIONES_MASTER_H
#define CONEXIONES_MASTER_H

#include <utils_master.h>

void inicializar_semaforos_y_estructuras();
void conexiones_master();
void *aceptar_conexiones_master(void *arg);
int recv_safe(int socket, void* buffer, size_t size);
op_code recibir_codigo_operacion_worker_a_master(int socket);
op_code recibir_codigo_operacion_query_control_a_master(int socket);
void worker_desconectado(int socket_cliente);
void query_control_desconectado(int socket_cliente);
void remover_worker_desocupado_por_id(int identificador);


#endif