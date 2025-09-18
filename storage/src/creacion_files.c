#include <creacion_files.h>

void crear_metadata(const char* ruta_metadata, const char* estado, const int* bloques, int cantidad_bloques, size_t tamanio) {
    FILE* file = fopen(ruta_metadata, "w");
    if (!file) {
        perror("Error creando metadata.config");
        exit(EXIT_FAILURE);
    }

    fprintf(file, "TAMAÑO=%zu\n", tamanio);
    fprintf(file, "BLOCKS=[");

    for (int i = 0; i < cantidad_bloques; i++) {
        fprintf(file, "%d", bloques[i]);
        if (i < cantidad_bloques - 1) fprintf(file, ",");
    }

    fprintf(file, "]\n");
    fprintf(file, "ESTADO=%s\n", estado);
    fclose(file);
}

void crear_logical_blocks(const char* dir_logical, const int* bloques, int cantidad_bloques) {
    for (int i = 0; i < cantidad_bloques; i++) {
        char path_link[256], path_fisico[256];

        snprintf(path_link, sizeof(path_link), "%s/%06d.dat", dir_logical, i);
        snprintf(path_fisico, sizeof(path_fisico), "./physical_blocks/block%04d.dat", bloques[i]);

        if (link(path_fisico, path_link) != 0) {
            perror("Error creando hardlink");
        }
    }
}