#ifndef AGING_H
#define AGING_H

#include <utils_master.h>
#include <planificador.h>

extern char* tiempo_aging;
extern cola_queries_t cola_queries;
extern char* algoritmo_planificacion;

void aging();

#endif