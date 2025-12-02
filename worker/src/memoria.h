#ifndef MEMORIA_H
#define MEMORIA_H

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
#include <instrucciones.h>
#include <time.h>


void gestionar_memoria();
void inicializar_memoria();
void inicializar_tabla_frames();

t_gestion_query* buscar_gestion_query(int id_query);
t_gestion_query* obtener_o_crear_tabla_query(int id_query);
t_file_tag_gestion* buscar_file_tag_en_tabla(t_gestion_query* tabla, char* file, char* tag);
t_file_tag_gestion* obtener_o_crear_file_tag(t_gestion_query* tabla, char* file, char* tag);


t_pagina* buscar_pagina(t_file_tag_gestion* file_tag_gestion, int nro_pagina);
t_pagina* obtener_o_crear_pagina(t_file_tag_gestion* file_tag_gestion, int nro_pagina);


t_file_tag_gestion* buscar_file_tag_global(char* file, char* tag);
t_file_tag_gestion* obtener_o_crear_file_tag_global(char* file, char* tag);
t_pagina* obtener_o_crear_pagina_global(t_file_tag_gestion* ft, int nro_pagina,t_query* query,int conexion_storage,char* file,char* tag);
void eliminar_file_tag_global_si_corresponde(t_file_tag_gestion* ft);



int buscar_frame_libre();
int seleccionar_victima();
int seleccionar_victima_lru();
int seleccionar_victima_clock_m();
uint64_t get_timestamp_ms();

void* frame_address(int frame_index);


#endif