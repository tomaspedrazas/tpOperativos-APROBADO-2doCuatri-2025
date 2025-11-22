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
        log_error(logger, "##<%d> - Error leyendo metadata de <%s>:<%s>", id_query, nombre_archivo, nombre_tag);
        return -2;
    }

    pthread_mutex_unlock(&mutex_filesystem);

    // Recorrer bloques lógicos y recalcular MD5
    int tamanio = config_get_int_value(metadata, "TAMANIO");
    int cantidad_bloques = cantidad_bloques_necesarios(tamanio);

    config_destroy(metadata);



    for (int i = 0; i < cantidad_bloques; i++) {
        int bloque_fisico = obtener_bloque_fisico_por_tag(ruta_tag, i);
        if (bloque_fisico < 0) continue;

        char* md5_nuevo = calcular_md5_bloque(bloque_fisico,ruta_archivo_bloques_fisicos);

        // Si hay duplicados, deduplicar y liberar bloque
        int bloque_existente = buscar_bloque_por_md5(md5_nuevo);
        if (bloque_existente >= 0 && bloque_existente != bloque_fisico) {
            reemplazar_bloque_fisico(ruta_tag, i, bloque_existente);
            marcar_bloque_libre(ruta_archivo_bitmap,bloque_fisico,cantidad_bloques);
            log_info(logger, "##<%d> - Bloque físico %d deduplicado con %d en <%s>:<%s>",
                     id_query, bloque_fisico, bloque_existente, nombre_archivo, nombre_tag);
        }

        free(md5_nuevo);
    }

    pthread_mutex_unlock(&mutex_filesystem);

    log_info(logger,"##<%d> - Commit de File:Tag <%s>:<%s>",id_query,nombre_archivo,nombre_tag);

    free(ruta_tag);
    free(ruta_metadata);

    return 0;
}


int cantidad_bloques_necesarios(int tamanio){

    if (tamanio <= 0) return 0;

    int cantidad_bloques = tamanio / block_size;

    log_info(logger,"La cantidad de bloques logicos del FILE:TAG a commitear es: %d",cantidad_bloques);

    return cantidad_bloques;

}

int obtener_bloque_fisico_por_tag(char* ruta_metadata,int iterador){

    t_config* config = config_create(ruta_metadata);
    

    if (!config) {
        log_error(logger, "Error leyendo metadata.config para TAG en ruta para <%s>",ruta_metadata);
        return -1;
    }

    char** bloques = config_get_array_value(config, "BLOCKS");
    if (!bloques) {
        config_destroy(config);
        return -1;
    }

    int bloque_fisico = -1;

    if (bloques[iterador] != NULL){
        bloque_fisico = atoi(bloques[iterador]);
    }

    config_destroy(config);
    return bloque_fisico;
    
}


char* calcular_md5_bloque(int bloque_fisico,char* ruta_directorio_bloques_fisicos){


    char ruta_bloque[256];
    sprintf(ruta_bloque, "%s/block%04d", ruta_directorio_bloques_fisicos, bloque_fisico);

    FILE* f = fopen(ruta_bloque, "rb");
    if (!f) return NULL;

    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);

    void* buffer = malloc(size);
    fread(buffer, 1, size, f);
    fclose(f);

    char* digest = crypto_md5(buffer, size);
    free(buffer);

    // convertir a string hex
    char* md5_str = malloc(33);
    for (int i = 0; i < 16; i++)
        sprintf(&md5_str[i * 2], "%02x", digest[i]);

    md5_str[32] = '\0';

    log_info(logger,"El hash calculado para el bloque fisico %s es: %s",ruta_bloque,md5_str);

    free(digest);
    return md5_str;


}


int buscar_bloque_por_md5(char* md5_buscado){

    FILE* f = fopen("blocks_hash_index.config", "r");
    if (!f) return -1;

    char linea[256];
    while (fgets(linea, sizeof(linea), f)) {

        char hash[64], bloque_str[64];
        sscanf(linea, "%[^=]=%s", hash, bloque_str);

        if (strcmp(hash, md5_buscado) == 0) {
            int numero;
            sscanf(bloque_str, "block%04d", &numero);
            fclose(f);
            return numero;
        }
    }

    fclose(f);
    return -1;


}


void reemplazar_bloque_fisico(char* ruta_tag,int iterador,int bloque_existente){

    //A DESAROLLAR

    return;


}
