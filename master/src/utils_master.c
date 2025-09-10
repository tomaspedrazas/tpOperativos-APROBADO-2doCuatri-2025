#include <utils_master.h>

#define MAX_WORKERS 10

typedef struct
{
    int socket;
    bool ocupado;
    int pc;
    int identificador;
} worker;

int servidor_master;
pthread_mutex_t worker_mutex = PTHREAD_MUTEX_INITIALIZER;
worker array_workers[MAX_WORKERS];
int cantidad_workers = 0;

void conexiones_master()
{

    servidor_master = iniciar_servidor(puerto_escucha);

    pthread_t hilo_master;

    pthread_create(&hilo_master, NULL, aceptar_conexiones_master, 0);

    pthread_join(hilo_master, NULL);
}

void *aceptar_conexiones_master(void *arg)
{

    op_code cod_operacion = 0;

    while (1)
    {
        int socket_cliente = esperar_cliente(servidor_master, "cliente");

        cod_operacion = recibir_codigo_operacion(socket_cliente);
        switch (cod_operacion)
        {
        case QUERY_CONTROL_HANDSHAKE:
            log_info(logger, "Se conectó el Query Control");
            pthread_t hilo_gestion_master;
            pthread_create(&hilo_gestion_master, NULL, manejar_master, 0);
            pthread_join(hilo_gestion_master, NULL);
            break;

        case WORKER_MASTER_HANDSHAKE:
            log_info(logger, "Se conectó un Worker");
            // Leer el resto del paquete para evitar desfasaje
            size_t buffer_size;
            recv(socket_cliente, &buffer_size, sizeof(size_t), MSG_WAITALL);
            int dummy_data;
            recv(socket_cliente, &dummy_data, sizeof(int), MSG_WAITALL);
            
            enviar_ok(WORKER_MASTER_HANDSHAKE, socket_cliente);
            registrar_worker(socket_cliente);
            pthread_t hilo_gestion_worker;
            pthread_create(&hilo_gestion_worker, NULL, manejar_worker, 0);
            pthread_join(hilo_gestion_worker, NULL);
            break;

        default:
            log_error(logger, "Tipo de cliente desconocido");
            break;
        }
    }
}

void *manejar_master()
{

    return NULL;
}

void *manejar_worker()
{

    return NULL;
}

void registrar_worker(int socket_cliente)
{
    int identificador = recibir_identificador(socket_cliente);
    pthread_mutex_lock(&worker_mutex);
    if (cantidad_workers < MAX_WORKERS)
    {
        array_workers[cantidad_workers] = (worker){
            .socket = socket_cliente,
            .ocupado = false,
            .pc = 0,
            .identificador = identificador};
        cantidad_workers++;
    }
    pthread_mutex_unlock(&worker_mutex);
}

int recibir_identificador(int socket_cliente)
{
    uint32_t identificador;
    op_code cod_op = recibir_codigo_operacion(socket_cliente);
    if (cod_op != WORKER_ENVIAR_IDENTIFICADOR)
    {
        log_warning(logger, "No se recibió WORKER_ENVIAR_IDENTIFICADOR, se recibió op_code %d", cod_op);
        close(socket_cliente);
        return -1;
    }
    
    // Recibir el tamaño del buffer, esto es innecesario, podríamos crear otro protocolo para cuando sabemos el formato de lo que se recibe?
    size_t buffer_size;
    recv(socket_cliente, &buffer_size, sizeof(size_t), MSG_WAITALL);
    
    // Recibir el identificador
    recv(socket_cliente, &identificador, sizeof(uint32_t), MSG_WAITALL);
    log_info(logger, "Se recibió el identificador %d del Worker", identificador);
    return identificador;
}
