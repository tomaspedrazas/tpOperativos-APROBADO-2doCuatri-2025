#include "tag_file.h"



int taggear_archivo(char* nombre_file_origen,char* nombre_tag_origen,char* nombre_file_destino,char* tag_file_destino,char* ruta_archivo_files,int query_id,char* ruta_bloques_fisicos){


    char* ruta_file_origen = string_duplicate(ruta_archivo_files);

    log_info(logger,"La ruta de los files en el filesystem es %s",ruta_archivo_files);

    log_info(logger,"El nombre del File origen es %s",nombre_file_origen);

    string_append(&ruta_file_origen,"/");
    string_append(&ruta_file_origen,nombre_file_origen);
    log_info(logger,"La ruta a buscar el file es %s",ruta_file_origen);

    char* ruta_tag_origen = string_duplicate(ruta_file_origen);

    string_append(&ruta_tag_origen,"/");
    string_append(&ruta_tag_origen,nombre_tag_origen);
    log_info(logger,"La ruta a buscar el tag es %s",ruta_tag_origen);

     if(!existe_directorio(ruta_file_origen)){

        log_error(logger,"No existe el directorio del file enviado %s",ruta_file_origen);

        free(ruta_file_origen);

        return 2;

    }

    if(!existe_directorio(ruta_tag_origen)){

        log_error(logger,"No existe el directorio del tag enviado %s",ruta_tag_origen);

        free(ruta_file_origen);
        free(ruta_tag_origen);

        return 3;
        
    }

   
    

    char* ruta_tag_destino = string_duplicate(ruta_file_origen);
    string_append(&ruta_tag_destino,"/");
    string_append(&ruta_tag_destino,tag_file_destino);

    if (existe_directorio(ruta_tag_destino))
    {

        log_error(logger,"El FILE:TAG %s:%s ya existe en STORAGE",nombre_file_destino,tag_file_destino);
        return 7;


    }
    

    crear_directorio_tag_destino(ruta_tag_origen,ruta_tag_destino);

    char* ruta_metadata_config_origen = string_duplicate(ruta_tag_origen);
    string_append(&ruta_metadata_config_origen,"/metadata.config");

    char* ruta_metadata_config_destino = string_duplicate(ruta_file_origen);
    string_append(&ruta_metadata_config_destino,"/");
    string_append(&ruta_metadata_config_destino,tag_file_destino);
    string_append(&ruta_metadata_config_destino,"/");
    string_append(&ruta_metadata_config_destino,"metadata.config");

    copiar_metadata_config(ruta_metadata_config_origen,ruta_metadata_config_destino);

    char* ruta_logical_blocks_origen = string_duplicate(ruta_tag_origen);
    string_append(&ruta_logical_blocks_origen,"/");
    string_append(&ruta_logical_blocks_origen,"logical_blocks");

    char* ruta_logical_blocks_destino = string_duplicate(ruta_tag_destino);
    string_append(&ruta_logical_blocks_destino,"/");
    string_append(&ruta_logical_blocks_destino,"logical_blocks");

    pthread_mutex_lock(&mutex_filesystem);
    copiar_bloques_logicos(ruta_logical_blocks_origen, ruta_logical_blocks_destino,query_id,nombre_file_destino,tag_file_destino,ruta_bloques_fisicos);
    pthread_mutex_unlock(&mutex_filesystem);


    log_info(logger,"##<%d> - Tag creado <%s>:<%s>",query_id,nombre_file_destino,tag_file_destino);


    free(ruta_file_origen);
    free(ruta_tag_origen);
    free(ruta_logical_blocks_origen);
    free(ruta_tag_destino);


    return 4;

}


int tag_file(const char* archivo_origen, const char* tag_origen,const char* archivo_destino, const char* tag_destino,int id_query,int retardo_operacion,char* ruta_bloques_fisicos) {

    char ruta_tag_origen[PATH_MAX];
    char ruta_tag_destino[PATH_MAX];

    snprintf(ruta_tag_origen, sizeof(ruta_tag_origen), "%s/%s", archivo_origen, tag_origen);
    snprintf(ruta_tag_destino, sizeof(ruta_tag_destino), "%s/%s", archivo_destino, tag_destino);

    if (!existe_directorio(ruta_tag_origen)) {
        log_error(logger, "##<%d> - Tag inexistente <%s>:<%s>", id_query, archivo_origen, tag_origen);
        return -1;
    }

    if (existe_directorio(ruta_tag_destino)) {
        log_error(logger, "##<%d> - Tag destino ya existe <%s>:<%s>", id_query, archivo_destino, tag_destino);
        return -2;
    }

    pthread_mutex_lock(&mutex_filesystem);
    usleep(retardo_operacion * 1000);

    copiar_directorio(ruta_tag_origen, ruta_tag_destino);

    // actualizar metadata del tag destino
    char*  ruta_metadata = malloc(strlen(ruta_tag_destino) + strlen("/metadata.config") + 1);
    sprintf(ruta_metadata, "%s/metadata.config", ruta_tag_destino);


    actualizar_estado_metadata(ruta_metadata, "WORK_IN_PROGRESS");

    pthread_mutex_unlock(&mutex_filesystem);

    log_info(logger, "##<%d> - Tag creado <%s>:<%s> (copiado de <%s>:<%s>)",
             id_query, archivo_destino, tag_destino, archivo_origen, tag_origen);

    free(ruta_metadata);

    return 0;
}

