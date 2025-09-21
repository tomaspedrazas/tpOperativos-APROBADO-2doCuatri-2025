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

void crear_archivo_inicial(char* ruta_archivo_inicial,int tamanio_bloque){


t_archivo* archivo_inicial = malloc(sizeof(t_archivo));

// Completar_ruta_archivo

archivo_inicial->nombre = malloc(strlen(ruta_archivo_inicial) + 1); // +1 para el '\0'

strcpy(archivo_inicial->nombre,ruta_archivo_inicial);

printf("La ruta del archivo inicial es: %s \n",archivo_inicial->nombre);

char* ruta_tag = string_duplicate(ruta_archivo_inicial);

string_append(&ruta_tag,"/BASE");

t_tag* tag_inicial =  malloc(sizeof(t_tag));

tag_inicial = crear_tag_inicial(ruta_tag,tamanio_bloque);

free(tag_inicial);

free(archivo_inicial);


}

t_tag* crear_tag_inicial(char* ruta_tag,int tamanio_bloque){

t_tag* tag_archivo_inicial = malloc(sizeof(t_tag));

tag_archivo_inicial->nombre_tag = malloc(strlen(ruta_tag) + 1); // +1 para el '\0'

strcpy(tag_archivo_inicial->nombre_tag,ruta_tag); //Completar nombre tag en estructura tag

tag_archivo_inicial->estado = WORK_IN_PROGRESS; //Agregar estado en el TAG 

tag_archivo_inicial->tamanio = tamanio_bloque;

//list_add_in_index(tag_archivo_inicial->bloques_fisicos_asociados,0,&(lista_bloques[0])); //Agregar bloque en la posicion 0

t_bloque_fisico* bloque_fisico_asociado = malloc(sizeof(t_bloque_fisico));

bloque_fisico_asociado = list_get(lista_bloques,0);

tag_archivo_inicial->bloques_fisicos_asociados = list_create();

list_add_in_index(tag_archivo_inicial->bloques_fisicos_asociados, 0, bloque_fisico_asociado);

printf("El primer bloque agregado al archivo %s es: %s ",tag_archivo_inicial->nombre_tag,bloque_fisico_asociado->nombre);



return tag_archivo_inicial;

}