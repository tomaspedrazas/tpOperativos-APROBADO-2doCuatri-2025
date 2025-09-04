#ifndef QUERY_CONTROL_H
#define QUERY_CONTROL_H


#include <commons/log.h>
#include <commons/string.h>
#include <commons/config.h>
#include <commons/error.h>
#include <utils/shared.h>
#include <utils/conexiones.h>
#include <utils/mensajes.h>

extern char* ruta_archivo_config;
extern char* ip_master;
extern char* puerto_master;
extern char* log_level;
extern int socket_master;

void leer_config(t_config *config);


void conexiones_query_control();

#endif