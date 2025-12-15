#ifndef UTILS_WORKER_H
#define UTILS_WORKER_H

//#include <../../utils/src/utils/estructuras.h>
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
#include <instrucciones.h>
#include <memoria.h>


extern char* ruta_archivo_config; //parametro 1
extern char* identificador; //parametro 2

extern int conexion_master;
extern char* ip_master;
extern char* puerto_master;
extern int conexion_storage;
extern char* ip_storage;
extern char* puerto_storage;
extern char* tam_memoria_string;
extern int tam_memoria;
extern char* retardo_memoria_string;
extern int retardo_memoria;
extern char* algoritmo_reemplazo;
extern char* path_scripts;
extern char* nivel_logueo;

extern uint32_t numero_a_enviar;

extern int tam_pagina; //tamanio de la pagina(la q recibimos del storage)
extern int cantidad_frames; // tam_memoria/tam_pagina
extern void* memoria_principal; //unico malloc
extern t_frame* tabla_frames;
extern t_list* tablas_queries;
extern t_list* tabla_file_tags_global;

extern bool finalizo;
extern bool desalojar;
extern int puntero_clock;
extern pthread_t hilo_desalojo;

void* conectar_master();
void* conectar_storage();
void enviar_identificador(uint32_t numero, int socket);
void recibir_ok_master(int socket);
void recibir_ok_storage(int socket);
void recibir_tamanio_bloque(int socket);
void gestionar_master();
char *recibir_path_query_de_master(int conexion_master);
t_query *recibir_query_de_master(int conexion_master);
t_query* deserializar_query(t_buffer* buffer);
void gestionar_query(t_query* query,t_gestion_query* files_query);
void enviar_resultado_read_a_master(t_query* query, void* buffer, int bytes_a_leer, char* parametro1);
void* escuchar_desalojo();

#endif