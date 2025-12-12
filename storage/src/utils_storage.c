#include <utils_storage.h>

int servidor_storage;
int cantidad_workers;

void conexiones_storage(){

    servidor_storage = iniciar_servidor(puerto_escucha_storage);

    pthread_t hilo_storage;

    pthread_create(&hilo_storage,NULL,aceptar_conexiones_storage,0);

    pthread_join(hilo_storage,NULL);

}    

void* aceptar_conexiones_storage(void* arg){

     op_code cod_operacion= 0;

    while(1) {
        int socket_cliente = esperar_cliente(servidor_storage,"cliente");
            
        cod_operacion = recibir_codigo_operacion(socket_cliente);
        
        switch (cod_operacion) {
    case WORKER_STORAGE_HANDSHAKE: {
        recibir_paquete_vacio(socket_cliente);
        enviar_ok(WORKER_STORAGE_HANDSHAKE, socket_cliente);

        int id = recibir_identificador(socket_cliente);
        if (id < 0) {
            log_warning(logger, "Handshake incompleto: no se recibió identificador. Cierro socket %d", socket_cliente);
            cerrar_socket(socket_cliente);
            break;
        }

        // crear struct worker y agregar a la lista
        t_worker* w = malloc(sizeof(t_worker));
        if (!w) { 
            log_error(logger, "malloc falló para t_worker"); 
            cerrar_socket(socket_cliente); 
            break; 
        }

        w->id = id;
        w->socket = socket_cliente;

        agregar_worker_a_lista(w);
        aumentar_contador_worker(&cantidad_workers);

        log_info(logger,"##Se conecta el Worker %d - Cantidad de Workers: %d", w->id, cantidad_workers);

        enviar_tamanio_bloque(socket_cliente);

        pthread_t hilo_gestion_worker;
        pthread_create(&hilo_gestion_worker, NULL, manejar_worker, w);
        pthread_detach(hilo_gestion_worker);
        break;
    }

    default:
        log_warning(logger, "Operacion %d no implementada en aceptar_conexiones_storage", cod_operacion);
        break;
}

    }

}

int recibir_identificador(int socket_cliente)
{
    uint32_t identificador;
    op_code cod_op = recibir_codigo_operacion(socket_cliente);
    if (cod_op != WORKER_ENVIAR_IDENTIFICADOR)
    {
        log_warning(logger, "No se recibió WORKER_ENVIAR_IDENTIFICADOR, se recibió op_code %d", cod_op);
        close(socket_cliente);
        return -1;
    }

    // Recibir el tamaño del buffer
    size_t buffer_size;
    recv(socket_cliente, &buffer_size, sizeof(size_t), MSG_WAITALL);

    // Recibir el identificador
    recv(socket_cliente, &identificador, sizeof(uint32_t), MSG_WAITALL);
    log_trace(logger, "Se recibió el identificador %d del Worker", identificador);
    return identificador;
}

void enviar_tamanio_bloque(int socket_cliente){

t_paquete* paquete_con_tamaño_bloque = crear_paquete(TAMANIO_BLOQUE);

    if (!paquete_con_tamaño_bloque){
        log_error(logger, "Fallo al reservar memoria para paquete.");
        exit(EXIT_FAILURE);
    }

    agregar_a_paquete(paquete_con_tamaño_bloque,&block_size,(int) sizeof(block_size));

    enviar_paquete(paquete_con_tamaño_bloque,socket_cliente);

    log_trace(logger, "Se envia paquete con tamanio del bloque a Worker. El tamanio enviado es: %d", block_size);

    eliminar_paquete(paquete_con_tamaño_bloque);

}


