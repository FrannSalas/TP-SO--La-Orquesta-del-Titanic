#include <utils/hello.h>
#include <memory_sticky.h>


t_memory_stc m_stc;
t_log* logger;
t_config* config;
int main(int argc, char* argv[]) {
    saludar("memory_stick");
    logger = iniciar_logger(MEMORY_STK);
    config = iniciar_config(argv[1]);
    m_stc = iniciar_memory_stc();
    int socket_cpu = iniciar_servidor(m_stc.puerto_cpu);
    int esperar_cpu = esperar_cliente(socket_cpu);
    int conexion_cpu = realizar_handshake(m_stc.ip_cpu, m_stc.puerto_cpu, "MEME_STICKY","CPU");
    
    pthread_t atiende_cpu_stk;

    pthread_create(&atiende_cpu_stk, NULL, (void*) recibir_cpu_sticky, (void*) socket_cpu);
    pthread_detach(atiende_cpu_stk);


    return 0;
}

int recibir_cpu_sticky(int conexion){ //esto es el servidor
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


t_memory_stc iniciar_memory_stc(){
   t_memory_stc mt;
    
    mt.memory_delay=config_get_string_value(config,"MEMORY_DELAY");
    mt.puerto_cpu=config_get_string_value(config,"PUERTO_CPU");
    mt.ip_cpu=config_get_string_value(config,"IP_CPU");



    return mt;
}