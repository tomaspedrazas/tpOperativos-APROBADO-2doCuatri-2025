#include <truncar_tag.h>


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


    t_tag_metadata* metadata_a_leer = malloc(sizeof(t_tag_metadata));

    metadata_a_leer = leer_metadata_tag_v2(ruta_metadata_config);


    if(metadata_a_leer->estado == COMMITED){

        log_error(logger,"No se puede truncar un FILE:TAG en estado COMMITED");
        return 5;
     }
 


     log_trace(logger,"El tamanio en el metadata.config del TAG es %d y el tamanio a truncar es %d",metadata_a_leer->tamanio,tamanio_a_truncar);

    //Caso que el tamanio leido del metadata.config sea menor que el tamanio a truncar(Se agranda el tag)
    if(metadata_a_leer->tamanio < tamanio_a_truncar){

        int diferencia_tamanio = tamanio_a_truncar - metadata_a_leer->tamanio;

        int cant_bloques_logicos_a_generar = diferencia_tamanio / block_size;

        pthread_mutex_lock(&mutex_filesystem);
        generar_bloques_logicos(cant_bloques_logicos_a_generar,ruta_tag_a_buscar,string_array_size(metadata_a_leer->bloques_fisicos_asociados),query_id,nombre_file_a_buscar,nombre_tag_a_buscar);

        // Se arma el Blocks con 0 para incluir en el archivo


        char* blocks = string_new();

        string_append(&blocks,"[");

        //Chequeo si estoy agrandando un archivo vacio o uno que ya tiene bloques logicos asociados

        if (string_array_is_empty(metadata_a_leer->bloques_fisicos_asociados) == true)
        {
        
            for(int i = 0;i<cant_bloques_logicos_a_generar;i++)
            {

               string_append(&blocks,"0");

                if (i != cant_bloques_logicos_a_generar - 1)
                {
                
                    string_append(&blocks,",");

                }

            }

        }



        if (string_array_is_empty(metadata_a_leer->bloques_fisicos_asociados) == false){

            char** bloques_fisicos_existentes_en_file_tag = metadata_a_leer->bloques_fisicos_asociados;


            for(int i = 0;i < string_array_size(bloques_fisicos_existentes_en_file_tag);i++)
            {

            string_append(&blocks,bloques_fisicos_existentes_en_file_tag[i]);
            string_append(&blocks,",");


            }

            for(int j = 0;j< cant_bloques_logicos_a_generar;j++)
            {


             string_append(&blocks,"0");

             if(j != cant_bloques_logicos_a_generar - 1)
             {

                string_append(&blocks,",");

             }
            

            }

        }

        string_append(&blocks,"]");

        log_trace(logger,"Se agrando el tamanio del tag y se crearon %d nuevos bloques logicos dentro del mismo",cant_bloques_logicos_a_generar);

        log_trace(logger,"La ruta del metadata.config a leer del TAG es %s",ruta_metadata_config);

        pthread_mutex_lock(&mutex_metadata_config);
        actualizar_metadata_con_truncado(ruta_metadata_config,tamanio_a_truncar,blocks);
        pthread_mutex_unlock(&mutex_metadata_config);

        pthread_mutex_unlock(&mutex_filesystem);

        log_info(logger,"##<%d> - File Truncado <%s:<%s> - Tamaño: <%d>",query_id,nombre_file_a_buscar,nombre_tag_a_buscar,tamanio_a_truncar);


    }

    //Caso que el tamanio leido del metadata.config sea mayor que el tamanio a truncar(Se achica el tag)
    if(metadata_a_leer->tamanio > tamanio_a_truncar){

        int diferencia_tamanio = metadata_a_leer->tamanio - tamanio_a_truncar;

        int cant_bloques_logicos_a_eliminar = diferencia_tamanio / block_size;

        pthread_mutex_lock(&mutex_filesystem);

        //Se eliminan los bloques logicos

        eliminar_bloques_logicos(cant_bloques_logicos_a_eliminar,ruta_tag_a_buscar,string_array_size(metadata_a_leer->bloques_fisicos_asociados),ruta_bloques_fisicos,ruta_bitmap,cantidad_bloques_fisicos,query_id);

        //Se arma el blocks para incluir en el metadata.config

        char* blocks = string_new();

        string_append(&blocks,"[");

        char** bloques_fisicos_existentes_en_file_tag = metadata_a_leer->bloques_fisicos_asociados;

        for (int i = 0; i < string_array_size(bloques_fisicos_existentes_en_file_tag) - cant_bloques_logicos_a_eliminar; i++)
        {
            
            string_append(&blocks,bloques_fisicos_existentes_en_file_tag[i]);

            if (i != string_array_size(bloques_fisicos_existentes_en_file_tag) - cant_bloques_logicos_a_eliminar -1)
            {
                
             string_append(&blocks,",");

            }
            

        }

        string_append(&blocks,"]");

        //Se actualiza el metadata.config

        pthread_mutex_lock(&mutex_metadata_config);
        actualizar_metadata_con_truncado(ruta_metadata_config,tamanio_a_truncar,blocks);
        pthread_mutex_unlock(&mutex_metadata_config);


        pthread_mutex_unlock(&mutex_filesystem);

        log_trace(logger,"Se achico el tamanio del tag y se eliminaron %d bloques logicos dentro del mismo y el tamanio final es %d",cant_bloques_logicos_a_eliminar,tamanio_a_truncar);

        log_info(logger,"##<%d> - File Truncado <%s:<%s> - Tamaño: <%d>",query_id,nombre_file_a_buscar,nombre_tag_a_buscar,tamanio_a_truncar);

        free(blocks);

    }

    if(metadata_a_leer->tamanio == tamanio_a_truncar){

        log_warning(logger,"El tamanio a truncar es el mismo que el tamanio actual del FILE:TAG");

        return 18;


    }


     free(metadata_a_leer);
     free(ruta_metadata_config);
     free(ruta_bitmap);

     return 15;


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


int cmp_bloque_logico(const void* a,const void* b) {
    t_bloque_logico* A = (t_bloque_logico*) a;
    t_bloque_logico* B = (t_bloque_logico*) b;
    return (A->numero_bloque_logico - B->numero_bloque_logico);
}


void actualizar_metadata_con_truncado(char* ruta_metadata,int nuevo_tamanio,char* blocks) {

    t_config* config_metadata = config_create(ruta_metadata);

    if(config_metadata ==NULL){
        log_error(logger,"No se pudo crear el config desde el archivo en la ruta %s",config_metadata->path);
        return exit(EXIT_FAILURE);
     } 

     config_set_value(config_metadata,"TAMANIO",string_itoa(nuevo_tamanio));

     config_set_value(config_metadata,"BLOCKS",blocks);

     config_save(config_metadata);

     config_destroy(config_metadata);

    
}