void* manejar_worker(void *arg) {
    t_worker* worker = (t_worker*) arg;
    int socket_worker = worker->socket;
    int id_local = worker->id;

    log_trace(logger,"Manejamos la conexion del worker %d en socket %d\n", id_local, socket_worker);

    while (1) {
        op_code cod_operacion = recibir_codigo_operacion(socket_worker);

        // tratar recv=0 o error como desconexión
        if (cod_operacion == 0) {
            // removemos por socket y obtenemos el struct (si existe)
            t_worker* removed = eliminar_worker_de_lista(socket_worker);
            if (removed) {
                decrementar_contador_worker(&cantidad_workers);
                log_info(logger,"#Se desconecta el Worker %d - Cantidad de Workers: %d", removed->id, cantidad_workers);
                free(removed); // liberar memoria del t_worker
            } else {
                // Si no lo encontró, igual cerramos e informamos
                log_warning(logger, "Desconexión: no se encontró worker para socket %d", socket_worker);
                // Si el worker fue pasado por arg y no estaba en la lista, liberarlo:
                free(worker);
            }
            break;
        }

        switch(cod_operacion){

            int query_id;

         case CREAR_FILE:

            usleep(retardo_operacion_entero * 1000);

            log_info(logger,"Se recibe el codigo de operacion %d desde el worker %d",cod_operacion,id_local);

            t_archivo* archivo_a_crear = malloc(sizeof(t_archivo));

            archivo_a_crear = recibir_file_a_crear(socket_worker,&query_id);

            int operacion =  crear_file_en_directorio(archivo_a_crear,ruta_archivo_files,retardo_operacion_entero,query_id);

                switch(operacion){

                     op_code resultado_sobre_crear_archivo;

                    case 3:

                        resultado_sobre_crear_archivo = ARCHIVO_YA_EXISTE_EN_STORAGE;

                        send(socket_worker,&resultado_sobre_crear_archivo,sizeof(op_code),MSG_WAITALL);

                        break;

                    case 5:

                        resultado_sobre_crear_archivo = TAG_YA_EXISTE_EN_ARCHIVO;

                        send(socket_worker,&resultado_sobre_crear_archivo,sizeof(op_code),MSG_WAITALL);

                        break;

                    case 6:

                        resultado_sobre_crear_archivo = OK_OPERACION;

                        send(socket_worker,&resultado_sobre_crear_archivo,sizeof(op_code),MSG_WAITALL);

                        break;


                    default:

                        break;
                }

                free(archivo_a_crear);
            break;

         case TRUNCATE_FILE:

            usleep(retardo_operacion_entero * 1000);

            log_info(logger,"Se recibe el codigo de operacion %d desde el worker %d",cod_operacion,id_local);

            int tamanio_recibido;

            char* nombre_file_a_truncar;

            char* nombre_tag_a_truncar;

            recibir_operacion_truncado(&tamanio_recibido,&nombre_file_a_truncar,&nombre_tag_a_truncar,socket_worker,&query_id);

            //concatena nombre_file_a_truncar_con_directorio_files

            log_info(logger,"Pasa luego de la recibir el comando de truncado y deserializar las variables");
            log_info(logger,"Se recibio desde la query: %d el tamanio a truncar: %d, el nombre file a buscar: %s, el nombre tag a buscar: %s",query_id,tamanio_recibido,nombre_file_a_truncar,nombre_tag_a_truncar);

            


           
            int operacion_truncado = truncar_archivo(tamanio_recibido,nombre_file_a_truncar,nombre_tag_a_truncar,block_size,punto_montaje,cantidad_bloques,query_id,ruta_archivo_files);
            


                switch (operacion_truncado)
                {
                    op_code resultado_operacion_truncado;


                case 2:

                    resultado_operacion_truncado = ARCHIVO_NO_EXISTENTE;
                    
                    send(socket_worker,&resultado_operacion_truncado,sizeof(op_code),0);

                    break;

                case 3:

                    resultado_operacion_truncado = TAG_NO_EXISTENTE;

                    send(socket_worker,&resultado_operacion_truncado,sizeof(op_code),0);

                    break;

                case 5:

                    resultado_operacion_truncado = FILE_TAG_EN_ESTADO_COMMITED_NO_PUEDE_MODIFICARSE;

                    send(socket_worker,&resultado_operacion_truncado,sizeof(op_code),0);

                    break;

                case 15:

                    resultado_operacion_truncado = OK_OPERACION;

                    send(socket_worker,&resultado_operacion_truncado,sizeof(op_code),0);

                    break;

                case 18:

                    resultado_operacion_truncado = OK_OPERACION;

                    send(socket_worker,&resultado_operacion_truncado,sizeof(op_code),0);

                    break;

                default:

                    break;
                }

              free(nombre_file_a_truncar);

              free(nombre_tag_a_truncar);


             break;

            case TAG_FILE:

                usleep(retardo_operacion_entero * 1000);

                log_info(logger,"Se recibe el codigo de operacion %d desde el worker %d",cod_operacion,id_local);


                char* nombre_file_origen;
                char* nombre_tag_origen;

                char* nombre_file_destino;
                char* nombre_tag_destino;

                recibir_operacion_tag(&nombre_file_origen,&nombre_tag_origen,&nombre_file_destino,&nombre_tag_destino,&query_id,socket_worker);

                log_info(logger,"Se recibio de la query %d, la operacion TAG con el nombre FILE:TAG ORIGEN %s:%s y el FILE_TAG DESTINO %s:%s",query_id,nombre_file_origen,nombre_tag_origen,nombre_file_destino,nombre_tag_destino);

                    if(strcmp(nombre_file_origen,nombre_file_destino) != 0){

                        log_error(logger,"El nombre de los Files ORIGEN y DESTINO no coinciden");
                        break;

                    }
                

                
                int operacion_tag = taggear_archivo(nombre_file_origen,nombre_tag_origen,nombre_file_destino,nombre_tag_destino,ruta_archivo_files,query_id,ruta_archivo_bloques_fisicos);
                

                switch(operacion_tag)
                {

                    op_code resultado_operacion_tag;

                 case 2:

                    resultado_operacion_tag = ARCHIVO_NO_EXISTENTE;
                    
                    send(socket_worker,&resultado_operacion_tag,sizeof(op_code),0);

                    break;

                case 3:

                    resultado_operacion_tag = TAG_NO_EXISTENTE;

                    send(socket_worker,&resultado_operacion_tag,sizeof(op_code),0);

                    break;

                case 7:

                    resultado_operacion_tag = TAG_YA_EXISTE_EN_ARCHIVO;

                    send(socket_worker,&resultado_operacion_tag,sizeof(op_code),0);

                    break;



                case 4: 

                    resultado_operacion_tag = OK_OPERACION;

                    send(socket_worker,&resultado_operacion_tag,sizeof(op_code),0);

                    break;

                

                default:

                    break;

                }

             free(nombre_file_origen);
             free(nombre_tag_origen);
             free(nombre_file_destino);
             free(nombre_tag_destino);
                

            break;

            case WRITE_FILE:

                usleep(retardo_operacion_entero * 1000);

                log_info(logger,"Se recibe el codigo de operacion %d desde el worker %d",cod_operacion,id_local);

                char* nombre_file_a_escribir;

                char* nombre_tag_a_escribir;

                int numero_bloque_logico_a_escribir;

                int largo_contenido;

                void* contenido_a_escribir;

                recibir_operacion_write(&nombre_file_a_escribir,&nombre_tag_a_escribir,&numero_bloque_logico_a_escribir,&query_id,socket_worker,&contenido_a_escribir,&largo_contenido);

                int operacion_write = escribir_bloque_logico_archivo(nombre_file_a_escribir,nombre_tag_a_escribir,numero_bloque_logico_a_escribir,punto_montaje,cantidad_bloques,query_id,contenido_a_escribir,block_size,largo_contenido);

                switch(operacion_write)
                {

                    op_code resultado_operacion_write;

                    case 2:

                        resultado_operacion_write = ARCHIVO_NO_EXISTENTE;
                    
                        send(socket_worker,&resultado_operacion_write,sizeof(op_code),0);

                        break;

                    case 3:

                        resultado_operacion_write = TAG_NO_EXISTENTE;

                        send(socket_worker,&resultado_operacion_write,sizeof(op_code),0);

                        break;

                    case 4:

                        resultado_operacion_write = BLOQUE_LOGICO_INEXISTENTE;

                        send(socket_worker,&resultado_operacion_write,sizeof(op_code),0);

                        break;


                    case 5:

                        resultado_operacion_write = FILE_TAG_EN_ESTADO_COMMITED_NO_PUEDE_MODIFICARSE;

                        send(socket_worker,&resultado_operacion_write,sizeof(op_code),0);

                        break;

                    case 6:

                        resultado_operacion_write = SIN_BLOQUES_FISICOS_DISPONIBLES;

                        send(socket_worker,&resultado_operacion_write,sizeof(op_code),0);

                        break;

                    case 7: 

                        log_info(logger,"Chequear error al abrir bitmap.bin en ruta: %s",ruta_archivo_bitmap);

                        break;

                    case 8:

                        resultado_operacion_write = TAMANIO_BLOQUE_INSUFICIENTE;

                        send(socket_worker,&resultado_operacion_write,sizeof(op_code),0);

                        break;

                    case 10:

                        resultado_operacion_write = OK_OPERACION;

                        send(socket_worker,&resultado_operacion_write,sizeof(op_code),0);

                        break;

                    default:

                        break;


                }

                free(nombre_file_a_escribir);
                free(nombre_tag_a_escribir);
                free(contenido_a_escribir);

             break;


            case COMMIT_FILE:

                usleep(retardo_operacion_entero * 1000);

                char* nombre_file_a_commitear;

                char* nombre_tag_a_commitear;

                recibir_operacion_commit(&nombre_file_a_commitear,&nombre_tag_a_commitear,&query_id,socket_worker);

                int operacion_commit = commit_tag(nombre_file_a_commitear,nombre_tag_a_commitear,query_id,retardo_operacion_entero,punto_montaje);

                switch(operacion_commit)
                {

                    op_code resultado_operacion_commit;

                    case 2:

                        resultado_operacion_commit = ARCHIVO_NO_EXISTENTE;

                        send(socket_worker,&resultado_operacion_commit,sizeof(op_code),0);

                        break;

                    case 3:

                        resultado_operacion_commit = TAG_NO_EXISTENTE;

                        send(socket_worker,&resultado_operacion_commit,sizeof(op_code),0);

                        break;

                    case 10:

                        resultado_operacion_commit = OK_OPERACION;

                        send(socket_worker,&resultado_operacion_commit,sizeof(op_code),0);

                        break;

                    case 11:

                        resultado_operacion_commit = OK_OPERACION;

                        send(socket_worker,&resultado_operacion_commit,sizeof(op_code),0);

                        break;



                    default:

                        break;

                }

                free(nombre_file_a_commitear);
                free(nombre_tag_a_commitear);

            break;       


            case READ_FILE:

                usleep(retardo_operacion_entero * 1000);

                log_info(logger,"Se recibe el codigo de operacion %d desde el worker %d",cod_operacion,id_local);

                char* nombre_file_a_leer;

                char* nombre_tag_a_leer;

                int numero_bloque_logico;

                recibir_operacion_read(&nombre_file_a_leer,&nombre_tag_a_leer,&numero_bloque_logico,&query_id,socket_worker);

                log_info(logger,"Se recibe desde la Query: %d,con el nombre FILE:TAG %s:%s y el numero bloque logico a leer: %d",query_id,nombre_file_a_leer,nombre_tag_a_leer,numero_bloque_logico);

                
                void* contenido_a_leer = string_new();

                        
                int operacion_read = read_bloque_logico_archivo(nombre_file_a_leer,nombre_tag_a_leer,numero_bloque_logico,&contenido_a_leer,retardo_acceso_bloque_entero,query_id,ruta_archivo_files,block_size);
                

                switch(operacion_read)
                {

                    op_code resultado_operacion_read;

                    case 2:

                    resultado_operacion_read = ARCHIVO_NO_EXISTENTE;
                    
                    send(socket_worker,&resultado_operacion_read,sizeof(op_code),0);



                    break;

                    case 3:

                    resultado_operacion_read = TAG_NO_EXISTENTE;

                    send(socket_worker,&resultado_operacion_read,sizeof(op_code),0);

                    break;

                    case 5:

                    resultado_operacion_read = LECTURA_POR_FUERA_FILE_TAG;

                    send(socket_worker,&resultado_operacion_read,sizeof(op_code),0);

                    break;

                    case 16:

                    t_paquete* paquete_read = crear_paquete(READ_COMPLETADO_BLOQUE_ESCRITO);

                    log_info(logger,"Se arma el paquete con el read: READ_COMPLETADO_BLOQUE_ESCRITO para enviar de vuelta a WORKER");

                    agregar_a_paquete(paquete_read,contenido_a_leer,block_size);

                    enviar_paquete(paquete_read,socket_worker);

                    log_info(logger,"Se MANDA  el paquete con el read: READ_COMPLETADO_BLOQUE_ESCRITO para enviar de vuelta a WORKER");

                    eliminar_paquete(paquete_read);

                    break;

                    case 17:

                    t_paquete* paquete_read_bloque_no_escrito = crear_paquete(READ_COMPLETADO_BLOQUE_NO_ESCRITO);

                    log_info(logger,"Se arma el paquete con el read: READ_COMPLETADO_BLOQUE_NO_ESCRITO para enviar de vuelta a WORKER");

                    agregar_a_paquete(paquete_read_bloque_no_escrito,contenido_a_leer,block_size);

                    enviar_paquete(paquete_read_bloque_no_escrito,socket_worker);

                    log_info(logger,"Se MANDA  el paquete con el read: READ_COMPLETADO_BLOQUE_NO_ESCRITO para enviar de vuelta a WORKER");

                    eliminar_paquete(paquete_read_bloque_no_escrito);

                    break;

                    default:

                    break;

                }

                free(contenido_a_leer);
                free(nombre_file_a_leer);
                free(nombre_tag_a_leer);


                break;

        case DELETE_FILE:

                usleep(retardo_operacion_entero * 1000);

                char* nombre_file_a_eliminar;

                char* nombre_tag_a_eliminar;

                recibir_operacion_delete(&nombre_file_a_eliminar,&nombre_tag_a_eliminar,&query_id,socket_worker);

                int operacion_delete = eliminar_file_tag(nombre_file_a_eliminar,nombre_tag_a_eliminar,query_id);

                switch(operacion_delete)
                {

                    op_code resultado_operacion_delete;

                    case 2: 

                    resultado_operacion_delete = ARCHIVO_NO_EXISTENTE;

                    send(socket_worker,&resultado_operacion_delete,sizeof(op_code),0);

                    break;


                    case 3:

                    resultado_operacion_delete = TAG_NO_EXISTENTE;

                    send(socket_worker,&resultado_operacion_delete,sizeof(op_code),0);

                    break;

                    case 4:

                    resultado_operacion_delete = ERROR_AL_ABRIR_METADATA_CONFIG_FILE_TAG;

                    send(socket_worker,&resultado_operacion_delete,sizeof(op_code),0);

                    break;



                    case 15:

                    resultado_operacion_delete = OK_OPERACION;

                    send(socket_worker,&resultado_operacion_delete,sizeof(op_code),0);

                    break;


                    default:

                    break;



                }        
                
                free(nombre_file_a_eliminar);
                free(nombre_tag_a_eliminar);


                break;

         default: 

         log_warning(logger, "No se reconoce la operacion recibida: %d desde el socket %d",cod_operacion,socket_worker);
         break;

        }
    }

    cerrar_socket(socket_worker);
    pthread_exit(NULL);
}


