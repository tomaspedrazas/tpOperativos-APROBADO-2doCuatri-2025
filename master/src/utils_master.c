#include <utils_master.h>
#include <planificador.h>

#define MAX_WORKERS 10

int servidor_master;

// WORKERS
pthread_mutex_t worker_mutex = PTHREAD_MUTEX_INITIALIZER;
worker array_workers[MAX_WORKERS];
int cantidad_workers = 0;

sem_t semaforo_workers_desocupados; // Semáforo para bloquear cuando no hay workers 
workers_desocupados_t workers_desocupados = {NULL, 0, 0, PTHREAD_MUTEX_INITIALIZER};

// QUERIES
cola_queries_t cola_queries = {NULL, 0, 0, PTHREAD_MUTEX_INITIALIZER};
sem_t semaforo_queries; // Semáforo para bloquear cuando no hay queries
int contador_querys = 0;

// TRACKING PRIORIDADES
pthread_mutex_t exec_tracking_mutex = PTHREAD_MUTEX_INITIALIZER;
int menor_prioridad_en_ejecucion = -1;
int worker_con_menor_prioridad = -1;

void* manejar_query_control(void *arg)
{
    int socket_cliente = (int)(intptr_t)arg;

    while(true) {
        op_code codigo_operacion = recibir_codigo_operacion_query_control_a_master(socket_cliente);

        // Si hubo error de lectura (query control desconectado), salir del loop
        if (codigo_operacion == -1) {
            break;
        }

        switch (codigo_operacion)
        {
        case ENVIAR_PATH_QUERY_MASTER:
            log_trace(logger, "Query control está enviando el path de un query");
            t_query *query;
            query = recibir_query_del_control(socket_cliente);

            // Si query es NULL, hubo error al recibir (desconexión)
            if (query == NULL) {
                query_control_desconectado(socket_cliente);
                return NULL;
            }

            log_trace(logger, "El ID de la query es: %d", query->id_query);
            log_trace(logger, "El PC de la query: %d", query->pc_query);
            log_trace(logger, "La longitud del path: %d", query->longitud_path);
            log_trace(logger, "El path: %s", query->path_query);

            // LOG OBLIGATORIO MASTER 1
            log_info(logger, "## Se conecta un Query Control para ejecutar la Query %s con prioridad %d - Id asignado: %d. Nivel multiprocesamiento %d",
                     query->path_query, query->prioridad, query->id_query, cantidad_workers);

            agregar_query_a_cola(query, true);
            break;

        default:
            log_error(logger, "Se esperaba ENVIAR_PATH_QUERY_MASTER, se recibió op_code %d", codigo_operacion);
            close(socket_cliente);
            return NULL;
        }
    }

    return NULL;
}

void registrar_worker(int socket_cliente)
{
    int identificador = recibir_identificador(socket_cliente);
    pthread_mutex_lock(&worker_mutex);
    if (cantidad_workers < MAX_WORKERS)
    {
        array_workers[cantidad_workers] = (worker){
            .socket = socket_cliente,
            .ocupado = false,
            .pc = 0,
            .query_actual = NULL,
            .identificador = identificador};

        int worker_index = cantidad_workers;
        cantidad_workers++;
        pthread_mutex_unlock(&worker_mutex);
        
        marcar_worker_como_desocupado(worker_index);

        // LOG OBLIGATORIO MASTER 2
        log_info(logger, "## Se conecta el Worker %d - Cantidad total de Workers: %d", identificador, cantidad_workers);

    }
    else
    {
        pthread_mutex_unlock(&worker_mutex);
    }
}

int recibir_identificador(int socket_cliente)
{
    uint32_t identificador;
    op_code cod_op = recibir_codigo_operacion(socket_cliente);
    if (cod_op != WORKER_ENVIAR_IDENTIFICADOR)
    {
        log_warning(logger, "No se recibió WORKER_ENVIAR_IDENTIFICADOR, se recibió op_code %d", cod_op);
        close(socket_cliente);
        return -1;
    }

    // Recibir el tamaño del buffer
    size_t buffer_size;
    recv(socket_cliente, &buffer_size, sizeof(size_t), MSG_WAITALL);

    // Recibir el identificador
    recv(socket_cliente, &identificador, sizeof(uint32_t), MSG_WAITALL);
    log_trace(logger, "Se recibió el identificador %d del Worker", identificador);
    return identificador;
}

