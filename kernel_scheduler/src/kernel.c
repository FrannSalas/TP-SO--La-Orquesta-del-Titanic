#include <utils/hello.h>
#include <kernel.h>
t_log* logger;
t_log* logger_obligatorio;
t_config* config;

int main(int argc, char* argv[]) {
    saludar("kernel_scheduler");
    
    logger=iniciar_logger(KERNEL_PLANI);
    config=config_create(argv[1]);
    //Aca va la t_kernel
    t_kernel kernel_scheduler=iniciar_kernel();
    
    //int socket_servidor_varios_cpus
    int socket_servidor_ios=iniciar_servidor(kernel_scheduler.puerto_io);
    int socket_servidor_cpu=iniciar_servidor(kernel_scheduler.puerto_cpu);
    //int cliente_io=esperar_cliente(socket_servidor_ios);

    //int conexion_io=realizar_handshake(kernel_scheduler.ip_io,kernel_scheduler.puerto_io,"KERNEL PLANIF","IO_TIPOX");
    
    int cliente_cpu=esperar_cliente(socket_servidor_cpu);

    int conexion_cpu=realizar_handshake(kernel_scheduler.ip_cpu,kernel_scheduler.puerto_cpu,"KERNEL PLANIF","CPU");

    //int conexion_kernel_memory=realizar_handshake(kernel_scheduler.ip_kernel_memory,kernel_scheduler.puerto_memoria,"Kernel_PLANIF","KERNEL_MEMORY");
  
   



    return 0;
}
t_kernel iniciar_kernel(){
     t_kernel k;
    //strings
    k.ip_kernel_memory=config_get_string_value(config,"IP_KERNEL_MEMORY");
    k.log_level=config_get_string_value(config,"LOG_LEVEL");
    k.algoritmo_planificador=config_get_string_value(config,"PLANIFICATION_ALGORITHM");
    k.ip_cpu=config_get_string_value(config,"IP_CPU");
    k.cola_algoritmo=config_get_string_value(config,"QUEUES_ALGORITHMS");
    //Ints
    k.puerto_cpu=config_get_string_value(config,"PUERTO_CPU");
    k.puerto_memoria=config_get_string_value(config,"PUERTO_KERNEL_MEMORIA");
    k.quantum=config_get_int_value(config,"RR_QUANTUM");
    k.queue_preemption=config_get_string_value(config,"QUEUE_PREEMPTION");
    k.suspension_timeout=atoi(config_get_string_value(config,"SUSPENSION_TIMEOUT"));
    k.ip_io=config_get_string_value(config,"IP_IO");
    k.puerto_io=config_get_string_value(config,"PUERTO_IO");

    return k;
}