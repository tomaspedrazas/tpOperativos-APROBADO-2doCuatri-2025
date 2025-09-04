#include <utils_master.h>

int servidor_master;

void conexiones_master(){

    servidor_master = iniciar_servidor(puerto_escucha);

    pthread_t hilo_master;

    pthread_create(&hilo_master,NULL,aceptar_conexiones_master,0);

    pthread_join(hilo_master,NULL);
 }   

 void* aceptar_conexiones_master(void* arg){

     op_code cod_operacion= 0;

    while(1) {
        int socket_cliente = esperar_cliente(servidor_master,"cliente");
            
        cod_operacion = recibir_codigo_operacion(socket_cliente);
        switch (cod_operacion) {
            case QUERY_CONTROL_HANDSHAKE:
            log_info(logger, "Se conectó el Query Control");
            pthread_t hilo_gestion_master;
            pthread_create(&hilo_gestion_master, NULL, manejar_master, 0);
            pthread_join(hilo_gestion_master,NULL);
            break;

            default:
            log_error(logger, "Tipo de cliente desconocido");
            break;
            
        }  

    }  

 }  

 void* manejar_master(){

    return NULL;

   }  