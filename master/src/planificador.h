#ifndef PLANIFICADOR_H
#define PLANIFICADOR_H

#include <commons/log.h>
#include <commons/string.h>
#include <pthread.h>
#include <semaphore.h>
#include <utils_master.h>


extern cola_queries_t cola_queries;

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

#endif