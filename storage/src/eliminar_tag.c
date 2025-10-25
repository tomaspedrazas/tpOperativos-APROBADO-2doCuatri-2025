#include "eliminar_tag.h"

// Función auxiliar: eliminar contenido recursivamente de un directorio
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

//Implementación principal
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


void eliminar_hard_link_bloque(char* ruta_tag,int iterador){

    // A DESAROLLAR

    return;

}

bool bloque_en_uso_por_otro_tag(int bloque_fisico){

    // A DESAROLLAR

    return false;

}



