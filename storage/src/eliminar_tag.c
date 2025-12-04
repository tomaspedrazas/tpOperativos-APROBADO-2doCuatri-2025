#include "eliminar_tag.h"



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

        log_info(logger,"##<%d> - <%s>:<%s> Se eliminó el hard link del bloque lógico <%d> al bloque físico <%d>",query_id,nombre_file_a_eliminar,nombre_tag_a_eliminar,i,atoi(bloque_fisico_asociado));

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

