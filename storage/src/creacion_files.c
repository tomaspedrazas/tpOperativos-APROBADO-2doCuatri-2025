#include <creacion_files.h>

void crear_metadata(const char* ruta_metadata, const char* estado, const int* bloques, int cantidad_bloques, size_t tamanio) {
    FILE* file = fopen(ruta_metadata, "w");
    if (!file) {
        perror("Error creando metadata.config");
        exit(EXIT_FAILURE);
    }

    fprintf(file, "TAMAÑO=%zu\n", tamanio);
    fprintf(file, "BLOCKS=[");

    for (int i = 0; i < cantidad_bloques; i++) {
        fprintf(file, "%d", bloques[i]);
        if (i < cantidad_bloques - 1) fprintf(file, ",");
    }

    fprintf(file, "]\n");
    fprintf(file, "ESTADO=%s\n", estado);
    fclose(file);
}

void crear_logical_blocks(const char* dir_logical, const int* bloques, int cantidad_bloques) {
    for (int i = 0; i < cantidad_bloques; i++) {
        char path_link[256], path_fisico[256];

        snprintf(path_link, sizeof(path_link), "%s/%06d.dat", dir_logical, i);
        snprintf(path_fisico, sizeof(path_fisico), "./physical_blocks/block%04d.dat", bloques[i]);

        if (link(path_fisico, path_link) != 0) {
            perror("Error creando hardlink");
        }
    }
}

void crear_archivo_inicial(char* ruta_archivo_inicial,int tamanio_bloque,int cantidad_bloques,char* ruta_del_bitmap,char* ruta_del_primer_bloque){


t_archivo* archivo_inicial = malloc(sizeof(t_archivo));

// Completar_ruta_archivo

archivo_inicial->nombre = malloc(strlen(ruta_archivo_inicial) + 1); // +1 para el '\0'

strcpy(archivo_inicial->nombre,ruta_archivo_inicial);

printf("La ruta del archivo inicial es: %s \n",archivo_inicial->nombre);

char* ruta_tag = string_duplicate(ruta_archivo_inicial);

string_append(&ruta_tag,"/BASE");

t_tag* tag_inicial =  malloc(sizeof(t_tag));

tag_inicial = crear_tag_inicial(ruta_tag,tamanio_bloque,cantidad_bloques);

archivo_inicial->tags_archivo = list_create();

list_add(archivo_inicial->tags_archivo,tag_inicial);

crear_archivo_inicial_en_directorio_files(archivo_inicial,tag_inicial,cantidad_bloques,ruta_del_bitmap,ruta_del_primer_bloque,tamanio_bloque);

free(tag_inicial);

free(archivo_inicial);


}

t_tag* crear_tag_inicial(char* ruta_tag,int tamanio_bloque,int cantidad_bloques){

t_tag* tag_archivo_inicial = malloc(sizeof(t_tag));

tag_archivo_inicial->nombre_tag = malloc(strlen(ruta_tag) + 1); // +1 para el '\0'

strcpy(tag_archivo_inicial->nombre_tag,ruta_tag); //Completar nombre tag en estructura tag

log_info(logger,"Pasa despues de asignar el nombre del TAG inicial");

tag_archivo_inicial->estado = COMMITED; //Agregar estado en el TAG 

tag_archivo_inicial->tamanio = tamanio_bloque;

log_info(logger,"Pasa despues de asignar el tamanio del TAG inicial");

//list_add_in_index(tag_archivo_inicial->bloques_fisicos_asociados,0,&(lista_bloques[0])); //Agregar bloque en la posicion 0

crear_lista_bloques(cantidad_bloques);


t_bloque_fisico* bloque_fisico_asociado = malloc(sizeof(t_bloque_fisico));


bloque_fisico_asociado = list_get(lista_bloques,0);

tag_archivo_inicial->bloques_fisicos_asociados = list_create();

log_info(logger,"Crea la lista para asignar los bloques fisicos");

list_add_in_index(tag_archivo_inicial->bloques_fisicos_asociados, 0, bloque_fisico_asociado);

printf("El primer bloque agregado al archivo %s es: %s ",tag_archivo_inicial->nombre_tag,bloque_fisico_asociado->nombre);

tag_archivo_inicial->cantidad_bloques_logicos = 1;

return tag_archivo_inicial;

}


