#ifndef UTILS_STORAGE_H
#define UTILS_STORAGE_H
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
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <semaforos_storage.h>
#include <creacion_files.h>
#include <manejo_files.h>
#include <tag_file.h>
#include <unistd.h>
#include <eliminar_tag.h>
#include <truncar_tag.h>


extern char* puerto_escucha_storage;
extern char* fresh_start_cadena;
extern bool fresh_start_booleano;
extern char* punto_montaje;
extern char* retardo_operacion_cadena;
extern int retardo_operacion_entero;
extern char* retardo_acceso_bloque_cadena;
extern int retardo_acceso_bloque_entero;
extern char* log_level;
extern int servidor_storage;
extern char* fs_size_cadena;
extern int fs_size;
extern char* block_size_cadena;
extern int block_size;
extern t_config* archivo_superbloc;
extern char* ruta_archivo_bitmap;
extern char* ruta_archivo_hash_index;
extern char* ruta_archivo_bloques_fisicos;
extern char* ruta_archivo_files;
extern char* ruta_archivo_config_storage;

extern FILE* archivo_bitmap;
extern FILE* archivo_hash_index;

extern int cantidad_bloques;
extern int cantidad_workers;

extern int id_worker;

void conexiones_storage();
void* aceptar_conexiones_storage(void* arg);
void* manejar_worker(void* arg);
void enviar_tamanio_bloque(int socket_cliente);
int recibir_identificador(int socket_cliente);
t_archivo* recibir_file_a_crear(int socket_cliente,int* query_id);
t_archivo* deserializar_archivo(t_buffer* buffer,int* id_query);


void recibir_operacion_truncado(int* tamanio,char** nombre_file,char** nombre_tag,int socket_worker,int* id_query);


void recibir_operacion_tag(char** nombre_file_origen,char** nombre_tag_origen,char** nombre_file_destino,char** nombre_tag_destino,int* id_query,int conexion_worker);

void recibir_operacion_read(char** nombre_file_a_leer,char** nombre_tag_a_leer,int* numero_bloque_logico,int* query_id,int socket_worker);

void recibir_operacion_write(char** nombre_file_a_leer,char** nombre_tag_a_leer,int* numero_bloque_logico,int* query_id,int socket_worker,void** contenido_a_escribir,int* largo_contenido);

void recibir_operacion_delete(char** nombre_file_a_leer,char** nombre_tag_a_leer,int* query_id,int socket_worker);

void recibir_operacion_commit(char** nombre_file_a_commitear,char** nombre_tag_a_commitear,int* query_id,int socket_worker);



#endif