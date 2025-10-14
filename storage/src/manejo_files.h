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

int truncar_archivo(int tamanio_a_truncar,char* nombre_file_a_buscar,char* nombre_tag_a_buscar,int block_size,char* ruta_storage);
t_tag* leer_metadata_tag(const char* ruta_tag,char* ruta_storage);
void generar_bloques_logicos(int cantidad_bloques_a_generar,char* ruta_tag,int cantidad_bloques_logicos_tag);
void eliminar_bloques_logicos(int cantidad_bloques_a_borrar,char* ruta_tag, int cantidad_bloques_logicos_tag);




#endif