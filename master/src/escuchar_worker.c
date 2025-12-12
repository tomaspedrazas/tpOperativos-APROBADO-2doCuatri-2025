#include <escuchar_worker.h>

void *manejar_worker(void *arg)
{
    int socket_cliente = (int)(intptr_t)arg;
    bool desconectado = false;

    while(true){
        // Esperar mensajes del worker
        op_code cod_op = recibir_codigo_operacion_worker_a_master(socket_cliente);

        // Si hubo error de lectura (worker desconectado), salir del loop
        if (cod_op == -1) {
            break;
        }

        switch(cod_op) {

            case FINALIZACION_QUERY_ERROR: {
                query_error_t error_info = recibir_error_query(socket_cliente);

                // Si id_query es 0, hubo error al recibir (desconexión)
                if (error_info.id_query == 0) {
                    desconectado = true;
                    break;
                }

                actualizar_estado_query(error_info.id_query, EXIT);

                worker_info_t info = obtener_info_worker(socket_cliente);
                if (info.worker_index == -1) break;

                liberar_worker(info.worker_index);

                reenviar_error_a_control(info.socket_control, error_info);
                cerrar_socket(info.socket_control);
                break;
            }

            case FINALIZACION_QUERY_OK: {
                query_finalizado_ok_t finalizado_info = recibir_finalizacion_query_ok(socket_cliente);

                // Si id_query es 0, hubo error al recibir (desconexión)
                if (finalizado_info.id_query == 0) {
                    desconectado = true;
                    break;
                }

                actualizar_estado_query(finalizado_info.id_query, EXIT);

                worker_info_t info = obtener_info_worker(socket_cliente);
                if (info.worker_index == -1) break;

                // LOG OBLIGATORIO MASTER 9
                log_info(logger,"## Se terminó la Query %d en el Worker %d", finalizado_info.id_query, info.worker_index);
                log_warning(logger, "Se va a liberar la query %d", array_workers[info.worker_index].query_actual->id_query);
                liberar_worker(info.worker_index);

                /*pthread_mutex_lock(&cola_queries.mutex);
                remover_query_de_cola(array_workers[info.worker_index].query_actual);
                pthread_mutex_unlock(&cola_queries.mutex);*/

                reenviar_finalizacion_ok_a_control(info.socket_control, finalizado_info);
                cerrar_socket(info.socket_control);
                break;
            }

            case READ_COMPLETADO:
            case READ_COMPLETADO_BLOQUE_NO_ESCRITO:
            case READ_COMPLETADO_BLOQUE_ESCRITO: {
                char** cadena;
                char** file_tag;
                recibir_read_data(socket_cliente, &cadena, &file_tag);

                // Si cadena es NULL, hubo error al recibir (desconexión)
                if (cadena == NULL) {
                    desconectado = true;
                    break;
                }

                worker_info_t info = obtener_info_worker(socket_cliente);
                if (info.worker_index == -1) {
                    log_error(logger, "No se encontró worker_index para socket %d", socket_cliente);
                    break;
                }

                // LOG OBLIGATORIO MASTER 10
                log_info(logger, "## Se envía un mensaje de lectura de la Query %d en el Worker %d al Query Control", info.query_id, info.worker_index);

                reenviar_read_data_a_control(info.socket_control, info.query_id, cadena, file_tag);

                break;
            }

            case FINALIZACION_QUERY_DESALOJADA: {
                query_finalizado_ok_t desalojada_info = recibir_finalizacion_query_ok(socket_cliente);

                // Si id_query es 0, hubo error al recibir (desconexión)
                if (desalojada_info.id_query == 0) {
                    desconectado = true;
                    break;
                }

                worker_info_t info = obtener_info_worker(socket_cliente);
                if (info.worker_index == -1) break;

                // Obtener ambas queries
                pthread_mutex_lock(&worker_mutex);
                t_query *query_desalojada = array_workers[info.worker_index].query_siendo_desalojada;
                t_query *nueva_query = array_workers[info.worker_index].query_actual;
                pthread_mutex_unlock(&worker_mutex);

                log_trace(logger, "[MASTER][MANEJAR_WORKER][CASE FINALIZACION_QUERY_DESALOJADA] Query %d desalojada en Worker %d para ejecutar query %d. PC final: %d",
                         desalojada_info.id_query, info.worker_index, nueva_query ? nueva_query->id_query : -1, desalojada_info.pc_query);

                if (query_desalojada != NULL) {
                    // Actualizar el PC de la query desalojada
                    query_desalojada->pc_query = desalojada_info.pc_query;
                    query_desalojada->estado = READY;

                    // Re-encolar la query desalojada SIN hacer sem_post todavía
                    // Lo haremos después de enviar la nueva query para evitar race condition
                    agregar_query_a_cola(query_desalojada, false);

                    log_trace(logger, "[MASTER][MANEJAR_WORKER][CASE FINALIZACION_QUERY_DESALOJADA] Query %d re-encolada con PC %d", query_desalojada->id_query, query_desalojada->pc_query);

                    // Limpiar el campo temporal
                    pthread_mutex_lock(&worker_mutex);
                    array_workers[info.worker_index].query_siendo_desalojada = NULL;
                    pthread_mutex_unlock(&worker_mutex);
                } else {
                    log_error(logger, "[MASTER][MANEJAR_WORKER][CASE FINALIZACION_QUERY_DESALOJADA] No se encontró query_siendo_desalojada para Worker %d", info.worker_index);
                }

                // AHORA enviar la nueva query (después de procesar el desalojo)
                if (nueva_query != NULL) {
                    // Actualizar estado de la nueva query
                    nueva_query->estado = EXEC;

                    // Actualizar tracking de prioridades
                    actualizar_menor_prioridad_en_ejecucion(nueva_query, info.worker_index);

                    // Enviar la query al worker
                    enviar_paquete_query(info.worker_index, nueva_query);

                    log_trace(logger, "[MASTER][MANEJAR_WORKER][CASE FINALIZACION_QUERY_DESALOJADA] Se envía la query %d al Worker %d después del desalojo",
                             nueva_query->id_query, info.worker_index);
                }

                // AHORA sí hacer sem_post para la query desalojada, después de que la nueva esté ejecutándose
                // Esto evita que el aging/planificador se despierte antes de que la nueva query esté realmente en EXEC
                if (query_desalojada != NULL) {
                    sem_post(&semaforo_queries);
                    log_trace(logger, "[MASTER][MANEJAR_WORKER][CASE FINALIZACION_QUERY_DESALOJADA] sem_post realizado para query desalojada %d", query_desalojada->id_query);
                }

                log_trace(logger, "[MASTER][MANEJAR_WORKER][CASE FINALIZACION_QUERY_DESALOJADA] Desalojo completado. Worker %d (%d) ejecutando nueva query %d",
                         info.worker_index, array_workers[info.worker_index].identificador, nueva_query ? nueva_query->id_query : -1);

                break;
            }

            default:
                log_error(logger, "[MASTER][MANEJAR_WORKER] Código de operación desconocido del worker: %d", cod_op);
                break;
        }

        // Si se detectó desconexión en medio de un recv, llamar a worker_desconectado y salir
        if (desconectado) {
            worker_desconectado(socket_cliente);
            break;
        }
    }

    return NULL;
}

