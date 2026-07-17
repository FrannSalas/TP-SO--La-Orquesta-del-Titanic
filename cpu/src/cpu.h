#ifndef CPU_H_
#define CPU_H_

#include <utils/utils.h>
#include <utils/servidor.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <commons/temporal.h>


extern t_log* logger;
extern t_config* config;

extern pthread_mutex_t mutex_interrupcion;

typedef struct {   // REGISTRO DE CPU
   uint32_t pc;
   uint8_t ax, bx, cx, dx;
   uint32_t eax, ebx, ecx, edx;
   uint32_t si, di;
}t_registros;

typedef struct {
   char*ip_kernel_scheduler,*ip_kernel_memory,*ip_mem_stk,*puerto_escucha_dispatch,*puerto_kernel_memory,*puerto_mem_stk;
   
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
int conexion_mem_stk;

t_cpu iniciar_cpu();



void* recibir_kernel_interrupt(void* SOCKET_CLIENTE_KERNEL_INTERRUPT);
void* recibir_kernel_dispatch(void* SOCKET_CLIENTE_KERNEL_DISPATCH);
int obtener_socket_mem_stick(int puerto_id);
void recibir_tabla_sticks_en_cpu(int conexion_kernel_memory);
void registrar_nuevo_stick_en_cpu (int conexion_kernel_memory);
void* escuchar_cambios_KM(void* conexion_a_kernel);

t_instruccion* fetch();
op_code decode(char* nombre_instruccion);
void checkInturrupt();
void ejecutar_ciclo_instruccion();
void execute(op_code instruccion_nombre, t_instruccion* instruccion);
void enviar_syscall_a_kernel(op_code codigo, void* buffer, int size);
void setear_registro (char* registro, uint32_t valor);
uint32_t obtener_valor_registro (char* parametro);
uint32_t tamanio_registro(char* reg);
void pedir_tam_max_segmento();
uint32_t mmu_traducir_direccion(uint32_t dir_logica, uint32_t tamanio_operacion, int* socket_memory_stick, uint32_t* bytes_disp_stick);

void ejecutar_SET (char* parametro1, char* parametro2);
void ejecutar_SUM(char* reg_destino, char* reg_origen);
void ejecutar_SUB (char* reg_destino, char* reg_origen);
void ejecutar_JNZ (char* registro, char* instruccion);
void ejecutar_NOOP ();
void ejecutar_MUTEX_CREATE(char* nombre);
void ejecutar_MUTEX_LOCK(char* nombre);
void ejecutar_MUTEX_UNLOCK(char* nombre);
void ejecutar_MEM_ALLOC(char* id_segmento, char* tamanio);
void ejecutar_MEM_FREE(char* id_segmento);
void ejecutar_SLEEP(char* tiempo);
void ejecutar_STDOUT(char* dir_logica, char* tamanio);
void ejecutar_STDIN(char* dir_logica, char* tamanio);
void ejecutar_INIT_PROC(char* archivo, char* prioridad);
void ejecutar_EXIT();
void ejecutar_MOV_IN(char* registro_datos);
void ejecutar_MOV_OUT(char* registro_datos);
void ejecutar_COPY_MEM(char* registro_tamanio);


t_contexto_ejecucion* contexto_ejecutando;

#endif