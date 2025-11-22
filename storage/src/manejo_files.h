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

int truncar_archivo(int tamanio_a_truncar,char* nombre_file_a_buscar,char* nombre_tag_a_buscar,int block_size,char* ruta_storage,int cantidad_bloques_fisicos,int query_id,char* ruta_file);
t_tag* leer_metadata_tag(const char* ruta_tag,char* ruta_storage);
void generar_bloques_logicos(int cantidad_bloques_a_generar,char* ruta_tag,int cantidad_bloques_logicos_tag,int query_id,char* nombre_file_a_buscar,char* nombre_tag_a_buscar);


void eliminar_bloques_logicos(int cantidad_bloques_a_borrar,char* ruta_tag,int cantidad_bloques_logicos_tag,char* ruta_bloques_fisicos,char* ruta_bitmap,int cantidad_bloques_fisicos,int query_id);
int cmp_bloque_logico(const void* a,const void* b);

void actualizar_tamanio_metadata(char* ruta_metadata,int nuevo_tamanio);


int read_bloque_logico_archivo(char* ruta_file_a_leer,char* ruta_tag_a_leer,int numero_bloque_logico,void** contenido_a_leer,int retardo_acceso_bloque_entero,int query_id,char* ruta_archivo_files,int block_size);
char* nombre_bloque_logico(int numero_bloque);
void* leer_bloque_logico(char* ruta_bloque_logico, size_t tamanio_out);

int escribir_bloque_logico_archivo(char* ruta_file_a_escribir,char* ruta_tag_a_escribir,int numero_bloque_logico_a_escribir,char* ruta_storage,int cantidad_bloques,int query_id,void* contenido_a_escribir,int tamanio_bloque);
bool bloque_logico_apunta_a_fisico_cero(const char* ruta_bloque_logico, const char* ruta_bloque_fisico_cero);
char* obtener_ruta_bloque_fisico(const char* ruta_directorio, int numero_bloque);
bool escribir_en_archivo(const char* ruta, const void* contenido);
void agregar_bloque_a_metadata_config(char* ruta_metadata, int nuevo_bloque);

bool bloque_fisico_esta_referenciado(char* ruta_files, int numero_bloque_fisico);

t_tag_metadata* leer_metadata_tag_v2(char* ruta_metadata_tag);

char* obtener_bloque_fisico_desde_bloque_logico(char* path_logical_block, char* dir_physical_blocks);





#endif