query_error_t recibir_error_query(int socket_cliente) {
    query_error_t resultado = {0, 0, 0};

    size_t buffer_size;
    if (recv_safe(socket_cliente, &buffer_size, sizeof(size_t)) <= 0) {
        return resultado;
    }

    void* buffer = malloc(buffer_size);
    if (buffer == NULL) {
        log_error(logger, "Error al asignar memoria para el buffer");
        return resultado;
    }

    if (recv_safe(socket_cliente, buffer, buffer_size) <= 0) {
        free(buffer);
        return resultado;
    }

    size_t offset = 0;
    memcpy(&resultado.id_query, buffer + offset, sizeof(int));
    offset += sizeof(int);
    log_trace(logger, "Se recibió el ID del query: %d", resultado.id_query);

    memcpy(&resultado.pc_query, buffer + offset, sizeof(int));
    offset += sizeof(int);
    log_trace(logger, "Se recibió el PC del query: %d", resultado.pc_query);

    memcpy(&resultado.codigo_error, buffer + offset, sizeof(op_code));
    log_trace(logger, "Se recibió el motivo de error: %d", resultado.codigo_error);

    free(buffer);
    return resultado;
}

query_finalizado_ok_t recibir_finalizacion_query_ok(int socket_cliente) {
    query_finalizado_ok_t resultado = {0, 0};

    size_t buffer_size;
    if (recv_safe(socket_cliente, &buffer_size, sizeof(size_t)) <= 0) {
        return resultado;
    }

    void* buffer = malloc(buffer_size);
    if (buffer == NULL) {
        log_error(logger, "Error al asignar memoria para el buffer");
        return resultado;
    }

    if (recv_safe(socket_cliente, buffer, buffer_size) <= 0) {
        free(buffer);
        return resultado;
    }

    size_t offset = 0;
    memcpy(&resultado.id_query, buffer + offset, sizeof(int));
    offset += sizeof(int);
    log_trace(logger, "Se recibió el ID del query finalizado: %d", resultado.id_query);

    memcpy(&resultado.pc_query, buffer + offset, sizeof(int));
    log_trace(logger, "Se recibió el PC del query finalizado: %d", resultado.pc_query);

    free(buffer);
    log_trace(logger,"CHECKPOINT 1");
    return resultado;
}

