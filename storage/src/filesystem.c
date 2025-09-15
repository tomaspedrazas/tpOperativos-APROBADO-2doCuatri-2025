#include <filesystem.h>

FILE* archivo_bitmap;
char* ruta_archivo_bitmap;
int cantidad_bloques;

void iniciar_filesystem(){

    printf("Iniciamos el FileSystem \n");

    long tamanio_punto_montaje = sizeof(punto_montaje);

    long tamanio_nombre_archivo_bitmap = sizeof("bitmap.bin");

    ruta_archivo_bitmap = malloc((long) tamanio_punto_montaje + (long) tamanio_nombre_archivo_bitmap + 1L);

    if (!ruta_archivo_bitmap) {
        perror("Error en malloc de la ruta del archivo de bitmap");
    }

    ruta_archivo_bitmap = string_duplicate(punto_montaje);


    if(fresh_start_booleano == true){

        string_append(&ruta_archivo_bitmap,"/bitmap.bin");

        armar_archivo_bitmap_nuevo();

        free(ruta_archivo_bitmap);

    }    
    

}

void armar_archivo_bitmap_nuevo(){


     printf("Armamos el archivo de Bitmap \n");

     cantidad_bloques = fs_size / block_size; //Defino la cantidad de Bloques 

     int tamanio_bytes = (cantidad_bloques + 7)/8;

    FILE* archivo_bitmap =  fopen(ruta_archivo_bitmap,"wb+");

     if (archivo_bitmap == NULL) {
        perror("Error creando archivo");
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
        bitarray_clean_bit(bitmap, i); // 1 → libre
    }

    if (msync(bitmap_mem, tamanio_bytes, MS_SYNC) == -1) {
        perror("Error sincronizando con msync");
    }

    bitarray_destroy(bitmap);


    munmap(bitmap_mem, tamanio_bytes);


    fclose(archivo_bitmap);

    printf("Se armo el bitarray en el archivo y se asocio \n");

}




