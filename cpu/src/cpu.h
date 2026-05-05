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

typedef struct {   // REGISTRO DE CPU
   uint32_t pc;
   uint8_t ax, bx, cx, dx;
   uint32_t eax, ebx, ecx, edx;
   uint32_t si, di;
}t_registros;

typedef struct {
   char*ip_kernel_scheduler,*ip_kernel_memory,*ip_mem_stk,*puerto_kernel_scheduler,*puerto_kernel_memory,*puerto_mem_stk;
   
   // PUERTOS PARA ESCUCHAR KERNEL
   char *puerto_escucha_interrupt;

   int identificador;
}t_cpu;

int hay_interrupcion;
int pid_ejecutando;
int pid_interrupcion;
int seguir_ejecutando;
int socket_kernel_dispatch;
int socket_kernel_interrupt;

int conexion_kernel_memory;

t_cpu iniciar_cpu();

int recibir_kernel_interrupt(int SOCKET_CLIENTE_KERNEL_INTERRUPT);
int recibir_kernel_dispatch(int SOCKET_CLIENTE_KERNEL_DISPATCH);
t_instruccion* fetch();
op_code decode(char* nombre_instruccion);
void checkInturrupt();
void ejecutar_ciclo_instruccion();

t_contexto_ejecucion* contexto_ejecutando;

#endif