#include <utils/estructuras.h>

t_list* lista_bloques;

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