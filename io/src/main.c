#include <utils/hello.h>
#include <utils/utils.h>
#include <io.h>

t_io io;
int main(int argc, char* argv[]) {
    saludar("io");
    logger=iniciar_logger(IO);
    config=iniciar_config(argv[1]);
    io=iniciar_io(argv[2]);
    io.tipo_io

    int conexion_kernel_sche=realizar_handshake(io.ip_kernel_sche,io.puerto_kernel_sche,"IO","Kernel Planif");
    
    enviar_string(conexion_kernel_sche,io.tipo_io,TIPO_IO);


    ejecutar_segun_tipo(io.tipo_io,conexion_kernel_sche);


    return 0;
}
t_io iniciar_io(char* tipo){
    t_io i;
    i.tipo_io=tipo;
    i.ip_kernel_sche=config_get_string_value(config,"IP_KERNEL_SCHEDULER");
    i.puerto_kernel_sche=config_get_string_value(config,"PUERTO_ESCUCHA");
    return i;
}

void ejecutar_segun_tipo(char * tipo, int conexion_k_sch){
    int tiempo_o_byts = recibir_entero(conexion_k_sch);

    if(strcmp(tipo,"SLEEP")==0){
        usleep(tiempo_o_byts);
        t_paquete* paquete =crear_paquete_op(FIN_IO);
        enviar_paquete(paquete,conexion_k_sch);
        eliminar_paquete(paquete);
    }
    if(strcmp(tipo,"STDIN")==0){
        
    }
    if(strcmp(tipo,"STDOUT")==0){

    }
}


