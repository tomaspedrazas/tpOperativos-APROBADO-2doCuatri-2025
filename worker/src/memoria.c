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

t_tabla_query* obtener_o_crear_tabla_query(int id_query) {

    // Primero buscar
    for (int i = 0; i < list_size(tablas_queries); i++) {
        t_tabla_query* tabla = list_get(tablas_queries, i);
        if (tabla->id_query == id_query) {
            return tabla; // ya existe
        }
    }

    // Si no existe, crear
    t_tabla_query* nueva = malloc(sizeof(t_tabla_query));
    nueva->id_query = id_query;
    nueva->paginas = list_create();
    list_add(tablas_queries, nueva);

    log_info(logger, "Se creó tabla de páginas para Query %d", id_query);

    return nueva;
}

t_pagina* buscar_pagina(t_tabla_query* tabla, int nro_pag){}
t_pagina* obtener_o_crear_pagina(t_tabla_query* tabla, int nro_pag){}