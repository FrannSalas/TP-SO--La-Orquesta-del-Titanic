//ACA va la definicion y estructuras
#ifndef UTILS_H_
#define UTILS_H_
#include<stdio.h>
#include<stdlib.h>
#include<pthread.h>
#include<sys/socket.h>
#include<unistd.h>
#include<netdb.h>
#include<commons/temporal.h>
#include<commons/config.h>
#include<commons/log.h>
#include<commons/collections/list.h>
#include<string.h>
#include<commons/bitarray.h>
#include<assert.h>
#include<sys/mman.h>
#include<sys/stat.h>
#include<math.h>
#include<readline/readline.h>
#include<errno.h>


typedef enum
{	TIPO_IO,
	MENSAJE,
	CASO_DE_PRUEBA,
	PAQUETE,
	OK,
	FIN_QUANTUM,
	EXEC,
	CONTEXTO_EJECUCION,
	ARCHIVO_DE_PSEUDOCODIGO,
	ESQUEMA_DE_MEMORIA_Y_ESTRUCTURAS,
	DESCONEXION_DE_UN_MEMORY_STICK,
	CREACION_DE_PROCESO,
	CREACION_DE_SEGMENTO,
	ELIMINACION_DE_SEGMENTO,
	SUSPECION_DE_PROCESO,
	DES_SUSPENCION_DE_PROCESO,
	FINALIZACION_DE_PROCESO,
	LECTURA_DE_DATOS,
	ESCRITURA_DE_DATOS,
	RESPUESTA_LECTURA_DATOS,
	SET,
	SUM,
	SUB,
	JNZ,
	MUTEX_CREATE,
	MUTEX_LOCK,
	MUTEX_UNLOCK,
	INTERRUPCION,
	ACTUALIZAR_CONTEXTO,
	PEDIR_INSTRUCCION,
	FIN_IO_SLEEP,
	FIN_IO_STDIN,
	FIN_IO_STDOUT,
	COPY_MEM,
	NOOP,
	MOV_IN,
	MOV_OUT,
	MEM_ALLOC,
	MEM_FREE,
	INIT_PROC,
	EXIT,
	READ_BLOCK,
	FIN_READ_BLOCK,
	WRITE_BLOCK,
	FIN_WRITE_BLOCK,
	CALCULAR_DIRECCION,
	COMPACTAR,
	MEMORIA_CORRUPTA,
	OK_DESALOJO,
	FIN_COMPACTACION,
	CONSULTAR_SEGMENTO,
	RESPUESTA_SEGMENTO,
	PEDIR_TAM_MAX_SEGMENTO,
	SEG_FAULT,
	LEER_MEMORIA,
	ESCRIBIR_MEMORIA,
	DIRECCION_FISICA_TRADUCIDA,
	PEDIR_TABLA_STICKS,
	ENVIAR_TABLA_STICKS,
	NUEVO_STICK,
	HAY_ESPACIO,
	SIN_ESPACIO,
	MEMORIA_DISPONIBLE,
	STDIN,
	STDOUT,
	SLEEP,
	MEMORIA_INSUFICIENTE,
	CPU_OPERACION,
    CPU_NOTIFICACION
}op_code;

typedef enum 
{
	KERNEL_MEMORY,
	KERNEL_PLANI,
	CPU,
	IO,SWAP,MEMORY_STK

}modulo_log;

typedef struct
{
	int size;
	void* stream;
} t_buffer;
typedef struct
{
	op_code codigo_operacion;
	t_buffer* buffer;
} t_paquete;


typedef struct {
	 uint32_t pc,
			  di,
			  si,
			  edx,
			  ecx,
			  ebx,
			  eax;
	uint8_t ax,bx,cx,dx;
	// t_list* tabla_segmentos; esto hay que borrarlo
}t_contexto_ejecucion;

typedef struct{
	char* parametros1;
    char* parametros2;
    char* parametros3;
}t_instruccion;

extern t_log* logger;
void* serializar_paquete(t_paquete* paquete, int bytes);
t_paquete* crear_paquete(void);
t_log* iniciar_logger(int);
t_config* iniciar_config(char* path);
void iterator(char* value);
void crear_buffer(t_paquete* paquete);
void* recibir_buffer(int*, int);
int recibir_entero_crudo(int socket);
t_list* recibir_paquete(int socket_cliente);
int recibir_entero(int socket);
t_list *recibir_string_2enteros(int socket);
t_list *recibir_2enteros(int socket);
t_list *recibir_string_entero(int socket);
t_list* recibir_3enteros(int socket);
t_list *recibir_string_3enteros(int socket);
void agregar_contexto(t_paquete* paquete,t_contexto_ejecucion* contexto);
uint32_t leer_entero_uint32(char *buffer, int *desplazamiento);
uint8_t leer_entero_uint8(char *buffer, int *desplazamiento);
t_list* recibir_entero_contexto(int socket);
void enviar_paquete(t_paquete* paquete, int socket_cliente);
void eliminar_paquete(t_paquete* paquete);
void terminar_programa(int conexion,t_log* l ,t_config* c);
void liberar_ptr(void* v);
t_list* recibir_4enteros(int socket);
void liberar_conexion(int socket_cliente);
t_instruccion* recibir_instruccion(int socket);
void enviar_entero(int entero, int socket_cliente);
int recibir_tamanio_stk(int socket);
t_list* recibir_5enteros(int socket);
int realizar_handshake(char* ip, char* puerto, char* quien_realiza_solicitud, char* con_quien_se_conecta);
int realizar_handshake_persistente(char* ip, char* puerto, char* nombre_emisor, char* nombre_receptor);
char* recibir_string(int socket);
void destruir_lista_solo_enteros(t_list* lista);
void destruir_lista_string_enteros(t_list* lista);
void destruir_lista_entero_contexto(t_list* lista);
void destruir_lista_string_entero_contexto(t_list* lista);

#endif
