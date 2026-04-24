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


typedef struct {
    uint32_t ax, bx, cx, dx;    
    uint32_t eax, ebx, ecx, edx;
    uint32_t si;    //Direccion lógica origen
    uint32_t di;    //Direccion lógica destino
}t_registros;

typedef struct {
    uint32_t pid;
    uint32_t quantum;
    uint32_t program_counter;
    t_registros registros;
}t_pcb;

#endif