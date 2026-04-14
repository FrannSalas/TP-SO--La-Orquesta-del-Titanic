#ifndef KERNEL_MEMORY_H_
#define KERNEL_MEMORY_H_

#include <utils/utils.h>
#include <utils/servidor.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <commons/temporal.h>

typedef struct {
    char*segmento_max,
        *compactacion_delay,
        *intruccion_delay,
        *script_base,
        *puerto_memoria_sticky,
        *puerto_swap,
        *ip_swap,
        *ip_memory_stick,
        *estrategia_alocacion,*ip_cpu,*puerto_cpu,*puerto_escucha;
}t_kernel_memory;

t_kernel_memory iniciar_kernel_memory();

int recibir_invitados(int conexion);










#endif