#include "tag_file.h"

static void copiar_directorio(const char* src, const char* dst);
static void actualizar_estado_metadata(const char* ruta_metadata, const char* nuevo_estado);

int tag_file(const char* archivo_origen, const char* tag_origen,
             const char* archivo_destino, const char* tag_destino,
             int id_query) {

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
    char ruta_metadata[PATH_MAX];
    snprintf(ruta_metadata, sizeof(ruta_metadata), "%s/metadata.config", ruta_tag_destino);
    actualizar_estado_metadata(ruta_metadata, "WORK_IN_PROGRESS");

    pthread_mutex_unlock(&mutex_filesystem);

    log_info(logger, "##<%d> - Tag creado <%s>:<%s> (copiado de <%s>:<%s>)",
             id_query, archivo_destino, tag_destino, archivo_origen, tag_origen);

    return 0;
}

static void copiar_directorio(const char* src, const char* dst) {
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

static void actualizar_estado_metadata(const char* ruta_metadata, const char* nuevo_estado) {
    t_config* metadata = config_create(ruta_metadata);
    if (!metadata) {
        perror("Error al abrir metadata.config");
        return;
    }

    config_set_value(metadata, "ESTADO", nuevo_estado);
    config_save(metadata);
    config_destroy(metadata);
}
