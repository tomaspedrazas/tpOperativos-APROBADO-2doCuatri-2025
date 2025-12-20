#include <utils/hello.h>
#include <query_control.h>

char *ruta_archivo_config;
char *archivo_query;
char *prioridad_cadena;
uint32_t prioridad;
char *ip_master;
char *puerto_master;
char *log_level;
int socket_master;

int main(int argc, char *argv[])
{
  saludar("query_control");

  if (argc < 3)
  {
    printf("Por favor ingrese un argumento.\n");
    return 1;
  }

  ruta_archivo_config = malloc(strlen(argv[1]) + 1); // Asegurate que el tamaño sea suficiente
  strcpy(ruta_archivo_config, argv[1]);

  archivo_query = malloc(strlen(argv[2]) + 1);
  strcpy(archivo_query, argv[2]);

  prioridad_cadena = malloc(strlen(argv[3]) + 1); 
  strcpy(prioridad_cadena, argv[3]);
  prioridad = (uint32_t) strtoul(prioridad_cadena,NULL,10);

  printf("Se recibe de lo ingresado por el usuario la ruta %s \n", ruta_archivo_config);

  config = config_create(ruta_archivo_config);

  if (config == NULL)
  {
    printf("Error con el config\n");
    return EXIT_FAILURE;
  }

  leer_config(config);

  logger = log_create("logs_query_control.log", "Query_control", 1, log_level_from_string(log_level));

  if (logger == NULL)
  {
    printf("error con el logger\n");
    return EXIT_FAILURE;
  }

  log_trace(logger, "Se obtiene desde el archivo config el valor de la IP_MASTER: %s y el valor del PUERTO_MASTER: %s", ip_master, puerto_master);

  conexiones_query_control();

  config_destroy(config);
  log_destroy(logger);
  free(ruta_archivo_config);

  return 0;
}

void leer_config(t_config *config)
{

  ip_master = config_get_string_value(config, "IP_MASTER");
  puerto_master = config_get_string_value(config, "PUERTO_MASTER");
  log_level = config_get_string_value(config, "LOG_LEVEL");
}

void conexiones_query_control()
{

  socket_master = conectar_a_servidor(ip_master, puerto_master, "Query control conectando a Master");
  enviar_ok(QUERY_CONTROL_HANDSHAKE, socket_master);

  // LOG OBLIGATORIO QUERY CONTROL 1
  log_info(logger, "## Conexión al Master exitosa. IP: %s, Puerto: %s", ip_master, puerto_master);

  enviar_query_a_master(archivo_query, prioridad, socket_master);

  while (1)
  {
    op_code codigo = recibir_codigo_operacion(socket_master);
    switch(codigo)
    {
      case FINALIZACION_QUERY_OK:
        log_info(logger, "## Query Finalizada - OK");
        return;
      case FINALIZACION_QUERY_ERROR:
        log_info(logger, "## Query Finalizada - ERROR");
        return;
      
      case DESCONECTADO:
        log_warning(logger, "Se detectó desconexión del Master");
        return;

      default:
        log_warning(logger, "Código de operación desconocido recibido del Master: %d", codigo);
        break;
      case  READ_COMPLETADO:
        recibir_read_data_de_master(socket_master);
        break;
    }
    
  }
}

void enviar_query_a_master(char *path, uint32_t prioridad, int socket)
{
  t_paquete *paquete = crear_paquete(ENVIAR_PATH_QUERY_MASTER);
  size_t tamanio_path = strlen(path) + 1; // +1 para el caracter nulo
  agregar_a_paquete(paquete, path, tamanio_path);
  agregar_a_paquete(paquete, &prioridad, sizeof(uint32_t));
  enviar_paquete(paquete, socket);
  
  // LOG OBLIGATORIO QUERY CONTROL 2
  log_info(logger, "## Solicitud de ejecución de Query: %s, prioridad: %d", path, prioridad);
  
  eliminar_paquete(paquete);

  log_trace(logger, "Se envió el path %s del query al Master", path);
}

void recibir_read_data_de_master(int socket){
  
    char** cadena;
    char** file_tag;
    recibir_read_data(socket, &cadena, &file_tag);

    if(cadena == NULL){
        log_error(logger, "Error al recibir los datos de lectura del Master");
        return;
    }

    log_info(logger, "## Lectura realizada: Archivo %s, Contenido: %s", *file_tag, *cadena);

    free(*cadena);
    free(cadena);
    free(*file_tag);
    free(file_tag);
}

void recibir_read_data(int socket_cliente, char ***_cadena, char ***_file_tag) {
    int tamanio_cadena;

    size_t buffer_size;
    recv(socket_cliente, &buffer_size, sizeof(size_t), MSG_WAITALL);

    void* buffer = malloc(buffer_size);
    if (buffer == NULL) {
        log_error(logger, "Error al asignar memoria para el buffer");
        return;
    }

    recv(socket_cliente, buffer, buffer_size, MSG_WAITALL);

    size_t offset = 0;
    memcpy(&tamanio_cadena, buffer + offset, sizeof(int));
    offset += sizeof(int);

    char** cadena = malloc(sizeof(char*));
    if (cadena == NULL) {
        log_error(logger, "Error al asignar memoria para cadena");
        free(buffer);
        return;
    }

    *cadena = malloc(tamanio_cadena + 1);
    if (*cadena == NULL) {
        log_error(logger, "Error al asignar memoria para la cadena");
        free(buffer);
        free(cadena);
        return;
    }

    memcpy(*cadena, buffer + offset, tamanio_cadena);
    (*cadena)[tamanio_cadena] = '\0';
    offset += tamanio_cadena;

    int tamanio_file_tag;

    memcpy(&tamanio_file_tag, buffer + offset, sizeof(int));
    offset += sizeof(int);

    char** file_tag = malloc(sizeof(char*));
    if (file_tag == NULL) {
        log_error(logger, "Error al asignar memoria para file:tag");
        free(buffer);
        return;
    }

    *file_tag = malloc(tamanio_file_tag + 1);
    if (*file_tag == NULL) {
        log_error(logger, "Error al asignar memoria para la cadena");
        free(buffer);
        free(file_tag);
        return;
    }

    memcpy(*file_tag, buffer + offset, tamanio_file_tag);
    (*file_tag)[tamanio_file_tag] = '\0';
    offset += tamanio_file_tag;

    log_trace(logger, "Query Control recibió: tamanio=%d, contenido='%s'", tamanio_cadena, *cadena);

    free(buffer);
    *_cadena = cadena;
    *_file_tag = file_tag;   
}
