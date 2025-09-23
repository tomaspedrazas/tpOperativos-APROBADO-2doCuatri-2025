#include <utils_master.h>

#define MAX_WORKERS 10

typedef struct
{
    int socket;
    bool ocupado;
    int pc;
    int identificador;
} worker;

int servidor_master;
pthread_mutex_t worker_mutex = PTHREAD_MUTEX_INITIALIZER;
worker array_workers[MAX_WORKERS];
int cantidad_workers = 0;
cola_queries_t cola_queries = {NULL, 0, 0, PTHREAD_MUTEX_INITIALIZER};
sem_t semaforo_queries; // Semáforo para bloquear cuando no hay queries

int contador_querys = 0;

void conexiones_master()
{
    // Inicializar el semáforo (comienza en 0 - bloqueado)
    sem_init(&semaforo_queries, 0, 0);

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
        case QUERY_CONTROL_HANDSHAKE:
            log_info(logger, "Se conectó el Query Control");

            // Leer el resto del paquete para evitar desfasaje
            recibir_paquete_vacio(socket_cliente);

            pthread_t hilo_gestion_master;
            pthread_create(&hilo_gestion_master, NULL, manejar_master, socket_cliente);
            pthread_detach(hilo_gestion_master);
            break;

        case WORKER_MASTER_HANDSHAKE:
            log_info(logger, "Se conectó un Worker");

            // Leer el resto del paquete para evitar desfasaje
            recibir_paquete_vacio(socket_cliente);

            enviar_ok(WORKER_MASTER_HANDSHAKE, socket_cliente);
            registrar_worker(socket_cliente);
            pthread_t hilo_gestion_worker;
            pthread_create(&hilo_gestion_worker, NULL, manejar_worker, socket_cliente);
            pthread_detach(hilo_gestion_worker);
            break;

        default:
            log_error(logger, "Tipo de cliente desconocido");
            break;
        }
    }
}

void *manejar_master(void *arg)
{
    int socket_cliente = (int)arg;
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
            enviar_query_a_worker(query);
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
    int socket_cliente = (int)arg;
    while(true){
        procesar_queries_pendientes();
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
            .identificador = identificador};
        cantidad_workers++;

        pthread_mutex_unlock(&worker_mutex);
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

    // Recibir el path
    //char *path = malloc(buffer_size);
    query_recibida->path_query = malloc(buffer_size);
    recv(socket_cliente, query_recibida->path_query, buffer_size, MSG_WAITALL);

    if (query_recibida->path_query == NULL)
    {
        log_error(logger, "Error al recibir el path del query");
        return 0;
    }else{
        log_info(logger, "Se recibió el path del query: %s", query_recibida->path_query);
        
        //TODO
        query_recibida->id_query = contador_querys + 1;
        contador_querys++;
        
        query_recibida->pc_query = 0;
        query_recibida->longitud_path = strlen(query_recibida->path_query);

        return query_recibida;
    }
}

bool enviar_query_a_worker(t_query* query)
{
    log_info(logger, "Intentando enviar query a un Worker.");

    int worker_index = encontrar_worker_disponible();
    if (worker_index != -1)
    {
        enviar_a_worker_especifico(worker_index, query);
        return true;
    }

    // No hay workers disponibles, agregar a cola y señalizar el semáforo
    log_warning(logger, "No hay Workers disponibles, agregando query a cola pendiente: %d", query->id_query);
    
    pthread_mutex_lock(&cola_queries.mutex);
    
    // Expandir la cola si es necesario
    if (cola_queries.count >= cola_queries.capacity) {
        cola_queries.capacity = (cola_queries.capacity == 0) ? 10 : cola_queries.capacity * 2;
        cola_queries.queries_pendientes = realloc(cola_queries.queries_pendientes, 
                                                 cola_queries.capacity * sizeof(t_query*));
    }
    
    // Agregar la query a la cola de queries pendientes
    cola_queries.queries_pendientes[cola_queries.count] = query;
    cola_queries.count++;
    
    pthread_mutex_unlock(&cola_queries.mutex);
    
    // Señalizar que hay una query pendiente
    sem_post(&semaforo_queries);
    
    log_info(logger, "Query agregada a cola pendiente. Total queries: %d", cola_queries.count);
    return false;
}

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
            // Enviar sin locks
            enviar_a_worker_especifico(worker_index, query);
            
            // Remover query de la cola
            for (int j = i; j < cola_queries.count - 1; j++) {
                cola_queries.queries_pendientes[j] = cola_queries.queries_pendientes[j + 1];
            }
            cola_queries.count--;
            free(query);
            // No incrementar i porque removimos un elemento
        } else {
            // No hay workers disponibles, salir del loop
            log_info(logger, "No hay más workers disponibles, saliendo del procesamiento de queries pendientes.");
            break;
        }
    }
    
    pthread_mutex_unlock(&cola_queries.mutex);
}

// Busca un worker disponible y lo marca como ocupado
int encontrar_worker_disponible()
{
    pthread_mutex_lock(&worker_mutex);
    for (int i = 0; i < cantidad_workers; i++)
    {
        if (!array_workers[i].ocupado)
        {
            array_workers[i].ocupado = true;
            pthread_mutex_unlock(&worker_mutex);
            return i; // Retorna el índice del worker
        }
    }
    pthread_mutex_unlock(&worker_mutex);
    return -1; // No hay workers disponibles
}

void enviar_a_worker_especifico(int worker_index, t_query *query) {
    //TODO, mandar query completa en vez de solo cadena
    t_paquete *paquete = crear_paquete(ENVIAR_QUERY_MASTER_WORKER);
    int tamanio_path = query->longitud_path;
    agregar_a_paquete(paquete, &query->id_query, sizeof(int));
    agregar_a_paquete(paquete, &query->pc_query, sizeof(int));
    agregar_a_paquete(paquete, &tamanio_path, sizeof(int));
    agregar_a_paquete(paquete, query->path_query, tamanio_path);
    enviar_paquete(paquete, array_workers[worker_index].socket);
    eliminar_paquete(paquete);

    log_info(logger, "Se envió el query N°%d al Worker %d", query->id_query, array_workers[worker_index].identificador);
}