t_query *recibir_query_del_control(int socket_cliente)
{
    t_query *query_recibida = malloc(sizeof(t_query));
    if (query_recibida == NULL) {
        log_error(logger, "Error al asignar memoria para query_recibida");
        return NULL;
    }

    // Recibir el tamaño del buffer
    size_t buffer_size;
    if (recv_safe(socket_cliente, &buffer_size, sizeof(size_t)) <= 0) {
        free(query_recibida);
        return NULL;
    }

    // Recibir el buffer
    void* buffer = malloc(buffer_size);
    if (buffer == NULL) {
        log_error(logger, "Error al asignar memoria para el buffer");
        free(query_recibida);
        return NULL;
    }

    if (recv_safe(socket_cliente, buffer, buffer_size) <= 0) {
        free(buffer);
        free(query_recibida);
        return NULL;
    }

    // Deserializar el path
    size_t offset = 0;
    size_t tamanio_path = strlen((char*)buffer) + 1;
    query_recibida->path_query = malloc(tamanio_path);
    if (query_recibida->path_query == NULL) {
        log_error(logger, "Error al asignar memoria para path_query");
        free(buffer);
        free(query_recibida);
        return NULL;
    }

    memcpy(query_recibida->path_query, buffer + offset, tamanio_path);
    offset += tamanio_path;

    log_trace(logger, "Se recibió el path del query: %s", query_recibida->path_query);

    // Deserializar la prioridad
    uint32_t prioridad;
    memcpy(&prioridad, buffer + offset, sizeof(uint32_t));
    log_trace(logger, "Se recibió la prioridad del query: %d", prioridad);

    free(buffer);

    query_recibida->id_query = contador_querys + 1;
    contador_querys++;

    query_recibida->pc_query = 0;

    query_recibida->longitud_path = strlen(query_recibida->path_query);

    query_recibida->prioridad = prioridad;

    query_recibida->estado = READY;

    query_recibida->socket_control = socket_cliente;

    return query_recibida;
}

// Busca un worker disponible y lo marca como ocupado
int encontrar_worker_disponible()
{
    sem_wait(&semaforo_workers_desocupados);
    pthread_mutex_lock(&workers_desocupados.mutex);
    
    if (workers_desocupados.count == 0) {
        pthread_mutex_unlock(&workers_desocupados.mutex);
        return encontrar_worker_disponible();
    }
    
    // Tomar el último worker disponible
    worker *worker_disp = workers_desocupados.workers_desocupados[workers_desocupados.count - 1];
    workers_desocupados.count--;
    
    pthread_mutex_unlock(&workers_desocupados.mutex);
    
    // Marcar como ocupado
    pthread_mutex_lock(&worker_mutex);
    worker_disp->ocupado = true;
    pthread_mutex_unlock(&worker_mutex);
    
    // Retornar índice del worker en array_workers
    return worker_disp - array_workers;
}

// Función auxiliar que prepara y envía el paquete de query al worker
void enviar_paquete_query(int worker_index, t_query *query) {
    t_paquete *paquete = crear_paquete(ENVIAR_QUERY_MASTER_WORKER);

    int tamanio_path = query->longitud_path;
    agregar_a_paquete(paquete, &query->id_query, sizeof(int));
    agregar_a_paquete(paquete, &query->pc_query, sizeof(int));
    agregar_a_paquete(paquete, &tamanio_path, sizeof(int));
    agregar_a_paquete(paquete, query->path_query, tamanio_path);

    log_trace(logger, "Enviando query %d con PC %d y path %s al Worker %d",
              query->id_query, query->pc_query, query->path_query, array_workers[worker_index].identificador);
    log_trace(logger, "[DEBUG MASTER] op_code: %d, buffer_size: %zu, id_query: %d, pc_query: %d, tamanio_path: %d",
              paquete->codigo_operacion, paquete->buffer->size, query->id_query, query->pc_query, tamanio_path);

    enviar_paquete(paquete, array_workers[worker_index].socket);
    eliminar_paquete(paquete);
}

void enviar_query_a_worker(int worker_index, t_query *query) {
    // Cambiar el estado de la query
    query->estado = EXEC;

    // Asociar la query al worker en el struct de workers
    pthread_mutex_lock(&worker_mutex);
    array_workers[worker_index].query_actual = query;
    pthread_mutex_unlock(&worker_mutex);

    log_trace(logger, "Se está enviando la query %d al Worker %d", query->id_query, array_workers[worker_index].identificador);
    // Actualizar tracking de menor prioridad
    actualizar_menor_prioridad_en_ejecucion(query, worker_index);

    // Enviar el paquete al worker
    enviar_paquete_query(worker_index, query);

    // LOG OBLIGATORIO MASTER 5
    log_info(logger, "## Se envía la query %d al Worker %d", query->id_query, worker_index);
}

