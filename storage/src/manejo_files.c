#include <manejo_files.h>

int truncar_archivo(int tamanio_a_truncar,char* nombre_file_a_buscar,char* nombre_tag_a_buscar,int block_size){

    if(tamanio_a_truncar < 0){

        log_error(logger,"No se puede agrandar/achicar el archivo mas del tamanio maximo del mismo, el tamanio maximo del es: %d y el tamanio para truncar es: %d",tamanio_a_truncar,block_size);
        return 1;
     }

     if(tamanio_a_truncar % block_size != 0){

        log_error(logger,"El tamanio a truncar %d no es multiplo del tamanio recibido: %d",tamanio_a_truncar,block_size);
        return 4;
      } 



    if(!existe_directorio(nombre_file_a_buscar)){

        log_error(logger,"No existe el directorio del file enviado %s",nombre_file_a_buscar);

        return 2;

    }

    if(!existe_directorio(nombre_tag_a_buscar)){

        log_error(logger,"No existe el directorio del tag enviado %s",nombre_tag_a_buscar);
        return 3;
        
    }

    t_tag* tag_a_leer = malloc(sizeof(t_tag));

    tag_a_leer = leer_metadata_tag(nombre_tag_a_buscar);

    if(tag_a_leer->estado == COMMITED){

        log_error(logger,"No se puede truncar un File:Tag en estado COMMITED");
        return 5;
     }   

    log_info(logger,"Pasa las validaciones, falta desarrollar TRUNCATE");
     // A desarrollar TRUNCATE


    if(tag_a_leer->tamanio < tamanio_a_truncar){

        int diferencia_tamanio = tamanio_a_truncar - tag_a_leer->tamanio;

        int cant_bloques_logicos_a_generar = diferencia_tamanio / block_size;

        generar_bloques_logicos(cant_bloques_logicos_a_generar,nombre_tag_a_buscar,tag_a_leer->cantidad_bloques_logicos);

        log_info(logger,"Se agrando el tamanio del tag y se crearon %d nuevos bloques logicos dentro del mismo",cant_bloques_logicos_a_generar);
    }


     free(tag_a_leer);

     return 15;


}

/* void leer_metadata_tag(const char* ruta_directorio, t_tag* tag) {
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

*/



t_tag* leer_metadata_tag(const char* ruta_tag) {
    char ruta_metadata[PATH_MAX];
    snprintf(ruta_metadata, sizeof(ruta_metadata), "%s/metadata.config", ruta_tag);

    t_config* metadata = config_create(ruta_metadata);
    if (!metadata) {
        fprintf(stderr, "No se pudo leer metadata.config en %s\n", ruta_metadata);
        return NULL;
    }

    t_tag* tag = malloc(sizeof(t_tag));
    memset(tag, 0, sizeof(t_tag));

    // ---- TAMAÑO ----
    tag->tamanio = (size_t) config_get_int_value(metadata, "TAMAÑO");

    // ---- ESTADO ----
    char* estado_str = config_get_string_value(metadata, "ESTADO");
    if (strcmp(estado_str, "WORK_IN_PROGRESS") == 0)
        tag->estado = WORK_IN_PROGRESS;
    else if (strcmp(estado_str, "COMMITED") == 0)
        tag->estado = COMMITED;
    else
        tag->estado = ERROR;  // Por si se agrega otro valor futuro

    // ---- BLOQUES FÍSICOS ----
    char** bloques_array = config_get_array_value(metadata, "BLOCKS");
    tag->bloques_fisicos_asociados = list_create();

    int i = 0;
    while (bloques_array[i] != NULL) {
        int* bloque = malloc(sizeof(int));
        *bloque = atoi(bloques_array[i]);
        list_add(tag->bloques_fisicos_asociados, bloque);
        i++;
    }
    tag->cantidad_bloques_fisicos = i;

    // ---- BLOQUES LÓGICOS ----
    tag->bloques_logicos = list_create();
    char ruta_logical_blocks[PATH_MAX];
    snprintf(ruta_logical_blocks, sizeof(ruta_logical_blocks), "%s/logical_blocks", ruta_tag);

    DIR* dir = opendir(ruta_logical_blocks);
    if (dir) {
        struct dirent* entry;
        while ((entry = readdir(dir)) != NULL) {
            if (entry->d_name[0] == '.') continue; // Ignorar "." y ".."

            // Crear estructura bloque lógico
            t_bloque_logico* bloque_log = malloc(sizeof(t_bloque_logico));

            // Ruta completa al bloque lógico
            bloque_log->ruta_bloque_logico = string_from_format("%s/%s", ruta_logical_blocks, entry->d_name);

            // Obtener inode con stat
            struct stat info_log;
            stat(bloque_log->ruta_bloque_logico, &info_log);
            bloque_log->inode_fisico = info_log.st_ino;

            // Buscar bloque físico asociado comparando inode
            DIR* dir_storage = opendir(".");  // Asumimos storage en cwd, podés cambiarlo
            struct dirent* file;
            bloque_log->ruta_bloque_fisico = strdup("Desconocido");
            if (dir_storage) {
                struct stat info_fis;
                while ((file = readdir(dir_storage)) != NULL) {
                    if (strstr(file->d_name, ".dat") == NULL) continue;
                    stat(file->d_name, &info_fis);
                    if (info_fis.st_ino == info_log.st_ino) {
                        bloque_log->ruta_bloque_fisico = strdup(file->d_name);
                        break;
                    }
                }
                closedir(dir_storage);
            }

            list_add(tag->bloques_logicos, bloque_log);
        }
        closedir(dir);
    }

    tag->cantidad_bloques_logicos = list_size(tag->bloques_logicos);

    config_destroy(metadata);
    string_array_destroy(bloques_array);
    return tag;
}

