#include <instrucciones.h>

void procesar_instruccion(t_query *query, char *linea,t_gestion_query* files_query){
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
        
            t_file_tag_gestion* ft_global = obtener_o_crear_file_tag_global(archivo_a_crear, tag);
            list_add(tabla_file_tags_global, ft_global);

            t_gestion_query* tabla_q = obtener_o_crear_tabla_query(query->id_query);
            t_file_tag_gestion* ft_query = obtener_o_crear_file_tag(tabla_q, archivo_a_crear, tag);
            list_add(tabla_q->files_en_uso, ft_query);

            log_info(logger, "## Query %d: - Instrucción realizada: CREATE", query->id_query);
            query->pc_query += 1;
        }

        free(parametro);

        break;
    }
    case TRUNCATE:{
        char *parametro = strdup(instruccion->valor1);

        char *archivo_a_modificar = strtok(parametro, ":");
        char *tag = strtok(NULL, ":");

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

        if(respuesta_storage(conexion_storage, query) == 1){
            log_info(logger, "## Query %d: - Instrucción realizada: TRUNCATE", query->id_query);
            query->pc_query += 1;
        }

        free(parametro);

    break;
    }
    case WRITE:{

        char *parametro1 = strdup(instruccion->valor1);
        char *archivo_a_escribir = strtok(parametro1, ":");
        char *tag_a_escribir = strtok(NULL, ":");

        char *direccion_base = string_duplicate(instruccion->valor2);
        
        char *valor_a_escribir = string_duplicate(instruccion->valor3);

        log_info(logger,"Se recibio la instruccion WRITE relacionada al FILE:TAG %s:%s,escribiendo en la direccion base %s el valor %s",archivo_a_escribir,tag_a_escribir,direccion_base,valor_a_escribir);
        
        t_gestion_query* tabla_q = obtener_o_crear_tabla_query(query->id_query);
        t_file_tag_gestion* ft = obtener_o_crear_file_tag(tabla_q, archivo_a_escribir, tag_a_escribir);

        int base = atoi(direccion_base);
        char* buffer = string_duplicate(valor_a_escribir);
        int bytes_a_escribir = string_length(buffer);


        int pagina_inicial = base / tam_pagina; //pagina sobre la que se arranca a buscar
        int offset_inicial = base % tam_pagina; //offset de la direccion enviada
        int pagina_final = (base + bytes_a_escribir - 1) / tam_pagina;

        log_info(logger,"La pagina inicial es %d,la pagina final a buscar es %d y el offset es %d",pagina_inicial,pagina_final,offset_inicial);

        int escrito = 0;

    for(int num_pag = pagina_inicial; num_pag <= pagina_final; num_pag++) 
    {

        // 1) Garantiza que la página exista y esté cargada
        t_pagina* pag = obtener_o_crear_pagina_global(ft, num_pag,query,conexion_storage,archivo_a_escribir,tag_a_escribir);

        if (pag == NULL)
        {
            
                op_code cod_respuesta_storage = ERROR_EN_WRITE;
                log_info(logger, "## Query <%d>: Desalojada por error en STORAGE", query->id_query);
                t_paquete* paquete_query_desalojada = crear_paquete(FINALIZACION_QUERY_ERROR);
                agregar_a_paquete(paquete_query_desalojada, &query->id_query, sizeof(int));
                agregar_a_paquete(paquete_query_desalojada, &query->pc_query, sizeof(int));
                agregar_a_paquete(paquete_query_desalojada, &cod_respuesta_storage, sizeof(op_code));
                enviar_paquete(paquete_query_desalojada, conexion_master);
                eliminar_paquete(paquete_query_desalojada);
                finalizo = 1;
                break;

        }
        

        int offset = (num_pag == pagina_inicial) ? offset_inicial : 0;
        int espacio_disp = tam_pagina - offset;

        int escribir_ahora = (bytes_a_escribir - escrito < espacio_disp)
                           ? (bytes_a_escribir - escrito)
                           : espacio_disp;

        // 2) Dirección física real del frame
        void* direccion_fisica = frame_address(pag->frame_asignado);

        // 3) Escritura real en memoria interna
        memcpy((char*)direccion_fisica + offset,buffer + escrito,escribir_ahora);

        // --- NUEVO: completar con ceros si quedó espacio libre en esta página ---
        int bytes_restantes_pagina = tam_pagina - (offset + escribir_ahora);

        if (bytes_restantes_pagina > 0 && num_pag == pagina_final) 
        {
        // Solo completamos ceros en la última página escrita
            //memset((char*)direccion_fisica + offset + escribir_ahora,0,bytes_restantes_pagina);
        }

        // 4) Marcar página modificada (dirty)
        tabla_frames[pag->frame_asignado].bit_modificado = true;
        tabla_frames[pag->frame_asignado].bit_uso = true;
        pag->bit_presencia = true;

        if(strcmp(algoritmo_reemplazo, "LRU") == 0) 
        {

        tabla_frames[pag->frame_asignado].timestamp_lru = get_timestamp_ms();

        }

        // 5) Avanzar el contador de bytes escritos
        escrito += escribir_ahora;


        }

        log_info(logger, "## Query %d: - Instrucción realizada: WRITE", query->id_query);

        query->pc_query += 1;

        free(parametro1);
        free(direccion_base);
        free(valor_a_escribir);
        free(buffer);

        break;
    }
    case READ:{
        
        char *parametro1 = string_duplicate(instruccion->valor1);

        char** file_tag = string_split(parametro1,":");

        char *tag_a_escribir = string_array_pop(file_tag);

        char *archivo_a_escribir = string_array_pop(file_tag);

        char *direccion_base = string_duplicate(instruccion->valor2);
        char *cantidad = string_duplicate(instruccion->valor3);

        log_info(logger,"Se recibio la instruccion READ relacionada al FILE:TAG %s:%s,leyendo desde la direccion base %s la cantidad de bytes %s",archivo_a_escribir,tag_a_escribir,direccion_base,cantidad);

        t_gestion_query* tabla_q = obtener_o_crear_tabla_query(query->id_query);
        t_file_tag_gestion* ft = obtener_o_crear_file_tag(tabla_q, archivo_a_escribir, tag_a_escribir);

        int base = atoi(direccion_base);
        int bytes_a_leer = atoi(cantidad);

        int pagina_inicial = base / tam_pagina; //pagina sobre la que se arranca a buscar
        int offset_inicial = base % tam_pagina; //offset de la direccion enviada
        int pagina_final = (base + bytes_a_leer - 1) / tam_pagina;

        log_info(logger,"La pagina inicial es %d,la pagina final a buscar es %d y el offset es %d",pagina_inicial,pagina_final,offset_inicial);

        int leido = 0;
        void* direccion_fisica_inicial;

        char* buffer = malloc(bytes_a_leer + 1); //+1 para el \0 al final
        buffer[bytes_a_leer] = '\0'; //null termination
        for(int num_pag = pagina_inicial; num_pag <= pagina_final; num_pag++) {

            // 1) Garantiza que la página exista y esté cargada
            t_pagina* pag = obtener_o_crear_pagina_global(ft, num_pag,query,conexion_storage, archivo_a_escribir,tag_a_escribir);

            if (pag == NULL)
            {
                pthread_cancel(hilo_desalojo);
                pthread_join(hilo_desalojo, NULL);
                op_code cod_respuesta_storage = ERROR_EN_READ;
                log_info(logger, "## Query <%d>: Desalojada por error en STORAGE", query->id_query);
                t_paquete* paquete_query_desalojada = crear_paquete(FINALIZACION_QUERY_ERROR);
                agregar_a_paquete(paquete_query_desalojada, &query->id_query, sizeof(int));
                agregar_a_paquete(paquete_query_desalojada, &query->pc_query, sizeof(int));
                agregar_a_paquete(paquete_query_desalojada, &cod_respuesta_storage, sizeof(op_code));
                enviar_paquete(paquete_query_desalojada, conexion_master);
                eliminar_paquete(paquete_query_desalojada);
                finalizo = 1;
                break;
            }
            

            int offset = (num_pag == pagina_inicial) ? offset_inicial : 0;
            int espacio_disp = tam_pagina - offset;

            int leer_ahora = (bytes_a_leer - leido < espacio_disp)
                               ? (bytes_a_leer - leido)
                               : espacio_disp;

            // 2) Dirección física real del frame donde leer
            void* direccion_fisica = frame_address(pag->frame_asignado);
            
            if(num_pag == pagina_inicial){//lo hago para copiarme la primer direccion fisica y poder hacer el log obligatorio
                direccion_fisica_inicial = frame_address(pag->frame_asignado);
            }

            // 3) Lectura real en memoria interna
            memcpy(buffer + leido,
                   (char*)direccion_fisica + offset,
                   leer_ahora);

            tabla_frames[pag->frame_asignado].bit_uso = true;

            if(strcmp(algoritmo_reemplazo, "LRU") == 0) {
                tabla_frames[pag->frame_asignado].timestamp_lru = get_timestamp_ms();
            }


            leido += leer_ahora;
        }

        if (finalizo != 1)
        {
            /* code */

        log_info(logger, "Query %d: Acción: LEER - Dirección Física: %p - Valor: %s", query->id_query, direccion_fisica_inicial, buffer);
        
        log_info(logger, "## Query %d: - Instrucción realizada: READ", query->id_query);

        log_trace(logger, "Reenviando lectura a Master: bytes_a_leer=%d, buffer='%s'", bytes_a_leer, buffer);

        enviar_resultado_read_a_master(query, buffer, bytes_a_leer, parametro1);

        query->pc_query += 1;

        free(buffer);
        free(parametro1);
        free(direccion_base);
        free(cantidad);
        free(tag_a_escribir);
        free(archivo_a_escribir);
        string_array_destroy(file_tag);

      }

      else
      {
        free(buffer);
        free(parametro1);
        free(direccion_base);
        free(cantidad);
        free(tag_a_escribir);
        free(archivo_a_escribir);
        string_array_destroy(file_tag);

      }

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

        if(respuesta_storage(conexion_storage, query) == 1){
            log_info(logger, "## Query %d: - Instrucción realizada: TAG", query->id_query);
            query->pc_query += 1;
        }

        free(parametro1);
        free(parametro2);

        break;
    }
    case COMMIT:{
        char *parametro = strdup(instruccion->valor1);

        char *archivo_a_commitear = strtok(parametro, ":");
        char *tag = strtok(NULL, ":");

        log_info(logger, "Se recibio la instruccion: COMMIT, el archivo: %s, y tag: %s", archivo_a_commitear, tag);

        realizar_flush(query, archivo_a_commitear, tag);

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

        if(respuesta_storage(conexion_storage, query) == 1){
             log_info(logger, "## Query %d: - Instrucción realizada: COMMIT", query->id_query);
            query->pc_query += 1;
        }

        free(parametro);

        break;
    }
    case FLUSH:{
        
        char* parametro1 = string_duplicate(instruccion->valor1);

        char** file_tag = string_split(parametro1,":");

        char* nombre_tag = string_array_pop(file_tag);

        char* nombre_file = string_array_pop(file_tag);

        log_info(logger, "## FLUSH solicitado para FILE:TAG %s:%s", nombre_file, nombre_tag);

        realizar_flush(query, nombre_file, nombre_tag);

        if (finalizo == false){
            query->pc_query += 1;
            log_info(logger, "## Query %d: - Instrucción realizada: FLUSH", query->id_query);
        }
        
        string_array_destroy(file_tag);
        free(parametro1);
        free(nombre_tag);
        free(nombre_file);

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

        if(respuesta_storage(conexion_storage, query) == 1)
        {
            log_info(logger, "## Query %d: - Instrucción realizada: DELETE", query->id_query);
            query->pc_query += 1;
        }

        free(parametro);

        break;
    }
    case END:{
        
        pthread_cancel(hilo_desalojo);
        pthread_join(hilo_desalojo, NULL);
        t_paquete* paquete_end = crear_paquete(FINALIZACION_QUERY_OK);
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
        pthread_cancel(hilo_desalojo);
        pthread_join(hilo_desalojo, NULL);
        log_info(logger, "## Query <%d>: Desalojada por error en STORAGE", query->id_query);
        t_paquete* paquete_query_desalojada = crear_paquete(FINALIZACION_QUERY_ERROR);
        agregar_a_paquete(paquete_query_desalojada, &query->id_query, sizeof(int));
        agregar_a_paquete(paquete_query_desalojada, &query->pc_query, sizeof(int));
        agregar_a_paquete(paquete_query_desalojada, &cod_respuesta_storage, sizeof(op_code));
        enviar_paquete(paquete_query_desalojada, conexion_master);
        eliminar_paquete(paquete_query_desalojada);
        finalizo = 1;
        return false;
    }
}

