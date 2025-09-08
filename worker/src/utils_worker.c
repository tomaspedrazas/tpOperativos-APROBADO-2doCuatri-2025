#include "utils_worker.h"

char* identificador;
int conexion_master;
char* ip_master;
char* puerto_master;
int conexion_storage;
char* ip_storage;
char* puerto_storage;
int tam_memoria;
int retardo_memoria;
char* algoritmo_reemplazo;
char* path_queries;
char* nivel_logueo;

uint32_t numero_a_enviar;


void* conectar_master(){

    conexion_master = conectar_a_servidor(ip_master,puerto_master,"WORKER conectando a MASTER");

    enviar_ok(WORKER_MASTER_HANDSHAKE, conexion_storage);
    log_info(logger, "Se conecto el worker con storage.");

    return NULL;
}

void* conectar_storage(){

    conexion_storage = conectar_a_servidor(ip_storage, puerto_storage,"WORKER conectando a STORAGE");
    enviar_ok(WORKER_STORAGE_HANDSHAKE, conexion_storage);
    log_info(logger, "Se conecto el worker con storage.");

    return NULL;
}