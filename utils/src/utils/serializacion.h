#ifndef SERIALIZACION_H_
#define SERIALIZACION_H_

// Librerías estándar
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>

#include "utils/shared.h"
// Estructuras
typedef struct {
    size_t size;
    void *stream;
} t_buffer;

typedef struct {
    op_code codigo_operacion;
    t_buffer *buffer;
} t_paquete;

// Funciones de serialización
void crear_buffer(t_paquete *paquete);
t_paquete *crear_paquete(op_code codigo_operacion);
void *recibir_buffer(int socket_cliente);
void agregar_a_paquete(t_paquete *paquete, void *valor, int tamanio);
void *serializar_paquete(t_paquete *paquete, int bytes);
void enviar_paquete(t_paquete *paquete, int socket_cliente);
void eliminar_paquete(t_paquete *paquete);


#endif // SERIALIZACION_H_