t_archivo* recibir_file_a_crear(int conexion_worker,int* id_query){

     t_paquete* paquete = malloc(sizeof(t_paquete));
    
    if (!paquete) {
        log_error(logger, "Fallo al reservar memoria para paquete.");
        return NULL;
    }
    paquete->codigo_operacion = CREAR_FILE;

    paquete->buffer = malloc(sizeof(t_buffer));
    if (!paquete->buffer) {
        log_error(logger, "Fallo al reservar memoria para buffer.");
        free(paquete);
        return NULL;
    }

    size_t size_tmp = 0;
    int size_recv = recv(conexion_worker, &size_tmp, sizeof(size_t), MSG_WAITALL);
    paquete->buffer->size = size_tmp;
    if (size_recv <= 0) {
        log_error(logger, "[STORAGE] Error al recibir tamaño del buffer");
        free(paquete->buffer);
        free(paquete);
        return NULL;
    }

    log_info(logger, "[STORAGE] Reservando memoria para stream. Size: %zu", paquete->buffer->size);

    paquete->buffer->stream = malloc(paquete->buffer->size);
    if (!paquete->buffer->stream) {
        log_error(logger, "[STORAGE] Falla al reservar memoria para stream. Size: %zu", paquete->buffer->size);
        free(paquete->buffer);
        free(paquete);
        return NULL;
    }

    int bytes_stream = recv(conexion_worker, paquete->buffer->stream, paquete->buffer->size, MSG_WAITALL);
    if (bytes_stream <= 0) {
        log_error(logger, "[STORAGE] Falló al recibir stream de la query. Bytes: %d | errno: %s", bytes_stream, strerror(errno));
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return NULL;
    }

    t_archivo* archivo;

    archivo = deserializar_archivo(paquete->buffer,id_query);

    //Libero memoria

    eliminar_paquete(paquete);

    return archivo;

}

