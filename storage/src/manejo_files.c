#include <manejo_files.h>

int truncar_archivo(int tamanio_a_truncar,char* nombre_file_a_buscar,char* nombre_tag_a_buscar,int block_size,char* ruta_storage,int cantidad_bloques_fisicos,int query_id,char* ruta_file){

    char* ruta_file_a_buscar = string_duplicate(ruta_file);
    string_append(&ruta_file_a_buscar,"/");
    string_append(&ruta_file_a_buscar,nombre_file_a_buscar);
    log_info(logger,"La ruta a buscar el file es %s",ruta_file_a_buscar);

    char* ruta_tag_a_buscar = string_duplicate(ruta_file_a_buscar);
    string_append(&ruta_tag_a_buscar,"/");
    string_append(&ruta_tag_a_buscar,nombre_tag_a_buscar);
    log_info(logger,"La ruta a buscar el tag es %s",ruta_tag_a_buscar);


     if(tamanio_a_truncar % block_size != 0){

        log_error(logger,"El tamanio a truncar %d no es multiplo del tamanio recibido: %d",tamanio_a_truncar,block_size);
        return 4;
      } 



    if(!existe_directorio(ruta_file_a_buscar)){

        log_error(logger,"No existe el directorio del file enviado %s",nombre_file_a_buscar);

        return 2;

    }

    if(!existe_directorio(ruta_tag_a_buscar)){

        log_error(logger,"No existe el directorio del tag enviado %s",ruta_tag_a_buscar);
        return 3;
        
    }

    char* ruta_metadata_config = string_duplicate(ruta_tag_a_buscar);
    string_append(&ruta_metadata_config,"/metadata.config");


    char* ruta_bitmap = string_duplicate(ruta_storage);
    string_append(&ruta_bitmap,"/bitmap.bin");

    char* ruta_bloques_fisicos = string_duplicate(ruta_storage);
    string_append(&ruta_bloques_fisicos,"/physical_blocks");


    t_tag* tag_a_leer = malloc(sizeof(t_tag));

    tag_a_leer = leer_metadata_tag(ruta_tag_a_buscar,ruta_storage);


    if(tag_a_leer->estado == COMMITED){

        log_error(logger,"No se puede truncar un File:Tag en estado COMMITED");
        return 5;
     }
 


     log_info(logger,"El tamanio en el metadata.config del TAG es %d y el tamanio a truncar es %d",(int) tag_a_leer->tamanio,tamanio_a_truncar);

    //Caso que el tamanio leido del metadata.config sea menor que el tamanio a truncar(Se agranda el tag)
    if(tag_a_leer->tamanio < tamanio_a_truncar){

        int diferencia_tamanio = tamanio_a_truncar - tag_a_leer->tamanio;

        int cant_bloques_logicos_a_generar = diferencia_tamanio / block_size;

        pthread_mutex_lock(&mutex_filesystem);
        generar_bloques_logicos(cant_bloques_logicos_a_generar,ruta_tag_a_buscar,tag_a_leer->cantidad_bloques_logicos,query_id,nombre_file_a_buscar,nombre_tag_a_buscar);

        log_info(logger,"Se agrando el tamanio del tag y se crearon %d nuevos bloques logicos dentro del mismo",cant_bloques_logicos_a_generar);

        log_info(logger,"La ruta del metadata.config a leer del TAG es %s",ruta_metadata_config);

        actualizar_tamanio_metadata(ruta_metadata_config,tamanio_a_truncar);
        pthread_mutex_unlock(&mutex_filesystem);

        log_info(logger,"##<%d> - File Truncado <%s:<%s> - Tamaño: <%d>",query_id,nombre_file_a_buscar,nombre_tag_a_buscar,tamanio_a_truncar);

    }

    //Caso que el tamanio leido del metadata.config sea mayor que el tamanio a truncar(Se achica el tag)
    if(tag_a_leer->tamanio > tamanio_a_truncar){

        int diferencia_tamanio = tag_a_leer->tamanio - tamanio_a_truncar;

        int cant_bloques_logicos_a_eliminar = diferencia_tamanio / block_size;

        pthread_mutex_lock(&mutex_filesystem);
        eliminar_bloques_logicos(cant_bloques_logicos_a_eliminar,ruta_tag_a_buscar,tag_a_leer->cantidad_bloques_logicos,ruta_bloques_fisicos,ruta_bitmap,cantidad_bloques_fisicos,query_id);
        actualizar_tamanio_metadata(ruta_metadata_config,tamanio_a_truncar);
        pthread_mutex_unlock(&mutex_filesystem);

        log_info(logger,"Se achico el tamanio del tag y se eliminaron %d bloques logicos dentro del mismo y el tamanio final es %d",cant_bloques_logicos_a_eliminar,tamanio_a_truncar);

        log_info(logger,"##<%d> - File Truncado <%s:<%s> - Tamaño: <%d>",query_id,nombre_file_a_buscar,nombre_tag_a_buscar,tamanio_a_truncar);

    }

    if(tag_a_leer->tamanio == tamanio_a_truncar){

        return 18;


    }


     free(tag_a_leer);
     free(ruta_metadata_config);
     free(ruta_bitmap);

     return 15;


}



