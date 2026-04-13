#include <utils/hello.h>
#include <utils/utils.h>
#include <io.h>

t_io io;
int main(int argc, char* argv[]) {
    saludar("io");
    logger=iniciar_logger(IO);
    config=iniciar_config(argv[1]);
    io=iniciar_io(argv[2]);
  

    int conexion_kernel_sche=realizar_handshake(io.ip_kernel_sche,io.puerto_kernel_sche,"IO","Kernel Planif");
    

    return 0;
}
t_io iniciar_io(char* tipo){
    t_io i;
    i.tipo_io=tipo;
    i.ip_kernel_sche=config_get_string_value(config,"IP_KERNEL_SCHEDULER");
    i.puerto_kernel_sche=config_get_string_value(config,"PUERTO_ESCUCHA");
    return i;
}
