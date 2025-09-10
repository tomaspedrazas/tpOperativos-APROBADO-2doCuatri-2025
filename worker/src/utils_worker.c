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


int conectar_master(){

    conexion_master = conectar_a_servidor(ip_master,puerto_master,"WORKER conectando a MASTER");

    enviar_ok(WORKER_MASTER_HANDSHAKE, conexion_master);
    log_info(logger, "Se conecto el worker con Master, enviando identificador...");
    recibir_ok_master(conexion_master);
    enviar_identificador_master(numero_a_enviar, conexion_master);
    return conexion_master;
}

void* conectar_storage(){

    conexion_storage = conectar_a_servidor(ip_storage, puerto_storage,"WORKER conectando a STORAGE");
    enviar_ok(WORKER_STORAGE_HANDSHAKE, conexion_storage);
    log_info(logger, "Se conecto el worker con Storage.");

    return NULL;
}

void enviar_identificador_master(uint32_t numero, int socket){

    t_paquete* paquete = crear_paquete(WORKER_ENVIAR_IDENTIFICADOR);
    agregar_a_paquete(paquete,&numero,sizeof(uint32_t));
    enviar_paquete(paquete,socket);
    eliminar_paquete(paquete);

    log_info(logger, "Se envio el identificador %d al Master", numero);

    return;
}

void recibir_ok_master(int socket){ // Ya existe recibir_ok en mensajes.c

   op_code codigo = recibir_codigo_operacion(socket);
   if(codigo != WORKER_MASTER_HANDSHAKE){
       log_error(logger, "Error al recibir el OK del Master");
   } else {
       log_info(logger, "Se recibio el OK del Master, codigo recibido: %d", codigo);
   }
    return;
}