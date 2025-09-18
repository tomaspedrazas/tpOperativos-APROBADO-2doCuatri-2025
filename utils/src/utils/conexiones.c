#include <utils/conexiones.h>
#include <string.h>
#include <errno.h>


int iniciar_servidor(char *puerto)
{
    struct addrinfo hints, *servinfo;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;
    int resultado = getaddrinfo(NULL, puerto, &hints, &servinfo);
    if (resultado != 0) {
        log_error(logger, "Error en getaddrinfo: %s", gai_strerror(resultado));
        abort();
    }

    int socket_servidor = socket(servinfo->ai_family, servinfo->ai_socktype, servinfo->ai_protocol);
    if (socket_servidor == -1) {
        log_error(logger, "Error al crear socket de servidor");
        abort();
    }

    int opt = 1;
    setsockopt(socket_servidor, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    int resultado_bind = bind(socket_servidor, servinfo->ai_addr, servinfo->ai_addrlen);
    if (resultado_bind < 0) {
    log_error(logger, "No se pudo bindear el socket al puerto %d, error %i: %s",atoi(puerto), resultado_bind, strerror(errno));
    abort();
}

    if (listen(socket_servidor, SOMAXCONN) == -1) {
        log_error(logger, "No se pudo escuchar las conexiones entrantes");
        abort();
    }

    freeaddrinfo(servinfo);

    log_info(logger, "Servidor con puerto %d creado!", atoi (puerto));

    return socket_servidor;
}

int esperar_cliente(int socket_servidor, char *descripcion)
{
    log_info(logger,"Esperando cliente en el socket %d...", socket_servidor);
    int socket_cliente = accept(socket_servidor, NULL, NULL);

    if (socket_cliente == -1) {
        log_error(logger, "Error al aceptar el cliente %s", descripcion);
        abort();
    }

    log_info(logger, "Se conectó %s! - socket: %i", descripcion, socket_cliente);

    return socket_cliente;
}

/// @brief Conecta a un servidor
/// @param ip
/// @param puerto
/// @return Socket al servidor
int conectar_a_servidor(char *ip, char *puerto, char *descripcion)
{
    struct addrinfo hints, *server_info;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    getaddrinfo(ip, puerto, &hints, &server_info);

    // Ahora vamos a crear el socket.
    int socket_cliente = socket(server_info->ai_family,server_info->ai_socktype,server_info->ai_protocol);

    if (socket_cliente == -1)
    {
        log_error(logger, "Error al crear socket a %s:%s %s", ip, puerto, descripcion);
        abort();
    }

    // Ahora que tenemos el socket, vamos a conectarlo
    log_info(logger, "Conectando a %s:%s...", ip, puerto);
    while (connect(socket_cliente, server_info->ai_addr, server_info->ai_addrlen) == -1)
    {
        log_trace(logger, "Reintentando conexion %s:%s %s...", ip, puerto, descripcion);
        sleep(3);
    }

    freeaddrinfo(server_info);

    log_trace(logger, "Conexion con servidor %s:%s %s exitosa!", ip, puerto, descripcion);

    return socket_cliente;
}

void cerrar_socket(int socket_fd) {
    if(close(socket_fd) == -1) {
        perror("Error al cerrar socket");
    } else {
        printf("Socket %d cerrado correctamente\n", socket_fd);
    }
}
