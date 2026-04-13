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



    return c;

}