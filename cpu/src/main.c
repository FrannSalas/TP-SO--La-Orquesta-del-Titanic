#include <utils/hello.h>
#include <cpu.h>
t_cpu cpu;
int main(int argc, char* argv[]) {
    saludar("cpu");
    logger=iniciar_logger(CPU);
    config=iniciar_config(argv[1]);
    cpu=iniciar_cpu(argv[2]);

    int conexion_kernel_scheduler=realizar_handshake(cpu.ip_kernel_scheduler,cpu.puerto_kernel_scheduler,"CPU","Kenrel_planif");
 //listo 
    int conexion_kernel_memory=realizar_handshake(cpu.ip_kernel_memory,cpu.puerto_kernel_memory,"CPU","Kenrel_Memory");
//LISTO
    int conexion_mem_stk=realizar_handshake(cpu.ip_mem_stk,cpu.puerto_mem_stk,"CPU","Memory_STK");

    int server_dispatch = iniciar_servidor(cpu.puerto_escucha_dispatch);
    log_info(logger, "INICIO SERVIDOR DISPATCH");
    int server_interrupt = iniciar_servidor(cpu.puerto_escucha_interrupt);
    log_info(logger, "INICIO SERVIDOR INTERRUPT");

    int socket_kernel_dispatch = esperar_cliente(server_dispatch); // ESPERAMOS CONEXIONES
    int socket_kernel_interrupt = esperar_cliente(server_interrupt);

    pthread_t thread_dispatch, thread_interrupt;

    pthread_create(&thread_dispatch, NULL, (void*)recibir_kernel_dispatch, (void*)socket_kernel_dispatch);
    pthread_detach(thread_dispatch);

    pthread_create(&thread_interrupt, NULL, (void*)recibir_kernel_interrupt, (void*)socket_kernel_interrupt);

    pthread_join(thread_interrupt, NULL);


    close(socket_kernel_dispatch);
    close(socket_kernel_interrupt);

    return 0;
}

t_cpu iniciar_cpu(char* identificador){
    t_cpu c;

    c.identificador=atoi(identificador);
    c.ip_kernel_memory=config_get_string_value(config,"IP_KERNEL_MEMORY");
    c.ip_kernel_scheduler=config_get_string_value(config,"IP_KERNEL_PLANIF");
    c.ip_mem_stk=config_get_string_value(config,"IP_MEM_STK");
    c.puerto_kernel_memory=config_get_string_value(config,"PUERTO_MEMORIA");
    c.puerto_kernel_scheduler=config_get_string_value(config,"PUERTO_KERNEL_PLANIF");
    c.puerto_mem_stk=config_get_string_value(config,"PUERTO_MEM_STK");

    c.puerto_escucha_dispatch = config_get_string_value(config, "PUERTO_ESCUCHA_DISPATCH");
    c.puerto_escucha_interrupt = config_get_string_value(config, "PUERTO_ESCUCHA_INTERRUPT");

    return c;

}

int recibir_kernel_dispatch(int SOCKET_CLIENTE_KERNEL_DISPATCH) {
    return 0;
}

int recibir_kernel_interrupt(int SOCKET_CLIENTE_KERNEL_INTERRUPT) {
    return 0;
}