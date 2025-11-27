#include <escuchar_worker.h>

void *manejar_worker(void *arg)
{
    int socket_cliente = (int)(intptr_t)arg;
    
    while(true){
        // Esperar mensajes del worker
        op_code cod_op = recibir_codigo_operacion(socket_cliente);

        switch(cod_op) {

            case FINALIZACION_QUERY_ERROR: {

                query_error_t error_info = recibir_error_query(socket_cliente);

                actualizar_estado_query(error_info.id_query, EXIT);

                // Identificar el worker que envió el mensaje
                int worker_index = buscar_worker_por_socket(socket_cliente);
                if (worker_index == -1) {
                    log_error(logger, "No se encontró el worker para el socket %d", socket_cliente);
                    break;
                }

                liberar_worker(worker_index);
                marcar_worker_como_desocupado(worker_index);

                // TODO: Reenviar a query control y cerrar la conexión

                break;
            }

            case FINALIZACION_QUERY_OK: {
                
                query_finalizado_ok_t finalizado_info = recibir_finalizacion_query_ok(socket_cliente);

                actualizar_estado_query(finalizado_info.id_query, EXIT);

                // Identificar el worker que envió el mensaje
                int worker_index = buscar_worker_por_socket(socket_cliente);
                if (worker_index == -1) {
                    log_error(logger, "No se encontró el worker para el socket %d", socket_cliente);                    
                    break;
                }

                liberar_worker(worker_index);
                marcar_worker_como_desocupado(worker_index);

                // TODO: Avisar a query control y cerrar la conexión

                break;
            }
            
            case READ_COMPLETADO: {

                char** cadena = recibir_read_data(socket_cliente);

                // LOG OBLIGATORIO MASTER 6
                log_info(logger, "## Se envía un mensaje de lectura de la Query %s en el Worker %s al Query Control", cadena[0], cadena[1]);

                // TODO: Reenviar al query control
                break;
            }
            
            default:
                log_error(logger, "Código de operación desconocido del worker: %d", cod_op);
                break;
        }
    }
    
    return NULL;
}

query_error_t recibir_error_query(int socket_cliente) {
    query_error_t resultado = {0, 0, 0};
    
    size_t buffer_size;
    recv(socket_cliente, &buffer_size, sizeof(size_t), MSG_WAITALL);
    
    void* buffer = malloc(buffer_size);
    if (buffer == NULL) {
        log_error(logger, "Error al asignar memoria para el buffer");
        return resultado;
    }
    
    recv(socket_cliente, buffer, buffer_size, MSG_WAITALL);
    
    size_t offset = 0;
    memcpy(&resultado.id_query, buffer + offset, sizeof(int));
    offset += sizeof(int);
    log_info(logger, "Se recibió el ID del query: %d", resultado.id_query);
    
    memcpy(&resultado.pc_query, buffer + offset, sizeof(int));
    offset += sizeof(int);
    log_info(logger, "Se recibió el PC del query: %d", resultado.pc_query);
    
    memcpy(&resultado.codigo_error, buffer + offset, sizeof(op_code));
    log_info(logger, "Se recibió el motivo de error: %d", resultado.codigo_error);
    
    free(buffer);
    return resultado;
}

query_finalizado_ok_t recibir_finalizacion_query_ok(int socket_cliente) {
    query_finalizado_ok_t resultado = {0, 0};
    
    size_t buffer_size;
    recv(socket_cliente, &buffer_size, sizeof(size_t), MSG_WAITALL);
    
    void* buffer = malloc(buffer_size);
    if (buffer == NULL) {
        log_error(logger, "Error al asignar memoria para el buffer");
        return resultado;
    }
    
    recv(socket_cliente, buffer, buffer_size, MSG_WAITALL);
    
    size_t offset = 0;
    memcpy(&resultado.id_query, buffer + offset, sizeof(int));
    offset += sizeof(int);
    log_info(logger, "Se recibió el ID del query finalizado: %d", resultado.id_query);
    
    memcpy(&resultado.pc_query, buffer + offset, sizeof(int));
    log_info(logger, "Se recibió el PC del query finalizado: %d", resultado.pc_query);
    
    free(buffer);
    return resultado;
}

char** recibir_read_data(int socket_cliente) {

    int tamanio_cadena;
    
    size_t buffer_size;
    recv(socket_cliente, &buffer_size, sizeof(size_t), MSG_WAITALL);
    
    void* buffer = malloc(buffer_size);
    if (buffer == NULL) {
        log_error(logger, "Error al asignar memoria para el buffer");
        return NULL;
    }
    
    recv(socket_cliente, buffer, buffer_size, MSG_WAITALL);
    
    size_t offset = 0;
    memcpy(&tamanio_cadena, buffer + offset, sizeof(int));
    offset += sizeof(int);
    
    char** cadena = malloc(tamanio_cadena);
    if (*cadena == NULL) {
        log_error(logger, "Error al asignar memoria para la cadena");
        free(buffer);
        free(cadena);
        return NULL;
    }
    
    memcpy(*cadena, buffer + offset, tamanio_cadena);
    
    free(buffer);
    return cadena;
}


