#ifndef COMMIT_TAG_H
#define COMMIT_TAG_H

#include <commons/log.h>
#include <commons/string.h>
#include <commons/config.h>
#include <pthread.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#include <limits.h>

#include <utils/shared.h>
#include <manejo_files.h>
#include <iniciar_filesystem.h>
#include <funciones_bitmap.h>
#include <semaforos_storage.h>

// Variables globales del entorno STORAGE
extern pthread_mutex_t mutex_blocks;
extern pthread_mutex_t mutex_hash_index;
extern t_log* logger;
extern int retardo_operacion;
extern char* punto_montaje;
extern char* ruta_archivo_hash_index;

// Función principal
int commit_tag(char* nombre_archivo, char* nombre_tag, int id_query);

// Funciones auxiliares de commit_tag
int cantidad_bloques_necesarios(int tamanio);
int obtener_bloque_fisico_por_tag(char* ruta_tag, int iterador);
char* calcular_md5_bloque(int bloque_fisico);
int buscar_bloque_por_md5(char* md5_nuevo);
void reemplazar_bloque_fisico(char* ruta_tag, int iterador, int bloque_existente);
void liberar_bloque_fisico(int bloque_fisico);

/**
 * @brief Confirma un File:Tag, deduplicando bloques y actualizando metadata.
 *
 * @param nombre_archivo Nombre del archivo (File)
 * @param nombre_tag Nombre del tag a confirmar
 * @param id_query Identificador de la consulta (para logs)
 * @return int 0 si el commit fue exitoso, -1 si ya estaba confirmado, -2 si hubo error.
 */

#endif

