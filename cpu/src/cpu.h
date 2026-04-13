#ifndef CPU_H_
#define CPU_H_

#include <utils/utils.h>
#include <utils/servidor.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <commons/temporal.h>
t_log* logger;
t_config* config;
typedef struct {
   char*ip_kernel_scheduler,*ip_kernel_memory,*ip_mem_stk,*puerto_kernel_scheduler,*puerto_kernel_memory,*puerto_mem_stk;
   int identificador;
}t_cpu;

t_cpu iniciar_cpu();












#endif