void agregar_query_a_cola(t_query *query, bool post) {
    //log_trace(logger, "Haciendo lock de cola_queries para agregar query %d", query->id_query);
    pthread_mutex_lock(&cola_queries.mutex);
    //log_trace(logger, "Lock de cola_queries adquirido para agregar query %d", query->id_query);
    
    // Inicializar la cola si es necesario
    if (cola_queries.queries_pendientes == NULL) {
        cola_queries.capacity = 100; // Capacidad inicial
        cola_queries.queries_pendientes = malloc(sizeof(t_query*) * cola_queries.capacity);
        cola_queries.count = 0;
    }
    
    // Expandir la cola si es necesario
    if (cola_queries.count >= cola_queries.capacity) {
        cola_queries.capacity *= 2;
        cola_queries.queries_pendientes = realloc(cola_queries.queries_pendientes, 
                                                  sizeof(t_query*) * cola_queries.capacity);
    }
    
    // Agregar la query a la cola
    cola_queries.queries_pendientes[cola_queries.count] = query;
    cola_queries.count++;
    
    pthread_mutex_unlock(&cola_queries.mutex);
    //log_trace(logger, "Lock de cola_queries liberado después de agregar query %d", query->id_query);

    // Señalizar que hay una nueva query disponible
    if (post) {
        sem_post(&semaforo_queries);

        // Si es una query nueva (no re-encolada), evaluar si debe desalojar
        // Solo en algoritmo de prioridades
        if (strcmp(algoritmo_planificacion, "PRIORIDADES") == 0) {
            evaluar_y_desalojar_si_corresponde_global();
        }
    }
    
    log_trace(logger, "Query %d agregada a la cola. Total en cola: %d", query->id_query, cola_queries.count);
}

void actualizar_menor_prioridad_en_ejecucion(t_query* query_nueva, int worker_index) {
    pthread_mutex_lock(&exec_tracking_mutex);

    int menor_prioridad = menor_prioridad_en_ejecucion;
    if (menor_prioridad == -1 || query_nueva->prioridad > menor_prioridad) {
        menor_prioridad_en_ejecucion = query_nueva->prioridad;
        worker_con_menor_prioridad = worker_index;
        log_trace(logger, "Actualizada menor prioridad en ejecución a %d por query %d", query_nueva->prioridad, query_nueva->id_query);
    }

    pthread_mutex_unlock(&exec_tracking_mutex);

}

void liberar_worker(int worker_index){
    // Proteger modificación del worker
    pthread_mutex_lock(&worker_mutex);
    t_query* query_a_liberar = array_workers[worker_index].query_actual;
    array_workers[worker_index].ocupado = false;
    array_workers[worker_index].query_actual = NULL;
    pthread_mutex_unlock(&worker_mutex);

    log_trace(logger, "Liberando query %d de la memoria. Worker %d (index %d) liberado.", 
              query_a_liberar != NULL ? query_a_liberar->id_query : -1, 
              array_workers[worker_index].identificador, worker_index);

    // Liberar la memoria de la query
    if (query_a_liberar != NULL) {
        if (query_a_liberar->path_query != NULL) {
            free(query_a_liberar->path_query);
        }
        free(query_a_liberar);
        log_trace(logger, "Query liberada de la memoria, nuevos valores: query_id=%d, prioridad=%d", 
                  query_a_liberar->id_query, query_a_liberar->prioridad);
    }

    // Actualizar métricas para algoritmo de prioridades
    pthread_mutex_lock(&exec_tracking_mutex);
    if (worker_con_menor_prioridad == worker_index) {
        pthread_mutex_unlock(&exec_tracking_mutex);
        buscar_query_menor_prioridad();
    } else {
        pthread_mutex_unlock(&exec_tracking_mutex);
    }

    // Si hay queries en cola sin señal pendiente, señalizar al planificador
    pthread_mutex_lock(&cola_queries.mutex);
    int queries_en_cola = cola_queries.count;
    pthread_mutex_unlock(&cola_queries.mutex);

    int valor_semaforo;
    sem_getvalue(&semaforo_queries, &valor_semaforo);

    if (queries_en_cola > valor_semaforo) {
        sem_post(&semaforo_queries);
        log_trace(logger, "Worker liberado: hay %d queries en cola y %d señales. Haciendo sem_post",
                  queries_en_cola, valor_semaforo);
    }

    // Marcar como desocupado
    marcar_worker_como_desocupado(worker_index);
}

