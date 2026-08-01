//ACA  VA el codigo
#include "utils.h"
#include "servidor.h"
#include "servidor.c"

void leer_consola(t_log* logger)
{
	char* leido;

	
	
	// El resto, las vamos leyendo y logueando hasta recibir un string vacío
	while(1){
		// La primera te la dejo de yapa
		log_info(logger,"Salir con exit");
		leido = readline("> ");
		if(strcmp(leido,"exit")==0){
			break;
		}
		log_info(logger,"%s",leido);
		free(leido);
	}

	// ¡No te olvides de liberar las lineas antes de regresar!

}

void liberar_ptr(void*v){
	free(v);
}

void iterator(char* value) {
	log_info(logger,"%s", value);
}


int crear_conexion(char *ip, char* puerto)
{
	struct addrinfo hints;
	struct addrinfo *server_info;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;

	getaddrinfo(ip, puerto, &hints, &server_info);

	// Ahora vamos a crear el socket.
	int socket_cliente = 0;
	socket_cliente=socket(server_info->ai_family,
                         server_info->ai_socktype,
                         server_info->ai_protocol
						 );
	// Ahora que tenemos el socket, vamos a conectarlo
	connect(socket_cliente, server_info->ai_addr, server_info->ai_addrlen);

	freeaddrinfo(server_info);

	return socket_cliente;
}
void enviar_mensaje(char* mensaje, int socket_cliente)
{
	t_paquete* paquete = malloc(sizeof(t_paquete));

	paquete->codigo_operacion = MENSAJE;
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = strlen(mensaje) + 1;
	paquete->buffer->stream = malloc(paquete->buffer->size);
	memcpy(paquete->buffer->stream, mensaje, paquete->buffer->size);

	int bytes = paquete->buffer->size + 2*sizeof(int);

	void* a_enviar = serializar_paquete(paquete, bytes);

	send(socket_cliente, a_enviar, bytes, 0);
	
	free(a_enviar);
	eliminar_paquete(paquete);
}

void crear_buffer(t_paquete* paquete)
{
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = 0;
	paquete->buffer->stream = NULL;
}

t_list* recibir_paquete(int socket_cliente)
{
	int size;
	int desplazamiento = 0;
	void * buffer;
	t_list* valores = list_create();
	int tamanio;

	buffer = recibir_buffer(&size, socket_cliente);
	while(desplazamiento < size)
	{
		memcpy(&tamanio, buffer + desplazamiento, sizeof(int));
		desplazamiento+=sizeof(int);
		char* valor = malloc(tamanio);
		memcpy(valor, buffer+desplazamiento, tamanio);
		desplazamiento+=tamanio;
		list_add(valores, valor);
	}
	free(buffer);
	return valores;
}

void* recibir_buffer(int* size, int socket_cliente)
{
	void * buffer;

	recv(socket_cliente, size, sizeof(int), MSG_WAITALL);
	buffer = malloc(*size);
	recv(socket_cliente, buffer, *size, MSG_WAITALL);

	return buffer;
}

void enviar_entero(int entero, int socket_cliente)
{
	send(socket_cliente, &entero, sizeof(int), 0);

}

t_paquete* crear_paquete(void)
{
	t_paquete* paquete = malloc(sizeof(t_paquete));
	paquete->codigo_operacion = PAQUETE;
	crear_buffer(paquete);
	return paquete;
}


void enviar_paquete(t_paquete* paquete, int socket_cliente)
{

	int bytes = paquete->buffer->size + 2*sizeof(int);

	void* a_enviar = serializar_paquete(paquete, bytes);

	send(socket_cliente, a_enviar, bytes, 0);

	free(a_enviar);
}

t_config*iniciar_config(char* path){
    t_config* c;
    c = config_create(path);
    return c;
}

//Realizar Handshake

