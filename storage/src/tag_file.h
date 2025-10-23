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
#include <manejo_files.h>
#include <iniciar_filesystem.h>
#include <funciones_bitmap.h>
#include <semaforos_storage.h>

int tag_file(const char* archivo_origen, const char* tag_origen,
             const char* archivo_destino, const char* tag_destino,
             int id_query);

#endif

