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
        *estrategia_alocacion,
        *ip_cpu,
        *ip_scheduler,
        *puerto_cpu,
        *puerto_escucha,
        *puerto_scheduler;
}t_kernel_memory;

typedef struct
{
    int socket;
    int tama_stk;
}stk_estructura;


t_kernel_memory iniciar_kernel_memory();

int recibir_instrucciones_del_cpu(int conexion_cpu);
int recibir_instrucciones_de_la_stick(int conexion_memory_sticky);
int recibir_instrucciones_del_planificador(int conexion_scheduler);


void manejo_de_stick();







#endif