bool enviar_write_a_storage(char* file,char* tag,int nro_pagina,void* buffer,int tam_pagina,t_query* query,int conexion_storage) {

    t_paquete* paquete_con_write_a_enviar = crear_paquete(WRITE_FILE);

    // --- FILE ---
    int len_file = string_length(file) + 1;
    agregar_a_paquete(paquete_con_write_a_enviar, &len_file, sizeof(int));
    agregar_a_paquete(paquete_con_write_a_enviar, file, len_file);

    // --- TAG ---
    int len_tag = string_length(tag) + 1;
    agregar_a_paquete(paquete_con_write_a_enviar, &len_tag, sizeof(int));
    agregar_a_paquete(paquete_con_write_a_enviar, tag, len_tag);

    // --- Número de página ---
    agregar_a_paquete(paquete_con_write_a_enviar, &nro_pagina, sizeof(int));

    // --- CONTENIDO DEL BLOQUE ---
    //
    //  FIX IMPORTANTE:
    //  El enunciado EXIGE que SIEMPRE se envíe un bloque COMPLETO (tam_pagina bytes)
    //  aunque el valor escrito ocupe menos espacio.
    //  Esto es lo que permite que Storage aplique correctamente su lógica de COW.
    //
    int len_contenido = tam_pagina;
    agregar_a_paquete(paquete_con_write_a_enviar, &len_contenido, sizeof(int));
    agregar_a_paquete(paquete_con_write_a_enviar, buffer, tam_pagina);

    log_info(logger,"El contenido que se manda a STORAGE para escribir es %s:",(char*) buffer);

    log_info(logger, 
        "[WORKER] WRITE → Enviando a STORAGE página %d de FILE:TAG %s:%s (tam=%d bytes)",
        nro_pagina, file, tag, tam_pagina
    );

    // --- ID_QUERY ---
    agregar_a_paquete(paquete_con_write_a_enviar, &query->id_query, sizeof(int));

    // Enviar
    enviar_paquete(paquete_con_write_a_enviar, conexion_storage);
    eliminar_paquete(paquete_con_write_a_enviar);

    // Respuesta del Storage
    if (respuesta_storage(conexion_storage, query)) {
        log_info(logger,
            "WRITE OK → Storage confirmó escritura de la página %d (%s:%s)",
            nro_pagina, file, tag
        );
        return true;
    }

    return false;
}