t_tag* leer_metadata_tag(const char* ruta_tag,char* ruta_storage) {
    // Crear estructura base
    t_tag* tag = malloc(sizeof(t_tag));
    tag->nombre_tag = string_duplicate(strrchr(ruta_tag, '/') + 1);
    tag->bloques_logicos = list_create();
    tag->bloques_fisicos_asociados = list_create();
    tag->cantidad_bloques_logicos = 0;
    tag->cantidad_bloques_fisicos = 0;

    // ---- Leer metadata.config ----
    char* ruta_metadata = string_from_format("%s/metadata.config", ruta_tag);
    FILE* archivo = fopen(ruta_metadata, "r");
    if (!archivo) {
        perror("Error abriendo metadata.config");
        free(tag);
        free(ruta_metadata);
        return NULL;
    }

    char linea[256];
    while (fgets(linea, sizeof(linea), archivo)) {
        if (string_starts_with(linea, "TAMANIO=")) {
            tag->tamanio = atoi(linea + 8);
        } else if (string_starts_with(linea, "BLOCKS=")) {
             char* lista_bloques = string_substring_from(linea, 7);
             string_trim(&lista_bloques);    

              // Sacamos los corchetes [ ]
            if (lista_bloques[0] == '[')
                memmove(lista_bloques, lista_bloques + 1, strlen(lista_bloques)); // corre 1 carácter a la izquierda
            if (lista_bloques[strlen(lista_bloques) - 1] == ']')
                lista_bloques[strlen(lista_bloques) - 1] = '\0';
            
             char** bloques = string_split(lista_bloques, ",");

            for (int i = 0; bloques[i] != NULL; i++) {
                int nro_bloque = atoi(bloques[i]);
                list_add(tag->bloques_fisicos_asociados, (void*)(intptr_t)nro_bloque);
                tag->cantidad_bloques_fisicos++;
                }

            string_array_destroy(bloques);
            free(lista_bloques);
        } else if (string_starts_with(linea, "ESTADO=")) {
            char* estado_str = string_substring_from(linea, 7);
            string_trim(&estado_str);

            if (string_equals_ignore_case(estado_str, "WORK_IN_PROGRESS"))
                tag->estado = WORK_IN_PROGRESS;
            else if (string_equals_ignore_case(estado_str, "COMMITED"))
                tag->estado = COMMITED;
            else
                tag->estado = ERROR;

            free(estado_str);
        }
    }
    fclose(archivo);
    free(ruta_metadata);

    // ---- Buscar bloques lógicos ----
    char* ruta_logical_blocks = string_from_format("%s/logical_blocks", ruta_tag);
    DIR* dir = opendir(ruta_logical_blocks);
    if (!dir) {
        perror("Error abriendo logical_blocks");
        free(ruta_logical_blocks);
        return tag;
    }

    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_type == DT_REG && string_ends_with(entry->d_name, ".dat")) {
            t_bloque_logico* bloque = malloc(sizeof(t_bloque_logico));

            bloque->ruta_bloque_logico = string_from_format("%s/%s", ruta_logical_blocks, entry->d_name);

            struct stat info_logico;
            if (stat(bloque->ruta_bloque_logico, &info_logico) == 0) {
                // Buscar qué bloque físico tiene el mismo inode
                DIR* dir_phys = opendir(string_from_format("%s/physical_blocks", ruta_storage));
                struct dirent* entry_phys;

                while ((entry_phys = readdir(dir_phys)) != NULL) {
                    if (entry_phys->d_type == DT_REG && string_ends_with(entry_phys->d_name, ".dat")) {
                        char* ruta_bloque_fisico = string_from_format("%s/physical_blocks/%s", ruta_storage, entry_phys->d_name);
                        struct stat info_fisico;

                        if (stat(ruta_bloque_fisico, &info_fisico) == 0) {
                            if (info_fisico.st_ino == info_logico.st_ino) {
                                bloque->ruta_bloque_fisico = ruta_bloque_fisico;
                                bloque->numero_bloque_fisico = atoi(entry_phys->d_name);
                                break;
                            }
                        }
                        free(ruta_bloque_fisico);
                    }
                }
                closedir(dir_phys);
            }

            list_add(tag->bloques_logicos, bloque);
            tag->cantidad_bloques_logicos++;
        }
    }

    closedir(dir);
    free(ruta_logical_blocks);

    

    return tag;
}