int realizar_handshake(char* ip, char* puerto, char* quien_realiza_solicitud, char* con_quien_se_conecta) {
    // Crear conexión al servidor
    int conexion = crear_conexion(ip, puerto);

    if (conexion == -1) {
        perror("Error al crear conexión");
        log_error(logger, "No se pudo conectar a %s:%s", ip, puerto);
        return -1;
    }

    uint32_t handshake = 1; // Código del handshake
    uint32_t result;        // Respuesta del servidor
    int bytes_enviados, bytes_recibidos;

    // Enviar el handshake
    bytes_enviados = send(conexion, &handshake, sizeof(handshake), MSG_NOSIGNAL);
    if (bytes_enviados == -1) {
        perror("Error al enviar handshake");
        log_error(logger, "Fallo al enviar handshake a %s:%s", ip, puerto);
        close(conexion);
        return -1;
    }

    // Esperar la respuesta del servidor
    bytes_recibidos = recv(conexion, &result, sizeof(result), MSG_WAITALL);
    if (bytes_recibidos <= 0) {
        if (bytes_recibidos == 0) {
            log_error(logger, "El servidor %s:%s cerró la conexión inesperadamente", ip, puerto);
        } else {
            perror("Error al recibir respuesta");
        }
        close(conexion);
        return -1;
    }

    // Validar la respuesta del handshake
    if (result != 0) {
        log_error(logger, "Handshake rechazado por el servidor %s:%s", ip, puerto);
        close(conexion);
        return -1;
    }

    // Loggear éxito del handshake
    log_info(logger, "Handshake exitoso. %s se conectó con %s en %s:%s",
             quien_realiza_solicitud, con_quien_se_conecta, ip, puerto);

    // Devolver el descriptor de la conexión
    return conexion;
}

int realizar_handshake_persistente(char* ip, char* puerto, char* nombre_emisor, char* nombre_receptor) {
    int conexion = -1;
    
    while (conexion == -1) {
        conexion = realizar_handshake(ip, puerto, nombre_emisor, nombre_receptor);
        
        if (conexion == -1) {
            log_warning(logger, "No se pudo conectar a %s. Reintentando en 30 segundos...", nombre_receptor);
            sleep(30); // Espera antes del siguiente intento
        }
    }
    
    log_info(logger, "Conexión exitosa a %s", nombre_receptor);
    return conexion;
}

void eliminar_paquete(t_paquete* paquete)
{
	free(paquete->buffer->stream);
	free(paquete->buffer);
	free(paquete);
}

void liberar_conexion(int socket_cliente)
{
	close(socket_cliente);
}

void* serializar_paquete(t_paquete* paquete, int bytes)
{
	void * magic = malloc(bytes);
	int desplazamiento = 0;

	memcpy(magic + desplazamiento, &(paquete->codigo_operacion), sizeof(int));
	desplazamiento+= sizeof(int);
	memcpy(magic + desplazamiento, &(paquete->buffer->size), sizeof(int));
	desplazamiento+= sizeof(int);
	memcpy(magic + desplazamiento, paquete->buffer->stream, paquete->buffer->size);
	desplazamiento+= paquete->buffer->size;

	return magic;
}

int recibir_entero(int socket)
{

    int size = 0;
    char *buffer;
    int desp = 0;

    buffer = recibir_buffer(&size, socket);
    int entero = leer_entero(buffer, &desp);
    
    free(buffer);
    return entero;
}
int recibir_tamanio_stk(int socket)
{

    int size = 0;
	recv(socket, &size, sizeof(int), MSG_WAITALL);
    
    return size;
}

int recibir_entero_crudo(int socket) {
    int valor_recibido;
	//int t=recibir_operacion(socket);
    int bytes = recv(socket, &valor_recibido, sizeof(int), MSG_WAITALL);
    if (bytes <= 0) return -1;
    return valor_recibido;
}
char* recibir_string(int socket){
	char* string;
	int size = 0;
	char *buffer;
    int desp = 0;
	buffer = recibir_buffer(&size, socket);

	string = leer_string(buffer, &desp);
	free(buffer);
	return string;
}
t_list *recibir_string_2enteros(int socket)
{

    t_list* lista = list_create();
	char* string;
	int entero1;
	int entero2;

    int size = 0;
    char *buffer;
    int desp = 0;

    buffer = recibir_buffer(&size, socket);

	string = leer_string(buffer, &desp);
    entero1 = leer_entero(buffer, &desp);
    entero2 = leer_entero(buffer, &desp);
    list_add(lista, string);
	list_add(lista, (void *)(uintptr_t)entero1);
	list_add(lista, (void *)(uintptr_t)entero2);

    free(buffer);
    return lista;
}

