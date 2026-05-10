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
    log_info(logger,"## Contecado a Kernel Memory");

    t_paquete* paquete=crear_paquete_op(SWAP);

    agregar_entero_a_paquete(conexion_kernel_memory,swapy.block_size);

    agregar_entero_a_paquete(conexion_kernel_memory,swapy.swap_file_size);

    enviar_paquete(paquete,conexion_kernel_memory);

    eliminar_paquete(paquete);

    crear_dirs();

    while(1){
        int op = recibir_operacion(conexion_kernel_memory);
        switch (op)
        {
        case READ_BLOCK:
            uint32_t bloque = recibir_entero(conexion_kernel_memory);

            void* buffer = malloc(swapy.block_size);


            pread()

            break;
        case WRITE_BLOCK:

            uint32_t bloque = recibir_entero(conexion_kernel_memory);


            break;
        
        default:
            break;
        }


    }



    return 0;
}

void crear_dir(char* path) {

    if(mkdir(path,0755)&& errno!=EEXIST){
        perror("): Este perrro culon no anduvo XD");
        exit(0);
    }

}


void crear_dirs(){

    crear_dir(swapy.swap_file_path);

    iniciar_archivo(swapy.swap_file_size,swapy.swap_file_path);


}

void* iniciar_archivo(int tamanio,char* dir){
    
    FILE* arch=fopen(dir,"a+");

    int fildes=fileno(arch);

    ftruncate(fildes,tamanio);

    fclose(arch);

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