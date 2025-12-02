#include <planificador.h>

void iniciar_planificador()
{
    log_info(logger, "Iniciando planificador con algoritmo: %s", algoritmo_planificacion);

    pthread_t hilo_planificador;

    pthread_create(&hilo_planificador, NULL, planificador, 0);

    log_info(logger, "Planificador finalizado");
}

void *planificador(void *arg)
{
    if (strcmp(algoritmo_planificacion, "FIFO") == 0) {
        fifo();
    }
    else if (strcmp(algoritmo_planificacion, "PRIORIDADES") == 0) {
        prioridades();
    }
    else {
        log_error(logger, "Algoritmo de planificación desconocido: %s", algoritmo_planificacion);
    }
    
    return NULL;
}

void* fifo() {
    log_info(logger, "Ejecutando planificación a corto plazo con algoritmo FIFO");

    while (1)
    {
        // Esperar a que haya una query pendiente
        sem_wait(&semaforo_queries);
        log_info(logger, "Hay al menos una query pendiente, iniciando procesamiento.");

        pthread_mutex_lock(&cola_queries.mutex);
        if (cola_queries.count > 0)
        {
            // Tomar la primera query de la cola
            t_query *query = cola_queries.queries_pendientes[0];

            // Remover query de la cola
            for (int j = 0; j < cola_queries.count - 1; j++)
            {
                cola_queries.queries_pendientes[j] = cola_queries.queries_pendientes[j + 1];
            }
            cola_queries.count--;

            pthread_mutex_unlock(&cola_queries.mutex);

            // Buscar worker disponible
            int worker_index = encontrar_worker_disponible();

            // Enviar query al worker
            enviar_query_a_worker(worker_index, query);

            // Liberar memoria del query
            free(query);
        }
        else
        {
            pthread_mutex_unlock(&cola_queries.mutex);
            log_warning(logger, "Se hizo signal de semáforo de queries pero no hay queries pendientes.");
        }
    }
    return NULL;
}

void* prioridades() {
    /*

    Prioridades con desalojo y aging 
    Las Queries se enviarán a ejecutar según su prioridad, siendo 0 la prioridad más alta (a mayor 
    número, menor prioridad).  
    En caso que los Workers estuvieran ocupados y una Query nueva tuviera más prioridad que alguna 
    de las que estuviera en ejecución, deberá ser desalojada aquella que tuviera la menor prioridad. 
    Para desalojar una Query de un Worker, se deberá solicitar al Worker su desalojo. Este último le 
    devolverá al Master el Program Counter (PC) para que éste luego sepa desde dónde reanudarlo.  
    Al momento de volver a planificar una Query previamente desalojada, se deberá enviar el PC 
    previamente recibido para poder retomar en el lugar correcto. 
    Aging 
    Para que una Query de baja prioridad no sufra starvation, se implementará un esquema de aging tal 
    que se aumente la prioridad de aquellas Queries que estén en READY por un período prolongado de 
    tiempo. Mientras las Queries se encuentren en READY, se les irá reduciendo en 1 (uno) su número de 
    prioridad cada cierto intervalo en milisegundos definido por archivo de configuración.

    */

    log_info(logger, "Ejecutando planificación a corto plazo con algoritmo de Prioridades");

    while (1) {
        sem_wait(&semaforo_queries);  // Hay query en cola
        
        pthread_mutex_lock(&cola_queries.mutex);
        t_query *query = obtener_query_mayor_prioridad();
        
        if (!query) {
            pthread_mutex_unlock(&cola_queries.mutex);
            continue;
        }
        
        remover_query_de_cola(query);
        pthread_mutex_unlock(&cola_queries.mutex);
        
        // Decidir si ejecutar directamente o desalojar
        if (hay_worker_disponible()) {
            int worker_idx = encontrar_worker_disponible();
            enviar_query_a_worker(worker_idx, query);
        } else {
            pthread_mutex_lock(&exec_tracking_mutex);
            
            if (query->prioridad < menor_prioridad_en_ejecucion) {
                // Desalojar
                desalojar_worker(worker_con_menor_prioridad, query);

                // LOG OBLIGATORIO MASTER 6
                log_info(logger, "## Se desaloja la Query %d (%d) y comienza a ejecutar la Query %d (%d) en el Worker %d",
                         array_workers[worker_con_menor_prioridad].query_actual->id_query,
                         array_workers[worker_con_menor_prioridad].query_actual->prioridad,
                         query->id_query,
                         query->prioridad,
                         worker_con_menor_prioridad);

                pthread_mutex_unlock(&exec_tracking_mutex);
            } else {
                pthread_mutex_unlock(&exec_tracking_mutex);
                
                // Volver a encolar la query porque no pudimos ejecutarla
                pthread_mutex_lock(&cola_queries.mutex);
                agregar_query_a_cola(query);
                pthread_mutex_unlock(&cola_queries.mutex);
                
                sem_post(&semaforo_queries);  // Restaurar semáforo
                
                // Esperar a que se libere un worker
                sem_wait(&semaforo_workers_desocupados);
            }
        }
    }
}

