#ifndef FUNCIONES_AUXILIARES_BLOQUES_H
#define FUNCIONES_AUXILIARES_BLOQUES_H

#include <commons/log.h>
#include <commons/string.h>
#include <commons/config.h>
#include <pthread.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#include <limits.h>
#include <commons/crypto.h>
#include <utils/shared.h>

char* formatear_block(char* numero);

bool existe_archivo(char* ruta);

bool bloque_tiene_mas_de_dos_hardlinks(char* ruta_bloque);

#endif