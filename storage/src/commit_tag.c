#include "commit_tag.h"

int commit_tag(char* nombre_archivo,char* nombre_tag, int id_query,char* punto_montaje,char* ruta_archivo_hash_index) {
    // Simula retardo de operación
    //usleep(retardo_operacion * 1000);

    // Construcción de ruta del metadata del tag
    char* ruta_metadata = string_from_format("%s/files/%s/%s/metadata.config",
                                             punto_montaje, nombre_archivo, nombre_tag);

    if (!ruta_metadata) {
        log_error(logger, "##%d - Error generando ruta de metadata para %s:%s", id_query, nombre_archivo, nombre_tag);
        return 2;
    }

    t_config* metadata = config_create(ruta_metadata);
    if (!metadata) {
        log_error(logger, "##%d - No se pudo leer metadata de %s:%s", id_query, nombre_archivo, nombre_tag);
        free(ruta_metadata);
        return -2;
    }

    char* estado = config_get_string_value(metadata, "ESTADO");
    if (estado && strcmp(estado, "COMMITED") == 0) {
        log_info(logger, "##%d - El File:Tag %s:%s ya se encuentra confirmado. No se realiza acción.",
                 id_query, nombre_archivo, nombre_tag);
        config_destroy(metadata);
        free(ruta_metadata);
        return 3;
    }

    log_info(logger, "##%d - Commit de File:Tag %s:%s", id_query, nombre_archivo, nombre_tag);


    char** bloques_logicos = config_get_array_value(metadata, "BLOCKS");

    int cantidad_bloques = string_array_size(bloques_logicos);

    log_info(logger,"La cantidad de bloques son %d",cantidad_bloques);


    pthread_mutex_lock(&mutex_blocks);
    pthread_mutex_lock(&mutex_filesystem);

    t_config* hash_index = config_create(ruta_archivo_hash_index);
    if (!hash_index) {
        log_error(logger, "##%d - No se pudo abrir blocks_hash_index.config", id_query);
        pthread_mutex_unlock(&mutex_filesystem);
        pthread_mutex_unlock(&mutex_blocks);
        config_destroy(metadata);
        free(ruta_metadata);
        return -2;
    }

    for (int i = 0; i < cantidad_bloques; i++) {
        if (!bloques_logicos[i]) break;

        char* bloque_logico = string_duplicate(bloques_logicos[i]);

        // Construir ruta física del bloque
        char* ruta_bloque_fisico = string_from_format("%s/physical_blocks/%s.dat",
                                                      punto_montaje, bloque_logico);
        FILE* bloque_file = fopen(ruta_bloque_fisico, "rb");
        if (!bloque_file) {
            log_error(logger, "##%d - Error abriendo bloque físico %s", id_query, ruta_bloque_fisico);
            free(ruta_bloque_fisico);
            free(bloque_logico);
            continue;
        }

        // Leer contenido completo del bloque físico
        fseek(bloque_file, 0, SEEK_END);
        long tam = ftell(bloque_file);
        rewind(bloque_file);

        void* buffer = malloc(tam);
        fread(buffer, 1, tam, bloque_file);
        fclose(bloque_file);

        // Calcular hash MD5
        char* hash_bloque = crypto_md5(buffer, tam);
        free(buffer);

        if (!hash_bloque) {
            log_error(logger, "##%d - No se pudo calcular hash del bloque %s", id_query, bloque_logico);
            free(ruta_bloque_fisico);
            free(bloque_logico);
            continue;
        }

        // Buscar bloque físico con el mismo hash (deduplicación)
        if (config_has_property(hash_index, hash_bloque)) {
            char* bloque_existente = config_get_string_value(hash_index, hash_bloque);
            if (strcmp(bloque_existente, bloque_logico) != 0) {
                // Deduplicación: liberar bloque actual y reasignar
                marcar_bloque_ocupado(ruta_archivo_hash_index, atoi(bloque_logico), 0); // liberar actual

                log_info(logger,
                         "##%d - %s:%s Bloque Lógico %d se reasigna de %s a %s",
                         id_query, nombre_archivo, nombre_tag, i, bloque_logico, bloque_existente);

                free(bloques_logicos[i]);
                bloques_logicos[i] = string_duplicate(bloque_existente);
            }
        } else {
            // No existe → agregar nuevo hash al índice
            config_set_value(hash_index, hash_bloque, bloque_logico);
            config_save(hash_index);
        }

        free(hash_bloque);
        free(ruta_bloque_fisico);
        free(bloque_logico);
    }

    // Actualizar metadata a estado COMMITED
    config_set_value(metadata, "ESTADO", "COMMITED");
    config_save(metadata);

    pthread_mutex_unlock(&mutex_filesystem);
    pthread_mutex_unlock(&mutex_blocks);

    config_destroy(hash_index);
    config_destroy(metadata);
    free(ruta_metadata);

    log_info(logger, "##%d - Commit de Tag %s:%s finalizado correctamente.", id_query, nombre_archivo, nombre_tag);
    return 0;
}