void generar_bloques_logicos(int cantidad_bloques_a_generar, char* ruta_tag, int cantidad_bloques_logicos_tag,int query_id,char* nombre_file_a_buscar,char* nombre_tag_a_buscar) {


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

    // Crear el directorio logical_blocks si no existe
    struct stat st = {0};
    if (stat(ruta_logical_blocks, &st) == -1) {
        if (mkdir(ruta_logical_blocks, 0777) != 0) {
            fprintf(stderr, "Error creando directorio %s: %s\n", ruta_logical_blocks, strerror(errno));
         return;
        } else {
            printf("Directorio creado: %s\n", ruta_logical_blocks);
         }
    }

    // Crear los nuevos bloques lógicos
    for (int i = 0; i < cantidad_bloques_a_generar; i++) {
        char nombre_bloque[32];
        snprintf(nombre_bloque, sizeof(nombre_bloque), "%06d.dat", cantidad_bloques_logicos_tag + i);

        char ruta_bloque_logico[1024];
        snprintf(ruta_bloque_logico, sizeof(ruta_bloque_logico), "%s/%s", ruta_logical_blocks, nombre_bloque);

        // Crear el hard link

        log_info(logger,"La ruta del bloque logico es: %s y la ruta del bloque fisico a apuntar es: %s",ruta_bloque_logico,ruta_bloque_fisico);

        int bloque_logico = obtener_numero_bloque_logico(ruta_bloque_logico);

        if (link(ruta_bloque_fisico, ruta_bloque_logico) != 0) {
            log_error(logger,"Error creando hard link %s: %s\n", ruta_bloque_logico, strerror(errno));
        } else {  
            log_info(logger,"##<%d> - <%s:<%s> Se agregó el hard link del bloque lógico <%d> al bloque físico <%d>",query_id,nombre_file_a_buscar,nombre_tag_a_buscar,bloque_logico,0);
        }
    }

    free(ruta_base);
    free(ruta_physical_blocks);
    free(ruta_logical_blocks);
}

void eliminar_bloques_logicos(int cantidad_bloques_a_borrar,char* ruta_tag,int cantidad_bloques_logicos_tag,char* ruta_bloques_fisicos,char* ruta_bitmap,int cantidad_bloques_fisicos,int query_id) {


    log_info(logger, "La ruta de los bloques físicos es: %s", ruta_bloques_fisicos);

    // Construir la ruta al directorio de bloques lógicos
    char* ruta_logical_blocks = string_duplicate(ruta_tag);
    string_append(&ruta_logical_blocks, "/logical_blocks");

    DIR* dir = opendir(ruta_logical_blocks);
    if (!dir) {
        log_error(logger, "Error abriendo directorio de bloques lógicos: %s", strerror(errno));
        free(ruta_logical_blocks);
        return;
    }

    // Reservamos array suficiente (cantidad_bloques_logicos_tag es un upper bound)
    t_bloque_logico* bloques = calloc((size_t)cantidad_bloques_logicos_tag, sizeof(t_bloque_logico));
    if (!bloques) {
        log_error(logger, "Error reservando memoria para lista de bloques lógicos");
        closedir(dir);
        free(ruta_logical_blocks);
        return;
    }

    int count = 0;
    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_type == DT_REG && strstr(entry->d_name, ".dat")) {
            // Quitar la extensión .dat y convertir el número
            char nombre_sin_ext[256];
            strncpy(nombre_sin_ext, entry->d_name, sizeof(nombre_sin_ext));
            nombre_sin_ext[sizeof(nombre_sin_ext) - 1] = '\0';
            char* punto = strrchr(nombre_sin_ext, '.');
            if (punto) *punto = '\0';

            int numero = atoi(nombre_sin_ext);
            if (numero >= 0) {
                bloques[count].numero_bloque_logico = numero;

                bloques[count].ruta_bloque_logico = malloc(PATH_MAX);
                if (!bloques[count].ruta_bloque_logico) {
                    log_error(logger, "Error de malloc para ruta_bloque_logico");
                    // liberar lo asignado hasta ahora
                    for (int k = 0; k < count; k++) free(bloques[k].ruta_bloque_logico);
                    free(bloques);
                    closedir(dir);
                    free(ruta_logical_blocks);
                    return;
                }
                snprintf(bloques[count].ruta_bloque_logico, PATH_MAX, "%s/%s", ruta_logical_blocks, entry->d_name);

                bloques[count].ruta_bloque_fisico = NULL;
                bloques[count].numero_bloque_fisico = -1;
                count++;
            }
        }
    }
    closedir(dir);

    if (count == 0) {
        log_warning(logger, "No se encontraron bloques lógicos en %s", ruta_logical_blocks);
        free(ruta_logical_blocks);
        free(bloques);
        return;
    }

    // Ordenar por número (ascendente)
    qsort(bloques, (size_t)count, sizeof(t_bloque_logico), cmp_bloque_logico);

    // Eliminar los últimos N bloques en orden descendente
    int bloques_borrados = 0;
    for (int idx = count - 1; idx >= 0 && bloques_borrados < cantidad_bloques_a_borrar; idx--) {
        t_bloque_logico* bloque = &bloques[idx];

        // Stat del bloque lógico para obtener su inodo
        struct stat info_link;
        if (stat(bloque->ruta_bloque_logico, &info_link) == -1) {
            log_error(logger, "Error obteniendo info de %s: %s", bloque->ruta_bloque_logico, strerror(errno));
            continue;
        }

        // Buscar bloque físico asociado (por inodo)
        DIR* dir_fisicos = opendir(ruta_bloques_fisicos);
        if (!dir_fisicos) {
            log_error(logger, "Error abriendo ruta de bloques físicos: %s", strerror(errno));
            continue;
        }

        struct dirent* entry_fisico;
        int bloque_fisico_asociado = -1;
        struct stat info_fisico;
        char ruta_bloque_fisico_encontrado[PATH_MAX];

        while ((entry_fisico = readdir(dir_fisicos)) != NULL) {
            if (entry_fisico->d_type == DT_REG && strstr(entry_fisico->d_name, "block")) {
                char ruta_bloque_fisico[PATH_MAX];
                snprintf(ruta_bloque_fisico, sizeof(ruta_bloque_fisico), "%s/%s", ruta_bloques_fisicos, entry_fisico->d_name);
                if (stat(ruta_bloque_fisico, &info_fisico) == -1) continue;

                if (info_fisico.st_ino == info_link.st_ino) {
                    // Found
                    char* ptr_num_fisico = strstr(entry_fisico->d_name, "block");
                    if (ptr_num_fisico) {
                        bloque_fisico_asociado = atoi(ptr_num_fisico + 5);
                    } else {
                        // fallback: intentar extraer número por posición si el nombre fuera "0000.dat"
                        char tmpname[64];
                        strncpy(tmpname, entry_fisico->d_name, sizeof(tmpname)); tmpname[sizeof(tmpname)-1] = '\0';
                        char* dot = strrchr(tmpname, '.'); if (dot) *dot = '\0';
                        bloque_fisico_asociado = atoi(tmpname);
                    }
                    strncpy(ruta_bloque_fisico_encontrado, ruta_bloque_fisico, PATH_MAX);
                    break;
                }
            }
        }
        closedir(dir_fisicos);

        // Eliminar el bloque lógico
        if (remove(bloque->ruta_bloque_logico) == 0) {
            log_info(logger, "Bloque lógico eliminado: %s", bloque->ruta_bloque_logico);
            bloques_borrados++;

            // Si pudimos identificar el físico asociado, verificar st_nlink y actualizar bitmap
            if (bloque_fisico_asociado > 0 && bloque_fisico_asociado < cantidad_bloques_fisicos) {
                struct stat info_fisico_final;
                // Usamos la ruta encontrada si existe; si no, construimos con formato block%04d.dat
                char ruta_bloque_fisico_final[PATH_MAX];
                if (ruta_bloque_fisico_encontrado[0] != '\0') {
                    strncpy(ruta_bloque_fisico_final, ruta_bloque_fisico_encontrado, PATH_MAX);
                } else {
                    snprintf(ruta_bloque_fisico_final, PATH_MAX, "%s/block%04d.dat", ruta_bloques_fisicos, bloque_fisico_asociado);
                }

                if (stat(ruta_bloque_fisico_final, &info_fisico_final) == 0) {
                    // Si solo queda 1 enlace -> nadie lo referencia (el propio archivo físico)
                    if (info_fisico_final.st_nlink == 1) {
                        log_info(logger, "El bloque físico %d ya no está referenciado. Se marcará libre.", bloque_fisico_asociado);
                        marcar_bloque_libre(ruta_bitmap, bloque_fisico_asociado, cantidad_bloques_fisicos);
                        log_info(logger,"##<%d> - Bloque Físico Liberado - Número de Bloque: <%d>",query_id,bloque_fisico_asociado);
                    } else {
                        log_info(logger, "El bloque físico %d aún tiene %lu referencias.", bloque_fisico_asociado, (unsigned long)info_fisico_final.st_nlink);
                    }
                } else {
                    // Si no existe el archivo físico (raro), lo marcamos libre por seguridad
                    log_warning(logger, "No se encontró archivo físico %s; marcando %d como libre por seguridad.", ruta_bloque_fisico_final, bloque_fisico_asociado);
                    marcar_bloque_libre(ruta_bitmap, bloque_fisico_asociado, cantidad_bloques_fisicos);
                }
            }
        } else {
            log_error(logger, "Error eliminando bloque lógico: %s (%s)", bloque->ruta_bloque_logico, strerror(errno));
        }

        // liberar la ruta del bloque lógico
        free(bloque->ruta_bloque_logico);
        bloque->ruta_bloque_logico = NULL;
    }

    log_info(logger, "Se eliminaron %d bloques lógicos de %d solicitados", bloques_borrados, cantidad_bloques_a_borrar);

    free(ruta_logical_blocks);
    free(bloques);
}

    

