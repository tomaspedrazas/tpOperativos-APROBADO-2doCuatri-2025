#include "worker.h"
#include <utils_worker.h>
#include <stdint.h>

int main(int argc, char* argv[]) {

    if (argc < 2) {
        printf("Por favor ingrese un argumento.\n");
        return 1;
    }

    identificador = malloc(strlen(argv[1]) + 1); // Asegurate que el tamaño sea suficiente
    strcpy(identificador, argv[1]);
    numero_a_enviar = (uint32_t) strtoul(identificador,NULL,10);

    //Esto realmente va como parametro junto al identificador
    config = config_create("/home/utnso/Desktop/tp-2025-2c-los-fundamentalistas-de-C/worker/src/worker.config"); // Cambiar por la ruta real
    if(config == NULL){
        printf("Error con el config\n");
        return EXIT_FAILURE;
    }

    leer_config(config); //faltaria leer los otros datos

    logger = log_create("logs_worker.log", identificador,1,log_level_from_string(nivel_logueo));
    if(logger == NULL){
        printf("error con el logger\n");
        return EXIT_FAILURE;
    }

    // Loggeamos el valor de config
    log_info(logger, "Se obtiene desde el archivo config el valor de la IP_MASTER: %s y el valor del PUERTO_MASTER: %s", ip_master, puerto_master);
    log_info(logger, "Se obtiene desde el archivo config el valor de la IP_STORAGE: %s y el valor del PUERTO_STORAGE: %s", ip_storage, puerto_storage);

    //conectar_master();
    conectar_storage();

    return 0;
}

void leer_config(t_config *config){
    ip_master = config_get_string_value(config,"IP_MASTER");
    puerto_master = config_get_string_value(config,"PUERTO_MASTER");
    ip_storage = config_get_string_value(config,"IP_STORAGE");
    puerto_storage = config_get_string_value(config,"PUERTO_STORAGE");
    nivel_logueo = config_get_string_value(config,"LOG_LEVEL");

}