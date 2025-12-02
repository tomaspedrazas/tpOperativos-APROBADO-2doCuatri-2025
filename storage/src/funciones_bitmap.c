#include <funciones_bitmap.h>


void marcar_bloque_ocupado(const char* ruta_bitmap, int bloque_num,int cantidad_bloques) {
    if (bloque_num < 0 || bloque_num >= cantidad_bloques) {
        fprintf(stderr, "Bloque %d fuera de rango\n", bloque_num);
        return;
    }

    int tamanio_bytes = (cantidad_bloques + 7) / 8;

    FILE* archivo = fopen(ruta_bitmap, "rb+");
    if (!archivo) {
        perror("Error abriendo archivo bitmap");
        return;
    }

    int fd = fileno(archivo);

    void* bitmap_mem = mmap(NULL, tamanio_bytes, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (bitmap_mem == MAP_FAILED) {
        perror("Error en mmap");
        fclose(archivo);
        return;
    }

    t_bitarray* bitmap = bitarray_create_with_mode(bitmap_mem, tamanio_bytes, LSB_FIRST);

    bitarray_set_bit(bitmap, bloque_num);  // 1 = ocupado

    if (msync(bitmap_mem, tamanio_bytes, MS_SYNC) == -1) {
        perror("Error sincronizando con msync");
    }

    bitarray_destroy(bitmap);
    munmap(bitmap_mem, tamanio_bytes);
    fclose(archivo);

    // printf("Bloque %d marcado como OCUPADO (1)\n", bloque_num);
}


int obtener_primer_bloque_libre(const char* ruta_bitmap, int cantidad_bloques) {
    int tamanio_bytes = (cantidad_bloques + 7) / 8;

    int fd = open(ruta_bitmap, O_RDWR);
    if (fd == -1) {
        perror("Error abriendo el archivo bitmap");
        return -1;
    }

    void* bitmap_mem = mmap(NULL, tamanio_bytes, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (bitmap_mem == MAP_FAILED) {
        log_error(logger,"Error al mapear el archivo bitmap");
        close(fd);
        return -1;
    }

    t_bitarray* bitmap = bitarray_create_with_mode(bitmap_mem, tamanio_bytes, LSB_FIRST);
    if (bitmap == NULL) {
        log_error(logger,"Error creando el bitarray");
        munmap(bitmap_mem, tamanio_bytes);
        close(fd);
        return -3;
    }

    int bloque_libre = -2;  // Valor por defecto si no se encuentra ningún bloque libre

    for (int i = 0; i < cantidad_bloques; i++) {
        if (!bitarray_test_bit(bitmap, i)) {  // 0 → libre
            bloque_libre = i;
            break;
        }
    }

    bitarray_destroy(bitmap);
    munmap(bitmap_mem, tamanio_bytes);
    close(fd);

    return bloque_libre; // -2 si no hay bloques libres, -1 si hubo error
}


void marcar_bloque_libre(const char* ruta_bitmap, int bloque_num, int cantidad_bloques) {
    if (bloque_num < 0 || bloque_num >= cantidad_bloques) {
        fprintf(stderr, "Bloque %d fuera de rango\n", bloque_num);
        return;
    }

    int tamanio_bytes = (cantidad_bloques + 7) / 8;

    FILE* archivo = fopen(ruta_bitmap, "rb+");
    if (!archivo) {
        perror("Error abriendo archivo bitmap");
        return;
    }

    int fd = fileno(archivo);

    void* bitmap_mem = mmap(NULL, tamanio_bytes, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (bitmap_mem == MAP_FAILED) {
        perror("Error en mmap");
        fclose(archivo);
        return;
    }

    t_bitarray* bitmap = bitarray_create_with_mode(bitmap_mem, tamanio_bytes, LSB_FIRST);

    bitarray_clean_bit(bitmap, bloque_num);  // 0 = libre

    if (msync(bitmap_mem, tamanio_bytes, MS_SYNC) == -1) {
        perror("Error sincronizando con msync");
    }

    bitarray_destroy(bitmap);
    munmap(bitmap_mem, tamanio_bytes);
    fclose(archivo);

    // printf("Bloque %d marcado como LIBRE (0)\n", bloque_num);
}



bool bloque_esta_ocupado(const char* ruta_bitmap, int bloque_num, int cantidad_bloques) {
    if (bloque_num < 0 || bloque_num >= cantidad_bloques) {
        fprintf(stderr, "Bloque %d fuera de rango\n", bloque_num);
        return false;  // O podés decidir devolver -1 en un int
    }

    int tamanio_bytes = (cantidad_bloques + 7) / 8;

    int fd = open(ruta_bitmap, O_RDONLY);
    if (fd == -1) {
        perror("Error abriendo archivo bitmap");
        return false;
    }

    void* bitmap_mem = mmap(NULL, tamanio_bytes, PROT_READ, MAP_SHARED, fd, 0);
    if (bitmap_mem == MAP_FAILED) {
        perror("Error en mmap");
        close(fd);
        return false;
    }

    t_bitarray* bitmap = bitarray_create_with_mode(bitmap_mem, tamanio_bytes, LSB_FIRST);
    if (!bitmap) {
        fprintf(stderr, "Error creando bitarray\n");
        munmap(bitmap_mem, tamanio_bytes);
        close(fd);
        return false;
    }

    bool ocupado = bitarray_test_bit(bitmap, bloque_num); // 1 = ocupado, 0 = libre

    bitarray_destroy(bitmap);
    munmap(bitmap_mem, tamanio_bytes);
    close(fd);

    return ocupado;
}