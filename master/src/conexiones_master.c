
#include <conexiones_master.h>

#define MAX_WORKERS 10

void inicializar_semaforos_y_estructuras()
{
    // Inicializar el semáforo de queries pendientes (comienza en 0 - bloqueado)
    sem_init(&semaforo_queries, 0, 0);
    sem_init(&semaforo_workers_desocupados, 0, 0);

    // Inicializar la estructura de workers desocupados
    workers_desocupados.capacity = MAX_WORKERS;
    workers_desocupados.workers_desocupados = malloc(sizeof(worker*) * MAX_WORKERS);
    workers_desocupados.count = 0;

    log_trace(logger, "Semáforos y estructuras inicializadas");
}

void conexiones_master()
{
    servidor_master = iniciar_servidor(puerto_escucha);

    pthread_t hilo_master;

    pthread_create(&hilo_master, NULL, aceptar_conexiones_master, 0);

    pthread_join(hilo_master, NULL);
}

void *aceptar_conexiones_master(void *arg)
{

    op_code cod_operacion = 0;

    while (1)
    {
        int socket_cliente = esperar_cliente(servidor_master, "cliente");

        cod_operacion = recibir_codigo_operacion(socket_cliente);
        switch (cod_operacion)
        {
        // En caso que se conecte un query control
        case QUERY_CONTROL_HANDSHAKE:
            log_trace(logger, "Se conectó el Query Control");

            // Leer el resto del paquete para evitar desfasaje
            recibir_paquete_vacio(socket_cliente);

            pthread_t hilo_gestion_master;
            pthread_create(&hilo_gestion_master, NULL, manejar_query_control, (void*)(intptr_t)socket_cliente);
            pthread_detach(hilo_gestion_master);
            break;

        // En caso que se conecte un worker
        case WORKER_MASTER_HANDSHAKE:
            log_trace(logger, "Se conectó un Worker");

            // Leer el resto del paquete para evitar desfasaje
            recibir_paquete_vacio(socket_cliente);

            enviar_ok(WORKER_MASTER_HANDSHAKE, socket_cliente);
            registrar_worker(socket_cliente);
            pthread_t hilo_gestion_worker;
            pthread_create(&hilo_gestion_worker, NULL, manejar_worker, (void*)(intptr_t)socket_cliente);
            pthread_detach(hilo_gestion_worker);
            break;

        default:
            log_error(logger, "Tipo de cliente desconocido");
            break;
        }
    }
}

// recv interceptado para manejar desconexiones de workers
int recv_safe(int socket, void* buffer, size_t size) {
    int bytes = recv(socket, buffer, size, MSG_WAITALL);
    if (bytes <= 0) {
        // Desconectado o error de lectura
        log_warning(logger, "Error al recibir datos (socket %d): %d bytes recibidos", socket, bytes);
        return -1;
    }
    return bytes;
}

op_code recibir_codigo_operacion_query_control_a_master(int socket) {
    op_code cod_op;
    int bytes = recv(socket, &cod_op, sizeof(op_code), MSG_WAITALL);

    if (bytes <= 0) {
        // Desconexión esperada - no loguear como warning
        log_trace(logger, "Query Control desconectado o sin datos (socket %d)", socket);
        query_control_desconectado(socket);
        return -1;
    }

    return cod_op;
}

op_code recibir_codigo_operacion_worker_a_master(int socket)
{
    op_code cod_op;
    int bytes = recv_safe(socket, &cod_op, sizeof(op_code));

    if (bytes <= 0) {
        log_trace(logger, "Detectada desconexión del worker (socket %d)", socket);
        worker_desconectado(socket);
        return -1;
    }

    return cod_op;
}

