#include "utils_worker.h"

char *ruta_archivo_config; // parametro 1
char *identificador;       // parametro 2

int conexion_master;
char *ip_master;
char *puerto_master;
int conexion_storage;
char *ip_storage;
char *puerto_storage;
char *tam_memoria_string;
int tam_memoria;
char *retardo_memoria_string;
int retardo_memoria;
char *algoritmo_reemplazo;
char *path_scripts;
char *nivel_logueo;

uint32_t numero_a_enviar;

int tam_pagina; // tamanio de la pagina(la q recibimos del storage) es igual al del frame
int cantidad_frames; //tam_memoria/tam_pagina
void* memoria_principal; //unico malloc
t_frame* tabla_frames;
t_list* tablas_queries;
t_list* tabla_file_tags_global;
int puntero_clock = 0;


bool finalizo;//para ver si una query tuvo error o finalizo
bool desalojar;//para ver si llego un desalojo
pthread_t hilo_desalojo;

void *conectar_master()
{

    conexion_master = conectar_a_servidor(ip_master, puerto_master, "WORKER conectando a MASTER");

    enviar_ok(WORKER_MASTER_HANDSHAKE, conexion_master);
    log_info(logger, "Se conecto el worker con Master");

    return NULL;
}

void *conectar_storage()
{

    conexion_storage = conectar_a_servidor(ip_storage, puerto_storage, "WORKER conectando a STORAGE");
    enviar_ok(WORKER_STORAGE_HANDSHAKE, conexion_storage);
    log_info(logger, "Se conecto el worker con Storage.");

    recibir_ok_storage(conexion_storage);
    enviar_identificador(numero_a_enviar, conexion_storage);
    log_info(logger, "Se envio el identificador %d al Storage", numero_a_enviar);

    recibir_tamanio_bloque(conexion_storage);

    return NULL;
}

void enviar_identificador(uint32_t numero, int socket)
{

    t_paquete *paquete = crear_paquete(WORKER_ENVIAR_IDENTIFICADOR);
    agregar_a_paquete(paquete, &numero, sizeof(uint32_t));
    enviar_paquete(paquete, socket);
    eliminar_paquete(paquete);

    return;
}

void recibir_ok_master(int socket)
{ // Ya existe recibir_ok en mensajes.c

    op_code codigo = recibir_codigo_operacion(socket);
    if (codigo != WORKER_MASTER_HANDSHAKE)
    {
        log_error(logger, "Error al recibir el OK del Master");
    }
    else
    {
        log_info(logger, "Se recibio el OK del Master, codigo recibido: %d", codigo);
    }
    recibir_paquete_vacio(socket);
    return;
}

void recibir_ok_storage(int socket)
{ // Ya existe recibir_ok en mensajes.c

    op_code codigo = recibir_codigo_operacion(socket);
    if (codigo != WORKER_STORAGE_HANDSHAKE)
    {
        log_error(logger, "Error al recibir el OK del Storage");
    }
    else
    {
        log_info(logger, "Se recibio el OK del Storage, codigo recibido: %d", codigo);
    }
    recibir_paquete_vacio(socket);
    return;
}

void recibir_tamanio_bloque(int socket)
{ // Ya existe recibir_ok en mensajes.c

    op_code codigo = recibir_codigo_operacion(socket);
    if (codigo != TAMANIO_BLOQUE)
    {
        log_error(logger, "Error al recibir el tamanio del bloque del Storage.");
    }
    else
    {
        size_t buffer_size;
        recv(socket, &buffer_size, sizeof(size_t), MSG_WAITALL);

        recv(socket, &tam_pagina, sizeof(int), MSG_WAITALL);
        
        log_info(logger, "Se recibio el tamanio del bloque del Storage, tamanio: %d", tam_pagina);
    }
    return;
}

void gestionar_master()
{

    recibir_ok_master(conexion_master);
    enviar_identificador(numero_a_enviar, conexion_master);

    log_info(logger, "Se envio el identificador %d al Master", numero_a_enviar);

    while (1)
    {

        log_info(logger,"Esperando codigo de operacion de MASTER");

        op_code codigo_operacion = recibir_codigo_operacion(conexion_master);
        log_info(logger, "op_code recibido de master: %d", codigo_operacion);

        switch (codigo_operacion)
        {
        case ENVIAR_QUERY_MASTER_WORKER:
            t_query *query_recibida;
            query_recibida = recibir_query_de_master(conexion_master);

            log_info(logger, "## Query %d: Se recibe la Query. El path de operaciones es: %s", query_recibida->id_query, query_recibida->path_query);
            finalizo = false;

            t_gestion_query *files_de_query = obtener_o_crear_tabla_query(query_recibida->id_query); //Se agrega la tabla para la Query recibida
            

            gestionar_query(query_recibida,files_de_query);


            
            log_info(logger, "Se le envia al MASTER aviso de finalizacion de la Query ID: %d", query_recibida->id_query);

            if(finalizo == 0){  //en caso que no se termine ni por error, desalojo o END(no deberia entrar nunca aca)
                t_paquete* paquete = crear_paquete(FINALIZACION_QUERY_OK);
            
                agregar_a_paquete(paquete, &query_recibida->id_query, sizeof(int));
                agregar_a_paquete(paquete, &query_recibida->pc_query, sizeof(int));
            
                enviar_paquete(paquete, conexion_master);

                eliminar_paquete(paquete);

                log_info(logger, "Se le envia al MASTER aviso de finalizacion de la Query ID: %d", query_recibida->id_query);
            }
            free(query_recibida);
            break;
            
        default:
            log_warning(logger, "Se esperaba ENVIAR_PATH_MASTER_WORKER, se recibió op_code: %d", codigo_operacion);
            return;
        }
    }

    return;
}