t_archivo* deserializar_archivo(t_buffer* buffer,int* id_query){

    t_archivo* archivo = malloc(sizeof(t_archivo));
    void* stream = buffer->stream;
    int offset = 0;

    // --- 1️⃣ Deserializar nombre del archivo ---
    int nombre_len = 0;
    memcpy(&nombre_len, stream + offset, sizeof(int));
    offset += sizeof(int);

    archivo->nombre = malloc(nombre_len + 1);
    memcpy(archivo->nombre, stream + offset, nombre_len);
    archivo->nombre[nombre_len] = '\0';
    offset += nombre_len;

    // --- 2️⃣ Deserializar nombre del primer tag ---
    int tag_len = 0;
    memcpy(&tag_len, stream + offset, sizeof(int));
    offset += sizeof(int);

    char* nombre_tag = malloc(tag_len + 1);
    memcpy(nombre_tag, stream + offset, tag_len);
    nombre_tag[tag_len] = '\0';
    offset += tag_len;

    memcpy(id_query,stream + offset,sizeof(int));
    offset += sizeof(int);

    // --- 3️⃣ Crear el t_tag inicial ---
    t_tag* tag_inicial = malloc(sizeof(t_tag));
    tag_inicial->nombre_tag = nombre_tag;
    tag_inicial->estado = WORK_IN_PROGRESS;   // o el valor por defecto que uses
    tag_inicial->tamanio = 0;
    tag_inicial->bloques_fisicos_asociados = list_create();
    tag_inicial->cantidad_bloques_logicos = 0;
    tag_inicial->bloques_logicos = list_create();

    // --- 4️⃣ Crear la lista de tags del archivo ---
    archivo->tags_archivo = list_create();

    // --- 5️⃣ Agregar el tag inicial a la lista ---
    list_add(archivo->tags_archivo, tag_inicial);

    return archivo;
}

