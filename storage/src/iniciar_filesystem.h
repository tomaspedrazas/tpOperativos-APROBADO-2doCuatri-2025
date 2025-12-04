#ifndef INICIAR_FILESYSTEM_H
#define INICIAR_FILESYSTEM_H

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
#include <utils_storage.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <creacion_files.h>


void iniciar_filesystem();
void armar_archivo_bitmap_nuevo();
void leer_archivo_bitmap();
void armar_archivo_hash_index_nuevo();
void armar_directorio_bloques_fisico();
void armar_directorio_files();

void eliminar_archivos_existentes(char* ruta_bitmap,char* ruta_hash_index,char* ruta_blocks,char* ruta_files);

int borrar_directorio_recursivo(char *path);


#endif