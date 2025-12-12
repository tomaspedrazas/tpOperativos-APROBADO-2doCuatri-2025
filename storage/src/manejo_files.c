#include <manejo_files.h>


int read_bloque_logico_archivo(char* nombre_file_a_leer,char* nombre_tag_a_leer,int numero_bloque_logico,void** contenido_a_leer,int retardo_acceso_bloque_entero,int query_id,char* ruta_archivo_files,int block_size){

    char* ruta_file_a_leer = string_duplicate(ruta_archivo_files);
    string_append(&ruta_file_a_leer,"/");
    string_append(&ruta_file_a_leer,nombre_file_a_leer);
    log_info(logger,"La ruta del FILE a leer es %s",nombre_file_a_leer);

    char* ruta_tag_a_leer = string_duplicate(ruta_file_a_leer);
    string_append(&ruta_tag_a_leer,"/");
    string_append(&ruta_tag_a_leer,nombre_tag_a_leer);

    char* ruta_metadata_tag_a_leer = string_duplicate(ruta_tag_a_leer);
    string_append(&ruta_metadata_tag_a_leer,"/");
    string_append(&ruta_metadata_tag_a_leer,"metadata.config");

    t_tag_metadata* metadata_tag_a_leer = leer_metadata_tag_v2(ruta_metadata_tag_a_leer);
    
    if(numero_bloque_logico >= string_array_size(metadata_tag_a_leer->bloques_fisicos_asociados))
    {
        log_error(logger,"Lectura fuera de tamanio de FILE:TAG");

        free(ruta_file_a_leer);
        free(ruta_tag_a_leer);
        free(ruta_metadata_tag_a_leer);

        return 5;

    }

    int bloque_fisico_asociado_al_logico = atoi(metadata_tag_a_leer->bloques_fisicos_asociados[numero_bloque_logico]);

    log_trace(logger,"El bloque fisco asociado al logico a leer es %d",bloque_fisico_asociado_al_logico);


    if(!existe_directorio(ruta_file_a_leer)){

        log_error(logger,"No existe el directorio del file enviado %s",ruta_file_a_leer);

        free(ruta_file_a_leer);
        free(ruta_tag_a_leer);

        return 2;

    }

    if(!existe_directorio(ruta_tag_a_leer)){

        log_error(logger,"No existe el directorio del tag enviado %s",ruta_tag_a_leer);

        free(ruta_file_a_leer);
        free(ruta_tag_a_leer);


        return 3;
        
    }

    char* bloque_logico_nombre = nombre_bloque_logico(numero_bloque_logico);

    char* ruta_a_leer_bloque_logico = string_duplicate(ruta_tag_a_leer);
    string_append(&ruta_a_leer_bloque_logico,"/");
    string_append(&ruta_a_leer_bloque_logico,"logical_blocks");
    string_append(&ruta_a_leer_bloque_logico,"/");
    string_append(&ruta_a_leer_bloque_logico,bloque_logico_nombre);

    log_info(logger,"Se debe retornar el contenido del bloque logico %d que se buscara en la ruta %s",numero_bloque_logico,ruta_a_leer_bloque_logico);

    usleep(retardo_acceso_bloque_entero * 100);
    if(!existe_archivo(ruta_a_leer_bloque_logico))
    {

        log_error(logger,"Lectura fuera de tamanio de FILE:TAG");

        free(ruta_file_a_leer);
        free(ruta_tag_a_leer);
        free(ruta_a_leer_bloque_logico);

        return 5;

    }





    pthread_mutex_lock(&mutex_filesystem);
    *contenido_a_leer = leer_bloque_logico(ruta_a_leer_bloque_logico,(size_t) block_size,retardo_acceso_bloque_entero);
    pthread_mutex_unlock(&mutex_filesystem);

    log_info(logger,"##<%d> - Bloque Lógico Leído <%s>:<%s> - Número de Bloque: <%d>",query_id,nombre_file_a_leer,nombre_tag_a_leer,numero_bloque_logico);

    if (contenido_a_leer != NULL && bloque_fisico_asociado_al_logico != 0)
    {
        //imprimir_contenido_hex(*contenido_a_leer, block_size);
        free(ruta_a_leer_bloque_logico);
        free(ruta_file_a_leer);
        free(ruta_tag_a_leer);
        // free(metadata_tag_a_leer);
        return 16;
    }

    if (contenido_a_leer != NULL && bloque_fisico_asociado_al_logico == 0)
    {
        // imprimir_contenido_hex(*contenido_a_leer, block_size);
        free(ruta_a_leer_bloque_logico);
        free(ruta_file_a_leer);
        free(ruta_tag_a_leer);
        // free(metadata_tag_a_leer);
        return 17;
    }
    

    free(ruta_file_a_leer);
    free(ruta_tag_a_leer);

    return 25;

}





