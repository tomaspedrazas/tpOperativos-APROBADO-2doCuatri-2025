#ifndef SHARED_H_
#define SHARED_H_

// Librerías estándar
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netdb.h>
#include <semaphore.h>


// Commons de so-commons
#include <commons/log.h>
#include <commons/config.h>
#include <commons/collections/list.h>


extern t_config *config;
extern t_log *logger;

typedef enum {

    QUERY_CONTROL_HANDSHAKE = 1,
    WORKER_HANDSHAKE = 2
    
}op_code;


#endif