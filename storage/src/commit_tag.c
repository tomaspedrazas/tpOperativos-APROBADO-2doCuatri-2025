#include "commit_tag.h"

int commit_tag(char* nombre_archivo,char* nombre_tag, int id_query,int retardo_acceso_bloque_entero,char* punto_montaje_fs) {
    
    char* ruta_file_a_commitear = string_duplicate(ruta_archivo_files);
    string_append(&ruta_file_a_commitear,"/");
    string_append(&ruta_file_a_commitear,nombre_archivo);

    if (!existe_directorio(ruta_file_a_commitear)) {
        log_error(logger, "##<%d> - No existe el FILE <%s>", id_query, nombre_archivo);

        free(ruta_file_a_commitear);

        return 2;
    }

    char* ruta_tag = string_duplicate(ruta_file_a_commitear);
    string_append(&ruta_tag,"/");
    string_append(&ruta_tag,nombre_tag);


    if (!existe_directorio(ruta_tag)) {
        log_error(logger, "##<%d> - No existe <%s>:<%s>", id_query, nombre_archivo, nombre_tag);

        free(ruta_file_a_commitear);
        free(ruta_tag);

        return 3;
    }



    char* ruta_metadata = malloc(strlen(ruta_tag) + strlen("/metadata.config") + 1);
    ruta_metadata = string_duplicate(ruta_tag);
    string_append(&ruta_metadata,"/metadata.config");

    char* ruta_directorio_bloques_logicos = string_duplicate(ruta_tag);

    string_append(&ruta_directorio_bloques_logicos,"/logical_blocks");

    char* ruta_archivo_bloque_fisico_0 = string_duplicate(ruta_archivo_bloques_fisicos);

    string_append(&ruta_archivo_bloque_fisico_0,"/block0000.dat");

    log_info(logger,"La ruta de aceso al bloque fisico 0 es: %s",ruta_archivo_bloque_fisico_0);

    pthread_mutex_lock(&mutex_metadata_config);
    t_config* metadata_tag = config_create(ruta_metadata);

    if (metadata_tag == NULL)
    {
        log_error(logger,"No se pudo abrir el config de %s:%s",nombre_archivo,nombre_tag);

        free(ruta_file_a_commitear);
        free(ruta_tag);
        free(metadata_tag);

    }

    if(string_to_estado_tag(config_get_string_value(metadata_tag,"ESTADO")) == COMMITED)
    {

        log_warning(logger,"El FILE:TAG %s:%s ya se encuentra COMMITEADO",nombre_archivo,nombre_tag);
        
        free(ruta_file_a_commitear);
        free(ruta_tag);
        free(metadata_tag);
        return 11;


    }

    log_info(logger,"La ruta del punto montaje es %s",punto_montaje_fs);

    char* ruta_blocks_hash_index = string_duplicate(punto_montaje_fs);
    string_append(&ruta_blocks_hash_index,"/blocks_hash_index.config");


    pthread_mutex_lock(&mutex_block_hash_index);
    t_config* block_hash_index_config = config_create(ruta_blocks_hash_index);

    if(block_hash_index_config == NULL) {

        log_error(logger,"No se pudo abrir el block_hash_index_config en la ruta %s",ruta_archivo_hash_index);

     }


    // int tamanio = config_get_int_value(metadata_tag,"TAMANIO");

    // int cantidad_bloques_file_tag = cantidad_bloques_necesarios(tamanio);

    char** bloques_fisicos_asociados = config_get_array_value(metadata_tag,"BLOCKS");

    if(string_array_is_empty(bloques_fisicos_asociados)== true){

        log_info(logger,"EL FILE:TAG no tiene bloques fisicos escritos asociados");

        config_destroy(block_hash_index_config);

        pthread_mutex_unlock(&mutex_block_hash_index);


    }

    if(string_array_size(bloques_fisicos_asociados) == 1)
    {

     log_info(logger,"Ingresa al caso que solo hay un bloque logico escrito y un solo bloque fisico asociado al FILE:TAG");

      int iterador = 0;

        while(iterador != string_array_size(bloques_fisicos_asociados))
        
        {

         char* ruta_bloque_logico = string_duplicate(ruta_directorio_bloques_logicos);
         
         string_append(&ruta_bloque_logico,"/");
         string_append(&ruta_bloque_logico,nombre_bloque_logico(iterador));


            log_info(logger,"El bloque logico %d apunta al bloque fisico %s",iterador,bloques_fisicos_asociados[0]);

            char* value_a_incluir_en_config = formatear_block(bloques_fisicos_asociados[0]);

            log_info(logger,"EL valor de la ruta del bloque logico a leer es %s",ruta_bloque_logico);

            void* contenido_bloque_logico = leer_bloque_logico(ruta_bloque_logico,(size_t) block_size,retardo_acceso_bloque_entero);

            log_info(logger,"El hash del bloque logico al que apunta el bloque fisico: %d es %s",atoi(bloques_fisicos_asociados[0]),crypto_md5(contenido_bloque_logico,block_size));

             if (config_has_property(block_hash_index_config,crypto_md5(contenido_bloque_logico,block_size)) == true && atoi(bloques_fisicos_asociados[iterador]) != 0)
            
                {

                log_info(logger,"Ingresa al IF donde reconoce que el hash se encuentra en el block_hash_index.config");

                
                char* bloque_fisico = config_get_string_value (block_hash_index_config,crypto_md5(contenido_bloque_logico,block_size));

                char* numero_bloque_fisico_a_incorporar = string_substring(bloque_fisico,5,4);

                log_info(logger,"El valor como char* del bloque fisico que debe asociarse al FILE:TAG es %s",numero_bloque_fisico_a_incorporar);

                int numero_bloque_fisico_a_asociar_a_file_tag = atoi(numero_bloque_fisico_a_incorporar);

                log_info(logger,"El bloque fisico que se debe asociar al FILE:TAG ya que tiene el mismo contenido es %d",numero_bloque_fisico_a_asociar_a_file_tag);

                // Elimino hard_link de Bloque Logico a Bloque Fisico actual
                
                eliminar_hard_link(ruta_bloque_logico);

                log_info(logger,"##<%d> - <%s>:<%s> Se eliminó el hard link del bloque lógico <%d> al bloque físico <%d>",id_query,nombre_archivo,nombre_tag,iterador,atoi(bloques_fisicos_asociados[0]));

                //Asocio hard_link a nuevo Bloque Fisico 

                char* ruta_bloque_fisico_a_asociar = string_duplicate(ruta_archivo_bloques_fisicos);

                string_append(&ruta_bloque_fisico_a_asociar,"/");
                string_append(&ruta_bloque_fisico_a_asociar, formatear_block(numero_bloque_fisico_a_incorporar));
                string_append(&ruta_bloque_fisico_a_asociar,".dat");

                crear_hard_link(ruta_bloque_fisico_a_asociar,ruta_bloque_logico);

                log_info(logger,"##<%d> - <%s>:<%s> Se agregó el hard link del bloque lógico <%d> al bloque físico <%d>",id_query,nombre_archivo,nombre_tag,iterador,numero_bloque_fisico_a_asociar_a_file_tag);

                //Actualizo bitmap


                pthread_mutex_lock(&mutex_bitmap);
                marcar_bloque_libre(ruta_archivo_bitmap,atoi(bloques_fisicos_asociados[0]),cantidad_bloques);
                pthread_mutex_unlock(&mutex_bitmap);

                log_info(logger,"##<%d> - Bloque Físico Liberado - Número de Bloque: <%d>",id_query,atoi(bloques_fisicos_asociados[0]));

                //Actualizo metadata.config

                char* blocks_a_actualizar = string_new();
                string_append(&blocks_a_actualizar,"[");
                string_append(&blocks_a_actualizar,string_itoa(numero_bloque_fisico_a_asociar_a_file_tag));
                string_append(&blocks_a_actualizar,"]");

                config_set_value(metadata_tag,"BLOCKS",blocks_a_actualizar);
                config_save(metadata_tag);

                log_info(logger,"##<%d> - <%s>:<%s> Bloque Lógico <%d> se reasigna de <%d> a <%d>",id_query,nombre_archivo,nombre_tag,iterador,atoi(bloques_fisicos_asociados[0]),numero_bloque_fisico_a_asociar_a_file_tag);

                free(blocks_a_actualizar);
                
                }

            if (config_has_property(block_hash_index_config,crypto_md5(contenido_bloque_logico,block_size)) == false && atoi(bloques_fisicos_asociados[iterador]) != 0)
            
                {

                log_info(logger,"Ingresa al IF donde  el HASH NO se encuentra en el block_hash_index.config");

                config_set_value(block_hash_index_config,crypto_md5(contenido_bloque_logico,block_size),value_a_incluir_en_config);
                
                }

            if (atoi(bloques_fisicos_asociados[iterador]) == 0)
            {
                char* blocks_a_actualizar = string_new();

                string_append(&blocks_a_actualizar,"[");
                string_append(&blocks_a_actualizar,"0");
                string_append(&blocks_a_actualizar,"]");

                config_set_value(metadata_tag,"BLOCKS",blocks_a_actualizar);
                config_save(metadata_tag);

                free(blocks_a_actualizar);
            }
            


                iterador ++;


            }   
        

          }



    if(string_array_is_empty(bloques_fisicos_asociados) == false && string_array_size(bloques_fisicos_asociados) > 1){
    
        log_info(logger,"El FILE:TAG tiene mas de un bloque fisico asociado y hay que evaluar si hay que consolidar los bloques fisicos");

        char* blocks_a_actualizar = string_new();

        string_append(&blocks_a_actualizar,"[");

        log_info(logger,"La cantidad de numeros dentro del metadata.config del FILE:TAG %s:%s es %d",nombre_archivo,nombre_tag,string_array_size(bloques_fisicos_asociados));

        for(int i=0;i<string_array_size(bloques_fisicos_asociados);i++){

         char* ruta_bloque_logico = string_duplicate(ruta_directorio_bloques_logicos);
         
         string_append(&ruta_bloque_logico,"/");
         string_append(&ruta_bloque_logico,nombre_bloque_logico(i));

         log_info(logger,"La ruta del bloque logico a leer es  %s",ruta_bloque_logico);

         void* contenido_bloque_logico = leer_bloque_logico(ruta_bloque_logico,(size_t) block_size,retardo_acceso_bloque_entero);
        
            if (config_has_property(block_hash_index_config,crypto_md5(contenido_bloque_logico,block_size)) == true && atoi(bloques_fisicos_asociados[i]) != 0)
            {

                char* bloque_fisico_a_liberar = bloques_fisicos_asociados[i];

                char* bloque_fisico_a_asociar = config_get_string_value (block_hash_index_config,crypto_md5(contenido_bloque_logico,block_size));


                char* numero_bloque_fisico_a_incorporar = string_substring(bloque_fisico_a_asociar,5,4);

                int numero_bloque_fisico_a_asociar_a_file_tag = atoi(numero_bloque_fisico_a_incorporar);

                log_info(logger,"El bloque fisico que se debe asociar al FILE:TAG ya que tiene el mismo contenido es %d y el bloque fisico a liberar es %d",numero_bloque_fisico_a_asociar_a_file_tag,atoi(bloque_fisico_a_liberar));

               // Elimino hard_link de Bloque Logico a Bloque Fisico actual
                
                eliminar_hard_link(ruta_bloque_logico);

                log_info(logger,"##<%d> - <%s>:<%s> Se eliminó el hard link del bloque lógico <%d> al bloque físico <%d>",id_query,nombre_archivo,nombre_tag,i,atoi(bloque_fisico_a_liberar));

                //Asocio hard_link a nuevo Bloque Fisico 

                char* ruta_bloque_fisico_a_asociar = string_duplicate(ruta_archivo_bloques_fisicos);

                string_append(&ruta_bloque_fisico_a_asociar,"/");
                string_append(&ruta_bloque_fisico_a_asociar,formatear_block(numero_bloque_fisico_a_incorporar));
                string_append(&ruta_bloque_fisico_a_asociar,".dat");

                crear_hard_link(ruta_bloque_fisico_a_asociar,ruta_bloque_logico);

                log_info(logger,"##<%d> - <%s>:<%s> Se agregó el hard link del bloque lógico <%d> al bloque físico <%d>",id_query,nombre_archivo,nombre_tag,i,numero_bloque_fisico_a_asociar_a_file_tag);


                //Actualizo bitmap
                pthread_mutex_lock(&mutex_bitmap);
                marcar_bloque_libre(ruta_archivo_bitmap,atoi(bloque_fisico_a_liberar),cantidad_bloques);
                pthread_mutex_unlock(&mutex_bitmap);

                log_info(logger,"##<%d> - Bloque Físico Liberado - Número de Bloque: <%d>",id_query,atoi(bloque_fisico_a_liberar));

                //Actualizo metadata.config

                if(i !=  string_array_size(bloques_fisicos_asociados) - 1)
                {

                    string_append(&blocks_a_actualizar,string_itoa(numero_bloque_fisico_a_asociar_a_file_tag));
                    string_append(&blocks_a_actualizar,",");

                }

                if (i ==  string_array_size(bloques_fisicos_asociados) - 1)
                {

                    string_append(&blocks_a_actualizar,string_itoa(numero_bloque_fisico_a_asociar_a_file_tag));

                }

                log_info(logger,"##<%d> - <%s>:<%s> Bloque Lógico <%d> se reasigna de <%d> a <%d>",id_query,nombre_archivo,nombre_tag,i,atoi(bloque_fisico_a_liberar),numero_bloque_fisico_a_asociar_a_file_tag);

            }

            if (config_has_property(block_hash_index_config,crypto_md5(contenido_bloque_logico,block_size)) == false && atoi(bloques_fisicos_asociados[i]) != 0)
            {
                
                //Agregar nuevo HASH a block_hash_index_config

                char* block_a_incluir_en_config = formatear_block(bloques_fisicos_asociados[i]);

                config_set_value(block_hash_index_config,crypto_md5(contenido_bloque_logico,block_size),block_a_incluir_en_config);

                config_save(block_hash_index_config);


                //Sigo completando el char* Blocks para luego actualizar el metadata.config

                if (i !=  string_array_size(bloques_fisicos_asociados) - 1)
                {
                    
                    string_append(&blocks_a_actualizar,bloques_fisicos_asociados[i]);
                    string_append(&blocks_a_actualizar,",");

                }

                if (i ==  string_array_size(bloques_fisicos_asociados) - 1)
                {
                    string_append(&blocks_a_actualizar,bloques_fisicos_asociados[i]);
                }

            }

            if(atoi(bloques_fisicos_asociados[i]) == 0 && i !=  string_array_size(bloques_fisicos_asociados) - 1)
            {

                string_append(&blocks_a_actualizar,"0");
                string_append(&blocks_a_actualizar,",");

            }

            if(atoi(bloques_fisicos_asociados[i]) == 0 && i ==  string_array_size(bloques_fisicos_asociados) - 1)
            {

                string_append(&blocks_a_actualizar,"0");

            }

         }   
        

       string_append(&blocks_a_actualizar,"]");

       config_set_value(metadata_tag,"BLOCKS",blocks_a_actualizar);

       config_save(metadata_tag);

    }

    //Actualizo block_hash_index_config

    config_save(block_hash_index_config);
            
    config_destroy(block_hash_index_config);

    pthread_mutex_unlock(&mutex_block_hash_index);

    //Actualizo metadata.config del FILE:TAG

    config_set_value(metadata_tag,"ESTADO","COMMITED");

    config_save(metadata_tag);

    config_destroy(metadata_tag);

    pthread_mutex_unlock(&mutex_metadata_config);


    log_info(logger,"##<%d> - Commit de File:Tag <%s>:<%s>",id_query,nombre_archivo,nombre_tag);

    free(ruta_file_a_commitear);
    free(ruta_tag);
    free(ruta_metadata);

    return 10;
}