int escribir_bloque_logico_archivo(char* nombre_file_a_escribir,char* nombre_tag_a_escribir,int numero_bloque_logico_a_escribir,char* ruta_storage,int cantidad_bloques,int query_id,void* contenido_a_escribir,int tamanio_bloque,int largo_contenido)
{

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

        free(ruta_file_a_escribir);
        free(ruta_tag_a_escribir);

        return 2;

    }

    if(!existe_directorio(ruta_tag_a_escribir)){

        log_error(logger,"No existe el directorio del tag enviado %s",ruta_tag_a_escribir);
        return 3;
        
    }


    char* ruta_metadata_config = string_duplicate(ruta_tag_a_escribir);
    string_append(&ruta_metadata_config,"/metadata.config");

    t_tag_metadata* tag_a_leer;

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



        char* bloque_fisico_asociado = (tag_a_leer->bloques_fisicos_asociados[numero_bloque_logico_a_escribir]);

        log_info(logger,"EL bloque fisico %d esta asociado actualmente al bloque logico %d ",atoi(bloque_fisico_asociado),numero_bloque_logico_a_escribir);

        char* ruta_bloque_fisico_a_escribir = string_duplicate(ruta_archivo_bloques_fisicos);


        string_append(&ruta_bloque_fisico_a_escribir,"/");
        string_append(&ruta_bloque_fisico_a_escribir,formatear_block(bloque_fisico_asociado));
        string_append(&ruta_bloque_fisico_a_escribir,".dat");

        log_info(logger,"La ruta del bloque fisico a escribir es: %s",ruta_bloque_fisico_a_escribir);
         


        
        //Evaluo si el bloque logico se vincula a otro bloque fisico diferente a 0

        if(bloque_tiene_mas_de_dos_hardlinks(ruta_bloque_fisico_a_escribir) == true){
            

            log_info(logger,"Se busca bloque fisico nuevo para escribir y marcar en bitmap el bloque ocupado");

            int bloque_fisico = obtener_primer_bloque_libre(ruta_bitmap,cantidad_bloques);

            if(bloque_fisico == -2){

               return 6;

             }

             if(bloque_fisico == -1 || bloque_fisico == -3){

                return 7;


            }

            if(bloque_fisico >= 0){

            log_info(logger,"El bloque fisico a escribir es: %d",bloque_fisico);

            pthread_mutex_lock(&mutex_bitmap);
            marcar_bloque_ocupado(ruta_bitmap,bloque_fisico,cantidad_bloques); // Se marca el bloque fisico ocupado en el bitmap
            pthread_mutex_unlock(&mutex_bitmap);

            log_info(logger,"##<%d> - Bloque Físico Reservado - Número de Bloque: <%d>",query_id,bloque_fisico);
            

            char* directorio_bloques_fisicos = string_duplicate(ruta_storage);
            string_append(&directorio_bloques_fisicos,"/physical_blocks");

            ruta_bloque_fisico_a_escribir = obtener_ruta_bloque_fisico(directorio_bloques_fisicos,bloque_fisico);

            // escribir archivo físico ya lo hiciste antes y debe devolver éxito
            if (!escribir_en_archivo(ruta_bloque_fisico_a_escribir,contenido_a_escribir,retardo_acceso_bloque_entero,block_size,largo_contenido))
            {
                log_error(logger, "No se pudo escribir archivo físico %s", ruta_bloque_fisico_a_escribir);
                // manejar error (liberar bitmap, etc.)
                return 11;
            }

            // ahora actualizamos el link lógico:
            if (!eliminar_hard_link(ruta_a_leer_bloque_logico)) 
            {
                log_error(logger, "No se pudo eliminar el hard link lógico previo %s", ruta_a_leer_bloque_logico);
                // decidir rollback o continuar según tu política
                // por ejemplo, marcar el bloque físico como libre y devolver error
            }

            log_info(logger,"##<%d> - <%s>:<%s> Se eliminó el hard link del bloque lógico <%d> al bloque físico <%d>",query_id,nombre_file_a_escribir,nombre_tag_a_escribir,numero_bloque_logico_a_escribir,atoi(bloque_fisico_asociado)); 

            if (!crear_hard_link(ruta_bloque_fisico_a_escribir,ruta_a_leer_bloque_logico)) 
            {
            log_error(logger, "Fallo al crear hard link logico->fisico. Intentando cleanup.");
             return 12;
            }

            log_info(logger,"##<%d> - <%s>:<%s> Se agregó el hard link del bloque lógico <%d> al bloque físico <%d>",query_id,nombre_file_a_escribir,nombre_tag_a_escribir,numero_bloque_logico_a_escribir,bloque_fisico);               

            // sólo si link ok, actualizamos metadata
            pthread_mutex_lock(&mutex_metadata_config);
            agregar_bloque_a_metadata_config(ruta_metadata_config, bloque_fisico,numero_bloque_logico_a_escribir);
            pthread_mutex_unlock(&mutex_metadata_config);

            log_info(logger, "Se agregó hard link: %s -> %s y actualizado metadata", ruta_bloque_fisico_a_escribir, ruta_a_leer_bloque_logico);

            log_info(logger,"##<%d> - Bloque Lógico Escrito <%s>:<%s> - Número de Bloque: <%d>",query_id,nombre_file_a_escribir,nombre_tag_a_escribir,numero_bloque_logico_a_escribir);

            free(ruta_bloque_fisico_a_escribir);


          }

          return 10;

        }

        if(bloque_tiene_mas_de_dos_hardlinks(ruta_bloque_fisico_a_escribir) == false){

            // Se debe escribir el bloque fisico en el mismo archivo de bloque fisico que apunta el bloque logico

            char* ruta_directorio_bloque_fisicos = string_duplicate(ruta_storage);
            string_append(&ruta_directorio_bloque_fisicos,"/physical_blocks");

            log_info(logger,"Se escribe sobre el mismo bloque fisico que apunta el bloque logico");

            ruta_bloque_fisico_a_escribir = obtener_bloque_fisico_desde_bloque_logico(ruta_a_leer_bloque_logico,ruta_directorio_bloque_fisicos);

            if (!escribir_en_archivo(ruta_bloque_fisico_a_escribir, contenido_a_escribir,retardo_acceso_bloque_entero,block_size,largo_contenido)) {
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

bool escribir_en_archivo(char* ruta, void* contenido, int retardo_acceso_bloque_entero, int tamanio_bloque, int tamaño_real) {

    FILE* archivo = fopen(ruta, "wb");
    if (archivo == NULL) {
        log_error(logger, "Error al abrir el archivo '%s' para escritura: %s",
                  ruta, strerror(errno));
        return false;
    }

    usleep(retardo_acceso_bloque_entero * 100);

    void* buffer = calloc(1, tamanio_bloque);   // bloque inicializado en 0
    if(buffer == NULL) {
        fclose(archivo);
        return false;
    }

    // copiar SOLO la parte real
    memcpy(buffer, contenido, tamaño_real);

    size_t escrito = fwrite(buffer, 1, tamanio_bloque, archivo);

    free(buffer);
    fclose(archivo);

    return escrito == tamanio_bloque;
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




void agregar_bloque_a_metadata_config(char* ruta_metadata, int nuevo_bloque,int numero_bloque_logico){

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

        char* blocks = string_new();

        string_append(&blocks,"[");


        for(int i=0; i<	string_array_size(bloques_fisicos_asociados);i++){

            char* valor_a_incluir = bloques_fisicos_asociados[i];

            if (i != numero_bloque_logico && i != string_array_size(bloques_fisicos_asociados) -1)
            {
                
                string_append(&blocks,valor_a_incluir);
                string_append(&blocks,",");

            }

            if (i != numero_bloque_logico && i == string_array_size(bloques_fisicos_asociados) -1)
            {
                
                string_append(&blocks,valor_a_incluir);

            }
            
            

            if (i == numero_bloque_logico && i != string_array_size(bloques_fisicos_asociados) -1)
            {

                string_append(&blocks,string_itoa(nuevo_bloque));
                string_append(&blocks,",");
                
            }

            if(i == numero_bloque_logico && i == string_array_size(bloques_fisicos_asociados) -1)
            {

                string_append(&blocks,string_itoa(nuevo_bloque));

            }

            free(valor_a_incluir);

        
       }

       string_append(&blocks,"]");

       config_set_value(config_metadata,"BLOCKS",blocks);
       
       config_save(config_metadata);

       free(blocks);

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

void imprimir_contenido_hex(void* contenido, int len) {
    unsigned char* data = contenido;
    printf("Contenido (hex): ");
    for (int i = 0; i < len; i++) {
        printf("%02X ", data[i]);
    }
    printf("\n");
}








