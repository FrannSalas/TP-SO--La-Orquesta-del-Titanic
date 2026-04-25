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
typedef struct {
    uint32_t ax, bx, cx, dx;    
    uint32_t eax, ebx, ecx, edx;
    uint32_t si;    //Direccion lógica origen
    uint32_t di;    //Direccion lógica destino
}t_registro;

typedef struct {
    uint32_t pid;
    //uint32_t program_counter; No creo que se use por que el pc lo tiene en coicideracion el cpu
    t_registro registros;
    char*archivo;
}t_pcb;
int pid_generador=0;

t_list* cola_new;
t_list* cola_new_aux;
t_list* cola_ready;
t_list* cola_exec;
t_list* cola_exit;
t_list* cola_block;
t_list* cola_susp_block;
t_list* cola_susp_ready;
t_list* lista_entrada_salida;


sem_t sem_listos_para_ready;
sem_t sem_listos_para_exec;
sem_t sem_listos_para_exit;
sem_t sem_probador;
sem_t sem_esperar_finalizacion_proceso;
sem_t sem_hay_entrada_salida;
sem_t sem_esperando_en_ready;
sem_t sem_termina_kernel;

void crear_proceso_init(char* path_archivo);
t_registro iniciar_registro();
t_kernel iniciar_kernel();

int recibir_scheduler(int conexion);
#endif