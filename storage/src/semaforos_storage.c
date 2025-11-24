#include <pthread.h>
#include <semaforos_storage.h>

pthread_mutex_t mutex_contador_worker = PTHREAD_MUTEX_INITIALIZER;

pthread_mutex_t mutex_filesystem = PTHREAD_MUTEX_INITIALIZER;

pthread_mutex_t mutex_bitmap = PTHREAD_MUTEX_INITIALIZER;

pthread_mutex_t mutex_block_hash_index = PTHREAD_MUTEX_INITIALIZER;

pthread_mutex_t mutex_metadata_config = PTHREAD_MUTEX_INITIALIZER;


void aumentar_contador_worker(int *contador_worker){


pthread_mutex_lock(&mutex_contador_worker);

(*contador_worker)++;

pthread_mutex_unlock(&mutex_contador_worker);


}

void decrementar_contador_worker(int *contador_worker){


pthread_mutex_lock(&mutex_contador_worker);

(*contador_worker)--;

pthread_mutex_unlock(&mutex_contador_worker);


}