void crear_archivo_inicial_en_directorio_files(t_archivo* archivo_inicial,t_tag* tag_inicial,int cantidad_bloques,char* ruta_del_bitmap,char* ruta_del_primer_bloque,int tamanio_bloque){

    //Crea el Directorio del Initial File

    if (mkdir(archivo_inicial->nombre, 0755) == -1) {
        perror("No se pudo crear el directorio de bloques fisicos");
        exit(EXIT_FAILURE);
    }

    printf("Se genero el archivo %s en el filesystem \n",archivo_inicial->nombre);

    //Crea el directorio del Tag


    if(mkdir(tag_inicial->nombre_tag, 0755) == -1) {
        perror("No se pudo crear el directorio de bloques fisicos");
        exit(EXIT_FAILURE);

        printf("Se creo el tag %s en el archivo %s \n",tag_inicial->nombre_tag,archivo_inicial->nombre);

    }

    //Generar metadata.config

    generar_metadata_config(tag_inicial->nombre_tag,tag_inicial);

    //Actualizar bitmap con la ocupacion del bloque 0

    marcar_bloque_ocupado_en_bitmap(ruta_del_bitmap,0,cantidad_bloques);


    //Escribir sobre el bloque 0

    llenar_bloque_inicial_con_ceros(ruta_del_primer_bloque,tamanio_bloque);

    // Crear hard link sobre bloque llenado

    char* ruta_tag_base_logical_blocks = string_duplicate(tag_inicial->nombre_tag);

    string_append(&ruta_tag_base_logical_blocks ,"/logical_blocks");

    if(mkdir(ruta_tag_base_logical_blocks, 0755) == -1) {
        perror("No se pudo crear el directorio de bloques fisicos");
        exit(EXIT_FAILURE);

        printf("Se creo el tag %s en el archivo %s \n",tag_inicial->nombre_tag,archivo_inicial->nombre);

    }

    char* ruta_destino_archivo = string_duplicate(ruta_tag_base_logical_blocks);

    string_append(&ruta_destino_archivo,"/00000.dat");

    crear_hard_link(ruta_del_primer_bloque,ruta_destino_archivo);

}   


void generar_metadata_config(const char* directorio, t_tag* tag) {
    if (!directorio || !tag) return;

    // Armamos la ruta completa
    char ruta[512];
    snprintf(ruta, sizeof(ruta), "%s/metadata.config", directorio);

    FILE* archivo = fopen(ruta, "w");
    if (!archivo) {
        perror("Error al crear metadata.config");
        return;
    }

    // Escribimos TAMAÑO
    fprintf(archivo, "TAMANIO=%zu\n", tag->tamanio);

    // Escribimos BLOCKS en formato [x,y,z]
    fprintf(archivo, "BLOCKS=[");
    for (int i = 0; i < tag->cantidad_bloques_logicos; i++) {
        int* bloque = (int*) list_get(tag->bloques_fisicos_asociados, i);
        fprintf(archivo, "%d", *bloque);
        if (i < tag->cantidad_bloques_logicos - 1) {
            fprintf(archivo, ",");
        }
    }
    fprintf(archivo, "]\n");

    // Escribimos ESTADO
    fprintf(archivo, "ESTADO=%s\n", estado_tag_to_string(tag->estado));

    fclose(archivo);
}