void recibir_operacion_truncado(int* tamanio,char** nombre_file,char** nombre_tag,int conexion_worker,int* id_query){

    t_paquete* paquete = malloc(sizeof(t_paquete));
    
    if (!paquete) {
        log_error(logger, "Fallo al reservar memoria para paquete.");
        return;
    }
    paquete->codigo_operacion = TRUNCATE_FILE;

    paquete->buffer = malloc(sizeof(t_buffer));
    if (!paquete->buffer) {
        log_error(logger, "Fallo al reservar memoria para buffer.");
        free(paquete);
        return;
    }

    size_t size_tmp = 0;
    int size_recv = recv(conexion_worker, &size_tmp, sizeof(size_t), MSG_WAITALL);
    paquete->buffer->size = size_tmp;
    if (size_recv <= 0) {
        log_error(logger, "[STORAGE] Error al recibir tamaño del buffer");
        free(paquete->buffer);
        free(paquete);
        return;
    }

    log_info(logger, "[STORAGE] Reservando memoria para stream. Size: %zu", paquete->buffer->size);

    paquete->buffer->stream = malloc(paquete->buffer->size);
    if (!paquete->buffer->stream) {
        log_error(logger, "[STORAGE] Falla al reservar memoria para stream. Size: %zu", paquete->buffer->size);
        free(paquete->buffer);
        free(paquete);
        return;
    }

    int bytes_stream = recv(conexion_worker, paquete->buffer->stream, paquete->buffer->size, MSG_WAITALL);
    if (bytes_stream <= 0) {
        log_error(logger, "[STORAGE] Falló al recibir stream de la query. Bytes: %d | errno: %s", bytes_stream, strerror(errno));
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return;
    }

    log_info(logger,"Recibe los bytes del buffer del paquete al recibir TRUNCATE");


    void* stream = paquete->buffer->stream;
    int offset = 0;

    int nombre_archivo_len;
    memcpy(&nombre_archivo_len, stream + offset,sizeof(int));
    offset += sizeof(int);


    char* nombre_file_a_recibir = malloc(nombre_archivo_len + 1);

    memcpy(nombre_file_a_recibir, stream + offset,nombre_archivo_len);
    offset += nombre_archivo_len;



    int nombre_tag_len;
    memcpy(&nombre_tag_len, stream + offset,sizeof(int));
    offset += sizeof(int);


    char* nombre_tag_a_recibir = malloc(nombre_tag_len + 1);
    memcpy(nombre_tag_a_recibir, stream + offset,nombre_tag_len);
    offset += nombre_tag_len;


    memcpy(tamanio,stream + offset, sizeof(int));
    offset += sizeof(int);


    memcpy(id_query,stream + offset,sizeof(int));
    offset += sizeof(int);


    log_info(logger,"Deserializacion de Truncate exitosa");

    *nombre_file = string_duplicate(nombre_file_a_recibir);

    *nombre_tag = string_duplicate(nombre_tag_a_recibir);

     //Limpieza de Memoria

    free(nombre_file_a_recibir);
    free(nombre_tag_a_recibir);

    eliminar_paquete(paquete);


}


