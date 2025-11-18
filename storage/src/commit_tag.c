#include "commit_tag.h"

int commit_tag(char* nombre_archivo,char* nombre_tag, int id_query,int retardo_operacion,char* ruta_files) {
    
    char* ruta_file_a_commitear = string_duplicate(ruta_files);
    string_append(&ruta_file_a_commitear,"/");
    string_append(&ruta_file_a_commitear,nombre_archivo);

    if (!existe_directorio(ruta_file_a_commitear)) {
        log_error(logger, "##<%d> - No existe el FILE <%s>", id_query, nombre_archivo);
        return 2;
    }

    char* ruta_tag = string_duplicate(ruta_file_a_commitear);
    string_append(&ruta_tag,"/");
    string_append(&ruta_tag,nombre_tag);


    if (!existe_directorio(ruta_tag)) {
        log_error(logger, "##<%d> - No existe <%s>:<%s>", id_query, nombre_archivo, nombre_tag);
        return 3;
    }

    pthread_mutex_lock(&mutex_filesystem);
    usleep(retardo_operacion * 1000);

    char* ruta_metadata = malloc(strlen(ruta_tag) + strlen("/metadata.config") + 1);
    ruta_metadata = string_duplicate(ruta_tag);
    string_append(&ruta_metadata,"/metadata.config");


    t_config* metadata = config_create(ruta_metadata);
    if (!metadata) {
        pthread_mutex_unlock(&mutex_filesystem);
        log_error(logger, "##<%d> - Error leyendo metadata de <%s>:<%s>", id_query, nombre_archivo, nombre_tag);
        return -2;
    }

    // Recorrer bloques lógicos y recalcular MD5
    int tamanio = config_get_int_value(metadata, "TAMANIO");
    int cantidad_bloques = cantidad_bloques_necesarios(tamanio);

    for (int i = 0; i < cantidad_bloques; i++) {
        int bloque_fisico = obtener_bloque_fisico_por_tag(ruta_tag, i);
        if (bloque_fisico < 0) continue;

        char* md5_nuevo = calcular_md5_bloque(bloque_fisico);

        // Si hay duplicados, deduplicar y liberar bloque
        int bloque_existente = buscar_bloque_por_md5(md5_nuevo);
        if (bloque_existente >= 0 && bloque_existente != bloque_fisico) {
            reemplazar_bloque_fisico(ruta_tag, i, bloque_existente);
            liberar_bloque_fisico(bloque_fisico);
            log_info(logger, "##<%d> - Bloque físico %d deduplicado con %d en <%s>:<%s>",
                     id_query, bloque_fisico, bloque_existente, nombre_archivo, nombre_tag);
        }

        free(md5_nuevo);
    }

    // Actualizar estado de metadata
    config_set_value(metadata, "ESTADO", "COMMITED");
    config_save(metadata);
    config_destroy(metadata);

    pthread_mutex_unlock(&mutex_filesystem);

    log_info(logger,"##<%d> - Commit de File:Tag <%s>:<%s>",id_query,nombre_archivo,nombre_tag);

    free(ruta_tag);
    free(ruta_metadata);

    return 0;
}


int cantidad_bloques_necesarios(int tamanio){

    //A DESAROLLAR


    return 0;

}

int obtener_bloque_fisico_por_tag(char* ruta_tag,int iterador){

    //A DESAROLLAR 

    return 0;


}

char* calcular_md5_bloque(int bloque_fisico){

    //A DESAROLLAR

    return "A DESAROLLAR";


}


int buscar_bloque_por_md5(char* md5_nuevo){

    //A DESAROLLAR

    return 0;

}


void reemplazar_bloque_fisico(char* ruta_tag,int iterador,int bloque_existente){

    //A DESAROLLAR

    return;


}

void liberar_bloque_fisico(int bloque_fisico){

    //A DESAROLLAR

    return;




}