void marcar_worker_como_desocupado(int worker_index){
    pthread_mutex_lock(&workers_desocupados.mutex);
    
    // Agregar al array de workers desocupados
    workers_desocupados.workers_desocupados[workers_desocupados.count] = &array_workers[worker_index];
    
    workers_desocupados.count++;
    pthread_mutex_unlock(&workers_desocupados.mutex);
    sem_post(&semaforo_workers_desocupados);
}

void buscar_query_menor_prioridad(){
    pthread_mutex_lock(&worker_mutex);
    
    // Resetear tracking
    menor_prioridad_en_ejecucion = -1;
    worker_con_menor_prioridad = -1;
    
    // Iterar todos los workers buscando el de menor prioridad (mayor número)
    for (int i = 0; i < cantidad_workers; i++) {
        if (array_workers[i].ocupado && array_workers[i].query_actual != NULL) {
            int prioridad_actual = array_workers[i].query_actual->prioridad;
            
            // Si es la primera query encontrada O tiene menor prioridad (número más grande)
            if (menor_prioridad_en_ejecucion == -1 || prioridad_actual > menor_prioridad_en_ejecucion) {
                menor_prioridad_en_ejecucion = prioridad_actual;
                worker_con_menor_prioridad = i;
            }
        }
    }
    
    pthread_mutex_unlock(&worker_mutex);
    
    if (menor_prioridad_en_ejecucion != -1) {
        log_trace(logger, "Nueva menor prioridad en ejecución: %d (worker %d)", 
                 menor_prioridad_en_ejecucion, 
                 array_workers[worker_con_menor_prioridad].identificador);
    } else {
        log_trace(logger, "No hay queries en ejecución");
    }
}

int buscar_worker_por_socket(int socket) {
    pthread_mutex_lock(&worker_mutex);
    
    for (int i = 0; i < cantidad_workers; i++) {
        if (array_workers[i].socket == socket) {
            pthread_mutex_unlock(&worker_mutex);
            return i;
        }
    }
    
    pthread_mutex_unlock(&worker_mutex);
    return -1;
}

void actualizar_estado_query(int id_query, estado_query nuevo_estado) {
    // Buscar la query en la cola de pendientes
    log_trace(logger, "Haciendo lock de cola_queries para actualizar estado de query %d", id_query);
    pthread_mutex_lock(&cola_queries.mutex);
    log_trace(logger, "Lock de cola_queries adquirido para actualizar estado de query %d", id_query);
    bool encontrada = false;
    for (int i = 0; i < cola_queries.count; i++) {
        if (cola_queries.queries_pendientes[i]->id_query == id_query) {
            cola_queries.queries_pendientes[i]->estado = nuevo_estado;
            encontrada = true;
            break;
        }
    }
    pthread_mutex_unlock(&cola_queries.mutex);
    log_trace(logger, "Lock de cola_queries liberado después de actualizar estado de query %d", id_query);

    // Si no está en la cola, buscar en los workers
    if (!encontrada) {
        pthread_mutex_lock(&worker_mutex);
        for (int i = 0; i < cantidad_workers; i++) {
            if (array_workers[i].query_actual != NULL &&
                array_workers[i].query_actual->id_query == id_query) {
                array_workers[i].query_actual->estado = nuevo_estado;
                encontrada = true;
                break;
            }
        }
        pthread_mutex_unlock(&worker_mutex);
    }

    if (encontrada) {
        log_trace(logger, "Se actualizó el estado del query %d a %d", id_query, nuevo_estado);
    } else {
        log_warning(logger, "No se encontró la query %d para actualizar su estado a %d", id_query, nuevo_estado);
    }
}

// Helper
worker_info_t obtener_info_worker(int socket_cliente) {
    worker_info_t info = {-1, -1, -1};

    int worker_index = buscar_worker_por_socket(socket_cliente);
    if (worker_index == -1) {
        log_error(logger, "No se encontró el worker para el socket %d", socket_cliente);
        return info;
    }

    pthread_mutex_lock(&worker_mutex);

    // Verificar que query_actual no sea NULL antes de acceder a sus campos
    if (array_workers[worker_index].query_actual != NULL) {
        info.worker_index = worker_index;
        info.socket_control = array_workers[worker_index].query_actual->socket_control;
        info.query_id = array_workers[worker_index].query_actual->id_query;
    } else {
        log_trace(logger, "El worker %d no tiene query_actual asignada", worker_index);
        info.worker_index = worker_index;
    }

    pthread_mutex_unlock(&worker_mutex);
    return info;
}