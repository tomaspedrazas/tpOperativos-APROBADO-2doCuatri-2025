#include <manejo_bloques_logicos.h>


char* nombre_bloque_logico(int numero_bloque) {
    // Reservamos memoria para el nombre: 6 dígitos + ".dat" + '\0' = 11 bytes
    char* nombre = malloc(11);
    if (nombre == NULL) {
        log_error(logger,"Error al reservar memoria para el nombre del bloque");
        return NULL;
    }

    // Formateamos con ceros a la izquierda
    sprintf(nombre, "%06d.dat", numero_bloque);

    return nombre; // El caller debe hacer free(nombre)
}


void* leer_bloque_logico(char* ruta_bloque_logico, size_t tam_pagina,int retardo_acceso_bloque_entero) {

    char ruta_real[PATH_MAX];

    if (realpath(ruta_bloque_logico, ruta_real) == NULL) {
        log_error(logger,"Error al resolver la ruta real");
        return NULL;
    }

    FILE* archivo = fopen(ruta_real, "rb");
    if (!archivo) {
        log_error(logger,"No se pudo abrir el bloque físico");
        return NULL;
    }

    // Reservar un buffer EXACTO del tamaño de página
    void* buffer = malloc(tam_pagina);
    if (!buffer) {
        log_error(logger,"malloc");
        fclose(archivo);
        return NULL;
    }

    // Leer hasta tam_pagina bytes (puede leer menos si el archivo es corto)
    usleep(retardo_acceso_bloque_entero * 100);
    size_t leidos = fread(buffer, 1, tam_pagina, archivo);

    // Si el archivo tiene menos bytes → rellenar con ceros
    if (leidos < tam_pagina) {
        memset(buffer + leidos, 0, tam_pagina - leidos);
    }

    fclose(archivo);
    return buffer;     // el caller debe hacer free()
}


bool son_hardlinks(char* path1,char* path2) {
    struct stat st1, st2;

    if (stat(path1, &st1) == -1)
        return false;

    if (stat(path2, &st2) == -1)
        return false;

    return (st1.st_ino == st2.st_ino) && (st1.st_dev == st2.st_dev);
}