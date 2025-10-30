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
    log_info(logger, "Ejecutando planificación a corto plazo con algoritmo de Prioridades");
    return NULL;
}