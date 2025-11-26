#include <utils_master.h>

#define MAX_WORKERS 10

int servidor_master;
pthread_mutex_t worker_mutex = PTHREAD_MUTEX_INITIALIZER;
worker array_workers[MAX_WORKERS];
int cantidad_workers = 0;
cola_queries_t cola_queries = {NULL, 0, 0, PTHREAD_MUTEX_INITIALIZER};
//queries_en_ejecucion_t queries_en_ejecucion = {NULL, 0, 0, PTHREAD_MUTEX_INITIALIZER, -1};
workers_desocupados_t workers_desocupados = {NULL, 0, 0, PTHREAD_MUTEX_INITIALIZER};
sem_t semaforo_queries; // Semáforo para bloquear cuando no hay queries
sem_t semaforo_workers_desocupados; // Semáforo para bloquear cuando no hay workers 

pthread_mutex_t exec_tracking_mutex = PTHREAD_MUTEX_INITIALIZER;
int menor_prioridad_en_ejecucion = -1;
int worker_con_menor_prioridad = -1;

int contador_querys = 0;

void conexiones_master()
{
    // Inicializar el semáforo de queries pendientes (comienza en 0 - bloqueado)
    sem_init(&semaforo_queries, 0, 0);
    sem_init(&semaforo_workers_desocupados, 0, 0);

    // Inicializar la estructura de workers desocupados
    workers_desocupados.capacity = MAX_WORKERS;
    workers_desocupados.workers_desocupados = malloc(sizeof(worker*) * MAX_WORKERS);
    workers_desocupados.count = 0;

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
            log_info(logger, "Se conectó el Query Control");

            // Leer el resto del paquete para evitar desfasaje
            recibir_paquete_vacio(socket_cliente);

            pthread_t hilo_gestion_master;
            pthread_create(&hilo_gestion_master, NULL, manejar_query_control, (void*)(intptr_t)socket_cliente);
            pthread_detach(hilo_gestion_master);
            break;

        // En caso que se conecte un worker
        case WORKER_MASTER_HANDSHAKE:
            log_info(logger, "Se conectó un Worker");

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

void* manejar_query_control(void *arg)
{
    int socket_cliente = (int)(intptr_t)arg;
    op_code codigo_operacion = recibir_codigo_operacion(socket_cliente);
    switch (codigo_operacion)
    {
    case ENVIAR_PATH_QUERY_MASTER:
        log_info(logger, "Query control está enviando el path de un query");
        t_query *query;
        query = recibir_query_del_control(socket_cliente);

        log_info(logger, "El ID de la query es: %d", query->id_query);
        log_info(logger, "El PC de la query: %d", query->pc_query);
        log_info(logger, "La longitud del path: %d", query->longitud_path);
        log_info(logger, "El path: %s", query->path_query);  

        if (query != NULL)
        {
            agregar_query_a_cola(query);
        }
        break;

    default:
        log_error(logger, "Se esperaba ENVIAR_PATH_QUERY_MASTER, se recibió op_code %d", codigo_operacion);
        close(socket_cliente);
        break;
    }
    return NULL;
}

void *manejar_worker(void *arg)
{
    int socket_cliente = (int)(intptr_t)arg;
    
    while(true){
        // Esperar mensajes del worker
        op_code cod_op = recibir_codigo_operacion(socket_cliente);
        
        switch(cod_op) {
            case FINALIZACION_QUERY_OK:
                // TODO
                // Terminó la ejecución de la query
                // Encontrar índice del worker, liberar_worker(), etc.
                break;
            
            case READ_COMPLETADO:
                // Reenviar al query control
            case OK_OPERACION:
                // Reenviar al query control
                recibir_reenviar_mensajes(socket_cliente);
                break;
            
            // Otros casos...
            
            default:
                log_error(logger, "Código de operación desconocido del worker: %d", cod_op);
                break;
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
    log_info(logger, "Se recibió el identificador %d del Worker", identificador);
    return identificador;
}

t_query *recibir_query_del_control(int socket_cliente)
{
    t_query *query_recibida = malloc(sizeof(t_query));

    // Recibir el tamaño del buffer
    size_t buffer_size;
    recv(socket_cliente, &buffer_size, sizeof(size_t), MSG_WAITALL);

    // Recibir el buffer
    void* buffer = malloc(buffer_size);
    recv(socket_cliente, buffer, buffer_size, MSG_WAITALL);

    // Deserializar el path
    size_t offset = 0;
    size_t tamanio_path = strlen((char*)buffer) + 1;
    query_recibida->path_query = malloc(tamanio_path);
    memcpy(query_recibida->path_query, buffer + offset, tamanio_path);
    offset += tamanio_path;

    if (query_recibida->path_query == NULL)
    {
        log_error(logger, "Error al recibir el path del query");
        return 0;
    }else{
        log_info(logger, "Se recibió el path del query: %s", query_recibida->path_query);

    // Deserializar la prioridad
    uint32_t prioridad;
    memcpy(&prioridad, buffer + offset, sizeof(uint32_t));
    log_info(logger, "Se recibió la prioridad del query: %d", prioridad);

    free(buffer);
        
        //TODO
        query_recibida->id_query = contador_querys + 1;
        contador_querys++;
        
        query_recibida->pc_query = 0;

        query_recibida->longitud_path = strlen(query_recibida->path_query);

        query_recibida->prioridad = prioridad;

        query_recibida->estado = READY;

        return query_recibida;
    }
}

/*
Esto ya lo hacen los planificadores
void procesar_queries_pendientes() {
    // Esperar hasta que haya queries pendientes
    sem_wait(&semaforo_queries);
    
    log_info(logger, "Procesando queries pendientes...");
    
    pthread_mutex_lock(&cola_queries.mutex);
    
    // Procesar queries de forma segura
    int i = 0;
    while (i < cola_queries.count) {
        t_query *query = cola_queries.queries_pendientes[i];
        
        // Buscar worker disponible
        int worker_index = encontrar_worker_disponible();
        if (worker_index != -1) {

            enviar_query_a_worker(worker_index, query);
            
            // Remover query de la cola
            for (int j = i; j < cola_queries.count - 1; j++) {
                cola_queries.queries_pendientes[j] = cola_queries.queries_pendientes[j + 1];
            }
            cola_queries.count--;
            // TODO: Don't free query here - worker might still need it
            // free(query); 
            // No incrementar i porque removimos un elemento
        } else {
            // No hay workers disponibles, salir del loop
            log_info(logger, "No hay más workers disponibles, saliendo del procesamiento de queries pendientes.");
            break;
        }
    }
    
    pthread_mutex_unlock(&cola_queries.mutex);
}*/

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

    // Actualizar tracking de menor prioridad
    actualizar_menor_prioridad_en_ejecucion(query, worker_index);

    // Enviar el paquete al worker
    enviar_paquete_query(worker_index, query);
    recibir_reenviar_mensajes(array_workers[worker_index].socket);

    log_info(logger, "Se envió el query N°%d al Worker %d", query->id_query, array_workers[worker_index].identificador);
}

void agregar_query_a_cola(t_query *query) {
    pthread_mutex_lock(&cola_queries.mutex);
    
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
    
    // Señalizar que hay una nueva query disponible
    sem_post(&semaforo_queries);
    
    log_info(logger, "Query %d agregada a la cola. Total en cola: %d", query->id_query, cola_queries.count);
}

void recibir_reenviar_mensajes(int socket_worker){
    // Esta función recibe las lecturas del worker y las reenvía al query control, además de esperar la finalización de la query
}

void actualizar_menor_prioridad_en_ejecucion(t_query* query_nueva, int worker_index) {
    pthread_mutex_lock(&exec_tracking_mutex);

    int menor_prioridad = menor_prioridad_en_ejecucion;
    if (menor_prioridad == -1 || query_nueva->prioridad > menor_prioridad) {
        menor_prioridad_en_ejecucion = query_nueva->prioridad;
        worker_con_menor_prioridad = worker_index;
        log_info(logger, "Actualizada menor prioridad en ejecución a %d por query %d", query_nueva->prioridad, query_nueva->id_query);
    }

    pthread_mutex_unlock(&exec_tracking_mutex);

}

void liberar_worker(int worker_index){
    // Proteger modificación del worker
    pthread_mutex_lock(&worker_mutex);
    array_workers[worker_index].ocupado = false;
    array_workers[worker_index].query_actual = NULL;
    pthread_mutex_unlock(&worker_mutex);
    
    // Actualizar métricas para algoritmo de prioridades
    pthread_mutex_lock(&exec_tracking_mutex);
    if (worker_con_menor_prioridad == worker_index) {
        pthread_mutex_unlock(&exec_tracking_mutex);
        buscar_query_menor_prioridad();
    } else {
        pthread_mutex_unlock(&exec_tracking_mutex);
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
        log_info(logger, "Nueva menor prioridad en ejecución: %d (worker %d)", 
                 menor_prioridad_en_ejecucion, 
                 array_workers[worker_con_menor_prioridad].identificador);
    } else {
        log_info(logger, "No hay queries en ejecución");
    }
}