void recibir_operacion_tag(char** nombre_file_origen,char** nombre_tag_origen,char** nombre_file_destino,char** nombre_tag_destino,int* id_query,int conexion_worker){

    t_paquete* paquete = malloc(sizeof(t_paquete));
    
    if (!paquete) {
        log_error(logger, "Fallo al reservar memoria para paquete.");
        return;
    }
    paquete->codigo_operacion = TAG_FILE;

    paquete->buffer = malloc(sizeof(t_buffer));
    if (!paquete->buffer) {
        log_error(logger, "Fallo al reservar memoria para buffer.");
        free(paquete);
        return;
    }

    size_t size_tmp = 0;
    int size_recv = recv(conexion_worker, &size_tmp, sizeof(size_t), MSG_WAITALL);
    paquete->buffer->size = size_tmp;
    if (size_recv <= 0) {
        log_error(logger, "[STORAGE] Error al recibir tamaño del buffer");
        free(paquete->buffer);
        free(paquete);
        return;
    }

    log_info(logger, "[STORAGE] Reservando memoria para stream. Size: %zu", paquete->buffer->size);

    paquete->buffer->stream = malloc(paquete->buffer->size);
    if (!paquete->buffer->stream) {
        log_error(logger, "[STORAGE] Falla al reservar memoria para stream. Size: %zu", paquete->buffer->size);
        free(paquete->buffer);
        free(paquete);
        return;
    }

    int bytes_stream = recv(conexion_worker, paquete->buffer->stream, paquete->buffer->size, MSG_WAITALL);
    if (bytes_stream <= 0) {
        log_error(logger, "[STORAGE] Falló al recibir stream de la query. Bytes: %d | errno: %s", bytes_stream, strerror(errno));
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return;
    }

    log_info(logger,"Recibe los bytes del buffer del paquete al recibir TAG");

     void* stream = paquete->buffer->stream;
     int offset = 0;

     int nombre_archivo_origen_len;
     memcpy(&nombre_archivo_origen_len, stream + offset,sizeof(int));
     offset += sizeof(int);

     char* nombre_file_origen_a_recibir = malloc(nombre_archivo_origen_len + 1);
     memcpy(nombre_file_origen_a_recibir, stream + offset,nombre_archivo_origen_len);
     offset += nombre_archivo_origen_len;

     int nombre_tag_origen_len;
     memcpy(&nombre_tag_origen_len, stream + offset,sizeof(int));
     offset += sizeof(int);

     char* nombre_tag_origen_a_recibir = malloc(nombre_tag_origen_len + 1);
     memcpy(nombre_tag_origen_a_recibir, stream + offset,nombre_tag_origen_len);
     offset += nombre_tag_origen_len;

     int nombre_archivo_destino_len;
     memcpy(&nombre_archivo_destino_len, stream + offset,sizeof(int));
     offset += sizeof(int);

     char* nombre_file_destino_a_recibir = malloc(nombre_archivo_destino_len + 1);
     memcpy(nombre_file_destino_a_recibir, stream + offset,nombre_archivo_destino_len);
     offset += nombre_archivo_destino_len;

     int nombre_tag_destino_len;
     memcpy(&nombre_tag_destino_len, stream + offset,sizeof(int));
     offset += sizeof(int);

     char* nombre_tag_destino_a_recibir = malloc(nombre_tag_destino_len + 1);
     memcpy(nombre_tag_destino_a_recibir, stream + offset,nombre_tag_destino_len);
     offset += nombre_tag_destino_len;

     memcpy(id_query,stream + offset,sizeof(int));
     offset += sizeof(int);



     *nombre_file_origen = string_duplicate(nombre_file_origen_a_recibir);
     *nombre_tag_origen = string_duplicate(nombre_tag_origen_a_recibir);

     *nombre_file_destino = string_duplicate(nombre_file_destino_a_recibir);
     *nombre_tag_destino = string_duplicate(nombre_tag_destino_a_recibir);

     //Limpieza de Memoria

     free(nombre_file_origen_a_recibir);
     free(nombre_tag_origen_a_recibir);
     free(nombre_file_destino_a_recibir);
     free(nombre_tag_destino_a_recibir);

     eliminar_paquete(paquete);


}

void recibir_operacion_read(char** nombre_file_a_leer,char** nombre_tag_a_leer,int* numero_bloque_logico,int* query_id,int conexion_worker){

    t_paquete* paquete = malloc(sizeof(t_paquete));
    
    if (!paquete) {
        log_error(logger, "Fallo al reservar memoria para paquete.");
        return;
    }
    paquete->codigo_operacion = READ_FILE;

    paquete->buffer = malloc(sizeof(t_buffer));
    if (!paquete->buffer) {
        log_error(logger, "Fallo al reservar memoria para buffer.");
        free(paquete);
        return;
    }

    size_t size_tmp = 0;
    int size_recv = recv(conexion_worker, &size_tmp, sizeof(size_t), MSG_WAITALL);
    paquete->buffer->size = size_tmp;
    if (size_recv <= 0) {
        log_error(logger, "[STORAGE] Error al recibir tamaño del buffer");
        free(paquete->buffer);
        free(paquete);
        return;
    }

    log_info(logger, "[STORAGE] Reservando memoria para stream. Size: %zu", paquete->buffer->size);

    paquete->buffer->stream = malloc(paquete->buffer->size);
    if (!paquete->buffer->stream) {
        log_error(logger, "[STORAGE] Falla al reservar memoria para stream. Size: %zu", paquete->buffer->size);
        free(paquete->buffer);
        free(paquete);
        return;
    }

    int bytes_stream = recv(conexion_worker, paquete->buffer->stream, paquete->buffer->size, MSG_WAITALL);
    if (bytes_stream <= 0) {
        log_error(logger, "[STORAGE] Falló al recibir stream de la query. Bytes: %d | errno: %s", bytes_stream, strerror(errno));
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return;
    }

    log_info(logger,"Recibe los bytes del buffer del paquete al recibir READ");

    void* stream = paquete->buffer->stream;
    int offset = 0;

    int nombre_archivo_len;
    memcpy(&nombre_archivo_len, stream + offset,sizeof(int));
    offset += sizeof(int);

    log_info(logger,"El largo del nombre archivo recibido en STORAGE al hacer READ es %d",nombre_archivo_len);

    char* nombre_archivo = malloc(nombre_archivo_len + 1);
    memcpy(nombre_archivo, stream + offset,nombre_archivo_len);
    nombre_archivo[nombre_archivo_len] = '\0';
    offset += nombre_archivo_len;

    log_info(logger,"El nombre archivo recibido en STORAGE al hacer READ es %s",nombre_archivo);

    log_info(logger,"El offset despues de deserializar el archivo es %d",offset);

    int nombre_tag_len;
    memcpy(&nombre_tag_len, stream + offset,sizeof(int));
    offset += sizeof(int);

    log_info(logger,"El largo del nombre de TAG recibido en STORAGE al hacer READ es %d",nombre_tag_len);



    char* nombre_tag = malloc(nombre_tag_len + 1);
    memcpy(nombre_tag, stream + offset,nombre_tag_len);
    nombre_tag[nombre_tag_len] = '\0'; 
    offset += nombre_tag_len;

    log_info(logger,"El  nombre de TAG recibido en STORAGE al hacer READ es %s",nombre_tag);

    string_trim(&nombre_tag);

    memcpy(numero_bloque_logico,stream + offset,sizeof(int));
    offset += sizeof(int);

    log_info(logger,"El  numero de bloque logico recibido en STORAGE al hacer READ es %d",*numero_bloque_logico);

    memcpy(query_id,stream + offset,sizeof(int));
    offset += sizeof(int);

    log_info(logger,"El  nombre del QUERY_ID recibido en STORAGE al hacer READ es %d",*query_id);

    *nombre_file_a_leer = string_duplicate(nombre_archivo);

    *nombre_tag_a_leer = string_duplicate(nombre_tag);

     //Limpieza de Memoria

    free(nombre_archivo);
    free(nombre_tag);

    eliminar_paquete(paquete);

}


