#ifndef UTILS_SERVIDOR_H_
#define UTILS_SERVIDOR_H_

#include<stdio.h>
#include<stdlib.h>
#include<sys/socket.h>
#include<unistd.h>
#include<netdb.h>
#include<commons/log.h>
#include<commons/string.h>
#include<commons/collections/list.h>
#include<string.h>
#include<assert.h>
#include<utils/utils.h>

int iniciar_servidor(char* );
int esperar_cliente(int);
void recibir_mensaje(int);
int recibir_operacion(int);
char* recibir_string_(int socket, t_log* logger);
void enviar_string (int conexion, char* palabra, int codop);
char* leer_string(char* buffer, int* desplazamiento);
int leer_entero(char *buffer, int *desplazamiento);
void agregar_a_paquete(t_paquete* paquete, void* valor, uint32_t tamanio);
void agregar_entero_a_paquete(t_paquete *paquete, int numero);
void agregar_enterou32_a_paquete(t_paquete *paquete, uint32_t numero);
t_paquete* crear_paquete_op(op_code codop);
void agregar_enterou8_a_paquete(t_paquete* paquete, uint8_t numero);
#endif /* UTILS_H_ */