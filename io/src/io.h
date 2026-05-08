#ifndef SWAP_H_
#define SWAP_H_

#include <utils/utils.h>
#include <utils/servidor.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <commons/temporal.h>

typedef struct {
   char*tipo_io,
   *ip_kernel_sche,
   *puerto_kernel_sche;
   
}t_io;
t_log*logger;
t_config* config;
t_io iniciar_io(char* tipo);
typedef enum
{
	SLEEP,
	STDIN,
	STDOUT,
   FIN_IO
}state_of_io;











#endif