void actualizar_tamanio_metadata(char* ruta_metadata,int nuevo_tamanio) {

    t_config* config_metadata = config_create(ruta_metadata);

    if(config_metadata ==NULL){
        log_error(logger,"No se pudo crear el config desde el archivo en la ruta %s",config_metadata->path);
        return exit(EXIT_FAILURE);
     } 

     config_set_value(config_metadata,"TAMANIO",string_itoa(nuevo_tamanio));

     config_save(config_metadata);

     config_destroy(config_metadata);

     
    

    /*
    FILE* archivo = fopen(ruta_metadata, "r");
    if (archivo == NULL) {
        perror("No se pudo abrir el archivo metadata.config para lectura");
        return;
    }

    // Leemos todas las líneas y las guardamos en memoria
    char** lineas = NULL;
    int cantidad_lineas = 0;
    char buffer[256];

    while (fgets(buffer, sizeof(buffer), archivo)) {
    char* linea_tmp = strdup(buffer);  // copiamos la línea del buffer
    string_trim(&linea_tmp);           // ahora sí, podemos modificarla

    lineas = realloc(lineas, sizeof(char*) * (cantidad_lineas + 1));
    lineas[cantidad_lineas] = linea_tmp;  // guardamos directamente la línea ya trimmeada
    cantidad_lineas++;
    }

    fclose(archivo);

    // Buscamos la línea TAMAÑO= y la reemplazamos
    for (int i = 0; i < cantidad_lineas; i++) {
        if (string_starts_with(lineas[i], "TAMANIO=")) {
            free(lineas[i]);
            char nuevo_valor[64];
            sprintf(nuevo_valor, "TAMANIO=%zu", nuevo_tamanio);
            lineas[i] = strdup(nuevo_valor);
            break;
        }
    }

    // Escribimos todo de nuevo al archivo
    archivo = fopen(ruta_metadata, "w");
    if (archivo == NULL) {
        perror("No se pudo abrir el archivo metadata.config para escritura");
        // liberar memoria antes de salir
        for (int i = 0; i < cantidad_lineas; i++) free(lineas[i]);
        free(lineas);
        return;
    }

    for (int i = 0; i < cantidad_lineas; i++) {
        fprintf(archivo, "%s\n", lineas[i]);
        free(lineas[i]);
    }

    free(lineas);
    fclose(archivo);

    */
}




