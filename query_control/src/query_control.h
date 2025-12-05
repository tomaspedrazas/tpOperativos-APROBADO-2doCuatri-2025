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
extern char *prioridad_cadena;
extern uint32_t prioridad;
extern char* puerto_master;
extern char* log_level;
extern int socket_master;

void leer_config(t_config *config);

void conexiones_query_control();
void enviar_query_a_master(char *path, uint32_t prioridad, int socket);
void recibir_read_data_de_master(int socket);
void recibir_read_data(int socket_cliente, char ***_cadena, char ***_file_tag);

#endif