#ifndef PLANIFICADOR_H
#define PLANIFICADOR_H

#include <stdbool.h>
#include <commons/log.h>
#include <commons/string.h>
#include <pthread.h>
#include <semaphore.h>
#include <utils_master.h>

extern cola_queries_t cola_queries;
extern worker array_workers[];
extern sem_t semaforo_workers_desocupados;
extern pthread_mutex_t worker_mutex;
extern workers_desocupados_t workers_desocupados;

extern char* log_level;
extern char* algoritmo_planificacion;
extern char* tiempo_aging;
extern int servidor_master;

extern int contador_querys;
extern sem_t semaforo_queries;

void iniciar_planificador();
void* planificador(void* arg);
void* fifo();
void* prioridades();
t_query* obtener_query_pendiente_mayor_prioridad();
void remover_query_de_cola(t_query *query);
void desalojar_worker(int worker_idx, t_query *nueva_query);
bool hay_worker_disponible();
bool evaluar_y_desalojar_si_corresponde(t_query *nueva_query);
bool evaluar_y_desalojar_si_corresponde_global();

#endif