t_list *recibir_string_3enteros(int socket)
{

    t_list* lista = list_create();
	char* string;
	int entero1;
	int entero2;
	int entero3;
	int entero4;

    int size = 0;
    char *buffer;
    int desp = 0;

    buffer = recibir_buffer(&size, socket);

	string = leer_string(buffer, &desp);
    entero1 = leer_entero(buffer, &desp);
    entero2 = leer_entero(buffer, &desp);
	entero3 = leer_entero(buffer, &desp);
	//entero4 = leer_entero(buffer, &desp);

    list_add(lista, string);
	list_add(lista, (void *)(uintptr_t)entero1);
	list_add(lista, (void *)(uintptr_t)entero2);
	list_add(lista, (void *)(uintptr_t)entero3);
	//list_add(lista, (void *)(uintptr_t)entero4);

    free(buffer);
    return lista;
}


t_list *recibir_string_entero(int socket)
{

    t_list* lista = list_create();
	char* string;
	int entero1;


    int size = 0;
    char *buffer;
    int desp = 0;

    buffer = recibir_buffer(&size, socket);

	string = leer_string(buffer, &desp);
    entero1 = leer_entero(buffer, &desp);
;
    list_add(lista, string);
	list_add(lista, (void *)(uintptr_t)entero1);

    free(buffer);
    return lista;
}

t_list *recibir_2enteros(int socket)
{

    t_list* lista = list_create();
	int entero1;
	int entero2;

    int size = 0;
    char *buffer;
    int desp = 0;

    buffer = recibir_buffer(&size, socket);

    entero1 = leer_entero(buffer, &desp);
    entero2 = leer_entero(buffer, &desp);
    
	list_add(lista, (void *)(uintptr_t)entero1);
	list_add(lista, (void *)(uintptr_t)entero2);

    free(buffer);
    return lista;
}

t_instruccion* recibir_instruccion(int socket){

    t_instruccion *inst = malloc(sizeof(t_instruccion));

    inst->parametros1 = NULL;
    inst->parametros2 = NULL;
    inst->parametros3 = NULL;

    int size = 0;
    int desp = 0;

    char *buffer = recibir_buffer(&size, socket);

    if(buffer == NULL){
        log_error(logger, "Error recibiendo instrucción (buffer NULL)");
        free(inst);
        return NULL;
    }

    inst->parametros1 = leer_string(buffer, &desp);

    if ((strcmp(inst->parametros1, "SET") == 0) || 
        (strcmp(inst->parametros1, "SUM") == 0) || 
        (strcmp(inst->parametros1, "SUB") == 0) || 
        (strcmp(inst->parametros1, "JNZ") == 0) ||
		(strcmp(inst->parametros1, "MEM_ALLOC") == 0) ||
		(strcmp(inst->parametros1, "STDOUT") == 0) || 
		(strcmp(inst->parametros1, "STDIN") == 0) || 
		(strcmp(inst->parametros1, "INIT_PROC") == 0)) 
    {
        inst->parametros2 = leer_string(buffer, &desp);
        inst->parametros3 = leer_string(buffer, &desp);
    }
    else if ((strcmp(inst->parametros1, "COPY_MEM") == 0) || 
	     	(strcmp(inst->parametros1, "MUTEX_CREATE") == 0) ||
	     	(strcmp(inst->parametros1, "MUTEX_LOCK") == 0) || 
	     	(strcmp(inst->parametros1, "MUTEX_UNLOCK") == 0) ||
	     	(strcmp(inst->parametros1, "MOV_IN") == 0) || 
	     	(strcmp(inst->parametros1, "MOV_OUT") == 0) || 
	     	(strcmp(inst->parametros1, "MEM_FREE") == 0) || 
	     	(strcmp(inst->parametros1, "SLEEP") == 0))
    {
        inst->parametros2 = leer_string(buffer, &desp);
    }
    else if ((strcmp(inst->parametros1, "EXIT") == 0) ||  
	     	(strcmp(inst->parametros1, "NOOP") == 0)) 
    {
    }
    else
    {
        log_warning(logger, "Instrucción desconocida: %s", inst->parametros1);
    }

    free(buffer);

    return inst;
}

