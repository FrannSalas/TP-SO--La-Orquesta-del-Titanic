#ifndef KERNEL_MEMORY_H_
#define KERNEL_MEMORY_H_

#include <utils/utils.h>
#include <utils/servidor.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <commons/temporal.h>

typedef struct {
    char*log_level,*memory_delay,*puerto_cpu,*ip_cpu,*puerto_memoria,*puerto_memoria_control,*ip_memoria;
}t_memory_stc;

t_memory_stc iniciar_memory_stc();

int recibir_sticky(int conexion);

void escribir_datos(int posicion, int tamanio_del_dato, void* dato);
void* leer_dato(int posicion, int tamanio_de_lectura);
typedef struct{
    int tamanio;
    void* espacio;
}memory_stick;

#endif