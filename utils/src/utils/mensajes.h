#ifndef MENSAJES_H
#define MENSAJES_H

#include "shared.h"
#include "serializacion.h"
// Librerías estándar
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <assert.h>
#include <sys/socket.h>
#include <netdb.h>

// Librerías de so-commons
#include <commons/log.h>
#include <commons/config.h>
#include <commons/collections/list.h>

#include <utils/serializacion.h>

op_code recibir_codigo_operacion(int socket);
void enviar_ok(op_code codigo_operacion, int socket);
void recibir_ok(int socket);
void validar_buffer(int socket);
void recibir_paquete_vacio(int socket);


#endif