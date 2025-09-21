#ifndef FUNCIONES_BITMAP_H
#define FUNCIONES_BITMAP_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <commons/bitarray.h>

void marcar_bloque_ocupado(const char* ruta_bitmap, int bloque_num,int cantidad_bloques);

#endif