char *recibir_path_query_de_master(int conexion_master){
    // Recibir el tamaño del buffer
    size_t buffer_size;
    recv(conexion_master, &buffer_size, sizeof(size_t), MSG_WAITALL);

    // Recibir el path directamente
    char *path = malloc(buffer_size);
    if (path == NULL) {
        log_error(logger, "Error al asignar memoria para el path");
        return NULL;
    }
    
    ssize_t bytes_recibidos = recv(conexion_master, path, buffer_size, MSG_WAITALL);
    if (bytes_recibidos <= 0) {
        log_error(logger, "Error al recibir el path del query");
        free(path);
        return NULL;
    }

    // Asegurar null termination
    path[buffer_size - 1] = '\0';
    
    return path;
}

t_query *recibir_query_de_master(int conexion_master){ 
    t_paquete* paquete = malloc(sizeof(t_paquete));
    
    if (!paquete) {
        log_error(logger, "Fallo al reservar memoria para paquete.");
        return NULL;
    }
    paquete->codigo_operacion = ENVIAR_QUERY_MASTER_WORKER;

    paquete->buffer = malloc(sizeof(t_buffer));
    if (!paquete->buffer) {
        log_error(logger, "Fallo al reservar memoria para buffer.");
        free(paquete);
        return NULL;
    }

    size_t size_tmp = 0;
    int size_recv = recv(conexion_master, &size_tmp, sizeof(size_t), MSG_WAITALL);
    paquete->buffer->size = size_tmp;
    if (size_recv <= 0) {
        log_error(logger, "[Worker] Error al recibir tamaño del buffer");
        free(paquete->buffer);
        free(paquete);
        return NULL;
    }

    log_info(logger, "[Worker] Reservando memoria para stream. Size: %zu", paquete->buffer->size);
    log_trace(logger, "[DEBUG WORKER] size_recv: %d bytes, buffer_size recibido: %zu", size_recv, size_tmp);

    paquete->buffer->stream = malloc(paquete->buffer->size);
    if (!paquete->buffer->stream) {
        log_error(logger, "[Worker] Falla al reservar memoria para stream. Size: %zu", paquete->buffer->size);
        free(paquete->buffer);
        free(paquete);
        return NULL;
    }

    int bytes_stream = recv(conexion_master, paquete->buffer->stream, paquete->buffer->size, MSG_WAITALL);
    if (bytes_stream <= 0) {
        log_error(logger, "[Worker] Falló al recibir stream de la query. Bytes: %d | errno: %s", bytes_stream, strerror(errno));
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return NULL;
    }

    log_trace(logger, "[DEBUG WORKER] bytes_stream recibidos: %d, esperados: %zu", bytes_stream, paquete->buffer->size);

    // Debug modularizado
    //debug_pcb_buffer(paquete, logger);
    // Solo deserialización y log esencial
    t_query* query;
    query = deserializar_query(paquete->buffer);

    return query;   
}
/*  NOTAS ENVIO DE QUERY:
el query_control manda bien el path al master
el master recibe bien el path y envia SOLO el path, llega hasta funcion(enviar_a_worker_especifico)
el worker no recibe bien del master porq solo se envia cadena, revisar como se manda paquete de muchas cosas.
*/


t_query* deserializar_query(t_buffer* buffer){
    t_query* query = malloc(sizeof(t_query));

    void* stream = buffer->stream;
    log_trace(logger, "[DEBUG WORKER] Iniciando deserializacion. Buffer size total: %zu", buffer->size);

    memcpy(&(query->id_query),stream,sizeof(int));
    stream += sizeof(int);
    log_info(logger, "(linea 233 funcion des_query)LLego el ID: %d", query->id_query);

    memcpy(&(query->pc_query), stream,sizeof(int));
    stream += sizeof(int);
    log_trace(logger, "[DEBUG WORKER] Despues de leer PC, offset: %ld bytes", stream - buffer->stream);

    memcpy(&(query->longitud_path),stream, sizeof(int));
    stream += sizeof(int);
    log_trace(logger, "[DEBUG WORKER] Despues de leer longitud_path, offset: %ld bytes", stream - buffer->stream);

    query->path_query = malloc(query->longitud_path + 1);
    memcpy(query->path_query, stream, query->longitud_path);

    query->path_query[query->longitud_path] = '\0'; //asegurando que el ulitmo caracter sea el fin

    log_info(logger, "Se recibio el ID de la query: %d", query->id_query);
    log_info(logger, "Se recibio el PC de la query: %d", query->pc_query);
    log_info(logger, "Se recibio la longitud del path: %d", query->longitud_path);
    log_info(logger, "Se recibio el path: %s", query->path_query);

    return query;
}