void marcar_bloque_ocupado_en_bitmap(const char* ruta_bitmap, int bloque_num,int cantidad_bloques) {
    if (bloque_num < 0 || bloque_num >= cantidad_bloques) {
        fprintf(stderr, "Bloque %d fuera de rango\n", bloque_num);
        return;
    }

    int tamanio_bytes = (cantidad_bloques + 7) / 8;

    FILE* archivo = fopen(ruta_bitmap, "rb+");
    if (!archivo) {
        perror("Error abriendo archivo bitmap");
        return;
    }

    int fd = fileno(archivo);

    void* bitmap_mem = mmap(NULL, tamanio_bytes, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (bitmap_mem == MAP_FAILED) {
        perror("Error en mmap");
        fclose(archivo);
        return;
    }

    t_bitarray* bitmap = bitarray_create_with_mode(bitmap_mem, tamanio_bytes, LSB_FIRST);

    bitarray_set_bit(bitmap, bloque_num);  // 1 = ocupado

    if (msync(bitmap_mem, tamanio_bytes, MS_SYNC) == -1) {
        perror("Error sincronizando con msync");
    }

    bitarray_destroy(bitmap);
    munmap(bitmap_mem, tamanio_bytes);
    fclose(archivo);

    printf("Bloque %d marcado como OCUPADO (1)\n", bloque_num);
}


void llenar_bloque_inicial_con_ceros(const char* ruta_bloque, int tamanio_bloque) {
    FILE* archivo = fopen(ruta_bloque, "rb+");  // abrimos en lectura/escritura SIN truncar
    if (!archivo) {
        perror("Error abriendo archivo de bloque");
        exit(EXIT_FAILURE);
    }

    // Creamos un buffer lleno de '0'
    char* buffer = malloc(tamanio_bloque);
    if (!buffer) {
        perror("Error al reservar memoria");
        fclose(archivo);
        exit(EXIT_FAILURE);
    }

    memset(buffer, '0', tamanio_bloque);  // llenamos con '0'

    fseek(archivo, 0, SEEK_SET);  // nos aseguramos de escribir desde el inicio
    size_t escritos = fwrite(buffer, 1, tamanio_bloque, archivo);
    if (escritos != tamanio_bloque) {
        fprintf(stderr, "Error: no se pudo escribir el bloque completo\n");
    }

    fflush(archivo);  // forzamos escritura en disco
    free(buffer);
    fclose(archivo);

    printf("Bloque '%s' llenado con %d bytes de '0'\n", ruta_bloque, tamanio_bloque);
}


bool crear_hard_link(char* ruta_fisica,char* ruta_logica) {
    // ruta_fisica: /.../physical_blocks/block0001.dat  (debe EXISTIR)
    // ruta_logica : /.../files/FILE/TAG/logical_blocks/000000.dat  (debe NO EXISTIR)
    if (link(ruta_fisica, ruta_logica) == -1) {
        log_error(logger, "Error creando hard link de '%s' a '%s': %s",
                  ruta_fisica, ruta_logica, strerror(errno));
        return false;
    }
    // log_info(logger, "Hard link creado: %s -> %s", ruta_logica, ruta_fisica);
    return true;
}

int crear_file_en_directorio(t_archivo* archivo, const char* ruta_file,int retardo_operacion_entero,int id_query) {
    if (archivo == NULL || archivo->nombre == NULL || list_get(archivo->tags_archivo, 0) == NULL) {
        fprintf(stderr, "Error: archivo o tag no válidos.\n");
        return 8;
    }

    char ruta_archivo[PATH_MAX];

    // Copiamos ruta_file a ruta_archivo
    strncpy(ruta_archivo, ruta_file, sizeof(ruta_archivo) - 1);
    ruta_archivo[sizeof(ruta_archivo) - 1] = '\0';

    // Concatenamos '/' y el nombre del archivo
    if (strlen(ruta_archivo) + 1 + strlen(archivo->nombre) >= sizeof(ruta_archivo)) {
        fprintf(stderr, "Error: ruta del archivo demasiado larga.\n");
        return 2;
    }
    strncat(ruta_archivo, "/", sizeof(ruta_archivo) - strlen(ruta_archivo) - 1);
    strncat(ruta_archivo, archivo->nombre, sizeof(ruta_archivo) - strlen(ruta_archivo) - 1);

    // Chequear si el archivo ya existe
    if (existe_directorio(ruta_archivo)) {
       log_error(logger,"Error: el archivo '%s' ya existe en el filesystem.\n", archivo->nombre);
       
        return 3;
    }

    // Crear el directorio del archivo

    // Obtener el tag a crear
    t_tag* tag_a_crear = list_get(archivo->tags_archivo, 0);

    char ruta_tag[PATH_MAX];
    strncpy(ruta_tag, ruta_archivo, sizeof(ruta_tag) - 1);
    ruta_tag[sizeof(ruta_tag) - 1] = '\0';

    // Concatenamos '/' y el nombre del tag
    if (strlen(ruta_tag) + 1 + strlen(tag_a_crear->nombre_tag) >= sizeof(ruta_tag)) {
        fprintf(stderr, "Error: ruta del tag demasiado larga.\n");
        return 4;
    }
    strncat(ruta_tag, "/", sizeof(ruta_tag) - strlen(ruta_tag) - 1);
    strncat(ruta_tag, tag_a_crear->nombre_tag, sizeof(ruta_tag) - strlen(ruta_tag) - 1);

    // Chequear si el tag ya existe
    if (existe_directorio(ruta_tag)) {
        log_error(logger,"Error: el tag '%s' ya existe dentro de '%s'.\n",
               tag_a_crear->nombre_tag, archivo->nombre);

        
        return 5;
    }

    pthread_mutex_lock(&mutex_filesystem);
     // Crear el directorio del archivo
    crear_directorio_si_no_existe(ruta_archivo);
    // Crear el directorio del tag
    crear_directorio_si_no_existe(ruta_tag);
    // Genera el metadata.config dentro de la ruta del tag
    generar_metadata_config_archivo_nuevo(ruta_tag,tag_a_crear);
    pthread_mutex_unlock(&mutex_filesystem);

    printf("Estructura creada exitosamente:\n");
    printf("Se creo el archivo %s \n", archivo->nombre);
    printf("Se creo el tag %s \n", tag_a_crear->nombre_tag);

    log_info(logger,"##<%d> - File Creado <%s>:<%s>",id_query,archivo->nombre,tag_a_crear->nombre_tag);
    log_info(logger,"##<%d> - Tag creado <%s>:<%s>",id_query,archivo->nombre,tag_a_crear->nombre_tag);

    return 6;
}


bool existe_directorio(const char* ruta) {
    struct stat st = {0};
    return (stat(ruta, &st) == 0 && S_ISDIR(st.st_mode));
}

void crear_directorio_si_no_existe(const char* ruta) {
    struct stat st = {0};
    if (stat(ruta, &st) == -1) {
        if (mkdir(ruta, 0777) == -1) {
            perror("Error al crear directorio");
        }
    }
}


void generar_metadata_config_archivo_nuevo(const char* directorio, t_tag* tag){
if (!directorio || !tag) return;

    // Armamos la ruta completa
    char ruta[512];
    snprintf(ruta, sizeof(ruta), "%s/metadata.config", directorio);

    FILE* archivo = fopen(ruta, "w");
    if (!archivo) {
        perror("Error al crear metadata.config");
        return;
    }

    // Escribimos TAMAÑO
    fprintf(archivo, "TAMANIO=%zu\n", tag->tamanio);

    // Escribimos BLOCKS en formato [x,y,z]
    fprintf(archivo, "BLOCKS=[]\n");
    

    // Escribimos ESTADO
    fprintf(archivo, "ESTADO=%s\n", estado_tag_to_string(tag->estado));

    fclose(archivo);

}

bool eliminar_hard_link(char* ruta_bloque_logico) {
    if (unlink(ruta_bloque_logico) == -1) {
        if (errno == ENOENT) {
            log_warning(logger, "Intentaron eliminar hard link inexistente: %s", ruta_bloque_logico);
            return true; // considerar OK si no existía
        }
        log_error(logger, "Error al eliminar el hard link del bloque lógico %s: %s",
                  ruta_bloque_logico, strerror(errno));
        return false;
    }
    log_info(logger, "Hard link eliminado: %s", ruta_bloque_logico);
    return true;
}

int obtener_numero_bloque_logico(const char* ruta_bloque_logico) {
    // Buscar el último '/'
    const char* nombre_archivo = strrchr(ruta_bloque_logico, '/');
    if (nombre_archivo == NULL)
        nombre_archivo = ruta_bloque_logico;  // No hay '/', usar todo el string
    else
        nombre_archivo++;  // Avanzar después del '/'

    // Copiar el número antes del ".dat"
    char numero_str[32];
    strncpy(numero_str, nombre_archivo, sizeof(numero_str));
    numero_str[sizeof(numero_str) - 1] = '\0';

    // Buscar el punto y cortarlo
    char* punto = strchr(numero_str, '.');
    if (punto != NULL)
        *punto = '\0';

    // Convertir a entero
    return atoi(numero_str);
}


int obtener_numero_bloque_fisico(const char* ruta_bloque_logico, const char* ruta_bloques_fisicos) {
    struct stat info_link;
    if (stat(ruta_bloque_logico, &info_link) == -1) {
        perror("Error obteniendo info del bloque lógico con stat");
        return -1;
    }

    DIR* dir = opendir(ruta_bloques_fisicos);
    if (!dir) {
        perror("Error abriendo directorio de bloques físicos");
        return -1;
    }

    struct dirent* entry;
    struct stat info_fisico;
    int numero_bloque_fisico = -1;

    // Recorremos todos los archivos en el directorio de bloques físicos
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_type == DT_REG && string_ends_with(entry->d_name, ".dat")) {
            char ruta_bloque_fisico[PATH_MAX];
            snprintf(ruta_bloque_fisico, sizeof(ruta_bloque_fisico), "%s/%s", ruta_bloques_fisicos, entry->d_name);

            if (stat(ruta_bloque_fisico, &info_fisico) == -1)
                continue;

            // Comparamos los inodos → si coinciden, es el mismo archivo físico
            if (info_fisico.st_ino == info_link.st_ino) {
                // El nombre del bloque físico suele ser "blockXXXX.dat"
                const char* ptr_num = strstr(entry->d_name, "block");
                if (ptr_num) {
                    numero_bloque_fisico = atoi(ptr_num + 5);  // salta "block"
                } else {
                    // Si no contiene "block", quitamos la extensión y convertimos igual
                    char base[256];
                    strncpy(base, entry->d_name, sizeof(base));
                    base[sizeof(base) - 1] = '\0';
                    char* punto = strrchr(base, '.');
                    if (punto) *punto = '\0';
                    numero_bloque_fisico = atoi(base);
                }
                break; // encontrado
            }
        }
    }

    closedir(dir);
    return numero_bloque_fisico;
}

bool existe_archivo(char* ruta) {
    struct stat st;
    return (stat(ruta, &st) == 0 && S_ISREG(st.st_mode));
}




