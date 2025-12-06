#include <utils/hello.h>
#include <storage.h>
#include <iniciar_filesystem.h>



char* puerto_escucha_storage;
char* fresh_start_cadena;
bool fresh_start_booleano;
char* punto_montaje;
char* retardo_operacion_cadena;
int retardo_operacion_entero;
char* retardo_acceso_bloque_cadena;
int retardo_acceso_bloque_entero;
char* log_level;
char* block_size_cadena;
int fs_size;
int block_size;
t_config* archivo_superbloc;
char* ruta_archivo_config_storage;

int id_worker;

int main(int argc, char* argv[]) {

    if (argc < 2) {
        printf("Por favor ingrese 1 argumento.\n");
        return 1;
    }

    ruta_archivo_config_storage = malloc(strlen(argv[1]) + 1); // Asegurate que el tamaño sea suficiente
    ruta_archivo_config_storage = string_duplicate(argv[1]);
  

    cantidad_workers = 0;

    inicializar_lista_workers();
    
    config = config_create(ruta_archivo_config_storage);

    if(config == NULL){
        printf("Error con el config\n");
        return EXIT_FAILURE;
    }

    leer_config_storage(config);

    logger = log_create("logs_storage.log","Storage",1,log_level_from_string(log_level));

      if(logger == NULL){
        printf("error con el logger \n");
        return EXIT_FAILURE;
    }

    log_trace(logger,"Se recibe del config el puerto de escucha %s, el tipo de arranque %s, el puerto de montaje %s, el retardo de operacion %s y el retardo acceso bloque %s",puerto_escucha_storage,fresh_start_cadena,punto_montaje,retardo_operacion_cadena,retardo_acceso_bloque_cadena);

    castear_variables_de_config();

    obtener_valores_de_archivo_superbloc();

    iniciar_filesystem();

    conexiones_storage();

    liberar_recursos(logger,config,archivo_superbloc);

    free(ruta_archivo_config_storage);



}


void leer_config_storage(t_config* config){

puerto_escucha_storage = config_get_string_value(config,"PUERTO_ESCUCHA");
fresh_start_cadena = config_get_string_value(config, "FRESH_START");
punto_montaje = config_get_string_value(config,"PUNTO_MONTAJE");
retardo_operacion_cadena = config_get_string_value(config,"RETARDO_OPERACION");
retardo_acceso_bloque_cadena = config_get_string_value(config,"RETARDO_ACCESO_BLOQUE");
log_level = config_get_string_value(config,"LOG_LEVEL");

}

void castear_variables_de_config(){

    if (strcmp(fresh_start_cadena, "TRUE") == 0) {
        fresh_start_booleano = true;
    }
    if (strcmp(fresh_start_cadena, "FALSE") == 0) {
        fresh_start_booleano = false;
    }
    if(strcmp(fresh_start_cadena, "FALSE") != 0 && strcmp(fresh_start_cadena, "TRUE") !=0){

        fresh_start_booleano = false;
      }  

retardo_operacion_entero = atoi(retardo_operacion_cadena);
retardo_acceso_bloque_entero = atoi(retardo_acceso_bloque_cadena);

 }


void obtener_valores_de_archivo_superbloc(){

    archivo_superbloc = config_create("../superblock.config");

    if(archivo_superbloc == NULL){
        printf("Error con el archivo de superbloc.config \n");
        exit(EXIT_FAILURE);
    }

    leer_superbloc_config(archivo_superbloc);
}

void leer_superbloc_config(t_config* archivo_superbloc){

    fs_size = config_get_int_value(archivo_superbloc,"FS_SIZE");

    block_size = config_get_int_value(archivo_superbloc,"BLOCK_SIZE");

    printf("El valor del fs_size obtenido es: %d y el valor del block_size obtenido es: %d \n",fs_size,block_size);

}


void liberar_recursos(t_log* logger,t_config* config_storage,t_config* config_superbloc){

    config_destroy(config_superbloc);
    config_destroy(config_storage);
    

    //log_destroy(logger); // Descomentar luego de hacer todas las pruebas


}


