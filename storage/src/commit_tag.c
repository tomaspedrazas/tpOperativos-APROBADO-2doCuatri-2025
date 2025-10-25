#include "commit_tag.h"

int commit_tag(const char* nombre_archivo, const char* nombre_tag, int id_query,int retardo_operacion) {
    char ruta_tag[PATH_MAX];
    snprintf(ruta_tag, sizeof(ruta_tag), "%s/%s", nombre_archivo, nombre_tag);

    if (!existe_directorio(ruta_tag)) {
        log_error(logger, "##<%d> - No existe <%s>:<%s>", id_query, nombre_archivo, nombre_tag);
        return -1;
    }

    pthread_mutex_lock(&mutex_filesystem);
    usleep(retardo_operacion * 1000);

    char* ruta_metadata = malloc(strlen(ruta_tag) + strlen("/metadata.config") + 1);
 
    sprintf(ruta_metadata, "%s/metadata.config", ruta_tag);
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

    log_info(logger, "##<%d> - Commit realizado sobre <%s>:<%s> (COMMITED)",
             id_query, nombre_archivo, nombre_tag);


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