void generar_bloques_logicos(int cantidad_bloques_a_generar, char* ruta_tag, int cantidad_bloques_logicos_tag) {


    size_t len_logical = strlen(ruta_tag) + strlen("/logical_blocks") + 1;
    char* ruta_logical_blocks = malloc(len_logical);
    snprintf(ruta_logical_blocks, len_logical, "%s/logical_blocks", ruta_tag);

    // Buscar el directorio "files" dentro de la ruta del tag
    char* pos_files = strstr(ruta_tag, "/files/");
    if (pos_files == NULL) {
        fprintf(stderr, "No se encontró el directorio 'files' en la ruta: %s\n", ruta_tag);
        return;
    }

    // Construir la ruta base (hasta antes de /files/)
    size_t len_base = pos_files - ruta_tag;
    char* ruta_base = malloc(len_base + 1); // +1 para '\0'
    if (!ruta_base) { perror("malloc"); exit(1); }
    strncpy(ruta_base, ruta_tag, len_base);
    ruta_base[len_base] = '\0';

    size_t len = strlen(ruta_base) + strlen("/physical_blocks") + 1;
    char *ruta_physical_blocks = malloc(len);
    snprintf(ruta_physical_blocks, len, "%s/physical_blocks", ruta_base);

    // Ruta completa del bloque físico al que se hará hard link
    char ruta_bloque_fisico[1024];
    snprintf(ruta_bloque_fisico, sizeof(ruta_bloque_fisico), "%s/block0000.dat", ruta_physical_blocks);


    // Crear los nuevos bloques lógicos
    for (int i = 0; i < cantidad_bloques_a_generar; i++) {
        char nombre_bloque[32];
        snprintf(nombre_bloque, sizeof(nombre_bloque), "%06d.dat", cantidad_bloques_logicos_tag + i);

        char ruta_bloque_logico[1024];
        snprintf(ruta_bloque_logico, sizeof(ruta_bloque_logico), "%s/%s", ruta_logical_blocks, nombre_bloque);

        // Crear el hard link

        log_info(logger,"La ruta del bloque logico es: %s y la ruta del bloque fisico a apuntar es: %s",ruta_bloque_logico,ruta_bloque_fisico);

        if (link(ruta_bloque_fisico, ruta_bloque_logico) != 0) {
            log_error(logger,"Error creando hard link %s: %s\n", ruta_bloque_logico, strerror(errno));
        } else {
            printf("Hard link creado: %s -> %s\n", ruta_bloque_logico, ruta_bloque_fisico);
        }
    }

    free(ruta_base);
    free(ruta_physical_blocks);
    free(ruta_logical_blocks);
}