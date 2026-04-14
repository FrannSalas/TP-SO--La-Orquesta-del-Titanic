#ifndef KERNEL_H_
#define KERNEL_H_

#include <utils/utils.h>
#include <utils/servidor.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <commons/temporal.h>

typedef struct {
    char*ip_kernel_memory,
        *ip_cpu,
        *algoritmo_planificador,
        *log_level,
        *puerto_memoria,
        *puerto_cpu,
        *cola_algoritmo,*ip_io,*puerto_io;
    int quantum,suspension_timeout;
    bool queue_preemption;    
}t_kernel;

t_kernel iniciar_kernel();

int recibir_scheduler(int conexion);










#endif