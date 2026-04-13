#ifndef SWAP_H_
#define SWAP_H_

#include <utils/utils.h>
#include <utils/servidor.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <commons/temporal.h>

typedef struct {
   char*swap_file_path,*ip_kernel_memory,*puerto_kernel_memory;
   int block_size,swap_file_size;
}t_swap;

t_swap iniciar_swap();












#endif