void copiar_directorio(const char* src, const char* dst) {
    mkdir(dst, 0777);

    DIR* dir = opendir(src);
    if (!dir) {
        perror("Error abriendo directorio fuente");
        return;
    }

    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;

        char ruta_src[PATH_MAX];
        char ruta_dst[PATH_MAX];

        snprintf(ruta_src, sizeof(ruta_src), "%s/%s", src, entry->d_name);
        snprintf(ruta_dst, sizeof(ruta_dst), "%s/%s", dst, entry->d_name);

        struct stat st;
        stat(ruta_src, &st);

        if (S_ISDIR(st.st_mode)) {
            copiar_directorio(ruta_src, ruta_dst);
        } else {
            FILE* origen = fopen(ruta_src, "rb");
            FILE* destino = fopen(ruta_dst, "wb");

            if (origen && destino) {
                char buffer[4096];
                size_t bytes;
                while ((bytes = fread(buffer, 1, sizeof(buffer), origen)) > 0)
                    fwrite(buffer, 1, bytes, destino);
            }

            if (origen) fclose(origen);
            if (destino) fclose(destino);
        }
    }
    closedir(dir);
}

void actualizar_estado_metadata(char* ruta_metadata,char* nuevo_estado) {
    t_config* metadata = config_create(ruta_metadata);
    if (!metadata) {
        perror("Error al abrir metadata.config");
        return;
    }

    config_set_value(metadata, "ESTADO", nuevo_estado);
    config_save(metadata);
    config_destroy(metadata);
}

void crear_directorio_tag_destino(char* ruta_file_destino,char* ruta_tag_destino) {

    if (mkdir(ruta_tag_destino, 0777) == -1 && errno != EEXIST) {
        log_error(logger, "Error creando el directorio del tag destino %s: %s", ruta_tag_destino, strerror(errno));
        return;
    }

    size_t tam_total = strlen(ruta_tag_destino) + strlen("/logical_blocks") + 1;

    char* ruta_logical_blocks = malloc(tam_total);
    sprintf(ruta_logical_blocks, "%s/logical_blocks", ruta_tag_destino);
    mkdir(ruta_logical_blocks, 0777);

    free(ruta_logical_blocks);

    log_info(logger, "Directorio de tag destino creado en %s", ruta_tag_destino);
}


void copiar_metadata_config(char* ruta_metadata_origen,char* ruta_metadata_destino) {
    FILE* origen = fopen(ruta_metadata_origen, "r");
    if (!origen) {
        log_error(logger, "No se pudo abrir metadata origen: %s", ruta_metadata_origen);
        return;
    }

    FILE* destino = fopen(ruta_metadata_destino, "w");
    if (!destino) {
        log_error(logger, "No se pudo crear metadata destino: %s", ruta_metadata_destino);
        fclose(origen);
        return;
    }

    char linea[256];
    while (fgets(linea, sizeof(linea), origen)) {
        if (strstr(linea, "ESTADO=")) {
            fprintf(destino, "ESTADO=WORK_IN_PROGRESS\n");
        } else {
            fputs(linea, destino);
        }
    }

    fclose(origen);
    fclose(destino);
    log_info(logger, "Metadata copiado y modificado correctamente: %s", ruta_metadata_destino);
}


void copiar_bloques_logicos(const char* ruta_logical_blocks_origen, const char* ruta_logical_blocks_destino,int query_id,char* nombre_file,char* nombre_tag,char* ruta_bloques_fisicos) {
    DIR* dir = opendir(ruta_logical_blocks_origen);
    if (!dir) {
        log_error(logger, "No se pudo abrir el directorio de bloques lógicos origen: %s", ruta_logical_blocks_origen);
        return;
    }

    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_type == DT_REG && string_ends_with(entry->d_name, ".dat")) {
            char ruta_origen[PATH_MAX];
            char ruta_destino[PATH_MAX];

            snprintf(ruta_origen, sizeof(ruta_origen), "%s/%s", ruta_logical_blocks_origen, entry->d_name);
            snprintf(ruta_destino, sizeof(ruta_destino), "%s/%s", ruta_logical_blocks_destino, entry->d_name);

            if (link(ruta_origen, ruta_destino) == -1) {
                log_error(logger, "Error creando hard link de %s a %s: %s", ruta_origen, ruta_destino, strerror(errno));
            } else {

                int numero_bloque_logico = obtener_numero_bloque_logico(ruta_origen);

                int numero_bloque_fisico = obtener_numero_bloque_fisico(ruta_origen,ruta_bloques_fisicos);

                log_info(logger, "##<%d> - <%s>:<%s> Se agregó el hard link del bloque lógico <%d> al bloque físico <%d>",query_id,nombre_file,nombre_tag,numero_bloque_logico,numero_bloque_fisico);
            }
        }
    }
    closedir(dir);
}