t_query *obtener_query_mayor_prioridad() {
    int indice_mayor_prioridad = -1;
    for (int i = 0; i < cola_queries.count; i++) {
        if (indice_mayor_prioridad == -1 || 
            cola_queries.queries_pendientes[i]->prioridad < cola_queries.queries_pendientes[indice_mayor_prioridad]->prioridad) {
            indice_mayor_prioridad = i;
        }
    }
    if (indice_mayor_prioridad != -1) {
        return cola_queries.queries_pendientes[indice_mayor_prioridad];
    } else {
        return NULL;
    }
}

void desalojar_worker(int worker_idx, t_query *nueva_query){
    log_info(logger, "Desalojando query del Worker %d", array_workers[worker_idx].identificador);
    
    // 1. Obtener la query actual que será desalojada
    pthread_mutex_lock(&worker_mutex);
    t_query *query_desalojada = array_workers[worker_idx].query_actual;
    pthread_mutex_unlock(&worker_mutex);
    
    if (query_desalojada == NULL) {
        log_error(logger, "Error: Se intentó desalojar un worker sin query asignada");
        return;
    }
    
    // 2. Enviar señal de desalojo al worker
    t_paquete *paquete_desalojo = crear_paquete(DESALOJAR_QUERY);
    enviar_paquete(paquete_desalojo, array_workers[worker_idx].socket);
    eliminar_paquete(paquete_desalojo);
    
    log_info(logger, "Señal de desalojo enviada al Worker %d", array_workers[worker_idx].identificador);
    
    // 3. Recibir PC del worker
    op_code cod_op = recibir_codigo_operacion(array_workers[worker_idx].socket);
    if (cod_op != FINALIZACION_QUERY_DESALOJADA) {
        log_error(logger, "Error: Se esperaba FINALIZACION_QUERY_DESALOJADA tras desalojo, se recibió %d", cod_op);
        return;
    }
    
    // Recibir el tamaño del buffer
    size_t buffer_size;
    recv(array_workers[worker_idx].socket, &buffer_size, sizeof(size_t), MSG_WAITALL);
    
    // Recibir el PC
    uint32_t pc_recibido;
    recv(array_workers[worker_idx].socket, &pc_recibido, sizeof(uint32_t), MSG_WAITALL);
    
    log_info(logger, "PC recibido del Worker %d: %d", array_workers[worker_idx].identificador, pc_recibido);
    
    // 4. Actualizar PC de la query desalojada
    query_desalojada->pc_query = pc_recibido;
    
    // 5. Cambiar estado de la query desalojada a READY
    query_desalojada->estado = READY;
    
    // 6. Volver a agregar la query desalojada a la cola
    pthread_mutex_lock(&cola_queries.mutex);
    
    // Expandir la cola si es necesario
    if (cola_queries.count >= cola_queries.capacity) {
        cola_queries.capacity *= 2;
        cola_queries.queries_pendientes = realloc(cola_queries.queries_pendientes, 
                                                  sizeof(t_query*) * cola_queries.capacity);
    }
    
    // Agregar al final de la cola
    cola_queries.queries_pendientes[cola_queries.count] = query_desalojada;
    cola_queries.count++;
    
    pthread_mutex_unlock(&cola_queries.mutex);
    
    // Señalizar que hay una nueva query en la cola
    sem_post(&semaforo_queries);
    
    log_info(logger, "Query %d desalojada y devuelta a READY con PC=%d", 
             query_desalojada->id_query, query_desalojada->pc_query);
    
    // 8. Enviar nueva query al mismo worker inmediatamente
    nueva_query->estado = EXEC;

    pthread_mutex_lock(&worker_mutex);
    array_workers[worker_idx].query_actual = nueva_query;
    pthread_mutex_unlock(&worker_mutex);

    // Enviar el paquete al worker
    enviar_paquete_query(worker_idx, nueva_query);

    log_info(logger, "Nueva query %d (prioridad %d) enviada al Worker %d",
             nueva_query->id_query, nueva_query->prioridad, array_workers[worker_idx].identificador);

    // 9. Actualizar tracking de menor prioridad
    buscar_query_menor_prioridad();
    
    log_info(logger, "Desalojo completado exitosamente");
}

void remover_query_de_cola(t_query *query) {
    // Buscar el índice de la query en la cola
    int indice = -1;
    for (int i = 0; i < cola_queries.count; i++) {
        if (cola_queries.queries_pendientes[i] == query) {
            indice = i;
            break;
        }
    }

    if (indice == -1) {
        log_error(logger, "Error: Se intentó remover una query que no está en la cola");
        return;
    }

    // Desplazar todas las queries posteriores una posición hacia adelante
    for (int j = indice; j < cola_queries.count - 1; j++) {
        cola_queries.queries_pendientes[j] = cola_queries.queries_pendientes[j + 1];
    }

    cola_queries.count--;

    log_trace(logger, "Query %d removida de la cola. Queries restantes: %d", query->id_query, cola_queries.count);
}

bool hay_worker_disponible() {
    pthread_mutex_lock(&workers_desocupados.mutex);
    bool disponible = workers_desocupados.count > 0;
    pthread_mutex_unlock(&workers_desocupados.mutex);
    return disponible;
}