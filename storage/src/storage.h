#ifndef STORAGE_H
#define STORAGE_H

#include <utils_storage.h>


void leer_config_storage(t_config* config);

void castear_variables_de_config();

void obtener_valores_de_archivo_superbloc();

void leer_superbloc_config(t_config* config);

void liberar_recursos(t_log* logger,t_config* config_storage,t_config* config_superbloc);


#endif