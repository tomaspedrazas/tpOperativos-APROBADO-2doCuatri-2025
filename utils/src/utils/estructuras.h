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
    COMMITED

} t_estado_tag;

typedef struct {
    char* nombre;
    t_list* tags_archivo;
} t_archivo;

typedef struct {
    char* nombre_tag;
    t_estado_tag estado;
    size_t tamanio;
    t_list* bloques_fisicos_asociados;
    int cantidad_bloques;
} t_tag;


extern t_list* lista_bloques;

void crear_lista_bloques(int cantidad_bloques_a_agregar);

const char* estado_tag_to_string(t_estado_tag estado);

#endif