int enviar_read_a_storage(char* file,char* tag,int nro_pagina,void* destino,t_query* query,int conexion_storage,int tamanio_pagina){

    t_paquete* paquete_con_read_a_enviar = crear_paquete(READ_FILE);

    //Agregar nombre FILE a paquete

    int len_file = string_length(file);

    agregar_a_paquete(paquete_con_read_a_enviar,&len_file,sizeof(int));
    agregar_a_paquete(paquete_con_read_a_enviar,file,len_file);

    //Agregar nombre TAG a paquete

    int len_tag = string_length(tag);

    agregar_a_paquete(paquete_con_read_a_enviar,&len_tag,sizeof(int));

    log_info(logger,"El nombre del tag que se envia para READ es %s",tag);

    agregar_a_paquete(paquete_con_read_a_enviar,tag,len_tag);

    //Agregar nro pagina- bloque logico a buscar en STORAGE en paquete 

    agregar_a_paquete(paquete_con_read_a_enviar,&nro_pagina,sizeof(int));

    //Agregar id query en paquete

    agregar_a_paquete(paquete_con_read_a_enviar,&query->id_query,sizeof(int));

    enviar_paquete(paquete_con_read_a_enviar,conexion_storage);
    eliminar_paquete(paquete_con_read_a_enviar);

    //Recibir datos desde STORAGE 

    op_code codigo_a_recibir_desde_storage = recibir_codigo_operacion(conexion_storage);

    if(codigo_a_recibir_desde_storage == READ_COMPLETADO_BLOQUE_ESCRITO)
    {

        bool respuesta_storage = recibir_contenido_pagina_desde_storage(&destino,conexion_storage,tamanio_pagina,nro_pagina);

        if (respuesta_storage == false)
        {
            return 0;
        }
        
        else {

         return 1;

        }

    }

    if (codigo_a_recibir_desde_storage == READ_COMPLETADO_BLOQUE_NO_ESCRITO)
    {

        bool respuesta_storage = recibir_contenido_pagina_desde_storage(&destino,conexion_storage,tamanio_pagina,nro_pagina);

        if (respuesta_storage == false)
        {
            return 0;
        }
        
        else {

         return 2;

        }

    }

    else
    {
        return 0;


    }
    
    
    
        
    

}

