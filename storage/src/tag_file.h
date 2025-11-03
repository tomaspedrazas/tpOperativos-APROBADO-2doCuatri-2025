#ifndef TAG_FILE_H
#define TAG_FILE_H

#include <commons/log.h>
#include <commons/string.h>
#include <commons/config.h>
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>
#include <pthread.h>
#include <errno.h>
#include <utils/shared.h>
#include <utils/estructuras.h>
#include <utils/conexiones.h>
#include <utils/mensajes.h>
#include <funciones_bitmap.h>
#include <semaforos_storage.h>
#include <creacion_files.h>

int tag_file(const char* archivo_origen, const char* tag_origen,const char* archivo_destino, const char* tag_destino,int id_query,int retardo_operacion,char* ruta_bloques_fisicos);


void copiar_directorio(const char* src, const char* dst);

void actualizar_estado_metadata(char* ruta_metadata,char* nuevo_estado);



int taggear_archivo(char* ruta_file_origen,char* ruta_tag_origen,char* nombre_file_destino,char* tag_file_destino,char* ruta_archivo_files,int query_id,char* ruta_bloques_fisicos);
void crear_directorio_tag_destino(char* ruta_file_destino,char* tag_file_destino);
void copiar_metadata_config(char* ruta_metadata_origen,char* ruta_metadata_destino);
void copiar_bloques_logicos(const char* ruta_logical_blocks_origen, const char* ruta_logical_blocks_destino,int query_id,char* nombre_file,char* nombre_tag,char* ruta_bloques_fisicos);

#endif

