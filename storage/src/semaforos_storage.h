#ifndef SEMAFOROS_STORAGE_H
#define SEMAFOROS_STORAGE_H

#include <pthread.h>

extern pthread_mutex_t mutex_contador_worker;

extern pthread_mutex_t mutex_filesystem;

extern pthread_mutex_t mutex_bitmap;

extern pthread_mutex_t metadata_config;

void aumentar_contador_worker(int *contador_worker);

void decrementar_contador_worker(int *contador_worker);

#endif