int read_bloque_logico_archivo(char* nombre_file_a_leer,char* nombre_tag_a_leer,int numero_bloque_logico,void** contenido_a_leer,int retardo_acceso_bloque_entero,int query_id,char* ruta_archivo_files,int block_size){

    char* ruta_file_a_leer = string_duplicate(ruta_archivo_files);
    string_append(&ruta_file_a_leer,"/");
    string_append(&ruta_file_a_leer,nombre_file_a_leer);
    log_info(logger,"La ruta del FILE a leer es %s",nombre_file_a_leer);

    char* ruta_tag_a_leer = string_duplicate(ruta_file_a_leer);
    string_append(&ruta_tag_a_leer,"/");
    string_append(&ruta_tag_a_leer,nombre_tag_a_leer);


    if(!existe_directorio(ruta_file_a_leer)){

        log_error(logger,"No existe el directorio del file enviado %s",ruta_file_a_leer);

        return 2;

    }

    if(!existe_directorio(ruta_tag_a_leer)){

        log_error(logger,"No existe el directorio del tag enviado %s",ruta_tag_a_leer);
        return 3;
        
    }

    char* bloque_logico_nombre = nombre_bloque_logico(numero_bloque_logico);

    char* ruta_a_leer_bloque_logico = string_duplicate(ruta_tag_a_leer);
    string_append(&ruta_a_leer_bloque_logico,"/");
    string_append(&ruta_a_leer_bloque_logico,"logical_blocks");
    string_append(&ruta_a_leer_bloque_logico,"/");
    string_append(&ruta_a_leer_bloque_logico,bloque_logico_nombre);

    log_info(logger,"Se debe retornar el contenido del bloque logico %d que se buscara en la ruta %s",numero_bloque_logico,ruta_a_leer_bloque_logico);

    pthread_mutex_lock(&mutex_filesystem);
    *contenido_a_leer = leer_bloque_logico(ruta_a_leer_bloque_logico,(size_t) block_size);
    pthread_mutex_unlock(&mutex_filesystem);

    log_info(logger,"##<%d> - Bloque Lógico Leído <%s>:<%s> - Número de Bloque: <%d>",query_id,nombre_file_a_leer,nombre_tag_a_leer,numero_bloque_logico);

    if (contenido_a_leer != NULL) {
    printf("Contenido del bloque:\n%s\n",(char*) *contenido_a_leer);
    free(ruta_a_leer_bloque_logico);
    free(ruta_file_a_leer);
    free(ruta_tag_a_leer);
    return 16;
    }

    free(ruta_file_a_leer);
    free(ruta_tag_a_leer);

    return 25;

}


char* nombre_bloque_logico(int numero_bloque) {
    // Reservamos memoria para el nombre: 6 dígitos + ".dat" + '\0' = 11 bytes
    char* nombre = malloc(11);
    if (nombre == NULL) {
        perror("Error al reservar memoria para el nombre del bloque");
        return NULL;
    }

    // Formateamos con ceros a la izquierda
    sprintf(nombre, "%06d.dat", numero_bloque);

    return nombre; // El caller debe hacer free(nombre)
}


void* leer_bloque_logico(char* ruta_bloque_logico, size_t tam_pagina) {

    char ruta_real[PATH_MAX];

    if (realpath(ruta_bloque_logico, ruta_real) == NULL) {
        log_error(logger,"Error al resolver la ruta real");
        return NULL;
    }

    FILE* archivo = fopen(ruta_real, "rb");
    if (!archivo) {
        log_error(logger,"No se pudo abrir el bloque físico");
        return NULL;
    }

    // Reservar un buffer EXACTO del tamaño de página
    void* buffer = malloc(tam_pagina);
    if (!buffer) {
        log_error(logger,"malloc");
        fclose(archivo);
        return NULL;
    }

    // Leer hasta tam_pagina bytes (puede leer menos si el archivo es corto)
    size_t leidos = fread(buffer, 1, tam_pagina, archivo);

    // Si el archivo tiene menos bytes → rellenar con ceros
    if (leidos < tam_pagina) {
        memset(buffer + leidos, 0, tam_pagina - leidos);
    }

    fclose(archivo);
    return buffer;     // el caller debe hacer free()
}


