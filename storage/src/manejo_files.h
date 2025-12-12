#ifndef MANEJO_FILES_H
#define MANEJO_FILES_H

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
#include <unistd.h>
#include <limits.h>
#include <dirent.h>
#include <sys/stat.h>
#include <semaforos_storage.h>
#include <creacion_files.h>
#include <manejo_bloques_logicos.h>
#include <utils_storage.h>
#include <funciones_auxiliares_bloques.h>




int read_bloque_logico_archivo(char* ruta_file_a_leer,char* ruta_tag_a_leer,int numero_bloque_logico,void** contenido_a_leer,int retardo_acceso_bloque_entero,int query_id,char* ruta_archivo_files,int block_size);
int escribir_bloque_logico_archivo(char* ruta_file_a_escribir,char* ruta_tag_a_escribir,int numero_bloque_logico_a_escribir,char* ruta_storage,int cantidad_bloques,int query_id,void* contenido_a_escribir,int tamanio_bloque,int largo_contenido);
bool bloque_logico_apunta_a_fisico_cero(const char* ruta_bloque_logico, const char* ruta_bloque_fisico_cero);
char* obtener_ruta_bloque_fisico(const char* ruta_directorio, int numero_bloque);
bool escribir_en_archivo(char* ruta, void* contenido, int retardo_acceso_bloque_entero, int tamanio_bloque, int tamaño_real);
void agregar_bloque_a_metadata_config(char* ruta_metadata, int nuevo_bloque,int numero_bloque_logico);

bool bloque_fisico_esta_referenciado(char* ruta_files, int numero_bloque_fisico);


char* obtener_bloque_fisico_desde_bloque_logico(char* path_logical_block, char* dir_physical_blocks);

void imprimir_contenido_hex(void* contenido, int len);





#endif