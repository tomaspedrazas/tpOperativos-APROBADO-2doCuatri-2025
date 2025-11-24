#ifndef MANEJO_BLOQUES_LOGICOS_H
#define MANEJO_BLOQUES_LOGICOS_H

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

char* nombre_bloque_logico(int numero_bloque);

void* leer_bloque_logico(char* ruta_bloque_logico, size_t tamanio_out,int retardo_acceso_bloque_entero);


bool son_hardlinks(char* path1,char* path2);



#endif