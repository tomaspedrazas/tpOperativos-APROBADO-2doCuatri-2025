#ifndef ELIMINAR_TAG_H
#define ELIMINAR_TAG_H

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
#include <dirent.h>
#include <limits.h>
#include <stdbool.h>

#include <utils/shared.h>
#include <manejo_files.h>
#include <iniciar_filesystem.h>
#include <funciones_bitmap.h>
#include <semaforos_storage.h>
#include <commit_tag.h>
#include <creacion_files.h>
#include <utils_storage.h>
#include <funciones_auxiliares_bloques.h>
#include <manejo_bloques_logicos.h>

//int eliminar_tag(const char* nombre_archivo, const char* nombre_tag, int id_query,int retardo_operacion);
void eliminar_hard_link_bloque(char* ruta_tag,int iterador);
bool bloque_en_uso_por_otro_tag(int bloque_fisico);

bool bloque_fisico_en_uso(char* ruta_bloque_fisico);


int eliminar_file_tag(char* nombre_file_a_eliminar,char* nombre_tag_a_eliminar,int query_id);

#endif
