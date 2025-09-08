#include <utils_storage.h>

int servidor_storage;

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
            log_info(logger, "Se conectó un Worker");
            pthread_t hilo_gestion_worker;
            pthread_create(&hilo_gestion_worker, NULL, manejar_worker, 0);
            pthread_join(hilo_gestion_worker,NULL);
            break;

            default:
            log_error(logger, "Tipo de cliente desconocido");
            break;
            
        }  

    }

}

void* manejar_worker(){

    //A Desarrollar

    printf("Manejamos la conexion del worker que ingreso \n");

    return NULL;
}
