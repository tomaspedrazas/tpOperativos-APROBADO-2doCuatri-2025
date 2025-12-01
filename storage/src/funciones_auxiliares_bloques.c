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


bool bloque_tiene_mas_de_dos_hardlinks(char* ruta_bloque) {
    struct stat info;

    if (stat(ruta_bloque, &info) == -1) {
        log_error(logger, "Error obteniendo stat de '%s': %s",
                  ruta_bloque, strerror(errno));
        return false; // Duda: acá se podría retornar false o abortar según tu flujo
    }

    // Verifica si hay más de dos hard links
    return (info.st_nlink > 2);
}