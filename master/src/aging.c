#include <aging.h>

void aging(){
    int tiempo = atoi(tiempo_aging);
    if (tiempo <= 0){
        log_warning(logger, "El tiempo de aging es menor o igual a 0, el aging no se aplicará.");
        return;
    }
    if (algoritmo_planificacion == NULL || strcmp(algoritmo_planificacion, "PRIORIDADES") != 0){
        log_trace(logger, "Se especificó tiempo de aging, pero el algoritmo de planificación no es PRIORIDADES, el aging no se aplicará.");
        return;
    }
    while (1){
        //log_info(logger, "Esperando %d milisegundos para el próximo ciclo de aging.", tiempo);
        usleep(tiempo * 1000);

        pthread_mutex_lock(&cola_queries.mutex);
        bool hubo_cambios = false;

        // Actualizar todas las prioridades
        for (int i = 0; i < cola_queries.count; i++){
            t_query* query = cola_queries.queries_pendientes[i];
            if (query->estado == READY && query->prioridad > 0){
                query->prioridad--;
                // LOG OBLIGATORIO MASTER 8
                log_info(logger, "##%d Cambio de prioridad: %d - %d", query->id_query, query->prioridad + 1, query->prioridad);
                hubo_cambios = true;
            }
        }
        pthread_mutex_unlock(&cola_queries.mutex);

        // Evaluar desalojo si hubo cambios
        if (hubo_cambios){
            evaluar_y_desalojar_si_corresponde_global();
        }
    }
}