#include <planificador.h>

void iniciar_planificador()
{
    log_trace(logger, "Iniciando planificador con algoritmo: %s", algoritmo_planificacion);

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
    log_trace(logger, "Ejecutando planificación a corto plazo con algoritmo FIFO");

    while (1)
    {
        // Esperar a que haya una query pendiente
        sem_wait(&semaforo_queries);
        log_trace(logger, "Hay al menos una query pendiente, iniciando procesamiento.");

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

    log_trace(logger, "Ejecutando planificación a corto plazo con algoritmo de Prioridades");

    while (1) {
        sem_wait(&semaforo_queries);  // Hay query en cola
        log_trace(logger, "Hay al menos una query pendiente, iniciando procesamiento.");
        
        pthread_mutex_lock(&cola_queries.mutex);
        t_query *query = obtener_query_pendiente_mayor_prioridad();
        
        // Si no hay queries (no debería pasar)
        if (!query) {
            pthread_mutex_unlock(&cola_queries.mutex);
            continue;
        }
        
        // Sacar query seleccionada de pendientes
        remover_query_de_cola(query);
        log_trace(logger, "Se removió la query %d de la cola para planificación", query->id_query);

        pthread_mutex_unlock(&cola_queries.mutex);
        
        // Decidir si ejecutar directamente o desalojar
        //log_trace(logger, "[MASTER][PRIORIDADES] Evaluando si hay worker disponible para query %d con prioridad %d",
                  //query->id_query, query->prioridad);
        if (hay_worker_disponible()) {
            //log_trace(logger, "[MASTER][PRIORIDADES] Hay worker disponible para query %d", query->id_query);
            int worker_idx = encontrar_worker_disponible();
            //log_trace(logger, "[MASTER][PRIORIDADES] Se encontró un worker disponible, enviando query %d según planificación", query->id_query);
            enviar_query_a_worker(worker_idx, query);
        } else {
            if (!evaluar_y_desalojar_si_corresponde(query)) {
                log_info(logger, "No hay workers disponibles y no se puede desalojar. Esperando worker para query %d", query->id_query);

                // Re-encolar la query actual antes de esperar
                pthread_mutex_lock(&cola_queries.mutex);
                cola_queries.queries_pendientes[cola_queries.count] = query;
                cola_queries.count++;
                pthread_mutex_unlock(&cola_queries.mutex);

                // Esperar a que haya un worker disponible
                int worker_idx = encontrar_worker_disponible();

                // Volver a obtener la query de mayor prioridad
                // (puede haber cambiado por aging mientras esperábamos)
                pthread_mutex_lock(&cola_queries.mutex);
                t_query *query_a_enviar = obtener_query_pendiente_mayor_prioridad();
                remover_query_de_cola(query_a_enviar);
                pthread_mutex_unlock(&cola_queries.mutex);

                enviar_query_a_worker(worker_idx, query_a_enviar);
            }
        }
    }
}

// Si la query nueva tiene mayor prioridad que la menor en ejecución, desalojar
// Returns: true si se desalojó, false si no
bool evaluar_y_desalojar_si_corresponde(t_query *nueva_query) {
    // Buscar dinámicamente la query en ejecución con menor prioridad
    pthread_mutex_lock(&worker_mutex);
    t_query* query_menor_prioridad_exec = NULL;
    int worker_con_menor_prioridad_local = -1;

    for (int i = 0; i < cantidad_workers; i++){
        if (array_workers[i].query_actual != NULL){
            if (query_menor_prioridad_exec == NULL ||
                array_workers[i].query_actual->prioridad > query_menor_prioridad_exec->prioridad){
                query_menor_prioridad_exec = array_workers[i].query_actual;
                worker_con_menor_prioridad_local = i;
            }
        }
    }
    pthread_mutex_unlock(&worker_mutex);

    // Desalojar si hay una query con mayor prioridad que la de menor prioridad ejecutando
    bool desalojar = (query_menor_prioridad_exec != NULL &&
                     nueva_query->id_query != query_menor_prioridad_exec->id_query &&
                     nueva_query->prioridad < query_menor_prioridad_exec->prioridad);

    if (desalojar) {
        // Guardar info de la query que será desalojada ANTES de desalojar
        int query_desalojada_id = query_menor_prioridad_exec->id_query;
        int query_desalojada_prioridad = query_menor_prioridad_exec->prioridad;
        int worker_idx = worker_con_menor_prioridad_local;

        desalojar_worker(worker_con_menor_prioridad_local, nueva_query);

        // LOG OBLIGATORIO MASTER 6
        log_info(logger, "## Se desaloja la Query %d (%d) y comienza a ejecutar la Query %d (%d) en el Worker %d",
                    query_desalojada_id,
                    query_desalojada_prioridad,
                    nueva_query->id_query,
                    nueva_query->prioridad,
                    worker_idx);
    }
    return desalojar;
}

bool evaluar_y_desalojar_si_corresponde_global(){
    // Si hay workers disponibles, no desalojar - dejar que el planificador asigne normalmente
    if (hay_worker_disponible()) {
        return false;
    }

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

    // Buscar la query en ejecución con menor prioridad (mayor número) y su worker
    for (int i = 0; i < cantidad_workers; i++){
        // No analizar workers desocupados
        if (array_workers[i].query_actual != NULL){
            // Si es la primera o tiene menor prioridad (mayor número)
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
        query_ready_mayor_prioridad->id_query != query_menor_prioridad_exec->id_query &&
        query_ready_mayor_prioridad->prioridad < query_menor_prioridad_exec->prioridad){

        // Guardar info antes de desalojar (para log obligatorio)
        int query_desalojada_id = query_menor_prioridad_exec->id_query;
        int query_desalojada_prioridad = query_menor_prioridad_exec->prioridad;
        int worker_idx = worker_con_menor_prioridad;

        // Remover la query de la cola antes de enviarla al worker
        log_trace(logger, "Removiendo query %d de la cola de queries pendientes para desalojar worker %d",
                  query_ready_mayor_prioridad->id_query, worker_con_menor_prioridad);
        pthread_mutex_lock(&cola_queries.mutex);
        remover_query_de_cola(query_ready_mayor_prioridad);
        pthread_mutex_unlock(&cola_queries.mutex);
        //remover_query_de_cola(query_ready_mayor_prioridad); TODO: revisar si hace falta el lock
        desalojar_worker(worker_con_menor_prioridad, query_ready_mayor_prioridad);

        // LOG OBLIGATORIO MASTER 6
        log_info(logger, "## Se desaloja la Query %d (%d) y comienza a ejecutar la Query %d (%d) en el Worker %d",
                 query_desalojada_id,
                 query_desalojada_prioridad,
                 query_ready_mayor_prioridad->id_query,
                 query_ready_mayor_prioridad->prioridad,
                 worker_idx);

        return true;
    }

    return false;
}


t_query *obtener_query_pendiente_mayor_prioridad() {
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
    log_trace(logger, "Desalojando query %d del Worker %d", array_workers[worker_idx].query_actual->id_query, array_workers[worker_idx].identificador);

    // 2. Guardar ambas queries para que manejar_worker las maneje
    pthread_mutex_lock(&worker_mutex);
    t_query *query_desalojada = array_workers[worker_idx].query_actual;

    // Raro
    if (query_desalojada == NULL) {
        pthread_mutex_unlock(&worker_mutex);
        log_error(logger, "Error: Se intentó desalojar un worker sin query asignada");
        return;
    }

    // Guardar queries en campos temporales
    array_workers[worker_idx].query_siendo_desalojada = query_desalojada;
    array_workers[worker_idx].query_actual = nueva_query; // Ya actualizar para evitar condición de carrera
    pthread_mutex_unlock(&worker_mutex);

    log_info(logger, "## Se desaloja la Query %d (con prioridad %d) del Worker %d",
            query_desalojada->id_query, query_desalojada->prioridad, array_workers[worker_idx].identificador);
    log_trace(logger, "La nueva query %d (prioridad %d) queda asignada temporalmente al Worker %d",
            nueva_query->id_query, nueva_query->prioridad, array_workers[worker_idx].identificador);

    // 3. Enviar señal de desalojo al worker
    t_paquete *paquete_desalojo = crear_paquete(DESALOJAR_QUERY);
    enviar_paquete(paquete_desalojo, array_workers[worker_idx].socket);
    eliminar_paquete(paquete_desalojo);

    log_trace(logger, "Señal de desalojo enviada. Worker %d responderá con PC y luego recibirá nueva query %d",
             array_workers[worker_idx].identificador, nueva_query->id_query);

    // NOTA: manejar_worker se encargará de:
    //   - Recibir FINALIZACION_QUERY_DESALOJADA con el PC
    //   - Actualizar el PC de query_siendo_desalojada
    //   - Re-encolar query_siendo_desalojada
    //   - ENVIAR la nueva query que está en query_actual
    //   - Limpiar query_siendo_desalojada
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
        log_error(logger, "Error: Se intentó remover una query (#%d) que no está en la cola", query->id_query);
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
    //log_trace(logger, "[MASTER][PRIORIDADES] Haciendo lock de mutex workers_desocupados");
    pthread_mutex_lock(&workers_desocupados.mutex);
    //log_trace(logger, "[MASTER][PRIORIDADES] Lock de mutex workers_desocupados adquirido");
    bool disponible = workers_desocupados.count > 0;
    //log_trace(logger, "[MASTER][PRIORIDADES] Hay %d workers desocupados", workers_desocupados.count);
    pthread_mutex_unlock(&workers_desocupados.mutex);
    log_trace(logger, "[MASTER][PRIORIDADES] Lock de mutex workers_desocupados liberado");
    return disponible;
}