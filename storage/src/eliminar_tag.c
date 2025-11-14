#include "eliminar_tag.h"

// Función auxiliar: eliminar contenido recursivamente de un directorio

/*
static void eliminar_directorio_recursivo(const char* ruta) {
    DIR* dir = opendir(ruta);
    if (!dir) return;

    struct dirent* entry;
    char path[PATH_MAX];

    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;

        snprintf(path, sizeof(path), "%s/%s", ruta, entry->d_name);

        struct stat st;
        if (stat(path, &st) == -1) continue;

        if (S_ISDIR(st.st_mode)) {
            eliminar_directorio_recursivo(path);
            rmdir(path);
        } else {
            unlink(path);
        }
    }

    closedir(dir);
}

*/

//Implementación principal


/*

int eliminar_tag(const char* nombre_archivo, const char* nombre_tag, int id_query,int retardo_operacion) {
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

    int tamanio = config_get_int_value(metadata, "TAMANIO");
    int cantidad_bloques = cantidad_bloques_necesarios(tamanio);

    for (int i = 0; i < cantidad_bloques; i++) {
        int bloque_fisico = obtener_bloque_fisico_por_tag(ruta_tag, i);
        if (bloque_fisico < 0) continue;

        eliminar_hard_link_bloque(ruta_tag, i);
        log_info(logger, "##<%d> - Hard Link eliminado: <%s>:<%s> (Bloque lógico %d -> Físico %d)",
                 id_query, nombre_archivo, nombre_tag, i, bloque_fisico);

        // Si ningún otro tag lo usa, liberarlo en el bitmap
        if (!bloque_en_uso_por_otro_tag(bloque_fisico)) {
            liberar_bloque_fisico(bloque_fisico);
            log_info(logger, "##<%d> - Bloque físico liberado: %d (sin referencias)",
                     id_query, bloque_fisico);
        }
    }

    config_destroy(metadata);

    eliminar_directorio_recursivo(ruta_tag);
    rmdir(ruta_tag);

    pthread_mutex_unlock(&mutex_filesystem);

    log_info(logger, "##<%d> - Eliminado completamente <%s>:<%s>",
             id_query, nombre_archivo, nombre_tag);

    free(ruta_metadata);

    return 0;
}

*/


void eliminar_hard_link_bloque(char* ruta_tag,int iterador){

    // A DESAROLLAR

    return;

}

bool bloque_en_uso_por_otro_tag(int bloque_fisico){

    // A DESAROLLAR

    return false;

}

int eliminar_file_tag(char* nombre_file_a_eliminar,char* nombre_tag_a_eliminar,int query_id,char* ruta_archivo_files,char* ruta_bloques_fisicos,char* ruta_bitmap,int cantidad_bloques_fisicos)
{
    // Construcción de rutas base
    char* ruta_file_a_eliminar = string_duplicate(ruta_archivo_files);
    string_append(&ruta_file_a_eliminar, "/");
    string_append(&ruta_file_a_eliminar, nombre_file_a_eliminar);

    if (!existe_directorio(ruta_file_a_eliminar)) {
        log_error(logger, "No existe el directorio del file enviado %s", ruta_file_a_eliminar);
        free(ruta_file_a_eliminar);
        return 2;
    }

    char* ruta_tag_a_eliminar = string_duplicate(ruta_file_a_eliminar);
    string_append(&ruta_tag_a_eliminar, "/");
    string_append(&ruta_tag_a_eliminar, nombre_tag_a_eliminar);

    if (!existe_directorio(ruta_tag_a_eliminar)) {
        log_error(logger, "No existe el directorio del tag enviado %s", ruta_tag_a_eliminar);
        free(ruta_file_a_eliminar);
        free(ruta_tag_a_eliminar);
        return 3;
    }

    // --- Obtener ruta a logical_blocks ---
    char* ruta_logical_blocks = string_duplicate(ruta_tag_a_eliminar);
    string_append(&ruta_logical_blocks, "/logical_blocks");

    pthread_mutex_lock(&mutex_filesystem);
    DIR* dir = opendir(ruta_logical_blocks);
    if (!dir) {
        log_error(logger, "No se pudo abrir el directorio logical_blocks en %s", ruta_logical_blocks);
        free(ruta_file_a_eliminar);
        free(ruta_tag_a_eliminar);
        free(ruta_logical_blocks);
        return 3;
    }

    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_type == DT_REG) {  // solo archivos
            char ruta_bloque_logico[PATH_MAX];
            snprintf(ruta_bloque_logico, sizeof(ruta_bloque_logico), "%s/%s", ruta_logical_blocks, entry->d_name);

            // Convertir nombre de archivo a número de bloque
            int numero_bloque_fisico = atoi(entry->d_name);

            // Verificamos si el bloque físico existe
            char ruta_bloque_fisico[PATH_MAX];
            snprintf(ruta_bloque_fisico, sizeof(ruta_bloque_fisico), "%s/block%04d.dat", ruta_bloques_fisicos, numero_bloque_fisico);

            struct stat st;
            if (stat(ruta_bloque_fisico, &st) == -1) {
                log_warning(logger, "Bloque físico %s no encontrado, se omite.", ruta_bloque_fisico);
                continue;
            }

            // Eliminamos el bloque lógico (unlink del hardlink)
            if (unlink(ruta_bloque_logico) == 0) {
                log_info(logger, "Eliminado bloque lógico: %s", ruta_bloque_logico);
            } else {
                log_warning(logger, "No se pudo eliminar el bloque lógico %s", ruta_bloque_logico);
            }

            log_info(logger,"El numero de bloque fisico a liberar es %d donde el bloque logico que lo esta referenciado que se esta eliminando es %s",numero_bloque_fisico,ruta_bloque_logico);

            // Si el bloque físico ya no está referenciado, lo marcamos libre
            if (!bloque_fisico_esta_referenciado(ruta_archivo_files, numero_bloque_fisico) && numero_bloque_fisico != 0) {
                marcar_bloque_libre(ruta_bitmap, numero_bloque_fisico, cantidad_bloques_fisicos);

                log_info(logger, "##<%d> - Bloque Físico Liberado - Número de Bloque: <%d>",query_id,numero_bloque_fisico);
            }
        }
    }

    closedir(dir);

    // Finalmente eliminamos el directorio del Tag completo
    char comando[PATH_MAX];
    snprintf(comando, sizeof(comando), "rm -rf %s", ruta_tag_a_eliminar);
    system(comando);
    pthread_mutex_unlock(&mutex_filesystem);

    log_info(logger,"##<%d> - Tag Eliminado <%s>:<%s>",query_id,nombre_file_a_eliminar,nombre_tag_a_eliminar);

    free(ruta_file_a_eliminar);
    free(ruta_tag_a_eliminar);
    free(ruta_logical_blocks);

    return 15;
}



