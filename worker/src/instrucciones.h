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

void procesar_instruccion(t_query *query, char *linea,t_gestion_query* files_query);
t_instruccion* generar_instruccion(char* linea);
char** descomponer_cadena_instruccion(char *cadena, char *delimitador);
tipo_instruccion convert_a_enum_tipo_instruccion(char *cadena_tipo);
void destruir_instruccion(t_instruccion* instr);
bool respuesta_storage(int conexion_storage, t_query *query);
bool enviar_write_a_storage(char* file,char* tag,int nro_pagina,void* buffer,int tam_pagina,t_query* query,int conexion_storage);
bool enviar_read_a_storage(char* file,char* tag,int nro_pagina,void* destino,t_query* query,int conexion_storage,int tamanio_pagina);
bool recibir_contenido_pagina_desde_storage(void** contenido,int conexion_storage,int tamanio_pagina,int numero_pagina);
void realizar_flush(t_query *query, char* file,char* tag);


#endif