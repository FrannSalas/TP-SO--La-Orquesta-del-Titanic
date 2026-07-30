#ifndef KERNEL_H_
#define KERNEL_H_

#include <utils/utils.h>
#include <utils/servidor.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <commons/temporal.h>
#include <semaphore.h>

typedef struct {
    char*ip_kernel_memory,
        *ip_cpu,
        *algoritmo_planificador,
        *log_level,
        *puerto_memoria,
        *puerto_cpu,
        *puerto_inter,
        *cola_algoritmo,*ip_io,*puerto_io;
    int quantum,suspension_timeout;
    bool queue_preemption;    
}t_kernel;

typedef struct {
   int conexion_ks;
   int conexion_interrupt;
   uint32_t id;
   bool ocupada;
   uint32_t pid_actual;
   bool pendiente_compactacion;
}t_cpu_k;
typedef struct 
{
    int conexion_io_k;
    char* tipo_io;
}t_io_k;

typedef struct {
    uint32_t pid;
    //uint32_t program_counter; No creo que se use por que el pc lo tiene en coicideracion el cpu
    t_contexto_ejecucion registros;
    char*archivo;
    uint prioridad_base;
    uint prioridad_actual;
    uint32_t dir_fisica;
    int max_stdin;
    t_temporal *tiempo_block;
    uint64_t timestamp_susp;
}t_pcb;
typedef struct {
char* nombre;
int estado;
t_list* p_blocked;
t_pcb* proceso_propietario;

}t_mutex_k;

typedef struct 
{
    int prioridad;
    char* algorit;
    t_list* cola_procesos;
    pthread_mutex_t mutex_cola;
}t_cmn_k;

t_cmn_k** colas_cmn;
int niveles_cola;

typedef struct 
{
    t_cpu_k*cpu;
    uint32_t pid;
}t_q_args;



int pid_generador=0;

t_list* cola_new;
t_list* cola_ready;
t_list* cola_exec;
t_list* cola_exit;
t_list* cola_block;
t_list* cola_susp_block;
t_list* cola_susp_ready;
t_list* lista_entrada_salida;
t_list* lista_mutex;

sem_t sem_listos_para_ready;
sem_t sem_listos_para_exec;
sem_t sem_listos_para_exit;
sem_t sem_esperar_finalizacion_proceso;
sem_t sem_hay_entrada_salida;
sem_t sem_esperando_en_ready;
sem_t sem_termina_kernel;
sem_t sem_procesos_en_new;
sem_t sem_hay_block_a_suspReady;
pthread_mutex_t mutex_iniciar_pid;
pthread_mutex_t mutex_cola_new,mutex_lista_mutex;
pthread_mutex_t mutex_probador;
pthread_mutex_t mutex_cola_ready;
pthread_mutex_t mutex_cola_exec;
pthread_mutex_t mutex_cola_exit;
pthread_mutex_t mutex_cola_block;
pthread_mutex_t mutex_entrada_salida;
pthread_mutex_t mutex_cola_susp_block;
pthread_mutex_t mutex_cola_susp_ready;
pthread_mutex_t mutex_cpu;
typedef struct 
{
    int sokete_dis,sokete_inter;
}odio_op;



int conexion_memoria;
t_list * lista_de_cpu;
pthread_mutex_t mutex_cpu;
sem_t sem_cpu_libre;
void reasignar_misma_cpu(t_cpu_k* cpu, t_pcb* proceso) ;
void iniciar_serv_cpu();
t_contexto_ejecucion iniciar_registro();
t_kernel iniciar_kernel();
void crear_proceso_init(char*archivo, int p);
int recibir_scheduler(int conexion);
void* recibir_cpu_dispatch(void* arg);
t_pcb * crear_pcb(char* archivo,int prioridad);
t_contexto_ejecucion iniciar_registro();
void iniciar_serv_io();
void reubicar_proceso_en_ready(t_pcb* p);
void* aceptar_io(int socket_io);
void* aceptar_cpu(void* socket_cpu);

uint64_t obtener_timestamp_actual();
void* ejecutar_entrada_salida(void* arg);
void iniciar_planificacion();
void planificar_largo_plazo();
void* ready_process();
void* exit_process();
void *block_process();
bool ordenar_suspendidos(t_pcb* p1,t_pcb* p2);
void enviar_interrupcion_rr(t_cpu_k * cpu, int pid);
void *suspReady();
void * exect_process();
void* operaciones_de_memoria();
void agregar_proceso_a_ready(t_pcb* pcb);
t_pcb* obtener_proceso_segunPlanificador();
t_pcb* buscar_primero_ready();
t_pcb* buscar_segunCMN_ready();
t_cpu_k* buscar_cpu_por_pid(int pid);
t_cpu_k* obtener_cpu_libre();
void ejecutar_proceso(t_pcb* proceso);
void iniciar_q_x_cpu(t_cpu_k *cpu, int pid);
void* timer_quantum(void* arg);
t_mutex_k* buscar_mutex_n(char* nombre);
t_io_k* buscar_io( char* tipo);
uint32_t recalcular_prioridad_propietario(t_pcb* propietario);



#endif