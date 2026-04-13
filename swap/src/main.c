#include <utils/hello.h>
#include <swap.h>

t_log* logger;
t_config* config;
t_swap swapy;

int main(int argc, char* argv[]) {
    saludar("swap");
    logger=iniciar_logger(SWAP);
    config=iniciar_config(argv[1]);
    swapy=iniciar_swap();

    int conexion_kernel_memory=realizar_handshake(swapy.ip_kernel_memory,swapy.puerto_kernel_memory,"SWAP","KERNEL_MEMORY");
    


    return 0;
}
 t_swap iniciar_swap(){
    t_swap s;

    s.ip_kernel_memory=config_get_string_value(config,"IP_KERNEL_MEMORY");
    s.puerto_kernel_memory=config_get_string_value(config,"PUERTO_MEMORIA");
    s.swap_file_path=config_get_string_value(config,"SWAP_FILE_PATH");

    //INTS
    s.block_size=config_get_int_value(config,"BLOCK_SIZE");
    s.swap_file_size=config_get_int_value(config,"SWAP_FILE_SIZE");





    return s;
}