void worker_desconectado(int socket_cliente)
/*
Los módulos Worker se podrán conectar y desconectar en tiempo de ejecución.
Al momento de que un Worker se desconecte, la Query que se encontraba en ejecución en dicho
Worker se finalizará con error y se notificará al Query Control correspondiente.
*/
{
    int worker_index = buscar_worker_por_socket(socket_cliente);
    if (worker_index == -1) {
        log_error(logger, "No se encontró el worker para el socket %d", socket_cliente);
        close(socket_cliente);
        return;
    }

    pthread_mutex_lock(&worker_mutex);
    worker* w = &array_workers[worker_index];
    t_query* query_en_ejecucion = w->query_actual;
    int socket_control = (query_en_ejecucion != NULL) ? query_en_ejecucion->socket_control : -1;
    int id_query = (query_en_ejecucion != NULL) ? query_en_ejecucion->id_query : -1;
    int identificador = w->identificador;
    bool estaba_ocupado = w->ocupado;

    w->ocupado = false;
    w->query_actual = NULL;

    // Decrementar la cantidad de workers
    cantidad_workers--;
    int workers_restantes = cantidad_workers;

    pthread_mutex_unlock(&worker_mutex);

    // Si tenía una query en ejecución, notificar al Query Control
    if (estaba_ocupado && query_en_ejecucion != NULL) {
        query_error_t error_info = {
            .id_query = id_query,
            .pc_query = query_en_ejecucion->pc_query,
            .codigo_error = FINALIZACION_QUERY_ERROR
        };

        actualizar_estado_query(id_query, EXIT);
        reenviar_error_a_control(socket_control, error_info);
        cerrar_socket(socket_control);

        // LOG OBLIGATORIO MASTER 4
        log_info(logger, "## Se desconecta el Worker %d - Se finaliza la Query %d - Cantidad total de Workers: %d", identificador, id_query, workers_restantes);
    }

    // Remover de la lista de desocupados si estaba
    remover_worker_desocupado_por_id(identificador);

    // Cerrar el socket del worker
    close(socket_cliente);

    log_trace(logger, "El Worker %d se ha desconectado", identificador);
}

void remover_worker_desocupado_por_id(int identificador) {
    pthread_mutex_lock(&workers_desocupados.mutex);

    bool encontrado = false;
    for (size_t i = 0; i < workers_desocupados.count; i++) {
        worker* w = workers_desocupados.workers_desocupados[i];
        if (w != NULL && w->identificador == identificador) {
            // Compactar el array
            for (size_t j = i; j + 1 < workers_desocupados.count; j++) {
                workers_desocupados.workers_desocupados[j] = workers_desocupados.workers_desocupados[j + 1];
            }
            workers_desocupados.workers_desocupados[workers_desocupados.count - 1] = NULL;
            workers_desocupados.count--;
            encontrado = true;
            break;
        }
    }

    pthread_mutex_unlock(&workers_desocupados.mutex);

    // Decrementar el semáforo si se removió el worker
    if (encontrado) {
        sem_wait(&semaforo_workers_desocupados);
    }
}

