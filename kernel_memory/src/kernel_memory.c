#include <utils/hello.h>
#include <kernel_memory.h>


t_config* config;
t_log* logger;

int main(int argc, char* argv[]) {
    saludar("kernel_memory");
    logger=iniciar_logger(KERNEL_MEMORY);
    config=iniciar_config(argv[1]);


    t_kernel_memory kernel_memory = iniciar_kernel_memory();
     
    int  socket_servidor_mem = iniciar_servidor(kernel_memory.puerto_escucha);

    int cliente_swap = esperar_cliente(socket_servidor_mem);

   // int conexion_swap=realizar_handshake(kernel_memory.ip_swap,kernel_memory.puerto_swap,"Kernel_MEME","SWAP");
    int conexion_cpu = realizar_handshake(kernel_memory.ip_cpu,kernel_memory.puerto_cpu,"Kernel_MEME","CPU");

    int conexion_memory_sticky = realizar_handshake(kernel_memory.ip_memory_stick,kernel_memory.puerto_swap,"Kernel_MEME","SWAP");

    pthread_t atiende_cpu, atiende_memory_stk, atiende_scheduler;

    pthread_create(&atiende_cpu, NULL, (void*) recibir_invitados, (void*) socket_servidor_mem);
    pthread_create(&atiende_memory_stk, NULL, (void*) recibir_invitados, (void*) socket_servidor_mem);
    pthread_create(&atiende_scheduler, NULL, (void*) recibir_invitados, (void*) socket_servidor_mem);

    pthread_detach(atiende_cpu);
    pthread_detach(atiende_memory_stk);
    pthread_detach(atiende_scheduler);

    return 0;
}

int recibir_invitados(int conexion){ //esto es el servidor
    t_list* lista;
    while (1) {
		int codigo_operacion = recibir_operacion(conexion);
		switch (codigo_operacion) {
		case MENSAJE:
			recibir_mensaje(conexion);
			break;
		case PAQUETE:
			lista = recibir_paquete(conexion);
			log_info(logger, "Me llegaron los siguientes valores:\n");
			list_iterate(lista, (void*) iterator);
			break;
		case -1:
			log_error(logger, "el cliente se desconecto. Terminando servidor");
			return EXIT_FAILURE;
		default:
			log_warning(logger,"Operacion desconocida. No quieras meter la pata");
			break;
		}
	}
}
// ------------------------------ahezthethik---------------

t_kernel_memory  iniciar_kernel_memory(){
    t_kernel_memory k;

    k.segmento_max=config_get_string_value(config,"SEGMENT_MAX_SIZE");
    k.estrategia_alocacion=config_get_string_value(config,"ALLOCATION_STRATEGY");
    k.ip_memory_stick=config_get_string_value(config,"IP_MEMORY_STICK");
    k.ip_swap=config_get_string_value(config,"IP_MEMORY_SWAP");
    k.puerto_escucha=config_get_string_value(config,"PUERTO_ESCUCHA");
    //Ints
    k.puerto_swap=config_get_string_value(config,"PUERTO_SWAP");
    k.puerto_memoria_sticky=config_get_string_value(config,"PUERTO_ESCUCHA_MEMORY_STICKY");
    k.script_base=config_get_string_value(config,"SCRIPTS_BASEPATH");
    k.compactacion_delay=config_get_string_value(config,"COMPACTION_DELAY");
    k.intruccion_delay=atoi(config_get_string_value(config,"INSTRUCTION_DELAY"));
    k.puerto_cpu=config_get_string_value(config,"PUERTO_CPU");
    k.ip_cpu=config_get_string_value(config,"IP_CPU");

    return k;
 }