void recibir_operacion_write(char** nombre_file_a_escribir,char** nombre_tag_a_escribir,int* numero_bloque_logico,int* query_id,int socket_worker,void** contenido_a_escribir,int* largo_contenido){

    t_paquete* paquete = malloc(sizeof(t_paquete));
    
    if (!paquete) {
        log_error(logger, "Fallo al reservar memoria para paquete.");
        return;
    }
    paquete->codigo_operacion = WRITE_FILE;

    paquete->buffer = malloc(sizeof(t_buffer));
    if (!paquete->buffer) {
        log_error(logger, "Fallo al reservar memoria para buffer.");
        free(paquete);
        return;
    }

    size_t size_tmp = 0;
    int size_recv = recv(socket_worker, &size_tmp, sizeof(size_t), MSG_WAITALL);
    paquete->buffer->size = size_tmp;
    if (size_recv <= 0) {
        log_error(logger, "[STORAGE] Error al recibir tamaño del buffer");
        free(paquete->buffer);
        free(paquete);
        return;
    }

    log_info(logger, "[STORAGE] Reservando memoria para stream. Size: %zu", paquete->buffer->size);

    paquete->buffer->stream = malloc(paquete->buffer->size);
    if (!paquete->buffer->stream) {
        log_error(logger, "[STORAGE] Falla al reservar memoria para stream. Size: %zu", paquete->buffer->size);
        free(paquete->buffer);
        free(paquete);
        return;
    }

    int bytes_stream = recv(socket_worker, paquete->buffer->stream, paquete->buffer->size, MSG_WAITALL);
    if (bytes_stream <= 0) {
        log_error(logger, "[STORAGE] Falló al recibir stream de la query. Bytes: %d | errno: %s", bytes_stream, strerror(errno));
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return;
    }

    log_info(logger,"Recibe los bytes del buffer del paquete al recibir WRITE");

    void* stream = paquete->buffer->stream;
    int offset = 0;

    // --- NOMBRE FILE ---
    int nombre_archivo_len;
    memcpy(&nombre_archivo_len, stream + offset, sizeof(int));
    offset += sizeof(int);

    char* nombre_archivo = malloc(nombre_archivo_len + 1);
    memcpy(nombre_archivo, stream + offset, nombre_archivo_len);
    nombre_archivo[nombre_archivo_len] = '\0';
    offset += nombre_archivo_len;

    log_info(logger,"Se recibio el nombre de archivo %s de longitud %d", nombre_archivo, nombre_archivo_len);


    // --- NOMBRE TAG ---
    int nombre_tag_len;
    memcpy(&nombre_tag_len, stream + offset, sizeof(int));
    offset += sizeof(int);

    char* nombre_tag = malloc(nombre_tag_len + 1);
    memcpy(nombre_tag, stream + offset, nombre_tag_len);
    nombre_tag[nombre_tag_len] = '\0';
    offset += nombre_tag_len;

    log_info(logger,"Se recibio el nombre del tag %s de longitud %d y el offset es %d",
             nombre_tag, nombre_tag_len, offset);


    // --- BLOQUE LÓGICO ---
    memcpy(numero_bloque_logico, stream + offset, sizeof(int));
    offset += sizeof(int);

    log_info(logger,"Se recibio el numero del bloque logico %d a escribir del FILE:TAG",
             *numero_bloque_logico);


    // --- CONTENIDO ---
    int contenido_len;
    memcpy(&contenido_len, stream + offset, sizeof(int));
    offset += sizeof(int);

    void* contenido = malloc(contenido_len);
    memcpy(contenido, stream + offset, contenido_len);
    offset += contenido_len;

    log_info(logger,"Se recibio contenido de tamaño %d (binario) y el contenido %s", contenido_len,(char*) contenido);


    // --- QUERY ID ---
    memcpy(query_id, stream + offset, sizeof(int));
    offset += sizeof(int);

    log_info(logger,"Se recibio el Query id %d desde WORKER para el WRITE_FILE", *query_id);


    // --- Asignación hacia afuera ---
    *nombre_file_a_escribir = nombre_archivo;
    *nombre_tag_a_escribir = nombre_tag;
    *contenido_a_escribir = contenido;
    *largo_contenido = contenido_len;


    //Limpieza de Memoria

    eliminar_paquete(paquete);


}


