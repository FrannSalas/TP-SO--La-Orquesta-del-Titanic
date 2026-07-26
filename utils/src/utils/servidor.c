#include "servidor.h"
#define handle_error(msg) \
           do { perror(msg); exit(EXIT_FAILURE); } while (0)
		   
int iniciar_servidor(char* puerto) {
    int socket_servidor;
    struct addrinfo hints, *servinfo;

    // Inicializando hints
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    // Recibe los addrinfo
    getaddrinfo(NULL, puerto, &hints, &servinfo);

    bool conecto = false;

    // Itera por cada addrinfo devuelto
    for (struct addrinfo *p = servinfo; p != NULL; p = p->ai_next) {
        socket_servidor = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (socket_servidor == -1) // fallo de crear socket
            continue;
        int yes=1;
        setsockopt(socket_servidor, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
        if (bind(socket_servidor, p->ai_addr, p->ai_addrlen) == -1) {
            // Si entra aca fallo el bind
            handle_error("bind");
            close(socket_servidor);
            continue;
        }
        // Ni bien conecta uno nos vamos del for
        conecto = true;
        break;
    }

    if(!conecto) {
        free(servinfo);
        return 0;
    }

    listen(socket_servidor, SOMAXCONN); // Escuchando (hasta SOMAXCONN conexiones simultaneas)

    freeaddrinfo(servinfo);

    return socket_servidor;
}


int esperar_cliente(int socket_servidor)
{

    uint32_t handshake;
    uint32_t resultOk = 0;
    uint32_t resultError = -1;

    // Aceptamos un nuevo cliente

    int socket_cliente = accept(socket_servidor, NULL, NULL);

    recv(socket_cliente, &handshake, sizeof(uint32_t), MSG_WAITALL);

    if(handshake == 1)
           send(socket_cliente, &resultOk, sizeof(uint32_t), 0);
    else
           send(socket_cliente, &resultError, sizeof(uint32_t), 0);

    log_info(logger, "Se conecto un cliente!");

    return socket_cliente;
}

int recibir_operacion(int socket_cliente)
{
	int cod_op;
	if(recv(socket_cliente, &cod_op, sizeof(int), MSG_WAITALL) > 0)
		return cod_op;
	else
	{
		close(socket_cliente);
		return -1;
	}
}


void recibir_mensaje(int socket_cliente)
{
	int size;
	char* buffer = recibir_buffer(&size, socket_cliente);
	log_info(logger, "Me llego el mensaje %s", buffer);
	free(buffer);
}

void paquete(int conexion)
{
	t_log* logger=iniciar_logger("server");
	// Ahora toca lo divertido!
	char* leido;
	t_paquete* paquete=crear_paquete();

	// Leemos y esta vez agregamos las lineas al paquete
	while(1){
		// La primera te la dejo de yapa
		log_info(logger,"Salir con exit");
		leido = readline("> ");
		agregar_a_paquete(paquete,leido,strlen(leido)+1);
		if(strcmp(leido,"exit")==0){
			break;
		}
		log_info(logger,"%s",leido);
		free(leido);
	}
	

	// ¡No te olvides de liberar las líneas y el paquete antes de regresar!
	enviar_paquete(paquete,conexion);
	eliminar_paquete(paquete);
}

t_paquete* crear_paquete_op(op_code codop)
{
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = codop;
    crear_buffer(paquete);
    return paquete;
}

void enviar_string (int conexion, char* palabra, int codop){
    t_paquete* paquete = crear_paquete_op(codop);

    agregar_a_paquete(paquete,palabra,strlen(palabra)+1);
    enviar_paquete(paquete,conexion);
    eliminar_paquete(paquete);
}

void agregar_a_paquete(t_paquete* paquete, void* valor, uint32_t tamanio)
{
    paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size + tamanio + sizeof(int));

    memcpy(paquete->buffer->stream + paquete->buffer->size, &tamanio, sizeof(uint32_t));
    memcpy(paquete->buffer->stream + paquete->buffer->size + sizeof(uint32_t), valor, tamanio);

    paquete->buffer->size += tamanio + sizeof(uint32_t);
}

void agregar_enterou32_a_paquete(t_paquete *paquete, uint32_t numero)
{

    paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size + sizeof(uint32_t));
    memcpy(paquete->buffer->stream + paquete->buffer->size, &numero, sizeof(uint32_t));
    paquete->buffer->size += sizeof(uint32_t);
}

void agregar_enterou8_a_paquete(t_paquete* paquete, uint8_t numero){
    paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size + sizeof(uint32_t));
    memcpy(paquete->buffer->stream + paquete->buffer->size, &numero, sizeof(uint8_t));
    paquete->buffer->size += sizeof(uint8_t);
}

void agregar_entero_a_paquete(t_paquete *paquete, int numero)
{

    paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size + sizeof(int));
    memcpy(paquete->buffer->stream + paquete->buffer->size, &numero, sizeof(int));
    paquete->buffer->size += sizeof(int);
}

char* recibir_string_(int socket,t_log* logger){
    
    int size = 0;
    char* buffer;
    int desp = 0;
        
    buffer = recibir_buffer(&size, socket);
    char* nuevo_string = leer_string(buffer, &desp);
    //log_info(logger, "Recibi el mensaje %s", nuevo_string);

    free(buffer);
    return nuevo_string;
}

int leer_entero(char *buffer, int * desplazamiento){
    int entero;
    memcpy(&entero, buffer + (*desplazamiento), sizeof(int));
    (*desplazamiento) += sizeof(int);
    return entero;
}


char* leer_string(char* buffer, int* desplazamiento) {
    int tamanio = leer_entero(buffer, desplazamiento);

    char* palabra = malloc(tamanio + 1);

    memcpy(palabra, buffer + *desplazamiento, tamanio);

    palabra[tamanio] = '\0';

    *desplazamiento += tamanio;

    return palabra;
}