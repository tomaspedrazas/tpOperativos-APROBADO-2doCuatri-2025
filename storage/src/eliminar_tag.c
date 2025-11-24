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



int eliminar_file_tag(char* nombre_file_a_eliminar,char* nombre_tag_a_eliminar,int query_id)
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

    char* ruta_metadata_tag = string_duplicate((ruta_tag_a_eliminar));
    string_append(&ruta_metadata_tag,"/metadata.config");

    t_config* config_metadata = config_create(ruta_metadata_tag);

    if(config_metadata == NULL){

    log_error(logger,"No se pudo abrir el metadata.config del FILE:TAG en la ruta %s",ruta_metadata_tag);
    return 4;

    }

    char** bloques_fisicos_asociados = config_get_array_value(config_metadata,"BLOCKS");

    for(int i = 0;i < string_array_size(bloques_fisicos_asociados);i++){

        char* bloque_fisico_asociado = bloques_fisicos_asociados[i];

        char* ruta_bloque_fisico = string_duplicate(ruta_archivo_bloques_fisicos);
        string_append(&ruta_bloque_fisico,"/");
        string_append(&ruta_bloque_fisico,formatear_block(bloque_fisico_asociado));
        string_append(&ruta_bloque_fisico,".dat");

        char* ruta_bloque_logico = string_duplicate(ruta_logical_blocks);
        string_append(&ruta_bloque_logico,"/");
        string_append(&ruta_bloque_logico,nombre_bloque_logico(i));

        //Borro los hard_link hacia los bloques fisicos asi decremento el contador

        eliminar_hard_link(ruta_bloque_logico);

        log_info(logger,"Se elimino el hard_link del bloque logico %d que esta asociado",i);

        //Chequeo si es el bloque fisico ya no tiene hard_link asociados, en caso que no tenga lo marco libre en el bitmap

        if (bloque_fisico_en_uso(ruta_bloque_fisico) == false)
        {
            pthread_mutex_lock(&mutex_bitmap);
            marcar_bloque_libre(ruta_archivo_bitmap,atoi(bloque_fisico_asociado),cantidad_bloques);
            pthread_mutex_unlock(&mutex_bitmap);

            log_info(logger,"##<%d> - Bloque Físico Liberado - Número de Bloque: <%d>",query_id,atoi(bloque_fisico_asociado));

        }
        

         free(bloque_fisico_asociado);
         free(ruta_bloque_fisico);
         free(ruta_bloque_logico);

    }


     char comando[PATH_MAX];
     snprintf(comando, sizeof(comando), "rm -rf %s", ruta_tag_a_eliminar);

     pthread_mutex_lock(&mutex_filesystem);
     system(comando);
     pthread_mutex_unlock(&mutex_filesystem);

     log_info(logger,"##<%d> - Tag Eliminado <%s>:<%s>",query_id,nombre_file_a_eliminar,nombre_tag_a_eliminar);

     config_destroy(config_metadata);

     free(ruta_file_a_eliminar);
     free(ruta_tag_a_eliminar);
     free(ruta_logical_blocks);

    return 15;
}


bool bloque_fisico_en_uso(char* ruta_bloque_fisico){

struct stat st;

    if (stat(ruta_bloque_fisico, &st) == -1)
    {

    log_error(logger, "Error haciendo stat al bloque físico %s", ruta_bloque_fisico);
    }

    if (st.st_nlink < 2)
    {

    return false;

    }

    else
    {

    return true;

    }

 }

