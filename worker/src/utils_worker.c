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

int tam_pagina; // tamanio de la pagina(la q recibimos del storage)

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
        op_code codigo_operacion = recibir_codigo_operacion(conexion_master);
        log_info(logger, "op_code recibido de master: %d", codigo_operacion);

        switch (codigo_operacion)
        {
        case ENVIAR_QUERY_MASTER_WORKER:
            t_query *query_recibida;
            query_recibida = recibir_query_de_master(conexion_master);

            log_info(logger, "## Query %d: Se recibe la Query. El path de operaciones es: %s", query_recibida->id_query, query_recibida->path_query);

            gestionar_query(query_recibida);
            
            free(query_recibida);
            break;
        default:
            log_warning(logger, "Se esperaba ENVIAR_PATH_MASTER_WORKER, se recibió op_code: %d", codigo_operacion);
        }

        return;
    }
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

    memcpy(&(query->id_query),stream,sizeof(int));
    stream += sizeof(int);
    log_info(logger, "(linea 233 funcion des_query)LLego el ID: %d", query->id_query);

    memcpy(&(query->pc_query), stream,sizeof(int));
    stream += sizeof(int);

    memcpy(&(query->longitud_path),stream, sizeof(int));
    stream += sizeof(int);

    query->path_query = malloc(query->longitud_path);
    memcpy(query->path_query, stream, query->longitud_path);

    query->path_query[query->longitud_path] = '\0'; //asegurando que el ulitmo caracter sea el fin

    log_info(logger, "Se recibio el ID de la query: %d", query->id_query);
    log_info(logger, "Se recibio el PC de la query: %d", query->pc_query);
    log_info(logger, "Se recibio la longitud del path: %d", query->longitud_path);
    log_info(logger, "Se recibio el path: %s", query->path_query);

    return query; 
}

void gestionar_query(t_query *query){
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

char *linea = NULL;
size_t len = 0;
ssize_t read;

while ((read = getline(&linea, &len, archivo)) != -1) {
    if (read > 0 && linea[read - 1] == '\n') {
        linea[read - 1] = '\0';
    }
    log_info(logger, "Se leyo la linea: %s", linea);

    procesar_instruccion(query, linea);
}

// liberar el buffer que getline reservó
free(linea);
linea = NULL;
}

void procesar_instruccion(t_query *query, char *linea){
    //estructurar la linea en una t_instruccion
    t_instruccion* instruccion = generar_instruccion(linea);

    log_info(logger, "## Query %d: FETCH - Program Counter: %d - %s", query->id_query, query->pc_query, instruccion->tipo);

    //Desde aca
    tipo_instruccion tipoInstruccion = convert_a_enum_tipo_instruccion(instruccion->tipo);
    switch (tipoInstruccion){
    case CREATE:
        char *parametro = strdup(instruccion->valor1);

        char *archivo_a_crear = strtok(parametro, ":");
        char *tag = strtok(NULL, ":");

        log_info(logger, "Se recibio la instruccion: CREATE, el archivo: %s, y tag: %s", archivo_a_crear, tag);

        int len_archivo_a_crear = strlen(archivo_a_crear);

        t_paquete* paquete_con_file_a_enviar = crear_paquete(CREAR_FILE);

        agregar_a_paquete(paquete_con_file_a_enviar,&len_archivo_a_crear,sizeof(int));
        agregar_a_paquete(paquete_con_file_a_enviar,archivo_a_crear,len_archivo_a_crear);

        int tag_len = strlen(tag) + 1;
        agregar_a_paquete(paquete_con_file_a_enviar, &tag_len, sizeof(int));  // tamaño
        agregar_a_paquete(paquete_con_file_a_enviar, tag, tag_len);  // contenido

        enviar_paquete(paquete_con_file_a_enviar,conexion_storage);

        log_info(logger,"Se envia el archivo %s a storage para crearlo",archivo_a_crear);

        eliminar_paquete(paquete_con_file_a_enviar);

        break;
    
    default:
        break;
    }

    //HAsta aca va a ser una neuva funcion q sea executa donde ejecute una a una.

     destruir_instruccion(instruccion);
}

