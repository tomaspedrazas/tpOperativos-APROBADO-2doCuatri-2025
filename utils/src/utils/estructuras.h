#ifndef ESTRUCTURAS_H_
#define ESTRUCTURAS_H_

#include <commons/log.h>
#include <commons/config.h>
#include <commons/collections/list.h>
#include <commons/crypto.h>
#include <string.h>

typedef struct {
    size_t tamanio;
    void *stream;
    char* nombre;
    char* hash;
} t_bloque_fisico;

extern t_list* lista_bloques;

void crear_lista_bloques(int cantidad_bloques_a_agregar);

#endif