void recibir_operacion_delete(char** nombre_file_a_leer,char** nombre_tag_a_leer,int* query_id,int socket_worker){

 t_paquete* paquete = malloc(sizeof(t_paquete));
    
    if (!paquete) {
        log_error(logger, "Fallo al reservar memoria para paquete.");
        return;
    }
    paquete->codigo_operacion = DELETE_FILE;

    paquete->buffer = malloc(sizeof(t_buffer));
    if (!paquete->buffer) {
        log_error(logger, "Fallo al reservar memoria para buffer.");
        free(paquete);
        return;
    }

    size_t size_tmp = 0;
    int size_recv = recv(socket_worker, &size_tmp, sizeof(size_t), MSG_WAITALL);
    paquete->buffer->size = size_tmp;
    if (size_recv <= 0) {
        log_error(logger, "[STORAGE] Error al recibir tamaño del buffer");
        free(paquete->buffer);
        free(paquete);
        return;
    }

    log_info(logger, "[STORAGE] Reservando memoria para stream. Size: %zu", paquete->buffer->size);

    paquete->buffer->stream = malloc(paquete->buffer->size);
    if (!paquete->buffer->stream) {
        log_error(logger, "[STORAGE] Falla al reservar memoria para stream. Size: %zu", paquete->buffer->size);
        free(paquete->buffer);
        free(paquete);
        return;
    }

    int bytes_stream = recv(socket_worker, paquete->buffer->stream, paquete->buffer->size, MSG_WAITALL);
    if (bytes_stream <= 0) {
        log_error(logger, "[STORAGE] Falló al recibir stream de la query. Bytes: %d | errno: %s", bytes_stream, strerror(errno));
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return;
    }

    log_info(logger,"Recibe los bytes del buffer del paquete al recibir DELETE");

    void* stream = paquete->buffer->stream;
    int offset = 0;

    int nombre_archivo_len;
    memcpy(&nombre_archivo_len, stream + offset,sizeof(int));
    offset += sizeof(int);

    char* nombre_archivo = malloc(nombre_archivo_len + 1);
    memcpy(nombre_archivo, stream + offset,nombre_archivo_len);
    offset += nombre_archivo_len;

    log_info(logger,"El offset despues de hacer el memcpy del tamanio de archivo es %d",offset);

    log_info(logger,"El nombre recibido del file es: %s",nombre_archivo);

    int nombre_tag_len;

    log_info(logger,"El sizeof del tag_len antes de hacer el malloc es %zu",sizeof(nombre_tag_len));

    memcpy(&nombre_tag_len, stream + offset,sizeof(int));
    offset += sizeof(int);

    log_info(logger,"El largo del tag a recibir es %d",nombre_tag_len);

    char* nombre_tag = malloc(nombre_tag_len + 1);
    memcpy(nombre_tag, stream + offset,nombre_tag_len);
    offset += nombre_tag_len;

    log_info(logger,"El nombre recibido del tag es: %s",nombre_tag);

    log_info(logger,"EL offset que se recibe antes de recibir el query id es %d",offset);

    memcpy(query_id,stream + offset,sizeof(int));
    offset += sizeof(int);

    log_info(logger,"Se recibe el query id %d",*query_id);

    *nombre_file_a_leer = string_duplicate(nombre_archivo);
    *nombre_tag_a_leer = string_duplicate(nombre_tag);

     //Limpieza de Memoria

    free(nombre_archivo);
    free(nombre_tag);

    eliminar_paquete(paquete);


}

void recibir_operacion_commit(char** nombre_file_a_commitear,char** nombre_tag_a_commitear,int* query_id,int socket_worker){

    t_paquete* paquete = malloc(sizeof(t_paquete));
    
    if (!paquete) {
        log_error(logger, "Fallo al reservar memoria para paquete.");
        return;
    }
    paquete->codigo_operacion = COMMIT_FILE;

    paquete->buffer = malloc(sizeof(t_buffer));
    if (!paquete->buffer) {
        log_error(logger, "Fallo al reservar memoria para buffer.");
        free(paquete);
        return;
    }

    size_t size_tmp = 0;
    int size_recv = recv(socket_worker, &size_tmp, sizeof(size_t), MSG_WAITALL);
    paquete->buffer->size = size_tmp;
    if (size_recv <= 0) {
        log_error(logger, "[STORAGE] Error al recibir tamaño del buffer");
        free(paquete->buffer);
        free(paquete);
        return;
    }

    log_info(logger, "[STORAGE] Reservando memoria para stream. Size: %zu", paquete->buffer->size);

    paquete->buffer->stream = malloc(paquete->buffer->size);
    if (!paquete->buffer->stream) {
        log_error(logger, "[STORAGE] Falla al reservar memoria para stream. Size: %zu", paquete->buffer->size);
        free(paquete->buffer);
        free(paquete);
        return;
    }

    int bytes_stream = recv(socket_worker, paquete->buffer->stream, paquete->buffer->size, MSG_WAITALL);
    if (bytes_stream <= 0) {
        log_error(logger, "[STORAGE] Falló al recibir stream de la query. Bytes: %d | errno: %s", bytes_stream, strerror(errno));
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return;
    }

    log_info(logger,"Recibe los bytes del buffer del paquete al recibir COMMIT");

    void* stream = paquete->buffer->stream;
    int offset = 0;

    int nombre_archivo_len;
    memcpy(&nombre_archivo_len, stream + offset,sizeof(int));
    offset += sizeof(int);

    char* nombre_archivo = malloc(nombre_archivo_len + 1);
    memcpy(nombre_archivo, stream + offset,nombre_archivo_len);
    offset += nombre_archivo_len;

    int nombre_tag_len;
    memcpy(&nombre_tag_len, stream + offset,sizeof(int));
    offset += sizeof(int);

    char* nombre_tag = malloc(nombre_tag_len + 1);
    memcpy(nombre_tag, stream + offset,nombre_tag_len);
    offset += nombre_tag_len;

    memcpy(query_id,stream + offset,sizeof(int));
    offset += sizeof(int);

     //Limpieza de Memoria


    *nombre_file_a_commitear = string_duplicate(nombre_archivo);
    *nombre_tag_a_commitear = string_duplicate(nombre_tag);

    free(nombre_archivo);
    free(nombre_tag);

    eliminar_paquete(paquete);



}