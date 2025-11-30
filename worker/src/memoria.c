#include <memoria.h>


void gestionar_memoria(){

    //inicializo memoria

    inicializar_memoria();

    //inicializo tabla_frames


    inicializar_tabla_frames();

    //inicializo tabla_paginas_file_tag

    tabla_file_tags_global = list_create();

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
        tabla_frames[i].nro_frame = i;
        tabla_frames[i].tamanio = tam_pagina;
        tabla_frames[i].bit_ocupado = false;
        tabla_frames[i].bit_uso = false;
        tabla_frames[i].bit_modificado = false;
        tabla_frames[i].ultima_vez_accedido = 0;
    }
}

void agregar_elemento_a_lista_file_tags_global(int nro_pagina,char* file,char* tag){

    t_file_tag_paginas* file_tag_pagina = malloc(sizeof(t_file_tag_paginas));

    file_tag_pagina->file = string_duplicate(file);

    file_tag_pagina->tag = string_duplicate(tag);

    file_tag_pagina->tabla_paginas = list_create();

    t_pagina* pagina = malloc(sizeof(t_pagina));

    pagina->nro_pagina = nro_pagina;

    pagina->contenido = NULL;

    pagina->bit_presencia_en_memoria_interna = false;

    list_add(file_tag_pagina->tabla_paginas,pagina);

    list_add(tabla_file_tags_global,file_tag_pagina);

    log_info(logger,"Se agrego la tabla de paginas del FILE:TAG %s:%s",file,tag);


}


t_file_tag_paginas* buscar_file_tag_en_tabla_global(char* file_buscado, char* tag_buscado) {

    t_file_tag_busqueda args = {
        .file = file_buscado,
        .tag = tag_buscado
    };

    return list_find(tabla_file_tags_global, coincide_file_tag, &args);


}

bool coincide_file_tag(void* elemento, void* args_void) {
    t_file_tag_paginas* ft = (t_file_tag_paginas*) elemento;
    t_file_tag_busqueda* args = (t_file_tag_busqueda*) args_void;

    return ft->file && args->file &&
           ft->tag && args->tag &&
           strcmp(ft->file, args->file) == 0 &&
           strcmp(ft->tag, args->tag) == 0;
}




void* frame_address(int frame_index) {
    return (void*)((char*)memoria_principal + ((size_t)frame_index * tam_pagina));
}
