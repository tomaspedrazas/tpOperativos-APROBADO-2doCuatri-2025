#ifndef ESTRUCTURAS_H_
#define ESTRUCTURAS_H_

#include <commons/log.h>
#include <commons/config.h>
#include <commons/collections/list.h>
#include <commons/crypto.h>
#include <string.h>
#include <unistd.h>

typedef struct {
    size_t tamanio;
    void *stream;
    char* nombre;
    char* hash;
} t_bloque_fisico;

typedef enum{

    WORK_IN_PROGRESS,
    COMMITED,
    ERROR

} t_estado_tag;

typedef struct {
    char* nombre;
    t_list* tags_archivo;
} t_archivo;

typedef struct {
    char* ruta_bloque_logico;   // ruta al .dat lógico
    char* ruta_bloque_fisico;   // ruta al .dat físico (link destino)
    int numero_bloque_fisico;
    int numero_bloque_logico;         // número de inodo del bloque físico (para verificación)
} t_bloque_logico;

typedef struct {
    char* nombre_tag;
    t_estado_tag estado;
    size_t tamanio;
    t_list* bloques_fisicos_asociados;
    t_list* bloques_logicos; 
    int cantidad_bloques_fisicos;
    int cantidad_bloques_logicos; 
} t_tag;


extern t_list* lista_bloques;

typedef struct {
    int id;     // identificador del worker
    int socket; // socket asociado
} t_worker;


extern t_list* workers_head;
extern pthread_mutex_t mutex_workers;




void crear_lista_bloques(int cantidad_bloques_a_agregar);

void inicializar_lista_workers();
void agregar_worker_a_lista(t_worker* w);
t_worker* eliminar_worker_de_lista(int socket);
t_worker* buscar_worker_por_socket(int socket);

const char* estado_tag_to_string(t_estado_tag estado);
t_estado_tag string_to_estado_tag(const char* str);



#endif