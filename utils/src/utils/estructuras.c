#include <utils/estructuras.h>

t_list* lista_bloques;


t_list* workers_head = NULL;
pthread_mutex_t mutex_workers = PTHREAD_MUTEX_INITIALIZER;

void crear_lista_bloques(int cantidad_bloques_a_agregar) {
    lista_bloques = list_create();

    for (int j = 0; j < cantidad_bloques_a_agregar; j++) {
        t_bloque_fisico* bloque_a_agregar = malloc(sizeof(t_bloque_fisico));

        // Generar nombre dinámico del bloque con formato "block0000"
        bloque_a_agregar->nombre = malloc(16);  // suficiente para "block" + 4 dígitos + '\0'
        snprintf(bloque_a_agregar->nombre, 16, "block%04d", j);

        // Inicializar stream y tamaño (ejemplo: null por ahora)
        bloque_a_agregar->stream = NULL;
        bloque_a_agregar->tamanio = 0;

        // Hash en NULL hasta que se setee el stream
        bloque_a_agregar->hash = NULL;

        list_add(lista_bloques, bloque_a_agregar);
    }
}

const char* estado_tag_to_string(t_estado_tag estado) {
    switch (estado) {
        case WORK_IN_PROGRESS: return "WORK_IN_PROGRESS";
        case COMMITED:       return "COMMITED";
        default:               return "DESCONOCIDO";
    }
}

t_estado_tag string_to_estado_tag(const char* str) {
    if (strcmp(str, "WORK_IN_PROGRESS") == 0) return WORK_IN_PROGRESS;
    if (strcmp(str, "COMMITED") == 0) return COMMITED;
    else{

        return ERROR;
    
    }
}

void inicializar_lista_workers() {
    workers_head = NULL;
    pthread_mutex_init(&mutex_workers, NULL);
    // mutex_cantidad ya fue inicializado arriba, pero si lo prefieres:
    // pthread_mutex_init(&mutex_cantidad, NULL);
}

void agregar_worker_a_lista(t_worker* w) {
    pthread_mutex_lock(&mutex_workers);

    if (workers_head == NULL) {
        workers_head = list_create();
        if (workers_head == NULL) {
            // manejo de error mínimo
            pthread_mutex_unlock(&mutex_workers);
            perror("list_create fallo");
            exit(EXIT_FAILURE);
        }
    }

    list_add(workers_head, w);
    pthread_mutex_unlock(&mutex_workers);
}

t_worker* eliminar_worker_de_lista(int socket) {
    pthread_mutex_lock(&mutex_workers);

    t_worker* eliminado = NULL;
    if (workers_head != NULL) {
        int size = list_size(workers_head);
        for (int i = 0; i < size; ++i) {
            t_worker* w = (t_worker*) list_get(workers_head, i);
            if (w != NULL && w->socket == socket) {
                eliminado = (t_worker*) list_remove(workers_head, i); // devuelve el elemento eliminado
                break;
            }
        }
    }

    pthread_mutex_unlock(&mutex_workers);
    return eliminado;
}

t_worker* buscar_worker_por_socket(int socket) {
    pthread_mutex_lock(&mutex_workers);

    t_worker* encontrado = NULL;
    if (workers_head != NULL) {
        int size = list_size(workers_head);
        for (int i = 0; i < size; ++i) {
            t_worker* w = (t_worker*) list_get(workers_head, i);
            if (w != NULL && w->socket == socket) {
                encontrado = w;
                break;
            }
        }
    }

    pthread_mutex_unlock(&mutex_workers);
    return encontrado;
}

t_tag_metadata* leer_metadata_tag_v2(char* ruta_metadata){

    t_tag_metadata* file_tag = malloc(sizeof(t_tag_metadata));

    t_config* config_a_leer = config_create(ruta_metadata);

    if(config_a_leer == NULL){

        printf("No se pudo leer config en ruta %s",ruta_metadata);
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