void gestionar_query(t_query *query,t_gestion_query* files_query){
    size_t tamanio_path_unido = strlen(query->path_query) + strlen(path_scripts);
    char *path_archivo = malloc(tamanio_path_unido);
    strcpy(path_archivo, path_scripts);
    strcat(path_archivo, "/"); //le agrego el separador
    strcat(path_archivo, query->path_query);    //Aca se pone al final del directorio el nombre de la query a operar
    log_info(logger, "La ruta completa del archivo buscado es: %s", path_archivo);

    FILE *archivo = fopen(path_archivo, "r");
    if(archivo == NULL){
        log_error(logger, "El archivo buscado no se encuentra en el directorio de Queries.");
        perror("Error al abrir el archivo.");
        exit(EXIT_FAILURE);
    }

    desalojar = false;
    finalizo = false;

    pthread_create(&hilo_desalojo, NULL, escuchar_desalojo, NULL);

    char *linea = NULL;
    size_t len = 0;
    ssize_t read;

    for(int i=0; i<query->pc_query; i++){   //esto mueve el puntero en caso de q el pc != 0 y solo lee pero no hace nada
        getline(&linea, &len, archivo);
    }

    while ((read = getline(&linea, &len, archivo)) != -1 && finalizo == 0) {
        if (read > 0 && linea[read - 1] == '\n') {
            linea[read - 1] = '\0';
        }
        log_info(logger, "Se leyo la linea: %s", linea);

        procesar_instruccion(query, linea,files_query);

        //verificacion de solicitud de desalojo
        if(desalojar == 1){ //osea llego desalojo

            pthread_cancel(hilo_desalojo);
            pthread_join(hilo_desalojo, NULL);

            t_instruccion* instruccion = generar_instruccion(linea);
            char* parametro1 = string_duplicate(instruccion->valor1);
            char** file_tag = string_split(parametro1,":");
            char* nombre_tag = string_array_pop(file_tag);
            char* nombre_file = string_array_pop(file_tag);

            realizar_flush(query, nombre_file, nombre_tag);

            log_info(logger, "## Query <%d>: Desalojada por pedido del Master", query->id_query);

            t_paquete* paquete_query_desalojada = crear_paquete(FINALIZACION_QUERY_DESALOJADA);
            agregar_a_paquete(paquete_query_desalojada, &query->id_query, sizeof(int));
            agregar_a_paquete(paquete_query_desalojada, &query->pc_query, sizeof(int));
            enviar_paquete(paquete_query_desalojada, conexion_master);
            eliminar_paquete(paquete_query_desalojada);
            finalizo=1;

            string_array_destroy(file_tag);
            free(parametro1);
            free(nombre_tag);
            free(nombre_file);
        }
    }

    if (!finalizo) {
    pthread_cancel(hilo_desalojo);
    pthread_join(hilo_desalojo, NULL);
    }

    // liberar el buffer que getline reservó
    free(linea);
    linea = NULL;
}


void* escuchar_desalojo(){

    while (!finalizo) {
        op_code codigo = recibir_codigo_operacion(conexion_master);
        log_error(logger, "&&&&&&&&&&&&&&&&&&&&&&&&&&&& SE RECIBIO CODIGO EN HILO DESALOJO: %d", codigo);
        if (codigo == DESALOJAR_QUERY) {
            desalojar = true;
            recibir_paquete_vacio(conexion_master);
            break;
        }else {
            log_warning(logger, "Hilo escucha: Se recibio op_code inesperado o desconexion: %d", codigo);
        }
    }
    return NULL;
}

void enviar_resultado_read_a_master(t_query* query, void* buffer, int bytes_a_leer, char* parametro1){
    t_paquete* paquete = crear_paquete(READ_COMPLETADO);

    agregar_a_paquete(paquete, &query->id_query, sizeof(int));
    agregar_a_paquete(paquete, &bytes_a_leer, sizeof(int));
    agregar_a_paquete(paquete, buffer, bytes_a_leer);
    int len_parametro1 = string_length(parametro1);
    agregar_a_paquete(paquete, &len_parametro1, sizeof(int));
    agregar_a_paquete(paquete, parametro1, len_parametro1);

    enviar_paquete(paquete, conexion_master);
    eliminar_paquete(paquete);
}