int escribir_bloque_logico_archivo(char* nombre_file_a_escribir,char* nombre_tag_a_escribir,int numero_bloque_logico_a_escribir,char* ruta_storage,int cantidad_bloques,int query_id,void* contenido_a_escribir,int tamanio_bloque){

    char* ruta_file_a_escribir = string_duplicate(ruta_storage);
    string_append(&ruta_file_a_escribir,"/files");
    string_append(&ruta_file_a_escribir,"/");
    string_append(&ruta_file_a_escribir,nombre_file_a_escribir);
    log_info(logger,"La ruta del FILE a escribir es %s",ruta_file_a_escribir);

    char* ruta_tag_a_escribir = string_duplicate(ruta_file_a_escribir);
    string_append(&ruta_tag_a_escribir,"/");
    string_append(&ruta_tag_a_escribir,nombre_tag_a_escribir);
    log_info(logger,"La ruta del TAG a escribir es %s",ruta_tag_a_escribir);


    if(!existe_directorio(ruta_file_a_escribir)){

        log_error(logger,"No existe el directorio del file enviado %s",ruta_file_a_escribir);

        return 2;

    }

    if(!existe_directorio(ruta_tag_a_escribir)){

        log_error(logger,"No existe el directorio del tag enviado %s",ruta_tag_a_escribir);
        return 3;
        
    }

    int longitud_contenido = strlen(contenido_a_escribir);

    if(longitud_contenido > tamanio_bloque){

        log_error(logger,"El tamanio del bloque: %d es mas chico que el tamanio del contenido a escribir: %d",tamanio_bloque,longitud_contenido);

        return 8;

    }

    char* ruta_metadata_config = string_duplicate(ruta_tag_a_escribir);
    string_append(&ruta_metadata_config,"/metadata.config");

    t_tag_metadata* tag_a_leer = malloc(sizeof(t_tag));

    tag_a_leer = leer_metadata_tag_v2(ruta_metadata_config);

    if(tag_a_leer->estado == COMMITED){

        log_error(logger,"No se puede escribir un File:Tag en estado COMMITED");
        return 5;
     } 

     log_info(logger,"El FILE:TAG a escribir esta en estado WORK_IN_PROGRESS, se procede con la escritura del bloque logico %d",numero_bloque_logico_a_escribir);


    if(tag_a_leer->estado == WORK_IN_PROGRESS){

        char* bloque_logico_nombre = nombre_bloque_logico(numero_bloque_logico_a_escribir);

        char* ruta_a_leer_bloque_logico = string_duplicate(ruta_tag_a_escribir);
        string_append(&ruta_a_leer_bloque_logico,"/");
        string_append(&ruta_a_leer_bloque_logico,"logical_blocks");
        string_append(&ruta_a_leer_bloque_logico,"/");
        string_append(&ruta_a_leer_bloque_logico,bloque_logico_nombre);


        if(!existe_archivo(ruta_a_leer_bloque_logico)){

        log_error(logger,"No existe el bloque logico del tag enviado,el archivo que no existe es: %s",ruta_a_leer_bloque_logico);
        return 4;
        
        }


        char* ruta__bloque_fisico_cero = string_duplicate(ruta_storage);

        string_append(&ruta__bloque_fisico_cero,"/physical_blocks");
        string_append(&ruta__bloque_fisico_cero,"/block0000.dat");

        char* ruta_bitmap = string_duplicate(ruta_storage);
        string_append(&ruta_bitmap,"/");
        string_append(&ruta_bitmap,"bitmap.bin");

        char* ruta_bloque_fisico_a_escribir = string_new();
        
        //Evaluo si el bloque logico se vincula a otro bloque fisico diferente a 0

        if(bloque_logico_apunta_a_fisico_cero(ruta_a_leer_bloque_logico,ruta__bloque_fisico_cero) == true){

            

            printf("Se busca bloque fisico nuevo para escribir y marcar en bitmap el bloque ocupado");

            log_info(logger,"La ruta del bitmap a recorrer para el WRITE es %s",ruta_bitmap);

            int bloque_fisico = obtener_primer_bloque_libre(ruta_bitmap,cantidad_bloques);

            if(bloque_fisico == -2){

               return 6;

             }

             if(bloque_fisico == -1 || bloque_fisico == -3){

                return 7;


            }

            if(bloque_fisico >= 0){

            log_info(logger,"El bloque fisico a escribir es: %d",bloque_fisico);

            marcar_bloque_ocupado(ruta_bitmap,bloque_fisico,cantidad_bloques); // Se marca el bloque fisico ocupado en el bitmap

            log_info(logger,"##<%d> - Bloque Físico Reservado - Número de Bloque: <%d>",query_id,bloque_fisico);
            

            char* directorio_bloques_fisicos = string_duplicate(ruta_storage);
            string_append(&directorio_bloques_fisicos,"/physical_blocks");

            ruta_bloque_fisico_a_escribir = obtener_ruta_bloque_fisico(directorio_bloques_fisicos,bloque_fisico);

            // escribir archivo físico ya lo hiciste antes y debe devolver éxito
            if (!escribir_en_archivo(ruta_bloque_fisico_a_escribir, contenido_a_escribir)) {
                log_error(logger, "No se pudo escribir archivo físico %s", ruta_bloque_fisico_a_escribir);
                // manejar error (liberar bitmap, etc.)
                return 11;
                }

            // ahora actualizamos el link lógico:
            if (!eliminar_hard_link(ruta_a_leer_bloque_logico)) {
                log_error(logger, "No se pudo eliminar el hard link lógico previo %s", ruta_a_leer_bloque_logico);
                // decidir rollback o continuar según tu política
                // por ejemplo, marcar el bloque físico como libre y devolver error
                }

            if (!crear_hard_link(ruta_bloque_fisico_a_escribir, ruta_a_leer_bloque_logico)) {
                log_error(logger, "Fallo al crear hard link físico->lógico. Intentando cleanup.");
                // revertir: marcar bloque físico libre en bitmap, unlink ruta_bloque_fisico_a_escribir si hace falta, etc.
                return 12;
            }

            // sólo si link ok, actualizamos metadata
            agregar_bloque_a_metadata_config(ruta_metadata_config, bloque_fisico);
            log_info(logger, "Se agregó hard link: %s -> %s y actualizado metadata", ruta_bloque_fisico_a_escribir, ruta_a_leer_bloque_logico);

            log_info(logger,"##<%d> - Bloque Lógico Escrito <%s>:<%s> - Número de Bloque: <%d>",query_id,nombre_file_a_escribir,nombre_tag_a_escribir,numero_bloque_logico_a_escribir);

            free(ruta_bloque_fisico_a_escribir);


          }

          return 10;

        }

        if(bloque_logico_apunta_a_fisico_cero(ruta_a_leer_bloque_logico,ruta__bloque_fisico_cero) == false){

            // Se debe escribir el bloque fisico en el mismo archivo de bloque fisico que apunta el bloque logico

            char* ruta_directorio_bloque_fisicos = string_duplicate(ruta_storage);
            string_append(&ruta_directorio_bloque_fisicos,"/physical_blocks");

            log_info(logger,"Se escribe sobre el mismo bloque fisico que apunta el bloque logico");

            ruta_bloque_fisico_a_escribir = obtener_bloque_fisico_desde_bloque_logico(ruta_a_leer_bloque_logico,ruta_directorio_bloque_fisicos);

            if (!escribir_en_archivo(ruta_bloque_fisico_a_escribir, contenido_a_escribir)) {
                log_error(logger, "No se pudo escribir archivo físico %s", ruta_bloque_fisico_a_escribir);
                // manejar error (liberar bitmap, etc.)
                return 11;
                }

            log_info(logger,"##<%d> - Bloque Lógico Escrito <%s>:<%s> - Número de Bloque: <%d>",query_id,nombre_file_a_escribir,nombre_tag_a_escribir,numero_bloque_logico_a_escribir);

            return 10;

        } 

    
    }


    free(ruta_tag_a_escribir);
    free(ruta_file_a_escribir);
    free(ruta_metadata_config);
    free(tag_a_leer);


    return 16;

}



