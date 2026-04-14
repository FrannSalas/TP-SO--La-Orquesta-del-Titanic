#ifndef KERNEL_MEMORY_H_
#define KERNEL_MEMORY_H_

#include <utils/utils.h>
#include <utils/servidor.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <commons/temporal.h>

typedef struct {
    char*log_level,*memory_delay,*puerto_cpu,*ip_cpu;
}t_memory_stc;

t_memory_stc iniciar_memory_stc();

int recibir_cpu_sticky(int conexion);








#endif