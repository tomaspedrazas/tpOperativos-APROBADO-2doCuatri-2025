#ifndef FUNCIONES_BITMAP_H
#define FUNCIONES_BITMAP_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <commons/bitarray.h>
#include <utils/shared.h>

void marcar_bloque_ocupado(const char* ruta_bitmap, int bloque_num,int cantidad_bloques);

int obtener_primer_bloque_libre(const char* ruta_bitmap, int cantidad_bloques);

void marcar_bloque_libre(const char* ruta_bitmap, int bloque_num, int cantidad_bloques);

bool bloque_esta_ocupado(const char* ruta_bitmap, int bloque_num, int cantidad_bloques);

#endif