bool bloque_logico_apunta_a_fisico_cero(const char* ruta_bloque_logico, const char* ruta_bloque_fisico_cero) {
    struct stat info_logico;
    struct stat info_fisico;

    // Obtener información del bloque lógico
    if (stat(ruta_bloque_logico, &info_logico) == -1) {
        log_error(logger,"Error al obtener información del bloque lógico");
        return false;
    }

    // Obtener información del bloque físico 0
    if (stat(ruta_bloque_fisico_cero, &info_fisico) == -1) {
        log_error(logger,"Error al obtener información del bloque físico 0");
        return false;
    }

    // Comparar los inodos (inode number)
    if (info_logico.st_ino == info_fisico.st_ino) {
        // Apunta al mismo archivo que block00000.dat
        return true;
    } else {
        return false;
    }
}



char* obtener_ruta_bloque_fisico(const char* ruta_directorio, int numero_bloque) {
    // Aseguramos espacio suficiente: ruta + "/blockXXXX.dat" + terminador
    char* ruta_completa = malloc(strlen(ruta_directorio) + 20);
    if (ruta_completa == NULL) {
        perror("Error al reservar memoria para la ruta del bloque físico");
        return NULL;
    }

    // Armamos la ruta con formato de nombre fijo de 4 dígitos
    sprintf(ruta_completa, "%s/block%04d.dat", ruta_directorio, numero_bloque);

    return ruta_completa; // El caller debe hacer free() luego
}


bool escribir_en_archivo(const char* ruta, const void* contenido) {

    FILE* archivo = fopen(ruta, "w");
    if (archivo == NULL) {
        log_error(logger, "Error al abrir el archivo '%s' para escritura: %s",
                  ruta, strerror(errno));
        return false;
    }

    // escribir sin asumir que es texto — usar fwrite en vez de fputs
    size_t longitud = strlen((const char*)contenido);

    size_t escrito = fwrite(contenido, 1, longitud, archivo);

    if (escrito < longitud) {
        log_error(logger,
                 "Error al escribir en archivo '%s': escrito %zu de %zu bytes (%s)",
                 ruta, escrito, longitud, strerror(errno));
        fclose(archivo);
        return false;
    }

    // Flush por seguridad
    if (fflush(archivo) != 0) {
        log_error(logger,
                  "Error al hacer flush en archivo '%s': %s",
                  ruta, strerror(errno));
        fclose(archivo);
        return false;
    }

    fclose(archivo);
    return true;
}

