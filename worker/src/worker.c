#include "worker.h"
#include <utils_worker.h>
#include <stdint.h>


int main(int argc, char* argv[]) {

    if (argc < 3) {
        printf("Por favor ingrese 2 argumentos.\n");
        return 1;
    }

    ruta_archivo_config = malloc(strlen(argv[1]) + 1); // Asegurate que el tamaño sea suficiente
    strcpy(ruta_archivo_config, argv[1]);

    identificador = malloc(strlen(argv[2]) + 1); 
    strcpy(identificador, argv[2]);
    numero_a_enviar = (uint32_t) strtoul(identificador,NULL,10);

    //  "/home/utnso/Desktop/tp-2025-2c-los-fundamentalistas-de-C/worker/src/worker.config"
    config = config_create(ruta_archivo_config); // Cambiar por la ruta real que se recibe como parametro junto al identificador
    if(config == NULL){
        printf("Error con el config\n");
        return EXIT_FAILURE;
    }

    leer_config(config); 

    logger = log_create("logs_worker.log", identificador,1,log_level_from_string(nivel_logueo));
    if(logger == NULL){
        printf("error con el logger\n");
        return EXIT_FAILURE;
    }

    //Log de los parametros recibidos
    log_info(logger, "Se recibe como primer parametro, el path: %s", ruta_archivo_config);
    log_info(logger, "Se recibe como segundo parametro, el identificador: %s", identificador);

    // Loggeamos el valor de config
    log_info(logger, "Se obtiene desde el archivo config el valor de la IP_MASTER: %s y el valor del PUERTO_MASTER: %s", ip_master, puerto_master);
    log_info(logger, "Se obtiene desde el archivo config el valor de la IP_STORAGE: %s y el valor del PUERTO_STORAGE: %s", ip_storage, puerto_storage);

    conectar_storage();
    conectar_master();
    
    gestionar_memoria();

    gestionar_master();

    free(tabla_frames);
    free(memoria_principal);

    return 0;
}

void leer_config(t_config *config){
    ip_master = config_get_string_value(config,"IP_MASTER");
    puerto_master = config_get_string_value(config,"PUERTO_MASTER");
    ip_storage = config_get_string_value(config,"IP_STORAGE");
    puerto_storage = config_get_string_value(config,"PUERTO_STORAGE");
    tam_memoria_string = config_get_string_value(config,"TAM_MEMORIA");
    retardo_memoria_string = config_get_string_value(config,"RETARDO_MEMORIA");
    algoritmo_reemplazo = config_get_string_value(config,"ALGORITMO_REEMPLAZO");
    path_scripts = config_get_string_value(config,"PATH_SCRIPTS");
    nivel_logueo = config_get_string_value(config,"LOG_LEVEL");

    tam_memoria = atoi(tam_memoria_string);
    retardo_memoria = atoi(retardo_memoria_string);
}