/*
Ante la desconexión de un módulo Query Control, la Query enviada por el mismo deberá cancelarse.
En el caso de que la Query se encuentre en READY, la misma se deberá enviar a EXIT directamente.
En caso de que la Query se encuentre en EXEC, previamente se deberá notificar al Worker que la está
ejecutando que debe desalojar dicha Query.
*/
void query_control_desconectado(int socket_cliente) {
    log_trace(logger, "Query Control desconectado (socket %d)", socket_cliente);

    // Buscar la query asociada a este socket de control
    pthread_mutex_lock(&cola_queries.mutex);

    t_query* query_a_cancelar = NULL;
    int query_index = -1;

    // Buscar en la cola de queries pendientes
    for (int i = 0; i < cola_queries.count; i++) {
        if (cola_queries.queries_pendientes[i]->socket_control == socket_cliente) {
            query_a_cancelar = cola_queries.queries_pendientes[i];
            query_index = i;
            break;
        }
    }

    pthread_mutex_unlock(&cola_queries.mutex);

    if (query_a_cancelar != NULL) {
        // La query está en READY, pasarla a EXIT directamente
        if (query_a_cancelar->estado == READY) {
            log_trace(logger, "Query %d estaba en READY, se pasa a EXIT por desconexión del Query Control",
                     query_a_cancelar->id_query);
            actualizar_estado_query(query_a_cancelar->id_query, EXIT);

            // Remover de la cola de pendientes
            pthread_mutex_lock(&cola_queries.mutex);
            for (int i = query_index; i < cola_queries.count - 1; i++) {
                cola_queries.queries_pendientes[i] = cola_queries.queries_pendientes[i + 1];
            }
            cola_queries.count--;
            pthread_mutex_unlock(&cola_queries.mutex);

            // Decrementar el semáforo de queries pendientes
            //log_error(logger, "Señal de semáforo de queries pendiente decrementada por desconexión de Query Control"); // TODO: ELIMINAR
            sem_wait(&semaforo_queries);
        }
    }

    // Buscar si hay un worker ejecutando la query de este control
    pthread_mutex_lock(&worker_mutex);

    int worker_index = -1;
    t_query* query_en_ejecucion = NULL;

    for (int i = 0; i < cantidad_workers; i++) {
        if (array_workers[i].ocupado &&
            array_workers[i].query_actual != NULL &&
            array_workers[i].query_actual->socket_control == socket_cliente) {
            worker_index = i;
            query_en_ejecucion = array_workers[i].query_actual;
            break;
        }
    }

    pthread_mutex_unlock(&worker_mutex);

    // Si la query está en EXEC, desalojar
    if (worker_index != -1 && query_en_ejecucion != NULL) {
        log_trace(logger, "Query %d estaba en EXEC en Worker %d, se solicita desalojo por desconexión del Query Control",
                 query_en_ejecucion->id_query, array_workers[worker_index].identificador);

        // Enviar mensaje de desalojo al worker
        t_paquete* paquete_desalojo = crear_paquete(DESALOJAR_QUERY);
        enviar_paquete(paquete_desalojo, array_workers[worker_index].socket);
        eliminar_paquete(paquete_desalojo);

        log_trace(logger, "Señal de desalojo enviada al Worker %d", array_workers[worker_index].identificador);

        // Recibir PC del worker
        op_code cod_op = recibir_codigo_operacion(array_workers[worker_index].socket);
        if (cod_op != FINALIZACION_QUERY_DESALOJADA) {
            log_error(logger, "Error: Se esperaba FINALIZACION_QUERY_DESALOJADA tras desalojo por desconexión, se recibió %d", cod_op);
        } else {
            // Recibir el tamaño del buffer
            size_t buffer_size;
            recv(array_workers[worker_index].socket, &buffer_size, sizeof(size_t), MSG_WAITALL);

            // Recibir el PC (lo descartamos porque la query va a EXIT)
            uint32_t pc_recibido;
            recv(array_workers[worker_index].socket, &pc_recibido, sizeof(uint32_t), MSG_WAITALL);

        // Cambiar estado de la query a EXIT
        actualizar_estado_query(query_en_ejecucion->id_query, EXIT);

        // Guardar el id y prioridad para el log obligatorio
        if (query_a_cancelar == NULL) {
            query_a_cancelar = query_en_ejecucion;
        }

        // Liberar el worker
        liberar_worker(worker_index);

        // LOG OBLIGATORIO MASTER 7
        log_info(logger, "## Se desaloja la Query %d del Worker %d", query_en_ejecucion->id_query, array_workers[worker_index].identificador);
    }

    // Cerrar el socket del control
    close(socket_cliente);

    // LOG OBLIGATORIO MASTER 3
    log_info(logger, "## Se desconecta un Query Control. Se finaliza la Query %d con prioridad %d. Nivel multiprocesamiento %d", query_a_cancelar->id_query, query_a_cancelar->prioridad, cantidad_workers);
}
}