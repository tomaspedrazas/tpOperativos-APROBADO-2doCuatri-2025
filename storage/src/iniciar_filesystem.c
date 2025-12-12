#include <iniciar_filesystem.h>

FILE* archivo_bitmap;
char* ruta_archivo_bitmap;
int cantidad_bloques;
char* ruta_archivo_hash_index;
FILE* archivo_hash_index;
char* ruta_archivo_bloques_fisicos;
char* ruta_archivo_files;
char* ruta_archivo_inicial;
char* ruta_primer_bloque;

void iniciar_filesystem(){

    printf("Iniciamos el FileSystem \n");

    cantidad_bloques = fs_size / block_size; //Defino la cantidad de Bloques 

    long tamanio_punto_montaje = sizeof(punto_montaje);

    long tamanio_nombre_archivo_bitmap = sizeof("bitmap.bin");

    long tamanio_nombre_archivo_hash_index = sizeof("blocks_hash_index.config");

    long tamanio_nombre_archivo_bloques_fisicos = sizeof("physical_blocks");

    long tamanio_nombre_archivo_directorio_files = sizeof("files");

    ruta_archivo_bitmap = malloc((long) tamanio_punto_montaje + (long) tamanio_nombre_archivo_bitmap + 1L);

    ruta_archivo_hash_index = malloc((long) tamanio_punto_montaje + (long) tamanio_nombre_archivo_hash_index + 1L);

    ruta_archivo_bloques_fisicos = malloc((long) tamanio_punto_montaje + (long) tamanio_nombre_archivo_bloques_fisicos + 1L);

    ruta_archivo_files = malloc((long) tamanio_punto_montaje + (long) tamanio_nombre_archivo_directorio_files+ 1L);

    if (!ruta_archivo_bitmap) {
        perror("Error en malloc de la ruta del archivo de bitmap");
    }

    ruta_archivo_bitmap = string_duplicate(punto_montaje);

    ruta_archivo_hash_index = string_duplicate(punto_montaje);

    ruta_archivo_bloques_fisicos = string_duplicate(punto_montaje);

    ruta_archivo_files = string_duplicate(punto_montaje);

    string_append(&ruta_archivo_bitmap,"/bitmap.bin");

    string_append(&ruta_archivo_hash_index,"/blocks_hash_index.config");

    string_append(&ruta_archivo_bloques_fisicos,"/physical_blocks");

    string_append(&ruta_archivo_files,"/files");

    ruta_archivo_inicial = string_duplicate(ruta_archivo_files);

    string_append(&ruta_archivo_inicial,"/initial_file");

    ruta_primer_bloque = string_duplicate(ruta_archivo_bloques_fisicos);

    string_append(&ruta_primer_bloque,"/block0000.dat");


    if(fresh_start_booleano == true){

        //Se eliminan los archivos si existiesen

        eliminar_archivos_existentes(ruta_archivo_bitmap,ruta_archivo_hash_index,ruta_archivo_bloques_fisicos,ruta_archivo_files);

        // Se generan los nuevos archivos 

        armar_archivo_bitmap_nuevo();

        armar_archivo_hash_index_nuevo();

        armar_directorio_bloques_fisico();

        armar_directorio_files();

        crear_archivo_inicial(ruta_archivo_inicial,block_size,cantidad_bloques,ruta_archivo_bitmap,ruta_primer_bloque);

        free(ruta_archivo_bitmap);

        free(ruta_archivo_hash_index);

    }    
    
}

