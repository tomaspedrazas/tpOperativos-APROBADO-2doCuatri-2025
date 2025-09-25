#include <utils/mensajes.h>

op_code recibir_codigo_operacion(int socket)
{
    op_code cod_op;
    int bytes = recv(socket, &cod_op, sizeof(op_code), MSG_WAITALL);

    if (bytes <= 0) {
        // bytes = 0 → conexión cerrada, bytes = -1 → error
        return 0; 
    }

    return cod_op;
}

void validar_buffer(int socket)
{
    size_t tamanio_esperado;
    recv(socket, &tamanio_esperado, sizeof(tamanio_esperado), MSG_WAITALL);

    void *buffer = malloc(tamanio_esperado);
    size_t tamanio_real = recv(socket, buffer, tamanio_esperado, MSG_WAITALL | MSG_PEEK);
    free(buffer);

    if (tamanio_real == -1)
    {
        log_error(logger, "No se pudo recibir todo el buffer ¿Te olvidaste de hacer recibir_codigo_operacion(socket)?");
        abort();
    }

    if (tamanio_real != tamanio_esperado)
    {
        log_error(logger, "Se recibio un buffer distinto al esperado.\nTamanio esperado: %li\nTamanio real: %li\n¿Te olvidaste de hacer recibir_codigo_operacion(socket)?", tamanio_esperado, tamanio_real);
        abort();
    }
}


void enviar_ok(op_code codigo_operacion, int socket)
{
    t_paquete *paquete = crear_paquete(codigo_operacion);
    int _ = -1;
    agregar_a_paquete(paquete, &_, sizeof(_));
    enviar_paquete(paquete, socket);
    eliminar_paquete(paquete);
}

void recibir_ok(int socket)
{
    validar_buffer(socket);
    int _;
    recv(socket, &_, sizeof(_), MSG_WAITALL);
    return;
}

void recibir_paquete_vacio(int socket)
{
    size_t tamaño_buffer;
    int dummy_data;

    recv(socket, &tamaño_buffer, sizeof(size_t), MSG_WAITALL);
    recv(socket, &dummy_data, sizeof(int), MSG_WAITALL);
}