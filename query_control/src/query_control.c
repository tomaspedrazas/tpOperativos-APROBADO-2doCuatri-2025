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

  log_info(logger, "Se obtiene desde el archivo config el valor de la IP_MASTER: %s y el valor del PUERTO_MASTER: %s", ip_master, puerto_master);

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

  log_info(logger, "## Conexión al Master exitosa. IP: %s, Puerto: %s", ip_master, puerto_master);

  enviar_query_a_master(archivo_query, prioridad, socket_master);

  while (1)
  {

    //TODO Desarollar luego para que no muera el Query_Control
    usleep(1000);
  }
}

void enviar_query_a_master(char *path, uint32_t prioridad, int socket)
{
  t_paquete *paquete = crear_paquete(ENVIAR_PATH_QUERY_MASTER);
  size_t tamanio_path = strlen(path) + 1; // +1 para el caracter nulo
  agregar_a_paquete(paquete, path, tamanio_path);
  agregar_a_paquete(paquete, &prioridad, sizeof(uint32_t));
  //TODO, faltaria mandar tmb la prioridad de la query
  enviar_paquete(paquete, socket);
  eliminar_paquete(paquete);

  log_info(logger, "Se envió el path %s del query al Master", path);
}