void reemplazar_bloque_fisico_en_config(t_config* cfg, int index, int bloque_existente) {

    char** bloques = config_get_array_value(cfg, "BLOCKS");
    if (!bloques) return;

    // Contar cantidad de bloques
    int count = 0;
    while (bloques[count] != NULL)
        count++;

    // Verificar si ya existe ese bloque físico en otro índice
    for (int j = 0; j < count; j++) {
        if (j != index && atoi(bloques[j]) == bloque_existente) {
            log_error(logger, "ERROR: bloque físico %d ya existe en BLOCKS, no puede duplicarse.", bloque_existente);
            return; // no reemplazar
        }
    }

    // Crear string del bloque nuevo
    char nuevo[16];
    sprintf(nuevo, "%d", bloque_existente);

    free(bloques[index]);
    bloques[index] = strdup(nuevo);

    // reconstruir BLOCKS=[...]
    int size = 2; // brackets
    for (int i = 0; i < count; i++)
        size += strlen(bloques[i]) + 2;

    char* buffer = malloc(size + 1);
    buffer[0] = '\0';

    strcat(buffer, "[");
    for (int i = 0; i < count; i++) {
        strcat(buffer, bloques[i]);
        if (i < count - 1)
            strcat(buffer, ", ");
    }
    strcat(buffer, "]");

    config_set_value(cfg, "BLOCKS", buffer);
    free(buffer);
}