void agregar_contexto(t_paquete* paquete,t_contexto_ejecucion* contexto){

	agregar_enterou32_a_paquete(paquete, contexto->pc);
	agregar_enterou8_a_paquete(paquete, contexto->ax);
	agregar_enterou8_a_paquete(paquete, contexto->bx);
	agregar_enterou8_a_paquete(paquete, contexto->cx);
	agregar_enterou8_a_paquete(paquete, contexto->dx);
	
	agregar_enterou32_a_paquete(paquete, contexto->si);
	agregar_enterou32_a_paquete(paquete, contexto->eax);
	agregar_enterou32_a_paquete(paquete, contexto->ebx);
	agregar_enterou32_a_paquete(paquete, contexto->ecx);
	agregar_enterou32_a_paquete(paquete, contexto->edx);
	agregar_enterou32_a_paquete(paquete, contexto->di);
	
	
}




t_list* recibir_entero_contexto(int socket){
	t_contexto_ejecucion* contexto = malloc(sizeof(t_contexto_ejecucion));
	int entero1;
	int entero2;

	int size = 0;
    char *buffer;
    int desp = 0;
	t_list* lista = list_create();

    buffer = recibir_buffer(&size, socket);

	entero1 = leer_entero(buffer,&desp);

	contexto->pc = leer_entero_uint32(buffer,&desp);
	contexto->ax = leer_entero_uint8(buffer,&desp);
	contexto->bx = leer_entero_uint8(buffer,&desp);
	contexto->cx = leer_entero_uint8(buffer,&desp);
	contexto->dx = leer_entero_uint8(buffer,&desp);
	contexto->si = leer_entero_uint32(buffer,&desp);
	contexto->eax = leer_entero_uint32(buffer,&desp);
	contexto->ebx = leer_entero_uint32(buffer,&desp);
	contexto->ecx= leer_entero_uint32(buffer,&desp);
	contexto->edx= leer_entero_uint32(buffer,&desp);
	contexto->di= leer_entero_uint32(buffer,&desp);
	list_add(lista, (void *)(uintptr_t)entero1);
	list_add(lista, contexto);

	free(buffer);
	return lista;
}

uint32_t leer_entero_uint32(char *buffer, int *desplazamiento)
{
    uint32_t entero;
    memcpy(&entero, buffer + (*desplazamiento), sizeof(uint32_t));
    (*desplazamiento) += sizeof(uint32_t);
    return entero;

    
}
uint8_t leer_entero_uint8(char *buffer, int *desplazamiento)
{
    uint8_t entero;
    memcpy(&entero, buffer + (*desplazamiento), sizeof(uint8_t));
    (*desplazamiento) += sizeof(uint8_t);
    return entero;    
}


t_list* recibir_3enteros(int socket){
	uint32_t entero1;
	uint32_t entero2;
	int entero3;
	

	int size = 0;
    char *buffer;
    int desp = 0;
	t_list* lista = list_create();

    buffer = recibir_buffer(&size, socket);

	entero1 = leer_entero_uint32(buffer,&desp);
	entero2 = leer_entero_uint32(buffer,&desp);
	entero3 = leer_entero(buffer,&desp);
	

	list_add(lista, (void *)(uintptr_t)entero1);
	list_add(lista, (void *)(uintptr_t)entero2);
	list_add(lista, (void *)(uintptr_t)entero3);
	

	free(buffer);
	return lista;
}

t_list* recibir_4enteros(int socket){
	uint32_t entero1;
	int entero2;
	int entero3;
	int entero4;
	

	int size = 0;
    char *buffer;
    int desp = 0;
	t_list* lista = list_create();

    buffer = recibir_buffer(&size, socket);

	entero1 = leer_entero_uint32(buffer,&desp);
	entero2 = leer_entero(buffer,&desp);
	entero3 = leer_entero(buffer,&desp);
	entero4 = leer_entero(buffer,&desp);

	list_add(lista, (void *)(uintptr_t)entero1);
	list_add(lista, (void *)(uintptr_t)entero2);
	list_add(lista, (void *)(uintptr_t)entero3);
	list_add(lista, (void *)(uintptr_t)entero4);
	

	free(buffer);
	return lista;
}

t_list* recibir_5enteros(int socket){
	uint32_t entero1;
	int entero2;
	int entero3;
	int entero4;
	int entero5;

	int size = 0;
    char *buffer;
    int desp = 0;
	t_list* lista = list_create();

    buffer = recibir_buffer(&size, socket);

	entero1 = leer_entero_uint32(buffer,&desp);
	entero2 = leer_entero(buffer,&desp);
	entero3 = leer_entero(buffer,&desp);
	entero4 = leer_entero(buffer,&desp);
	entero5 = leer_entero(buffer,&desp);
	list_add(lista, (void *)(uintptr_t)entero1);
	list_add(lista, (void *)(uintptr_t)entero2);
	list_add(lista, (void *)(uintptr_t)entero3);
	list_add(lista, (void *)(uintptr_t)entero4);
	list_add(lista, (void *)(uintptr_t)entero5);

	free(buffer);
	return lista;
}