bool recibir_contenido_pagina_desde_storage(void** contenido, int conexion_storage, int tamanio_pagina, int numero_pagina)
{
    t_paquete* paquete = malloc(sizeof(t_paquete));
    
    if (!paquete) {
        log_error(logger, "Fallo al reservar memoria para paquete.");
        return false;
    }

    
    // paquete->codigo_operacion = READ_COMPLETADO;

    paquete->buffer = malloc(sizeof(t_buffer));
    if (!paquete->buffer) {
        log_error(logger, "Fallo al reservar memoria para buffer.");
        free(paquete);
        return false;
    }

    size_t size_tmp = 0;
    int size_recv = recv(conexion_storage, &size_tmp, sizeof(size_t), MSG_WAITALL);
    paquete->buffer->size = size_tmp;

    if (size_recv <= 0) {
        log_error(logger, "[WORKER] Error al recibir tamaño del buffer");
        free(paquete->buffer);
        free(paquete);
        return false;
    }

    log_info(logger, "[WORKER] Reservando memoria para stream. Size: %zu", paquete->buffer->size);

    paquete->buffer->stream = malloc(paquete->buffer->size);
    if (!paquete->buffer->stream) {
        log_error(logger, "[WORKER] Falla al reservar memoria para stream. Size: %zu", paquete->buffer->size);
        free(paquete->buffer);
        free(paquete);
        return false;
    }

    int bytes_stream = recv(conexion_storage, paquete->buffer->stream, paquete->buffer->size, MSG_WAITALL);
    if (bytes_stream <= 0) {
        log_error(logger, "[WORKER] Falló al recibir stream desde STORAGE. Bytes: %d | errno: %s",
                 bytes_stream, strerror(errno));
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return false;
    }

    if (bytes_stream != tamanio_pagina) {
        log_warning(logger, "[WORKER] Storage devolvió %d bytes, se esperaban %d",
                    bytes_stream, tamanio_pagina);
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return false;
    }

    // *** FIX IMPORTANTE ***
    // Copiamos exactamente lo que Storage mandó → puede incluir '0', letras o cualquier byte
    memcpy(*contenido, paquete->buffer->stream, tamanio_pagina);

    log_info(logger,
        "[WORKER] Página %d leída correctamente (%d bytes). Guardada en memoria interna.",
        numero_pagina, bytes_stream);

    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    return true;
}
    
    /*

    log_info(logger,"Recibe los bytes del buffer del paquete al recibir TRUNCATE");

    void* stream = paquete->buffer->stream;
    int offset = 0;

    memcpy(*contenido, stream + offset,tamanio_pagina);

    log_info(logger,"Se recibieron los datos desde STORAGE con el contenido del bloque logico asociado a la pagina");

    */