void armar_archivo_bitmap_nuevo(){


     printf("Armamos el archivo de Bitmap \n");


     int tamanio_bytes = (cantidad_bloques + 7)/8;

     archivo_bitmap =  fopen(ruta_archivo_bitmap,"wb+");

     printf("La ruta del archivo bitmap es %s \n", ruta_archivo_bitmap);

     if (archivo_bitmap == NULL) {
        perror("Error creando archivo de bitmap");
        exit(EXIT_FAILURE);
    }

    int fd= fileno(archivo_bitmap);

    ftruncate(fd,tamanio_bytes);

    // 3️ Mapear el archivo en memoria

    void* bitmap_mem = mmap(NULL, tamanio_bytes, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (bitmap_mem == MAP_FAILED) {
        perror("Error en mmap");
        fclose(archivo_bitmap);
        exit(EXIT_FAILURE);
    }

    // 4️ Crear el bitarray sobre la memoria mapeada
    t_bitarray* bitmap = bitarray_create_with_mode(bitmap_mem, tamanio_bytes, LSB_FIRST);

    // 5️ Inicializar todos los bits en 0 (bloques ocupados/libres)
    for (int i = 0; i < cantidad_bloques; i++) {
        bitarray_clean_bit(bitmap, i); // 0 → libre
    }

    if (msync(bitmap_mem, tamanio_bytes, MS_SYNC) == -1) {
        perror("Error sincronizando con msync");
    }

    bitarray_destroy(bitmap);


    munmap(bitmap_mem, tamanio_bytes);


    fclose(archivo_bitmap);

    printf("Se armo el bitarray en el archivo y se asocio \n");

}


void armar_archivo_hash_index_nuevo(){

      printf("Armamos el archivo de blocks_hash_index.config (solo block0000)\n");

    FILE* archivo_hash_index = fopen(ruta_archivo_hash_index, "w+");
    if (archivo_hash_index == NULL) {
        log_error(logger,"Error creando archivo de hash_index");
        exit(EXIT_FAILURE);
    }

    // Crear estructura del bloque físico 0
    t_bloque_fisico* bloque = malloc(sizeof(t_bloque_fisico));

    bloque->nombre = malloc(16);
    snprintf(bloque->nombre, 16, "block%04d", 0);

    // Generamos un contenido para el bloque (puede ser su nombre mismo)
    bloque->tamanio = strlen(bloque->nombre);
    bloque->stream = malloc(bloque->tamanio);
    memcpy(bloque->stream, bloque->nombre, bloque->tamanio);

    // Calcular el hash MD5
    bloque->hash = crypto_md5(bloque->stream, bloque->tamanio);

    // Escribir la línea en el archivo
    fprintf(archivo_hash_index, "%s=%s\n", bloque->hash, bloque->nombre);
    fflush(archivo_hash_index);

    fclose(archivo_hash_index);

    printf("Archivo blocks_hash_index.config creado correctamente con block0000\n");

    // Liberar memoria
    free(bloque->stream);
    free(bloque->nombre);
    free(bloque);


}

void armar_directorio_bloques_fisico(){

// Crear un directorio con permisos rwxr-xr-x
    if (mkdir(ruta_archivo_bloques_fisicos, 0755) == -1) {
        perror("No se pudo crear el directorio de bloques fisicos");
        exit(EXIT_FAILURE);
    }

    printf("Directorio creado exitosamente: %s\n", ruta_archivo_bloques_fisicos);


     for (int i = 0; i < cantidad_bloques; i++) {
        char ruta_archivo[256];
        snprintf(ruta_archivo, sizeof(ruta_archivo), "%s/block%04d.dat", ruta_archivo_bloques_fisicos, i);

        FILE* archivo = fopen(ruta_archivo, "wb");
        if (!archivo) {
            perror("Error al crear archivo de bloque");
            continue;
        }

        // Inicializar el bloque con ceros
        void* buffer = calloc(1, block_size);
        fwrite(buffer, 1, block_size, archivo);

        fclose(archivo);
        free(buffer);


    }

    printf("Se genero la ruta physical blocks con los .dat para guardar los bloques fisicos \n");

}

void armar_directorio_files(){

    // Crear un directorio de files con permisos rwxr-xr-x
    if (mkdir(ruta_archivo_files, 0755) == -1) {
        perror("No se pudo crear el directorio de bloques fisicos");
        exit(EXIT_FAILURE);
    }

    printf("Se genero la ruta files para guardar los archivos \n");


}

int borrar_directorio_recursivo(char *path) {
    DIR *dir = opendir(path);
    if (!dir) {
        // Si no existe, no es un error grave
        return errno == ENOENT ? 0 : -1;
    }

    struct dirent *entry;
    char ruta_completa[4096];

    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 ||
            strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        snprintf(ruta_completa, sizeof(ruta_completa), "%s/%s", path, entry->d_name);

        struct stat st;
        stat(ruta_completa, &st);

        if (S_ISDIR(st.st_mode)) {
            // Recursión para subdirectorios
            borrar_directorio_recursivo(ruta_completa);
        }

        // Borrar archivo o directorio vacío
        if (remove(ruta_completa) != 0) {
            // perror("Error eliminando archivo o directorio");
        }
    }

    closedir(dir);

    // Finalmente eliminamos el directorio raíz
    if (rmdir(path) != 0) {
        perror("Error eliminando directorio raíz");
        return -1;
    }

    return 0;
}


void eliminar_archivos_existentes(char* ruta_bitmap,char* ruta_hash_index,char* ruta_blocks,char* ruta_files) 
{

    log_info(logger,"Eliminando filesystem anterior...\n");

    // Borrar archivo bitmap.binvoid eliminar_archivos_existentes(char* ruta_bitmap,char* ruta_hash_index,char* ruta_blocks,char* ruta_files) 
    if (remove(ruta_bitmap) == 0) {
        log_info(logger,"Eliminado: %s\n", ruta_bitmap);
    }

    // Borrar archivo blocks_hash_index.config
    if (remove(ruta_hash_index) == 0) {
        log_info(logger,"Eliminado: %s\n", ruta_hash_index);
    }

    // Borrar directorio physical_blocks y sus archivos
    if (borrar_directorio_recursivo(ruta_blocks) == 0) {
        log_info(logger,"Eliminado directorio: %s\n", ruta_blocks);
    }

    // Borrar directorio files y su contenido
    if (borrar_directorio_recursivo(ruta_files) == 0) {
        log_info(logger,"Eliminado directorio: %s\n", ruta_files);
    }

    log_info(logger,"FileSystem eliminado con éxito.\n");
}










