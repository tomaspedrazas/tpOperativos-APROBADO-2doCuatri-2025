#ifndef SHARED_H_
#define SHARED_H_

// Librerías estándar
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netdb.h>
#include <semaphore.h>


// Commons de so-commons
#include <commons/log.h>
#include <commons/config.h>
#include <commons/collections/list.h>


extern t_config *config;
extern t_log *logger;

typedef enum {

    QUERY_CONTROL_HANDSHAKE = 1,
    WORKER_STORAGE_HANDSHAKE = 2,
    WORKER_MASTER_HANDSHAKE = 3,
    TAMANIO_BLOQUE = 4,
    WORKER_ENVIAR_IDENTIFICADOR = 5,
    ENVIAR_PATH_QUERY_MASTER = 6,
    ENVIAR_QUERY_MASTER_WORKER = 7,
    CREAR_FILE = 8
    
}op_code;

typedef struct {
    int id_query;
    int pc_query;
    int longitud_path;
    char* path_query;
}t_query;

typedef struct{
    char *tipo;
    char *valor1;
    char *valor2;
    char *valor3;
}t_instruccion;

typedef enum{
    CREATE,
    TRUNCATE,
    WRITE,
    READ,
    TAG,
    COMMIT,
    FLUSH,
    DELETE,
    END,
    ERROR_AL_CASTEAR_A_ENUM,
    TRUNCAR_FILE
}tipo_instruccion;

#endif