void realizar_flush(t_query *query, char* nombre_file,char* nombre_tag){
    
    // 1) Buscar la estructura del File:Tag dentro de la query
    t_gestion_query* tabla_q = obtener_o_crear_tabla_query(query->id_query);
    t_file_tag_gestion* ft = obtener_o_crear_file_tag(tabla_q, nombre_file, nombre_tag);

    // 2) Iterar todas las páginas lógicas del File:Tag
    for (int i = 0; i < list_size(ft->paginas); i++) {

        t_pagina* pag = list_get(ft->paginas, i);

        // Si no está cargada en memoria, no hay nada para flushear
        if (!pag->bit_presencia || pag->frame_asignado < 0)
            continue;

        t_frame* frame = &tabla_frames[pag->frame_asignado];

        // Si no está modificada, no debemos enviarla
        if (!frame->bit_modificado)
            continue;

        log_info(logger,
            "FLUSH: Página lógica %d modificada → enviando a Storage",
            pag->numero_pagina);

        // 3) Obtener datos crudos de la memoria interna
        void* direccion_fisica = frame_address(pag->frame_asignado);

        // 4) Crear paquete de solicitud de escritura al Storage
        t_paquete* paquete = crear_paquete(WRITE_FILE);

        int len_file = strlen(nombre_file) + 1;
        int len_tag = strlen(nombre_tag) + 1;

        agregar_a_paquete(paquete, &len_file, sizeof(int));
        agregar_a_paquete(paquete, nombre_file, len_file);

        agregar_a_paquete(paquete, &len_tag, sizeof(int));
        agregar_a_paquete(paquete, nombre_tag, len_tag);

        agregar_a_paquete(paquete, &(pag->numero_pagina), sizeof(int));

        log_info(logger,"El numero de pagina agregado al paquete de WRITE para mandar a STORAGE es %d y el tamanio del dato en el paquete es %zu",pag->numero_pagina,sizeof(int));

        agregar_a_paquete(paquete, &tam_pagina, sizeof(int));

        // Contenido del bloque lógico completo

        



        agregar_a_paquete(paquete, direccion_fisica, tam_pagina);

        

        log_info(logger,"Se envia a escribir a STORAGE el valor %s",(char*) direccion_fisica);

        agregar_a_paquete(paquete,&query->id_query,sizeof(int));

        enviar_paquete(paquete, conexion_storage);
        eliminar_paquete(paquete);

        if(respuesta_storage(conexion_storage, query) == 1){
            log_info(logger,"FLUSH OK: Storage confirmó escritura de la página %d",pag->numero_pagina);
        }else{
            finalizo = true;
        }

         // 6) Una vez persistida, marco la página como no modificada
        frame->bit_modificado = false;
    }
    // log_info(logger, "Se realizó una actualización de la memoria interna al Storage");

}
