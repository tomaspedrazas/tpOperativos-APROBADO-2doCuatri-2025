#ifndef UTILS_MASTER_H
#define UTILS_MASTER_H

#include <commons/log.h>
#include <commons/string.h>
#include <commons/config.h>
#include <commons/error.h>
#include <utils/shared.h>
#include <utils/conexiones.h>
#include <utils/mensajes.h>
#include <pthread.h>
#include <semaphore.h>
#include <escuchar_worker.h>
#include <conexiones_master.h>

typedef struct {
    t_query** queries_pendientes;
    int count;
    int capacity;
    pthread_mutex_t mutex;
} cola_queries_t;

typedef struct
{
    int socket;
    bool ocupado;
    int pc;
    int identificador;
    t_query* query_actual;
    t_query* query_siendo_desalojada;  // Temporal para proceso de desalojo
} worker;

typedef struct {
    worker** workers_desocupados;
    int count;
    int capacity;
    pthread_mutex_t mutex;
} workers_desocupados_t;

typedef struct {
    int worker_index;
    int socket_control;
    int query_id;
} worker_info_t;

extern char* puerto_escucha;

extern int puerto_escucha_num;
extern char* log_level;
extern char* algoritmo_planificacion;
extern char* tiempo_aging;
extern int servidor_master;

// Variables globales de trackeo para algoritmo de prioridad
extern pthread_mutex_t exec_tracking_mutex;
extern int menor_prioridad_en_ejecucion;  // -1 si no hay queries ejecutándose
extern int worker_con_menor_prioridad;    // índice del worker con menor prioridad

extern worker array_workers[];
extern pthread_mutex_t worker_mutex;
extern int cantidad_workers;

extern cola_queries_t cola_queries;
extern sem_t semaforo_queries;
extern sem_t semaforo_workers_desocupados;
extern workers_desocupados_t workers_desocupados;

void conexiones_master();
void* aceptar_conexiones_master(void* arg);
void* manejar_query_control(void *arg);
void registrar_worker(int socket_cliente);
int recibir_identificador(int socket_cliente);
t_query* recibir_query_del_control(int socket_cliente);
void enviar_query_a_worker(int worker_index, t_query* query);
void enviar_paquete_query(int worker_index, t_query *query);
int encontrar_worker_disponible();
void agregar_query_a_cola(t_query *query, bool post);
void recibir_reenviar_mensajes(int socket_worker);
void liberar_worker(int worker_index);
void marcar_worker_como_desocupado(int worker_index);
void buscar_query_menor_prioridad();
void actualizar_menor_prioridad_en_ejecucion(t_query* query_nueva, int worker_index);
int buscar_worker_por_socket(int socket);
void actualizar_estado_query(int id_query, estado_query nuevo_estado);
worker_info_t obtener_info_worker(int socket_cliente);

#endif