void agregar_bloque_a_metadata_config(char* ruta_metadata, int nuevo_bloque){

    t_config* config_metadata = config_create(ruta_metadata);

    if(config_metadata == NULL){
        log_error(logger,"Error con el config metadata.config al abrirlo en el path %s\n",ruta_metadata);
        return exit(EXIT_FAILURE);
    }

    log_info(logger,"Se genero el config desde el archivo %s",config_metadata->path);

    char** bloques_fisicos_asociados = config_get_array_value(config_metadata,"BLOCKS");

    log_info(logger,"Se pueden leer los bloques fisicos desde la clave BLOCKS");

    if(string_array_is_empty(bloques_fisicos_asociados) == true){

        log_info(logger,"Ingresa al if del array de Strings vacio");

        char* bloques_fisicos_en_metadata = string_new();
        string_append(&bloques_fisicos_en_metadata, "[");
        string_append(&bloques_fisicos_en_metadata, string_itoa(nuevo_bloque));
        string_append(&bloques_fisicos_en_metadata, "]");

        log_info(logger,"El valor a incluir en BLOCKS es: %s",bloques_fisicos_en_metadata);

        config_set_value(config_metadata,"BLOCKS",bloques_fisicos_en_metadata);

        config_save(config_metadata);

        free(bloques_fisicos_en_metadata);

    }

    if(string_array_is_empty(bloques_fisicos_asociados) == false){

         log_info(logger,"Ingresa al if del array de Strings con datos previos");

         char* valor_blocks_a_escribir = string_new();

         string_append(&valor_blocks_a_escribir,"[");


        while(string_array_is_empty(bloques_fisicos_asociados) == false){


        char* bloques_fisico_a_incluir = string_array_pop(bloques_fisicos_asociados);

        
        string_append(&valor_blocks_a_escribir,bloques_fisico_a_incluir);
        string_append(&valor_blocks_a_escribir,",");

        free(bloques_fisico_a_incluir);

        }

        string_append(&valor_blocks_a_escribir,string_itoa(nuevo_bloque));   

        string_append(&valor_blocks_a_escribir,"]");

        log_info(logger,"El valor a incluir en BLOCKS es: %s",valor_blocks_a_escribir);

        config_set_value(config_metadata,"BLOCKS",valor_blocks_a_escribir);

        config_save(config_metadata);
        

    }
    config_destroy(config_metadata);


}

char* obtener_bloque_fisico_desde_bloque_logico(char* path_logical_block, char* dir_physical_blocks)
{
    struct stat st_logical;
    if (stat(path_logical_block, &st_logical) == -1) {
        perror("stat logical");
        return NULL;
    }

    DIR* dir = opendir(dir_physical_blocks);
    if (!dir) return NULL;

    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_type != DT_REG) continue;  // solo archivos normales

        char path_fisico[512];
        snprintf(path_fisico, sizeof(path_fisico),
                 "%s/%s", dir_physical_blocks, entry->d_name);

        struct stat st_phys;
        if (stat(path_fisico, &st_phys) == -1) continue;

        // Mismo inode → es el archivo físico al que apunta
        if (st_phys.st_ino == st_logical.st_ino &&
            st_phys.st_dev == st_logical.st_dev)
        {
            closedir(dir);
            return strdup(path_fisico);
        }
    }

    closedir(dir);
    return NULL;
}




int cmp_bloque_logico(const void* a,const void* b) {
    t_bloque_logico* A = (t_bloque_logico*) a;
    t_bloque_logico* B = (t_bloque_logico*) b;
    return (A->numero_bloque_logico - B->numero_bloque_logico);
}


bool bloque_fisico_esta_referenciado(char* ruta_files, int numero_bloque_fisico) {
    char ruta_bloque_fisico[PATH_MAX];
    snprintf(ruta_bloque_fisico, sizeof(ruta_bloque_fisico),
             "%s/block%04d.dat", ruta_files, numero_bloque_fisico);

    struct stat st;
    if (stat(ruta_bloque_fisico, &st) == -1) {
        perror("Error obteniendo stat de bloque físico");
        return false;  // si no existe, lo tratamos como no referenciado
    }

    // Si hay más de un hardlink (st_nlink > 1), aún está referenciado por otro File:Tag
    if (st.st_nlink > 1) {
        return true;
    }

    return false;
}

t_tag_metadata* leer_metadata_tag_v2(char* ruta_metadata){

    t_tag_metadata* file_tag = malloc(sizeof(t_tag_metadata));

    t_config* config_a_leer = config_create(ruta_metadata);

    if(config_a_leer == NULL){

        log_error(logger,"No se pudo leer el metadata del FILE:TAG en el path %s",ruta_metadata);
        exit(EXIT_FAILURE);

     }   

    else{

        file_tag->tamanio = config_get_int_value(config_a_leer,"TAMANIO");
        file_tag->bloques_fisicos_asociados = config_get_array_value(config_a_leer,"BLOCKS");
        
        const char* estado = config_get_string_value(config_a_leer,"ESTADO");

        file_tag->estado = string_to_estado_tag(estado);


        config_destroy(config_a_leer);

    }

    return file_tag;
       
    


}







