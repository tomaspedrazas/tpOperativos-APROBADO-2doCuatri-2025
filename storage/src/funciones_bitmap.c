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

    printf("Bloque %d marcado como OCUPADO (1)\n", bloque_num);
}