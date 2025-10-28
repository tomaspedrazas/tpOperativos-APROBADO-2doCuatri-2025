#ifndef INSTRUCCIONES_H
#define INSTRUCCIONES_H

#include <../../utils/src/utils/estructuras.h>
#include <../../utils/src/utils/conexiones.h>
#include <../../utils/src/utils/serializacion.h>
#include <../../utils/src/utils/mensajes.h>
#include <../../utils/src/utils/shared.h>
#include <stdio.h>
#include <stdlib.h>
#include <commons/log.h>
#include <commons/error.h>
#include <commons/string.h>
#include <pthread.h>
#include <../../utils/src/utils/mensajes.h>
#include <utils_worker.h>

void procesar_instruccion(t_query *query, char *linea);
t_instruccion* generar_instruccion(char* linea);
char** descomponer_cadena_instruccion(char *cadena, char *delimitador);
tipo_instruccion convert_a_enum_tipo_instruccion(char *cadena_tipo);
void destruir_instruccion(t_instruccion* instr);
bool respuesta_storage(int conexion_storage, t_query *query);

#endif