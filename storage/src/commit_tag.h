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
#include <utils_storage.h>
#include <manejo_bloques_logicos.h>
#include <commons/crypto.h>

int commit_tag(char* nombre_archivo,char* nombre_tag, int id_query,int retardo_acceso_bloque_entero,char* punto_montaje_fs);
int cantidad_bloques_necesarios(int tamanio);
int obtener_bloque_fisico_por_tag(char* ruta_metadata,int iterador);
char* calcular_md5_bloque(int bloque_fisico,char* ruta_directorio_bloques_fisicos);
int buscar_bloque_por_md5(char* md5_nuevo);
void reemplazar_bloque_fisico_en_config(t_config* cfg, int index, int bloque_existente);

char* formatear_block(char* numero);

#endif
