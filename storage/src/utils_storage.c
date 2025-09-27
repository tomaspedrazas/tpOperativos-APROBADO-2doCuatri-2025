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
    log_info(logger, "Se recibió el identificador %d del Worker", identificador);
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

    log_info(logger, "Se envia paquete con tamanio del bloque a Worker. El tamanio enviado es: %d", block_size);

}


void* manejar_worker(void *arg) {
    t_worker* worker = (t_worker*) arg;
    int socket_worker = worker->socket;
    int id_local = worker->id;

    printf("Manejamos la conexion del worker %d en socket %d\n", id_local, socket_worker);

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

        // --- manejar otros códigos operacionales aquí ---
    }

    cerrar_socket(socket_worker);
    pthread_exit(NULL);
}