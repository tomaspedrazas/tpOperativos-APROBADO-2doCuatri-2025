#include <instrucciones.h>

void procesar_instruccion(t_query *query, char *linea){
    //estructura la linea en una t_instruccion
    t_instruccion* instruccion = generar_instruccion(linea);

    log_info(logger, "## Query %d: FETCH - Program Counter: %d - %s", query->id_query, query->pc_query, instruccion->tipo);

    tipo_instruccion tipoInstruccion = convert_a_enum_tipo_instruccion(instruccion->tipo);
    switch (tipoInstruccion){
    case CREATE:{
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

        agregar_a_paquete(paquete_con_file_a_enviar, &query->id_query, sizeof(int));

        enviar_paquete(paquete_con_file_a_enviar,conexion_storage);

        log_info(logger,"Se envia el archivo %s a storage para crearlo",archivo_a_crear);

        eliminar_paquete(paquete_con_file_a_enviar);
        
        if(respuesta_storage(conexion_storage, query) == 1){
            log_info(logger, "## Query %d: - Instrucción realizada: CREATE", query->id_query);
            query->pc_query += 1;
        }

        break;
    }
    case TRUNCATE:{
        char *parametro = strdup(instruccion->valor1);

        char *archivo_a_modificar = strtok(parametro, ":");
        char *tag = strtok(NULL, ":");

        //TODO, ver si poner un if para ver si es multiplo del tamaño de bloque, pero si no lo es???
        int nuevo_tamanio = atoi(instruccion->valor2);

        log_info(logger, "Se recibio la instruccion: TRUNCATE, el archivo: %s, tag: %s, y tamaño: %d", archivo_a_modificar, tag, nuevo_tamanio);

        int len_archivo_a_modificar = strlen(archivo_a_modificar);

        t_paquete* paquete_con_file_a_enviar = crear_paquete(TRUNCATE_FILE);

        log_info(logger,"Se crea paquete con op: %d TRUNCATE FILE",paquete_con_file_a_enviar->codigo_operacion);

        agregar_a_paquete(paquete_con_file_a_enviar,&len_archivo_a_modificar,sizeof(int));
        agregar_a_paquete(paquete_con_file_a_enviar,archivo_a_modificar,len_archivo_a_modificar);

        int tag_len = strlen(tag) + 1;
        agregar_a_paquete(paquete_con_file_a_enviar, &tag_len, sizeof(int));  // tamaño
        agregar_a_paquete(paquete_con_file_a_enviar, tag, tag_len);  // contenido

        agregar_a_paquete(paquete_con_file_a_enviar, &nuevo_tamanio, sizeof(int));

        agregar_a_paquete(paquete_con_file_a_enviar, &query->id_query, sizeof(int));

        log_info(logger, "[WORKER] Envia paquete con stream. Size: %zu", paquete_con_file_a_enviar->buffer->size);

        log_info(logger, "El paquete a enviar desde contiene en orden: el largo del nombre de archivo: %d, el nombre de archivo %s, el largo del nombre de tag: %d, el nombre del tag %s, el tamanio a truncar %d desde el id_query: %d",len_archivo_a_modificar,archivo_a_modificar,tag_len,tag,nuevo_tamanio,query->id_query);

        enviar_paquete(paquete_con_file_a_enviar,conexion_storage);

        log_info(logger,"Se envia el archivo %s a storage para modificarlo.",archivo_a_modificar);

        eliminar_paquete(paquete_con_file_a_enviar);

        log_info(logger, "## Query %d: - Instrucción realizada: TRUNCATE", query->id_query);
    break;
    }
    case WRITE:{
        
        //TODO, ver el tema de paginas y memoria interna
        log_info(logger, "## Query %d: - Instrucción realizada: WRITE", query->id_query);
        break;
    }
    case READ:{
        //TODO, ver el tema de paginas y memoria interna
        log_info(logger, "## Query %d: - Instrucción realizada: READ", query->id_query);
        break;
    }
    case TAG:{
        char *parametro1 = strdup(instruccion->valor1);
        char *archivo_origen = strtok(parametro1, ":");
        char *tag_origen = strtok(NULL, ":");
        log_info(logger, "Se recibio la instruccion: TAG, el archivo origen: %s, y tag: %s", archivo_origen, tag_origen);

        int len_archivo_origen = strlen(archivo_origen);
        int len_tag_origen = strlen(tag_origen) + 1;

        char *parametro2 = strdup(instruccion->valor2);
        char *archivo_destino = strtok(parametro2, ":");
        char *tag_destino = strtok(NULL, ":");
        log_info(logger, "El archivo destino: %s, y tag destino: %s", archivo_destino , tag_destino);

        int len_archivo_destino = strlen(archivo_destino);
        int len_tag_destino = strlen(tag_destino) + 1;        

        t_paquete* paquete_con_file_a_enviar = crear_paquete(TAG_FILE);
//archivo origen
        agregar_a_paquete(paquete_con_file_a_enviar, &len_archivo_origen, sizeof(int));
        agregar_a_paquete(paquete_con_file_a_enviar, archivo_origen, len_archivo_origen);
//tag origen
        agregar_a_paquete(paquete_con_file_a_enviar, &len_tag_origen, sizeof(int)); 
        agregar_a_paquete(paquete_con_file_a_enviar, tag_origen, len_tag_origen);  
//archivo destino
        agregar_a_paquete(paquete_con_file_a_enviar, &len_archivo_destino, sizeof(int));
        agregar_a_paquete(paquete_con_file_a_enviar, archivo_destino, len_archivo_destino);
//tag destino
        agregar_a_paquete(paquete_con_file_a_enviar, &len_tag_destino, sizeof(int)); 
        agregar_a_paquete(paquete_con_file_a_enviar, tag_destino, len_tag_destino); 

        agregar_a_paquete(paquete_con_file_a_enviar, &query->id_query, sizeof(int));

        enviar_paquete(paquete_con_file_a_enviar,conexion_storage);

        log_info(logger,"Se envia el archivo %s a storage para tagear del archivo %s.",archivo_destino, archivo_origen);

        eliminar_paquete(paquete_con_file_a_enviar);

        log_info(logger, "## Query %d: - Instrucción realizada: TAG", query->id_query);

        break;
    }
    case COMMIT:{
        char *parametro = strdup(instruccion->valor1);

        char *archivo_a_commitear = strtok(parametro, ":");
        char *tag = strtok(NULL, ":");

        log_info(logger, "Se recibio la instruccion: COMMIT, el archivo: %s, y tag: %s", archivo_a_commitear, tag);

        int len_archivo_a_commitear = strlen(archivo_a_commitear);

        t_paquete* paquete_con_file_a_enviar = crear_paquete(COMMIT_FILE);

        agregar_a_paquete(paquete_con_file_a_enviar, &len_archivo_a_commitear, sizeof(int));
        agregar_a_paquete(paquete_con_file_a_enviar, archivo_a_commitear, len_archivo_a_commitear);

        int tag_len = strlen(tag) + 1;
        agregar_a_paquete(paquete_con_file_a_enviar, &tag_len, sizeof(int));  // tamaño
        agregar_a_paquete(paquete_con_file_a_enviar, tag, tag_len);  // contenido

        agregar_a_paquete(paquete_con_file_a_enviar, &query->id_query, sizeof(int));

        enviar_paquete(paquete_con_file_a_enviar,conexion_storage);

        log_info(logger,"Se envia el archivo %s a storage para commitear", archivo_a_commitear);

        eliminar_paquete(paquete_con_file_a_enviar);

        log_info(logger, "## Query %d: - Instrucción realizada: COMMIT", query->id_query);

        break;
    }
    case FLUSH:{
        //TODO, ver bien el tema de la nota del enunciado
        log_info(logger, "## Query %d: - Instrucción realizada: FLUSH", query->id_query);
        break;
    }
    case DELETE:{
        char *parametro = strdup(instruccion->valor1);

        char *archivo_a_eliminar = strtok(parametro, ":");
        char *tag = strtok(NULL, ":");

        log_info(logger, "Se recibio la instruccion: DELETE, el archivo: %s, y tag: %s", archivo_a_eliminar, tag);

        int len_archivo_a_eliminar = strlen(archivo_a_eliminar);

        t_paquete* paquete_con_file_a_enviar = crear_paquete(DELETE_FILE);

        agregar_a_paquete(paquete_con_file_a_enviar, &len_archivo_a_eliminar, sizeof(int));
        agregar_a_paquete(paquete_con_file_a_enviar, archivo_a_eliminar, len_archivo_a_eliminar);

        int tag_len = strlen(tag) + 1;
    
        agregar_a_paquete(paquete_con_file_a_enviar, &tag_len, sizeof(int));  // tamaño
        agregar_a_paquete(paquete_con_file_a_enviar, tag, tag_len);  // contenido

        agregar_a_paquete(paquete_con_file_a_enviar, &query->id_query, sizeof(int));

        enviar_paquete(paquete_con_file_a_enviar,conexion_storage);

        log_info(logger,"Se envia el archivo %s a storage para eliminar", archivo_a_eliminar);

        eliminar_paquete(paquete_con_file_a_enviar);

        log_info(logger, "## Query %d: - Instrucción realizada: DELETE", query->id_query);

        break;
    }
    case END:{
        t_paquete* paquete_end = crear_paquete(END_FILE);
        agregar_a_paquete(paquete_end, &query->id_query, sizeof(int));
        agregar_a_paquete(paquete_end, &query->pc_query, sizeof(int));
        enviar_paquete(paquete_end, conexion_master);
        eliminar_paquete(paquete_end);
        finalizo = 1;

        log_info(logger, "## Query %d: - Instrucción realizada: END", query->id_query);       

        break;
    }
    default:
        log_error(logger, "Instruccion no reconocida" );
        break;
    }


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


bool respuesta_storage(int conexion_storage, t_query *query){
    op_code cod_respuesta_storage = recibir_codigo_operacion(conexion_storage);
    log_info(logger, "Se recibio del storage como respuesta a la instruccion, el op_code: %d", cod_respuesta_storage);

    if(cod_respuesta_storage == OK_OPERACION){
        return true;
    }else{
        log_info(logger, "## Query <%d>: Desalojada por error en STORAGE", query->id_query);
        t_paquete* paquete_query_desalojada = crear_paquete(FINALIZACION_QUERY);
        agregar_a_paquete(paquete_query_desalojada, &query->id_query, sizeof(int));
        agregar_a_paquete(paquete_query_desalojada, &query->pc_query, sizeof(int));
        enviar_paquete(paquete_query_desalojada, conexion_master);
        eliminar_paquete(paquete_query_desalojada);
        finalizo = 1;
        return false;
    }
    /*switch(cod_respuesta_storage){
        case OK_OPERACION:
            return true;
            break;
        case ARCHIVO_YA_EXISTE_EN_STORAGE:
            desalojar_query(conexion_master, )

            break;
        case default:
            break; 
    }*/
}