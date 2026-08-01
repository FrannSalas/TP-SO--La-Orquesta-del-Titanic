#ifndef KERNEL_MEMORY_H_
#define KERNEL_MEMORY_H_

#include <utils/utils.h>
#include <utils/servidor.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <commons/temporal.h>
//ap
//T_CPU_KM
typedef struct 
{
    int identificador_cpu;
    int conexion_cpu;
    pthread_mutex_t mutex_envio;
}t_cpu_km;

typedef struct 
{
    int id_segmento;
    t_list* bloques;
}t_grupo_segmento;


t_list** lista_instruciones_pid;

typedef struct {
    char*segmento_max,
        *compactacion_delay,
        
        *script_base,
        *puerto_memoria_sticky,
        *puerto_memoria_sticky_control,
        *puerto_swap,
        *ip_swap,
        *ip_memory_stick,
        *estrategia_alocacion,
        *ip_cpu,
        *ip_scheduler,
        *puerto_cpu,
        *puerto_escucha,
        *puerto_scheduler;
        int intruccion_delay;
}t_kernel_memory;

typedef struct{
    int id;
    int socket;
    int socket_vivo;
    int tama_stk;
}stk_estructura;

typedef struct{
    int pid_proceso;
    t_contexto_ejecucion* registros;
    t_list* segmentosss;
    t_list* instrucciones;
}estructura_del_proceso;

typedef struct{
    int id_segmento;
    int base_direccion;
    int tamanio_segmento;
}estructura_del_segmento;

typedef struct{
    int direccion_memoria_disp;
    int tamanio_espacio_disp;
}estructura_tamanios;

typedef struct{
    int pid_process;
    int id_segmento;
    int parte_segmento;
    int tamanio_del_segmento;
    int numero_de_bloque;
}estructura_bloques;

t_kernel_memory iniciar_kernel_memory();

int recibir_instrucciones_del_cpu(int conexion_cpu);
int recibir_instrucciones_de_la_stick(int conexion_memory_sticky);
int recibir_instrucciones_del_planificador(int conexion_scheduler);

pthread_mutex_t mutex_estructuras_memoria;
pthread_mutex_t mutex_conexion_swapito;
void manejo_de_stick();
void recibir_swap();
void recibir_KS();
void manejo_de_cpu();
void* vigilar_conexion_notif(void* arg);
void recibir_peticiones_de_cpu(void* arg);
estructura_tamanios* buscar_mayor_espacio(int tamanio, t_list* lista_tamanios);
estructura_tamanios* buscar_menor_espacio(int tamanio, t_list* lista_tamanios);
estructura_tamanios* buscar_espacio(int tamanio);
void crear_segmento(int pidDelProceso, int idDelSegmento, int tamanioDelNuevoSegmento, void* bytes_a_escribir, estructura_tamanios* espacio_disponible);
void escribir_segmento_en_memoria(int tamanioDelNuevoSegmento, void* bytes_a_escribir, int direccion_espacio, int tamanio_espacio);
void escribir_dato(int direccion, int tamanio_segmento, int conexion, void* faltan_los_bytes);
void escritura_datos(int direccion_fisica, int tamanio, void* contenido);
void agregar_procesos_a_lista(int pidDelProceso, int idDelSegmento, int tamanioDelNuevoSegmento, int direccion_espacio);
void eliminar_segmento(int pid_proceso, int id_seg);
void gestion_eliminar_segmentos(estructura_del_segmento* segmento);
void compactacion();
bool menor_direccion(void* seg1, void* seg2);
void* leer_segmento(estructura_del_segmento* segmento);
// void* leer_datos(int direccion, int tamanio);
void* auxiliar_leer_datos(int direccion, int tamanio, int conexion);
void* leer_datos(int direccion, int tamanio);
void envio_paquete_a_cpu(int direccion_segmento, int tamanio, int conexion);
void crear_proceso(int pid);
void agregar_espacio_libre(int tamanio_del_stick);
void actualizar_contexto(int pid, t_contexto_ejecucion* contexto);
estructura_del_proceso* buscar_proceso(int pid);
void* archivo_de_pseudocodigo(int pid, int pc);
t_instruccion instruccion_a_manda(char* linea);
void recibir_swap();
void inicializar_array_de_bloques();
int buscar_hueco_en_array();
void suspencion_de_procesos(int pidDelProceso);
void des_suspencion_de_proceso(int pid);
void finalizacion_de_proceso(int pid);
void* monitorear_stick_conectado(void* arg);
int buscar_indice_del_proceso(int pid_buscado);
void borrar_proceso(void* elemento);
bool ete_va_ante(estructura_bloques* bloque1, estructura_bloques* bloque2);
bool comparar_por_parte(void* a, void* b);
estructura_del_segmento* buscar_segmento(int numero_segmento, estructura_del_proceso* proceso);
stk_estructura* buscar_stick_por_direccion(int direccion);
int posicion_inicial_del_stick(estructura_del_segmento* el_segmento);
int calcular_memoria_libre_total();
int memoria_necesaria_para_desuspender(int pid_a_verificar);

void agregar_void_a_paquete(t_paquete* p,void* contenido,int tamanio);
void agregar_instruccion_a_paquete(t_paquete *paquete, t_instruccion *instruccion_nueva);
#endif