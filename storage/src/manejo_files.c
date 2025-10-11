#include <manejo_files.h>

void truncar_archivo(int tamanio_a_truncar,char* nombre_file_a_buscar,char* nombre_tag_a_buscar,int block_size){

    if(tamanio_a_truncar < 0){

        log_error(logger,"No se puede agrandar/achicar el archivo mas del tamanio maximo del mismo, el tamanio maximo del es: %d y el tamanio para truncar es: %d",tamanio_a_truncar,block_size);
        return;
     }

     if(tamanio_a_truncar % block_size != 0){

        log_error(logger,"El tamanio a truncar %d no es multiplo del tamanio recibido: %d",tamanio_a_truncar,block_size);
        return;
      } 



    if(!existe_directorio(nombre_file_a_buscar)){

        log_error(logger,"No existe el directorio del file enviado %s",nombre_file_a_buscar);
        return;

    }

    if(!existe_directorio(nombre_tag_a_buscar)){

        log_error(logger,"No existe el directorio del tag enviado %s",nombre_tag_a_buscar);
        return;
        
    }

    t_tag* tag_a_leer = malloc(sizeof(t_tag));

    leer_metadata_tag(nombre_tag_a_buscar,tag_a_leer);

    if(tag_a_leer->estado == COMMITED){

        log_error(logger,"No se puede truncar un File:Tag en estado COMMITED");

     }   

    log_info(logger,"Pasa las validaciones, falta desarrollar TRUNCATE");
     // A desarrollar TRUNCATE


     free(tag_a_leer);


}

void leer_metadata_tag(const char* ruta_directorio, t_tag* tag) {
    if (!ruta_directorio || !tag) {
        fprintf(stderr, "Error: ruta o tag nulo\n");
        exit(EXIT_FAILURE);
    }

    // Construir ruta completa al archivo metadata.config
    char ruta_metadata[512];
    snprintf(ruta_metadata, sizeof(ruta_metadata), "%s/metadata.config", ruta_directorio);

    FILE* archivo = fopen(ruta_metadata, "r");
    if (!archivo) {
        log_error(logger,"Error al abrir metadata.config");
        exit(EXIT_FAILURE);
    }

    // Inicializar lista
    tag->bloques_fisicos_asociados = list_create();

    char linea[256];
    while (fgets(linea, sizeof(linea), archivo)) {
        // Eliminar salto de línea
        linea[strcspn(linea, "\n")] = '\0';

        // ---- TAMAÑO ----
        if (strncmp(linea, "TAMAÑO=", 7) == 0) {
            tag->tamanio = atoi(linea + 7);
        }

        // ---- BLOCKS ----
        else if (strncmp(linea, "BLOCKS=", 7) == 0) {
            char* inicio = strchr(linea, '[');
            char* fin = strchr(linea, ']');
            if (inicio && fin && fin > inicio) {
                *fin = '\0';
                inicio++; // salteo '['
                char* token = strtok(inicio, ",");
                while (token != NULL) {
                    int* bloque = malloc(sizeof(int));
                    *bloque = atoi(token);
                    list_add(tag->bloques_fisicos_asociados, bloque);
                    token = strtok(NULL, ",");
                }
            }
        }

        // ---- ESTADO ----
        else if (strncmp(linea, "ESTADO=", 7) == 0) {
            char* valor_estado = linea + 7;
            tag->estado = string_to_estado_tag(valor_estado);
        }
    }

    fclose(archivo);

    tag->cantidad_bloques = list_size(tag->bloques_fisicos_asociados);

    
}