t_instruccion* generar_instruccion(char* linea){
    t_instruccion *instruccion = malloc(sizeof(t_instruccion));
    if (!instruccion) {
        log_error(logger, "Error al reservar memoria para instruccion");
        return NULL; // no free(linea) aquí
    }

    instruccion->tipo = NULL;
    instruccion->valor1 = NULL;
    instruccion->valor2 = NULL;
    instruccion->valor3 = NULL;

    char** partes = descomponer_cadena_instruccion(linea, " ");
    if (partes == NULL) {
        free(instruccion);
        return NULL; // no free(linea) aquí
    }

    // Asigno las partes al struct de instrucción (las strings ya vienen con strdup)
    if (partes[0] != NULL) {
        instruccion->tipo = partes[0];
        if (partes[1] != NULL) {
            instruccion->valor1 = partes[1];
            if (partes[2] != NULL) {
                instruccion->valor2 = partes[2];
                if(partes[3] != NULL){
                    instruccion->valor3 = partes[3];
                }
            }
        }
    }

    log_info(logger, "[CPU] Instrucción deserializada: Tipo: %s, Valor1: %s, Valor2: %s, Valor3: %s", 
             instruccion->tipo ? instruccion->tipo : "NULL", 
             instruccion->valor1 ? instruccion->valor1 : "NULL", 
             instruccion->valor2 ? instruccion->valor2 : "NULL",
             instruccion->valor3 ? instruccion->valor3 : "NULL");

    // liberar SOLO el array de punteros; no liberar las cadenas porque ahora forman parte de instruccion
    free(partes);

    // NO liberar 'linea' aquí, la gestora (getline loop) se encargará
    log_info(logger, "Instrucción deserializada correctamente");

    return instruccion;
}


tipo_instruccion convert_a_enum_tipo_instruccion(char *cadena_tipo){

    if (strcmp(cadena_tipo, "CREATE") == 0) return CREATE;
    if (strcmp(cadena_tipo, "TRUNCATE") == 0) return TRUNCATE;
    if (strcmp(cadena_tipo, "WRITE") == 0) return WRITE;
    if (strcmp(cadena_tipo, "READ") == 0) return READ;
    if (strcmp(cadena_tipo, "TAG") == 0) return TAG;
    if (strcmp(cadena_tipo, "COMMIT") == 0) return COMMIT;
    if (strcmp(cadena_tipo, "FLUSH") == 0) return FLUSH;
    if (strcmp(cadena_tipo, "DELETE") == 0) return DELETE;
    if (strcmp(cadena_tipo, "END") == 0) return END;

    log_error(logger, "Instruccion no reconocida a la hora de convertir a enum.");

    return ERROR_AL_CASTEAR_A_ENUM;
}

char** descomponer_cadena_instruccion(char *cadena, char *delimitador) {
    // Crear una copia de la cadena para no modificar la original
    char *copia_cadena = strdup(cadena);

    // Hago una segunda copia para recorrerla y contar los tokens
    char *temp = strdup(cadena);
    int cantidad_tokens = 0;
    char *token_temp = strtok(temp, delimitador);
    while (token_temp != NULL) {
        cantidad_tokens++;
        token_temp = strtok(NULL, delimitador);
    }
    free(temp);

    // Si no hay tokens, retornar NULL
    if (cantidad_tokens == 0) {
        free(copia_cadena);
        return NULL;
    }

    // Reservar memoria para el array de strings
    char **instruccion_array = malloc((cantidad_tokens + 1) * sizeof(char*));

    // Segunda pasada para obtener los tokens y duplicarlos
    int i = 0;
    char *token = strtok(copia_cadena, delimitador);
    while (token != NULL) {
        instruccion_array[i] = strdup(token);
        i++;
        token = strtok(NULL, delimitador);
    }
    // Termino con NULL para no tener errores al momento de recorrer el array
    instruccion_array[i] = NULL;
    free(copia_cadena);

    log_info(logger, "[CPU] Cadena de instrucción descompuesta en %d partes", cantidad_tokens);
    return instruccion_array;
}

void destruir_instruccion(t_instruccion* instr) {
    if (!instr) return;
    if (instr->tipo) free(instr->tipo);
    if (instr->valor1) free(instr->valor1);
    if (instr->valor2) free(instr->valor2);
    if (instr->valor3) free(instr->valor3);
    free(instr);
}
