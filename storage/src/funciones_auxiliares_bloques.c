#include <funciones_auxiliares_bloques.h>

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

bool existe_archivo(char* ruta) {
    struct stat st;
    return (stat(ruta, &st) == 0 && S_ISREG(st.st_mode));
}