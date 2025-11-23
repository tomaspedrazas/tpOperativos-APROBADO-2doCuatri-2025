#include "commit_tag.h"

int commit_tag(char* nombre_archivo,char* nombre_tag, int id_query,int retardo_acceso_bloque_entero,char* punto_montaje_fs) {
    
    char* ruta_file_a_commitear = string_duplicate(ruta_archivo_files);
    string_append(&ruta_file_a_commitear,"/");
    string_append(&ruta_file_a_commitear,nombre_archivo);

    if (!existe_directorio(ruta_file_a_commitear)) {
        log_error(logger, "##<%d> - No existe el FILE <%s>", id_query, nombre_archivo);
        return 2;
    }

    char* ruta_tag = string_duplicate(ruta_file_a_commitear);
    string_append(&ruta_tag,"/");
    string_append(&ruta_tag,nombre_tag);


    if (!existe_directorio(ruta_tag)) {
        log_error(logger, "##<%d> - No existe <%s>:<%s>", id_query, nombre_archivo, nombre_tag);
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

    
    t_config* metadata_tag = config_create(ruta_metadata);

    if (metadata_tag == NULL)
    {
        log_error(logger,"No se pudo abrir el config de %s:%s",nombre_archivo,nombre_tag);

    }

    log_info(logger,"La ruta del punto montaje es %s",punto_montaje_fs);

    char* ruta_blocks_hash_index = string_duplicate(punto_montaje_fs);
    string_append(&ruta_blocks_hash_index,"/blocks_hash_index.config");


    t_config* block_hash_index_config = config_create(ruta_blocks_hash_index);

    if(block_hash_index_config == NULL) {

        log_error(logger,"No se pudo abrir el block_hash_index_config en la ruta %s",ruta_archivo_hash_index);

     }


    


    // Recorrer bloques lógicos y recalcular MD5

    int tamanio = config_get_int_value(metadata_tag,"TAMANIO");

    int cantidad_bloques_file_tag = cantidad_bloques_necesarios(tamanio);

    char** bloques_fisicos_asociados = config_get_array_value(metadata_tag,"BLOCKS");

    if(string_array_is_empty(bloques_fisicos_asociados)== true){

        log_info(logger,"EL FILE:TAG no tiene bloques fisicos escritos asociados");


    }

    if(string_array_size(bloques_fisicos_asociados) == 1){

        for(int i = 0; i < cantidad_bloques_file_tag; i++){

         char* ruta_bloque_logico = string_duplicate(ruta_directorio_bloques_logicos);
         
         string_append(&ruta_bloque_logico,"/");
         string_append(&ruta_bloque_logico,nombre_bloque_logico(i));

         log_info(logger,"La ruta del bloque logico asociado al bloque fisico es %s",ruta_bloque_logico);

         if(son_hardlinks(ruta_bloque_logico,ruta_archivo_bloque_fisico_0) == false){

            log_info(logger,"El bloque logico %d apunta al bloque fisico %s",i,bloques_fisicos_asociados[0]);

            char* value_a_incluir_en_config = formatear_block(bloques_fisicos_asociados[0]);

            void* contenido_bloque_logico = leer_bloque_logico(ruta_bloque_logico,(size_t) block_size);

            config_set_value(block_hash_index_config,crypto_md5(contenido_bloque_logico,block_size),value_a_incluir_en_config);

            config_save(block_hash_index_config);
            
            config_destroy(block_hash_index_config);

            }   
        

          }

        }


    if(string_array_is_empty(bloques_fisicos_asociados) == false && string_array_size(bloques_fisicos_asociados) > 1){
    
        log_info(logger,"El FILE:TAG tiene mas de un bloque fisico asociado y hay que evaluar si hay que consolidar los bloques fisicos");

        for (int i = 0; i < cantidad_bloques_file_tag; i++) {
            int bloque_fisico = obtener_bloque_fisico_por_tag(ruta_tag, i);
            if (bloque_fisico < 0) continue;

                char* md5_nuevo = calcular_md5_bloque(bloque_fisico,ruta_archivo_bloques_fisicos);

                // Si hay duplicados, deduplicar y liberar bloque
                int bloque_existente = buscar_bloque_por_md5(md5_nuevo);
                if (bloque_existente >= 0 && bloque_existente != bloque_fisico) {
                    reemplazar_bloque_fisico_en_config(metadata_tag, i, bloque_existente);

                    pthread_mutex_lock(&mutex_bitmap);
                    marcar_bloque_libre(ruta_archivo_bitmap,bloque_fisico,cantidad_bloques);
                    pthread_mutex_unlock(&mutex_bitmap);


                    log_info(logger, "##<%d> - Bloque físico %d deduplicado con %d en <%s>:<%s>",
                        id_query, bloque_fisico, bloque_existente, nombre_archivo, nombre_tag);
                }

            free(md5_nuevo);
        }

    }

    config_set_value(metadata_tag,"ESTADO","COMMITED");

    config_save(metadata_tag);

    config_destroy(metadata_tag);


    log_info(logger,"##<%d> - Commit de File:Tag <%s>:<%s>",id_query,nombre_archivo,nombre_tag);

    free(ruta_tag);
    free(ruta_metadata);

    return 0;
}


int cantidad_bloques_necesarios(int tamanio){

    if (tamanio <= 0) return 0;

    int cantidad_bloques = tamanio / block_size;

    log_info(logger,"La cantidad de bloques logicos del FILE:TAG a commitear es: %d",cantidad_bloques);

    return cantidad_bloques;

}

int obtener_bloque_fisico_por_tag(char* ruta_metadata,int iterador){

    t_config* config = config_create(ruta_metadata);
    

    if (!config) {
        log_error(logger, "Error leyendo metadata.config para TAG en ruta para <%s>",ruta_metadata);
        return -1;
    }

    char** bloques = config_get_array_value(config, "BLOCKS");
    if (!bloques) {
        config_destroy(config);
        return -1;
    }

    int bloque_fisico = -1;

    if (bloques[iterador] != NULL){
        bloque_fisico = atoi(bloques[iterador]);
    }

    config_destroy(config);
    return bloque_fisico;
    
}


char* calcular_md5_bloque(int bloque_fisico,char* ruta_directorio_bloques_fisicos){


    char ruta_bloque[256];
    sprintf(ruta_bloque, "%s/block%04d", ruta_directorio_bloques_fisicos, bloque_fisico);

    FILE* f = fopen(ruta_bloque, "rb");
    if (!f) return NULL;

    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);

    void* buffer = malloc(size);
    fread(buffer, 1, size, f);
    fclose(f);

    char* digest = crypto_md5(buffer, size);
    free(buffer);

    // convertir a string hex
    char* md5_str = malloc(33);
    for (int i = 0; i < 16; i++)
        sprintf(&md5_str[i * 2], "%02x", digest[i]);

    md5_str[32] = '\0';

    log_info(logger,"El hash calculado para el bloque fisico %s es: %s",ruta_bloque,md5_str);

    free(digest);
    return md5_str;


}


int buscar_bloque_por_md5(char* md5_buscado){

    FILE* f = fopen("blocks_hash_index.config", "r");
    if (!f) return -1;

    char linea[256];
    while (fgets(linea, sizeof(linea), f)) {

        char hash[64], bloque_str[64];
        sscanf(linea, "%[^=]=%s", hash, bloque_str);

        if (strcmp(hash, md5_buscado) == 0) {
            int numero;
            sscanf(bloque_str, "block%04d", &numero);
            fclose(f);
            return numero;
        }
    }

    fclose(f);
    return -1;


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

char* formatear_block(char* numero) {
    // Convertimos a entero para validar y formatear
    int n = atoi(numero);

    // Reservamos memoria para "block" + 4 dígitos + '\0' = 10 chars
    char* resultado = malloc(10);
    if (!resultado) return NULL;

    // Formateamos con ceros a la izquierda
    sprintf(resultado, "block%04d", n);

    return resultado; // IMPORTANTE: liberar con free() luego
}