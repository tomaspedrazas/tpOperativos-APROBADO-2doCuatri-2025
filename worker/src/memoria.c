#include <memoria.h>


void gestionar_memoria(){
    inicializar_memoria();
    inicializar_tabla_frames();
    tablas_queries = list_create();

}

void inicializar_memoria() {
    cantidad_frames = tam_memoria / tam_pagina;

    memoria_principal = malloc(tam_memoria);
    if (!memoria_principal) {
        log_error(logger, "No se pudo reservar memoria para el Worker");
        exit(EXIT_FAILURE);
    }

    memset(memoria_principal, 0, tam_memoria);
    log_info(logger, "Memoria del Worker inicializada (%d bytes, %d frames)", tam_memoria, cantidad_frames);
}

void inicializar_tabla_frames() {
    tabla_frames = malloc(sizeof(t_frame) * cantidad_frames);

    for (int i = 0; i < cantidad_frames; i++) {
        tabla_frames[i].ocupado = 0;
        tabla_frames[i].id_query = -1;
        tabla_frames[i].pagina = -1;
        tabla_frames[i].bit_uso = 0;
        tabla_frames[i].bit_modificado = 0;
        tabla_frames[i].timestamp_lru = 0;
    }
}

t_gestion_query* buscar_gestion_query(int id_query){
    for (int i = 0; i < list_size(tablas_queries); i++) {
        t_gestion_query* tabla = list_get(tablas_queries, i);
        if (tabla->id_query == id_query)
            return tabla;
    }
    return NULL;
}

t_gestion_query* obtener_o_crear_tabla_query(int id_query) {
    t_gestion_query* tabla = buscar_gestion_query(id_query);
    
    if(tabla == NULL){
        tabla = malloc(sizeof(t_gestion_query));
        tabla->id_query = id_query;
        tabla->files_en_uso = list_create();
        list_add(tablas_queries, tabla);
        log_info(logger, "Se creó la estructura de gestión para Query %d", id_query);
    }
    return tabla;
}

t_file_tag_gestion* buscar_file_tag_en_tabla(t_gestion_query* tabla, char* file, char* tag){
    for (int i = 0; i < list_size(tabla->files_en_uso); i++) {
        t_file_tag_gestion* file_tag_gestion = list_get(tabla->files_en_uso, i);
        if (strcmp(file_tag_gestion->nombre_file, file) == 0 && strcmp(file_tag_gestion->tag, tag) == 0)
            return file_tag_gestion;
    }
    return NULL;
}

t_file_tag_gestion* obtener_o_crear_file_tag(t_gestion_query* tabla, char* file, char* tag) {
    t_file_tag_gestion* file_tag_gestion = buscar_file_tag_en_tabla(tabla, file, tag);
    
    if(file_tag_gestion == NULL){
        file_tag_gestion = malloc(sizeof(t_file_tag_gestion));
        file_tag_gestion->nombre_file = strdup(file); // IMPORTANTE: duplicar la cadena
        file_tag_gestion->tag = strdup(tag);         // IMPORTANTE: duplicar la cadena
        file_tag_gestion->paginas = list_create();
        list_add(tabla->files_en_uso, file_tag_gestion);

        log_info(logger, "Se creó la tabla de pagina para FILE:TAG %s:%s", file, tag);
    }
    return file_tag_gestion;
}

t_pagina* buscar_pagina(t_file_tag_gestion* file_tag_gestion, int nro_pagina){
    for (int i = 0; i < list_size(file_tag_gestion->paginas); i++) {
        t_pagina* pagina = list_get(file_tag_gestion->paginas, i);
        if (pagina->numero_pagina == nro_pagina)
            return pagina;
    }
    return NULL;
}

t_pagina* obtener_o_crear_pagina(t_file_tag_gestion* file_tag_gestion, int nro_pagina) {
    
    t_pagina* pagina = buscar_pagina(file_tag_gestion, nro_pagina);

    if(pagina == NULL){
        pagina = malloc(sizeof(t_pagina));
        pagina->numero_pagina = nro_pagina;
        pagina->frame_asignado = -1;
        pagina->bit_presencia = 0;
        list_add(file_tag_gestion->paginas, pagina);
    }
    
    return pagina;
}