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
            case WORKER_STORAGE_HANDSHAKE:
            aumentar_contador_worker(&cantidad_workers);
            recibir_paquete_vacio(socket_cliente);
            
            enviar_ok(WORKER_STORAGE_HANDSHAKE, socket_cliente);
            id_worker = recibir_identificador(socket_cliente);

             log_info(logger,"##Se conecta el Worker %s - Cantidad de Workers: %d","Colocar Worker ID",cantidad_workers);

            enviar_tamanio_bloque(socket_cliente);

            int* socket_puntero = malloc(sizeof(int));

            *socket_puntero = socket_cliente;

            pthread_t hilo_gestion_worker;
            pthread_create(&hilo_gestion_worker, NULL, manejar_worker, socket_puntero);
            pthread_detach(hilo_gestion_worker);
            break;

            default:
            log_error(logger, "Tipo de cliente desconocido");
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


void* manejar_worker(void *arg){

    int socket_worker = *(int*)arg;
    free(arg); // Liberamos el puntero que se pasó


    printf("Manejamos la conexion del worker que ingreso \n");

    while(1) {
        int cod_operacion = recibir_codigo_operacion(socket_worker);

        if(cod_operacion == 0) { // Suponemos 0 = desconexión

            decrementar_contador_worker(&cantidad_workers);
            usleep(1000);
            log_info(logger,"#Se desconecta el Worker %s - Cantidad de Workers: %d","Colocar Worker ID",cantidad_workers);
            break;
        }

     }

    cerrar_socket(socket_worker);
    
    pthread_exit(NULL);

 }