#include <planificador.h>

void iniciar_planificador()
{
    log_info(logger, "Iniciando planificador con algoritmo: %s", algoritmo_planificacion);

    pthread_t hilo_planificador;

    pthread_create(&hilo_planificador, NULL, planificador, 0);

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
            log_trace(logger, "Se encontró un worker disponible, enviando query %d según planificación", query->id_query);
            enviar_query_a_worker(worker_idx, query);
        } else {
            if (!evaluar_y_desalojar_si_corresponde(query)) {
                // Volver a encolar la query porque no pudimos ejecutarla
                // agregar_query_a_cola ya maneja el mutex internamente
                log_trace(logger, "Volviendo a encolar query %d porque no se desalojó ningún worker", query->id_query);
                agregar_query_a_cola(query);

                sem_post(&semaforo_queries);  // Restaurar semáforo
                
                // Esperar a que se libere un worker
                // TODO: Me parece que esto no es correcto, porque si llega una query nueva con mayor prioridad se queda esperando un worker desocupado
                sem_wait(&semaforo_workers_desocupados);
            }
        }
    }
}

// Si la query nueva tiene mayor prioridad que la menor en ejecución, desalojar
// Returns: true si se desalojó, false si no
bool evaluar_y_desalojar_si_corresponde(t_query *nueva_query) {
    pthread_mutex_lock(&exec_tracking_mutex);
    bool desalojar = nueva_query->prioridad < menor_prioridad_en_ejecucion;
    if (desalojar) {
    desalojar_worker(worker_con_menor_prioridad, nueva_query);

    // LOG OBLIGATORIO MASTER 6
    log_info(logger, "## Se desaloja la Query %d (%d) y comienza a ejecutar la Query %d (%d) en el Worker %d",
                array_workers[worker_con_menor_prioridad].query_actual->id_query,
                array_workers[worker_con_menor_prioridad].query_actual->prioridad,
                nueva_query->id_query,
                nueva_query->prioridad,
                worker_con_menor_prioridad);
    }
    pthread_mutex_unlock(&exec_tracking_mutex);
    return desalojar;
}

bool evaluar_y_desalojar_si_corresponde_global(){

    // TODO: se analiza solo el worker con menor prioridad, puede pasar que haya otra query con mayor prioridad que la que está en otro worker de mayor prioridad
    // Buscar la query READY con mayor prioridad en la cola
    pthread_mutex_lock(&cola_queries.mutex);
    t_query* query_ready_mayor_prioridad = NULL;

    for (int i = 0; i < cola_queries.count; i++){
        t_query* query = cola_queries.queries_pendientes[i];

        if (query->estado == READY){
            if (query_ready_mayor_prioridad == NULL ||
                query->prioridad < query_ready_mayor_prioridad->prioridad){
                query_ready_mayor_prioridad = query;
            }
        }
    }
    pthread_mutex_unlock(&cola_queries.mutex);

    // Si no hay queries en READY, no hay nada que hacer
    if (query_ready_mayor_prioridad == NULL){
        return false;
    }

    // Buscar la query en ejecución con menor prioridad (mayor número)
    pthread_mutex_lock(&worker_mutex);
    t_query* query_menor_prioridad_exec = NULL;
    int worker_con_menor_prioridad = -1;

    for (int i = 0; i < cantidad_workers; i++){
        if (array_workers[i].query_actual != NULL){
            if (query_menor_prioridad_exec == NULL ||
                array_workers[i].query_actual->prioridad > query_menor_prioridad_exec->prioridad){
                query_menor_prioridad_exec = array_workers[i].query_actual;
                worker_con_menor_prioridad = i;
            }
        }
    }
    pthread_mutex_unlock(&worker_mutex);

    // Desalojar si hay una query READY con mayor prioridad que la de menor prioridad ejecutando
    if (query_menor_prioridad_exec != NULL &&
        query_ready_mayor_prioridad->prioridad < query_menor_prioridad_exec->prioridad){

        // IMPORTANTE: Remover la query de la cola ANTES de enviarla al worker
        log_trace(logger, "Removiendo query %d de la cola de queries pendientes para desalojar worker %d", 
                  query_ready_mayor_prioridad->id_query, worker_con_menor_prioridad);
        /*pthread_mutex_lock(&cola_queries.mutex);
        remover_query_de_cola(query_ready_mayor_prioridad);
        pthread_mutex_unlock(&cola_queries.mutex);*/

        desalojar_worker(worker_con_menor_prioridad, query_ready_mayor_prioridad);
        return true;
    }

    return false;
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

    // 3. Enviar señal de desalojo al worker
    t_paquete *paquete_desalojo = crear_paquete(DESALOJAR_QUERY);
    enviar_paquete(paquete_desalojo, array_workers[worker_idx].socket);
    eliminar_paquete(paquete_desalojo);

    log_info(logger, "## Se desaloja la Query %d (con prioridad %d) del Worker %d",
            query_desalojada->id_query, query_desalojada->prioridad, array_workers[worker_idx].identificador);


    // 4. La respuesta FINALIZACION_QUERY_DESALOJADA será manejada por el thread manejar_worker
    // El thread manejar_worker se encargará de:
    //   - Recibir el PC actualizado del worker
    //   - Actualizar el PC y estado de la query desde query_siendo_desalojada
    //   - Re-encolar la query desalojada
    //   - Limpiar query_siendo_desalojada
    //
    // 5. Esperar un momento para que el worker procese completamente el desalojo
    // y el thread manejar_worker re-encole la query desalojada antes de enviar la nueva
    //usleep(100000); // 100ms de delay

    log_trace(logger, "Removiendo query %d de la cola de queries pendientes para enviar al worker %d después de desalojar", 
              nueva_query->id_query, worker_idx);
    pthread_mutex_lock(&cola_queries.mutex);
    remover_query_de_cola(nueva_query);
    pthread_mutex_unlock(&cola_queries.mutex);

    enviar_query_a_worker(worker_idx, nueva_query);

    log_info(logger, "Se está enviando la query %d al Worker %d después de desalojar", nueva_query->id_query, array_workers[worker_idx].identificador);

    // 7. Actualizar tracking de menor prioridad
    //actualizar_menor_prioridad_en_ejecucion(nueva_query, worker_idx);

    log_info(logger, "Nueva query %d (prioridad %d) enviada al Worker %d",
             nueva_query->id_query, nueva_query->prioridad, array_workers[worker_idx].identificador);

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