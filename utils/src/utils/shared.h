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

    DESCONECTADO = 0,
    QUERY_CONTROL_HANDSHAKE = 1,
    WORKER_STORAGE_HANDSHAKE = 2,
    WORKER_MASTER_HANDSHAKE = 3,
    TAMANIO_BLOQUE = 4,
    WORKER_ENVIAR_IDENTIFICADOR = 5,
    ENVIAR_PATH_QUERY_MASTER = 6,
    ENVIAR_QUERY_MASTER_WORKER = 7,
    CREAR_FILE = 8,
    TRUNCATE_FILE = 9,
    WRITE_FILE = 10,
    READ_FILE = 11,
    TAG_FILE = 12,
    COMMIT_FILE = 13,
    FLUSH_FILE = 14,
    DELETE_FILE = 15,
    END_FILE = 16,
    FINALIZACION_QUERY_OK = 17,  //cuando un worker finaliza una query y le avisa al master
    ARCHIVO_YA_EXISTE_EN_STORAGE = 18, //Error de archivo ya existente al generar un archivo nuevo en STORAGE
    TAG_YA_EXISTE_EN_ARCHIVO = 19,  //Error al generar un tag nuevo que ya existe en nombre de File enviado
    ARCHIVO_NO_EXISTENTE = 20, //No existe el nombre del File enviado desde Worker para operar sobre el file
    TAG_NO_EXISTENTE = 21, //No existe el nombre del tag enviado desde Worker para operar sobre el TAG
    FILE_TAG_EN_ESTADO_COMMITED_NO_PUEDE_MODIFICARSE = 22, //No se puede hacer ninguna operacion de modificacion/escritura sobre un FILE:TAG en estado COMMITED,
    OK_OPERACION = 23,
    READ_COMPLETADO_BLOQUE_ESCRITO = 24,
    DESALOJAR_QUERY = 25, //el master envia solicitud de desalojo al worker
    BLOQUE_LOGICO_INEXISTENTE = 26, //No existe el bloque logico enviado por worker en FILE:TAG especificado
    SIN_BLOQUES_FISICOS_DISPONIBLES = 27, //Todos los bloques fisicos del Filesystem estan ocupados y referenciados por algun bloque logico
    TAMANIO_BLOQUE_INSUFICIENTE = 28, // EL tamanio del bloque es mas chico que el contenido a escribir
    ERROR_AL_ABRIR_METADATA_CONFIG_FILE_TAG = 29, //No se pudo abrir el METADATA.config del FILE:TAG
    FINALIZACION_QUERY_ERROR = 30, //una query finaliza con error
    FINALIZACION_QUERY_DESALOJADA = 31, //el worker envia query desalojada al master
    LECTURA_POR_FUERA_FILE_TAG = 32, //Se quiere leer un bloque logico que no existe en el FILE:TAG
    READ_COMPLETADO_BLOQUE_NO_ESCRITO = 33,
    ERROR_EN_WRITE = 34,
    ERROR_EN_READ = 35,
    READ_COMPLETADO = 36 // Exclusivamente para enviar de master a query control
}op_code;

typedef enum{
    READY,
    EXEC,
    EXIT
}estado_query;

typedef struct {
    int id_query;
    int pc_query;
    int longitud_path;
    char* path_query;
    int socket_control;
    uint32_t prioridad;
    estado_query estado;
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
    ERROR_AL_CASTEAR_A_ENUM
}tipo_instruccion;

#endif