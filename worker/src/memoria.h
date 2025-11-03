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


void gestionar_memoria();
void inicializar_memoria();
void inicializar_tabla_frames();
t_tabla_query* obtener_o_crear_tabla_query(int id_query);

t_pagina* buscar_pagina(t_tabla_query* tabla, int nro_pag);
t_pagina* obtener_o_crear_pagina(t_tabla_query* tabla, int nro_pag);

#endif