void recibir_read_data(int socket_cliente, char*** _cadena, char*** _file_tag) {

    int tamanio_cadena;
    int tamanio_file_tag;

    size_t buffer_size;
    if (recv_safe(socket_cliente, &buffer_size, sizeof(size_t)) <= 0) {
        return;
    }

    void* buffer = malloc(buffer_size);
    if (buffer == NULL) {
        log_error(logger, "Error al asignar memoria para el buffer");
        return;
    }

    if (recv_safe(socket_cliente, buffer, buffer_size) <= 0) {
        free(buffer);
        return;
    }

    size_t offset = 0;

    // Recibir query_id que no se usa
    int query_id;
    memcpy(&query_id, buffer + offset, sizeof(int));
    offset += sizeof(int);

    memcpy(&tamanio_cadena, buffer + offset, sizeof(int));
    offset += sizeof(int);

    char** cadena = malloc(sizeof(char*));
    if (cadena == NULL) {
        log_error(logger, "Error al asignar memoria para cadena");
        free(buffer);
        return;
    }

    *cadena = malloc(tamanio_cadena + 1);
    if (*cadena == NULL) {
        log_error(logger, "Error al asignar memoria para la cadena");
        free(buffer);
        free(cadena);
        return;
    }

    memcpy(*cadena, buffer + offset, tamanio_cadena);
    (*cadena)[tamanio_cadena] = '\0';
    offset += tamanio_cadena;

    memcpy(&tamanio_file_tag, buffer + offset, sizeof(int));
    offset += sizeof(int);

    char** file_tag = malloc(sizeof(char*));
    if (file_tag == NULL) {
        log_error(logger, "Error al asignar memoria para file:tag");
        free(buffer);
        return;
    }

    *file_tag = malloc(tamanio_file_tag + 1);
    if (*file_tag == NULL) {
        log_error(logger, "Error al asignar memoria para la cadena");
        free(buffer);
        free(file_tag);
        return;
    }

    memcpy(*file_tag, buffer + offset, tamanio_file_tag);
    (*file_tag)[tamanio_file_tag] = '\0';
    offset += tamanio_file_tag;

    //log_trace(logger, "Master recibió de Worker: tamanio=%d, file:tag='%s', contenido='%s'", tamanio_file_tag, *file_tag, *cadena);

    free(buffer);
    *_cadena = cadena;;
    *_file_tag = file_tag;
}

void reenviar_error_a_control(int socket_control, query_error_t error_info) {
    t_paquete* paquete = crear_paquete(FINALIZACION_QUERY_ERROR);
    
    agregar_a_paquete(paquete, &error_info.id_query, sizeof(int));
    agregar_a_paquete(paquete, &error_info.pc_query, sizeof(int));
    agregar_a_paquete(paquete, &error_info.codigo_error, sizeof(op_code));
    
    enviar_paquete(paquete, socket_control);
    eliminar_paquete(paquete);
}

void reenviar_finalizacion_ok_a_control(int socket_control, query_finalizado_ok_t finalizado_info) {
    t_paquete* paquete = crear_paquete(FINALIZACION_QUERY_OK);
        
    enviar_paquete(paquete, socket_control);
    eliminar_paquete(paquete);
}

void reenviar_read_data_a_control(int socket_control, int query_id, char** cadena, char** file_tag) {
    t_paquete* paquete = crear_paquete(READ_COMPLETADO);
    
    int tamanio_cadena = strlen(*cadena) + 1;
    agregar_a_paquete(paquete, &tamanio_cadena, sizeof(int));
    agregar_a_paquete(paquete, *cadena, tamanio_cadena);
    int tamanio_file_tag = strlen(*file_tag) + 1;
    agregar_a_paquete(paquete, &tamanio_file_tag, sizeof(int));
    agregar_a_paquete(paquete, *file_tag, tamanio_file_tag);
    
    enviar_paquete(paquete, socket_control);
    eliminar_paquete(paquete);
}