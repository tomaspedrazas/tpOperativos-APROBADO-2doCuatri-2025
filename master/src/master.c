#include <utils/hello.h>
#include <master.h>

char* puerto_escucha;
char* log_level;
char* algoritmo_planificacion;
char* tiempo_aging;
int puerto_escucha_num;

int main(int argc, char* argv[]) {
    saludar("master");

    config = config_create("../src/master.config");

    if(config == NULL){
        printf("Error con el config\n");
        return EXIT_FAILURE;
    }

    leer_config_master(config);

    logger = log_create("logs_master.log","Master",1,log_level_from_string(log_level));

      if(logger == NULL){
        printf("error con el logger\n");
        return EXIT_FAILURE;
    }

    log_trace(logger,"Se obtiene desde el archivo config el valor del PUERTO_ESCUCHA %s, el valor del ALGORITMO_PLANIFICACION: %s y el TIEMPO_AGING %s", puerto_escucha,algoritmo_planificacion,tiempo_aging);


    puerto_escucha_num = atoi(puerto_escucha);

    // IMPORTANTE: Inicializar semáforos ANTES de crear hilos que los usan
    inicializar_semaforos_y_estructuras();

    iniciar_planificador();

    pthread_t hilo_aging;
    pthread_create(&hilo_aging, NULL, (void*) aging, NULL);
    
    conexiones_master();

    return 0;
}


void leer_config_master(t_config* config){

puerto_escucha = config_get_string_value(config,"PUERTO_ESCUCHA");
algoritmo_planificacion = config_get_string_value(config,"ALGORITMO_PLANIFICACION");
tiempo_aging = config_get_string_value(config,"TIEMPO_AGING");
log_level = config_get_string_value(config,"LOG_LEVEL");

}

