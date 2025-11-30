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
#include <commons/list.h>
#include <pthread.h>
#include <../../utils/src/utils/mensajes.h>
#include <utils_worker.h>
#include <instrucciones.h>
#include <time.h>


void gestionar_memoria();
void inicializar_memoria();
void inicializar_tabla_frames();
void inicializar_tabla_file_tags_global();


void agregar_elemento_a_lista_file_tags_global(int nro_pagina,char* file,char* tag);
bool coincide_file_tag(void* elemento, void* args_void);



int buscar_frame_libre();
int seleccionar_victima();

void* frame_address(int frame_index);


t_file_tag_paginas* buscar_file_tag_en_tabla_global(char* file,char* tag);


void busco_pagina_internamente(t_file_tag_paginas* file_tag_paginas,int num_pag);


typedef struct {
    char* file;
    char* tag;
} t_file_tag_busqueda;


typedef struct {
    int nro_pag;
} t_busqueda_pag;


#endif