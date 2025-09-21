#ifndef CREACION_FILES_H
#define CREACION_FILES_H

#include <commons/log.h>
#include <commons/string.h>
#include <commons/config.h>
#include <commons/error.h>
#include <commons/bitarray.h>
#include <utils/shared.h>
#include <utils/conexiones.h>
#include <utils/mensajes.h>
#include <utils/estructuras.h>
#include <string.h>
#include <pthread.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <funciones_bitmap.h>

void crear_metadata(const char* ruta_metadata, const char* estado, const int* bloques, int cantidad_bloques, size_t tamanio);

void crear_logical_blocks(const char* dir_logical, const int* bloques, int cantidad_bloques);

void crear_archivo_inicial(char* ruta_archivo_inicial,int tamanio_bloque);

t_tag* crear_tag_inicial(char* ruta_tag,int tamanio_bloque);

void asociar_primer_bloque_fisico();

#endif