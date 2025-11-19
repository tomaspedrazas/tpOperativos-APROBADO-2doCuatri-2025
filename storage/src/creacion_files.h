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
#include <unistd.h>
#include <limits.h>
#include <sys/stat.h>
#include <semaforos_storage.h>
#include <dirent.h> 

void crear_metadata(const char* ruta_metadata, const char* estado, const int* bloques, int cantidad_bloques, size_t tamanio);

void crear_logical_blocks(const char* dir_logical, const int* bloques, int cantidad_bloques);

void crear_archivo_inicial(char* ruta_archivo_inicial,int tamanio_bloque,int cantidad_bloques,char* ruta_del_bitmap,char* ruta_del_primer_bloque);

t_tag* crear_tag_inicial(char* ruta_tag,int tamanio_bloque,int cantidad_bloques);

void asociar_primer_bloque_fisico();

void crear_archivo_inicial_en_directorio_files(t_archivo* archivo_inicial,t_tag* tag_inicial,int cantidad_bloques,char* ruta_del_bitmap,char* ruta_del_primer_bloque,int tamanio_bloque);

void generar_metadata_config(const char* directorio, t_tag* tag);

void marcar_bloque_ocupado_en_bitmap(const char* ruta_bitmap, int bloque_num,int cantidad_bloques);

void llenar_bloque_inicial_con_ceros(const char* ruta_bloque, int tamanio_bloque);

void crear_hard_link(const char* ruta_origen, const char* ruta_destino);

int crear_file_en_directorio(t_archivo* archivo,const char* ruta_file,int retardo_operacion_entero, int id_query);

bool existe_directorio(const char* ruta);

void crear_directorio_si_no_existe(const char* ruta);

void generar_metadata_config_archivo_nuevo(const char* directorio, t_tag* tag);

bool eliminar_hard_link(char* ruta_bloque_logico);

int obtener_numero_bloque_logico(const char* ruta_bloque_logico);

int obtener_numero_bloque_fisico(const char* ruta_bloque_logico, const char* ruta_bloques_fisicos);


bool existe_archivo(char* ruta);

#endif