t_log* iniciar_logger(int quien){
	t_log* nuevo_logger;

	switch (quien)
	{
	case KERNEL_PLANI:
		nuevo_logger=log_create("kernel_scheduler.log","kernel_scheduler",true,LOG_LEVEL_INFO);
		return nuevo_logger;
		break;
	case KERNEL_MEMORY:
		nuevo_logger=log_create("kernel_memory.log","kernel_memory",true,LOG_LEVEL_INFO);
		return nuevo_logger;
		break;
	case IO:
		nuevo_logger=log_create("io.log","io",true,LOG_LEVEL_INFO);
		return nuevo_logger;
		break;
	case CPU:
		nuevo_logger=log_create("cpu.log","cpu",true,LOG_LEVEL_INFO);
		return nuevo_logger;
		break;
	case MEMORY_STK:
		nuevo_logger=log_create("memory_stick.log","memory_stick",true,LOG_LEVEL_INFO);
		return nuevo_logger;
		break;
	case SWAP:
		nuevo_logger=log_create("swap.log","swap",true,LOG_LEVEL_INFO);
		return nuevo_logger;
		break;
	}
	
}

t_list *recibir_string_entero_contexto(int socket)
{

    t_list* lista = list_create();
	char* string;
	int entero1;
	t_contexto_ejecucion* contexto = malloc(sizeof(t_contexto_ejecucion));


    int size = 0;
    char *buffer;
    int desp = 0;

    buffer = recibir_buffer(&size, socket);

	string = leer_string(buffer, &desp);
    entero1 = leer_entero(buffer, &desp);
	contexto->pc = leer_entero_uint32(buffer,&desp);
	contexto->ax = leer_entero_uint8(buffer,&desp);
	contexto->bx = leer_entero_uint8(buffer,&desp);
	contexto->cx = leer_entero_uint8(buffer,&desp);
	contexto->dx = leer_entero_uint8(buffer,&desp);
	contexto->si = leer_entero_uint32(buffer,&desp);
	contexto->eax = leer_entero_uint32(buffer,&desp);
	contexto->ebx = leer_entero_uint32(buffer,&desp);
	contexto->ecx= leer_entero_uint32(buffer,&desp);
	contexto->edx= leer_entero_uint32(buffer,&desp);
	contexto->di= leer_entero_uint32(buffer,&desp);
	
    list_add(lista, string);
	list_add(lista, (void *)(uintptr_t)entero1);
	list_add(lista, contexto);

    free(buffer);
    return lista;
}

// --- DESTRUCTORES SEGUROS PARA LISTAS MIXTAS ---

void destruir_lista_solo_enteros(t_list* lista) {
    // Para listas de 2, 3, 4 o 5 enteros. Como son valores por casting, no llevan free.
    list_destroy(lista);
}

void destruir_lista_string_enteros(t_list* lista) {
    // Para listas creadas con recibir_string_2enteros o recibir_string_3enteros
    if (lista != NULL && !list_is_empty(lista)) {
        char* string = (char*)list_get(lista, 0);
        free(string); // El string se alojó con malloc en leer_string()
    }
    list_destroy(lista); // Destruye los nodos y descarta los enteros (valores)
}

void destruir_lista_entero_contexto(t_list* lista) {
    // Para listas creadas con recibir_entero_contexto
    if (lista != NULL && list_size(lista) >= 2) {
        t_contexto_ejecucion* contexto = (t_contexto_ejecucion*)list_get(lista, 1);
        free(contexto); // El contexto se alojó con malloc()
    }
    list_destroy(lista);
}

void destruir_lista_string_entero_contexto(t_list* lista) {
    // Para listas creadas con recibir_string_entero_contexto
    if (lista != NULL && list_size(lista) >= 3) {
        char* string = (char*)list_get(lista, 0);
        t_contexto_ejecucion* contexto = (t_contexto_ejecucion*)list_get(lista, 2);
        free(string);
        free(contexto);
    }
    list_destroy(lista);
}