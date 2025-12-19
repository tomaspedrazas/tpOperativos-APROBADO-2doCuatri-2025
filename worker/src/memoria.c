#include <memoria.h>


void gestionar_memoria(){
    inicializar_memoria();
    inicializar_tabla_frames();
    tablas_queries = list_create();
    tabla_file_tags_global = list_create();

}

void inicializar_memoria() {
    cantidad_frames = tam_memoria / tam_pagina;

    memoria_principal = malloc(tam_memoria);
    if (!memoria_principal) {
        log_error(logger, "No se pudo reservar memoria para el Worker");
        exit(EXIT_FAILURE);
    }

    memset(memoria_principal, '0', tam_memoria);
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


t_file_tag_gestion* buscar_file_tag_global(char* file, char* tag) {
    for (int i = 0; i < list_size(tabla_file_tags_global); i++) {
        t_file_tag_gestion* ft = list_get(tabla_file_tags_global, i);
        if (strcmp(ft->nombre_file, file) == 0 && strcmp(ft->tag, tag) == 0) {
            return ft;
        }
    }
    return NULL;
}

t_file_tag_gestion* obtener_o_crear_file_tag_global(char* file, char* tag) {

    t_file_tag_gestion* ft = buscar_file_tag_global(file, tag);

    if (ft == NULL) {
        ft = malloc(sizeof(t_file_tag_gestion));
        ft->nombre_file = strdup(file);
        ft->tag = strdup(tag);
        ft->paginas = list_create();

        list_add(tabla_file_tags_global, ft);

        log_info(logger, "Se agregó FILE:TAG global %s:%s", file, tag);
    }

    return ft;
}

t_pagina* obtener_o_crear_pagina_global(t_file_tag_gestion* ft, int nro_pagina,t_query* query,int conexion_storage,char* file,char* tag) {
    if (ft == NULL) return NULL;

    // 1) buscar o crear metadata de la página en el File:Tag
    t_pagina* pag = buscar_pagina(ft, nro_pagina);
    if (pag == NULL) {
        pag = obtener_o_crear_pagina(ft, nro_pagina); // inicializa frame_asignado=-1, bit_presencia=false
        if (pag == NULL) return NULL; // fallo malloc interno
    }


    // 2) Si ya está cargada en memoria, actualizar metadata de frame y devolver
    if (pag->bit_presencia && pag->frame_asignado >= 0) {
        int fidx = pag->frame_asignado;
        // marcar uso para CLOCK-M y actualizar timestamp para LRU
        tabla_frames[fidx].bit_uso = true;
        tabla_frames[fidx].timestamp_lru = get_timestamp_ms();
        // retardo por referencia a página
        usleep(retardo_memoria * 100);
        return pag;
    }

    log_info(logger,"Query <%d>: - Memoria Miss - File: <%s> - Tag: <%s> - Pagina: <%d>",query->id_query,file,tag,nro_pagina);

    // 3) Necesitamos un frame: buscar uno libre
    int fidx = buscar_frame_libre();

    // 4) Si no hay frame libre, elegir víctima y liberarla
    if (fidx == -1) {
        fidx = seleccionar_victima();
    
        if (fidx == -1) {
            // no pudimos obtener frame
            return NULL;
        }

        char* vict_file = tabla_frames[fidx].nombre_file;
        char* vict_tag = tabla_frames[fidx].tag;
        int vict_pag = tabla_frames[fidx].pagina;

        // Recorremos todas las queries activas para avisar que esta página se va
        for(int i = 0; i < list_size(tablas_queries); i++) {
            t_gestion_query* q_temp = list_get(tablas_queries, i);
            t_file_tag_gestion* ft_temp = buscar_file_tag_en_tabla(q_temp, vict_file, vict_tag);

            if(ft_temp != NULL) {
                t_pagina* p_temp = buscar_pagina(ft_temp, vict_pag);
                if(p_temp != NULL) {
                    p_temp->bit_presencia = 0;
                    p_temp->frame_asignado = -1;
                    // Opcional: p_temp->bit_modificado = 0; (ya se persistió si era necesario)
                }
            }
        }


        log_info(logger,
        "## Query %d: Se reemplaza la página <%s:%s>/<%d> por la <%s:%s><%d>",
        query->id_query, tabla_frames[fidx].nombre_file, tabla_frames[fidx].tag, tabla_frames[fidx].pagina,
        ft->nombre_file, ft->tag, nro_pagina);

        // Si la víctima está modificada => enviar a Storage
        if (tabla_frames[fidx].bit_modificado) {
            // Guardar valores de la víctima antes de sobreescribir metadata del frame
            char* vict_file = tabla_frames[fidx].nombre_file;
            char* vict_tag  = tabla_frames[fidx].tag;
            int vict_pag_num      = tabla_frames[fidx].pagina;

            void* src = frame_address(fidx);
            // enviar; si falla, podés decidir retry / log / abortar (aquí hacemos log y continuamos si falla)
            if (!enviar_write_a_storage(vict_file, vict_tag, vict_pag_num, src, tam_pagina,query,conexion_storage)) {
                log_error(logger, "Error al enviar pagina %d de %s:%s a Storage al reemplazar", vict_pag_num, vict_file, vict_tag);
                // Podés decidir retornar NULL para indicar error crítico. Aquí seguimos para liberar el frame.
            }
            tabla_frames[fidx].bit_modificado = false;
        }

        // Además, debemos actualizar la metadata de la página víctima (si existe en la tabla global)
        if (tabla_frames[fidx].nombre_file != NULL && tabla_frames[fidx].tag != NULL) {
            t_file_tag_gestion* ft_v = buscar_file_tag_global(tabla_frames[fidx].nombre_file, tabla_frames[fidx].tag);
            if (ft_v != NULL) {
                t_pagina* pag_v = buscar_pagina(ft_v, tabla_frames[fidx].pagina);
                if (pag_v != NULL) {
                    pag_v->bit_presencia = false;
                    pag_v->frame_asignado = -1;
                }
            }
        }

        // limpiar metadata del frame (prepararlo para reutilizar)
        log_info(logger, "Query %d: Se libera el Marco: %d perteneciente al - File: %s - Tag: %s", query->id_query, fidx, tabla_frames[fidx].nombre_file, tabla_frames[fidx].tag);
        free(tabla_frames[fidx].nombre_file); tabla_frames[fidx].nombre_file = NULL;
        free(tabla_frames[fidx].tag); tabla_frames[fidx].tag = NULL;
        tabla_frames[fidx].ocupado = false;
        tabla_frames[fidx].pagina = -1;
        tabla_frames[fidx].bit_uso = false;
        tabla_frames[fidx].bit_modificado = false;
        tabla_frames[fidx].timestamp_lru = 0;
        tabla_frames[fidx].id_query = -1;
    }

    // 5) fidx ahora contiene un frame disponible; cargar la página desde Storage al frame
    void* destino = frame_address(fidx);
    int respuesta_storage = enviar_read_a_storage(ft->nombre_file, ft->tag, nro_pagina, destino,query,conexion_storage,tam_pagina);

    if (respuesta_storage == 0) {
        log_error(logger,
            "Query %d: Página %d fuera del límite en Storage para %s:%s",
            query->id_query, nro_pagina, ft->nombre_file, ft->tag);

        return NULL;
    }
    

    if (respuesta_storage == 2)
    {
        log_info(logger,
            "Query %d: Página nueva %d en %s:%s, inicializando",
            query->id_query, nro_pagina, ft->nombre_file, ft->tag);

        memset(destino, '0', tam_pagina);
    }
    

    // 6) actualizar metadata de frame y de página
    tabla_frames[fidx].ocupado = true;
    tabla_frames[fidx].nombre_file = strdup(ft->nombre_file);
    tabla_frames[fidx].tag = strdup(ft->tag);
    tabla_frames[fidx].pagina = nro_pagina;
    tabla_frames[fidx].bit_uso = true;
    tabla_frames[fidx].bit_modificado = false;
    tabla_frames[fidx].timestamp_lru = get_timestamp_ms();

    log_info(logger,"Se actualizaron los datos de la posicion en la tabla de frames en el frame %d",fidx);

    // id_query lo dejamos en -1 o lo podés setear desde el caller si corresponde:
    // tabla_frames[fidx].id_query = id_del_query_actual; // opcional

    log_info(logger, "Query %d: Se asigna el Marco: %d a la Página: %d perteneciente al - File: %s - Tag: %s", query->id_query, fidx, nro_pagina, ft->nombre_file, ft->tag);
    log_info(logger,"Query <%d>: - Memoria Add - File: - Tag: - Pagina: <%d> - Marco: <%d>",query->id_query,nro_pagina,fidx);

    pag->frame_asignado = fidx;
    pag->bit_presencia = true;

    // 7) retardo por traer la página a memoria
    usleep(retardo_memoria * 100);

    return pag;
}

void eliminar_file_tag_global_si_corresponde(t_file_tag_gestion* ft) {

    bool alguna_presente = false;

    for (int i = 0; i < list_size(ft->paginas); i++) {
        t_pagina* pag = list_get(ft->paginas, i);
        if (pag->bit_presencia == 1) {
            alguna_presente = true;
            break;
        }
    }

    if (!alguna_presente) {

        list_remove_element(tabla_file_tags_global, ft);

        // liberar memoria
        for (int i = 0; i < list_size(ft->paginas); i++) {
            free(list_get(ft->paginas, i));
        }
        list_destroy(ft->paginas);

        free(ft->nombre_file);
        free(ft->tag);
        free(ft);

        log_info(logger, "File:Tag %s:%s removido de global por no tener ninguna página presente",
                 ft->nombre_file, ft->tag);
    }
}


void* frame_address(int frame_index) {
    return (void*)((char*)memoria_principal + ((size_t)frame_index * tam_pagina));
}

int buscar_frame_libre() {
    for (int i = 0; i < cantidad_frames; i++) {
        if (!tabla_frames[i].ocupado) {
            return i; // devuelve índice del frame libre
        }
    }
    return -1; // no hay frames libres
}

int seleccionar_victima() {

    if (strcmp(algoritmo_reemplazo, "LRU") == 0) {
        return seleccionar_victima_lru();
    }
    else {   // CLOCK-M
        return seleccionar_victima_clock_m();
    }
}

int seleccionar_victima_lru() {
    int victima = -1;
    uint64_t min_timestamp = UINT64_MAX;

    for (int i = 0; i < cantidad_frames ; i++) {
        if (tabla_frames[i].ocupado && tabla_frames[i].bit_modificado == false) {
            if (tabla_frames[i].timestamp_lru < min_timestamp) {
                min_timestamp = tabla_frames[i].timestamp_lru;
                victima = i;
            }
        }
    }

    // Si no encontró sin modificar, elige cualquiera (forzado)
    if (victima == -1) {
        for (int i = 0; i < cantidad_frames ; i++) {
            if (tabla_frames[i].ocupado) {
                if (tabla_frames[i].timestamp_lru < min_timestamp) {
                    min_timestamp = tabla_frames[i].timestamp_lru;
                    victima = i;
                }
            }
        }
    }

    return victima;
}

int seleccionar_victima_clock_m() {
    int vueltas = 0;
    int recorridos = 0; // Contador de frames revisados
    
    while (vueltas < 4) {
        t_frame* f = &tabla_frames[puntero_clock];
        
        if (f->ocupado) {
            // Vuelta 0: Buscar U=0, M=0
            if (vueltas == 0) {
                if (!f->bit_uso && !f->bit_modificado) {
                    int victima = puntero_clock;
                    puntero_clock = (puntero_clock + 1) % cantidad_frames;
                    return victima;
                }
            }
            // Vuelta 1: Buscar U=0, M=1 y limpiar U
            else if (vueltas == 1) {
                if (!f->bit_uso && f->bit_modificado) {
                    int victima = puntero_clock;
                    puntero_clock = (puntero_clock + 1) % cantidad_frames;
                    return victima;
                }
                // Limpiar bit de uso en esta vuelta
                if (f->bit_uso) {
                    f->bit_uso = false;
                }
            }
            // Vuelta 2: Buscar U=0, M=0 (después de limpiar)
            else if (vueltas == 2) {
                if (!f->bit_uso && !f->bit_modificado) {
                    int victima = puntero_clock;
                    puntero_clock = (puntero_clock + 1) % cantidad_frames;
                    return victima;
                }
            }
            // Vuelta 3: Buscar U=0, M=1 (última opción)
            else if (vueltas == 3) {
                if (!f->bit_uso && f->bit_modificado) {
                    int victima = puntero_clock;
                    puntero_clock = (puntero_clock + 1) % cantidad_frames;
                    return victima;
                }
            }
        }
        
        puntero_clock = (puntero_clock + 1) % cantidad_frames;
        recorridos++;
        
        // Completamos una vuelta completa
        if (recorridos >= cantidad_frames) {
            vueltas++;
            recorridos = 0;
        }
    }
    
    // Si llegamos aquí, retornamos el frame actual como última opción
    // Esto puede pasar si todos los frames tienen U=1, M=1 al inicio
    int victima = puntero_clock;
    puntero_clock = (puntero_clock + 1) % cantidad_frames;
    return victima;
}

uint64_t get_timestamp_ms() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}