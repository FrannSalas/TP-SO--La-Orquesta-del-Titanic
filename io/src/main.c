#include <utils/hello.h>
#include <utils/utils.h>
#include <io.h>

t_io io;
int main(int argc, char* argv[]) {
    saludar("io");
    logger= iniciar_logger(IO);
    config= iniciar_config(argv[1]);
    io= iniciar_io(argv[2]);
    io.tipo_io

    int conexion_kernel_sche= realizar_handshake(io.ip_kernel_sche,io.puerto_kernel_sche,"IO","Kernel Planif");
    
    log_info(logger,"## Conectado a Kernel Scheduler")


    enviar_string(conexion_kernel_sche,io.tipo_io,TIPO_IO);

    pthread_t ejecutar_kernel_scheduler;
    pthread_create(&ejecutar_kernel_scheduler,null,(void*)exect_request_kernel_sch,(void*)conexion_kernel_sche);
    pthread_detach(&ejecutar_kernel_scheduler);
   


    return 0;
}
t_io iniciar_io(char* tipo){
    t_io i;
    i.tipo_io= tipo;
    i.ip_kernel_sche= config_get_string_value(config,"IP_KERNEL_SCHEDULER");
    i.puerto_kernel_sche=config_get_string_value(config,"PUERTO_ESCUCHA");
    return i;
}

int exect_request_kernel_sch(int conexion){
    while(1){
        //AGREGAR EN EL UTILS SLEEP;STDIN;STDOUT
        op_code operacion=recibir_operacion(conexion);
        switch (operacion)
        {
            case SLEEP:
                t_list* pid_sleep=recibir_2entero(conexion);
                uint pid=list_get(pid_sleep,0);

                log_info(logger,"## PID : <%d> - Inicio de IO",pid);
                
                uint ejecutar_sleep=list_get(pid_sleep,1);

                log_info(logger,"## PID : <%d> - Haciendo sleep por <%d> milisegundos",pid,ejecutar_sleep);

                usleep(ejecutar_sleep*1000);
                
                log_info(logger,"## PID : <%d> - Fin de IO",pid);

                t_paquete fin_io = crear_paquete_op(FIN_IO_SLEEP);
                
                agregar_entero_a_paquete(fin_io,pid);
                
                enviar_paquete(fin_io,conexion);
                
                eliminar_paquete(fin_io);

                break;
        case STDIN:

            t_list * pid_conTam = recibir_2enteros(conexion);

            uint32_t pid = list_get(pid_conTam,0), tamanio = list_get(pid_conTam,1);

            log_info(logger,"## PID : <%d> - Inicio de IO",pid);

            list_destroy(pid_conTam);

            log_info(logger,"## PID: <%d> - Ingrese <%d> caracteres:",pid,tamanio);

            char* teclado = readline("> ");
            uint32_t len_teclado = strlen(teclado);
                // 12
                //2>1
                //1 /0
            if(len_teclado>tamanio){
                len_teclado = tamanio;
            }
            char* teclado_recortado_o_llenado = calloc(1,tamanio);
            //lo que esta en teclado lo paso al recordado 
            memcpy(teclado_recortado_o_llenado,teclado,len_teclado);

            t_paquete* fin_io = crear_paquete_op(FIN_IO);

            agregar_entero_a_paquete(fin_io,pid);

            agregar_a_paquete(fin_io,teclado_recortado_o_llenado,tamanio); // Ks read_mem => write_mem

            enviar_paquete(fin_io,conexion);

            eliminar_paquete(fin_io);

            free(teclado);

            free(teclado_recortado_o_llenado);

            log_info(logger,"## PID : <%d> - Fin de IO",pid);

            break;
        case STDOUT:
            
            t_list* imprimir_pid= recibir_2enteros(conexion);

            uint32_t pid = list_get(imprimir_pid,0);
            
            int cadena_aImprimir = list_get(imprimir_pid,1);
                //HOLA
            

            list_destroy(imprimir_pid);

            log_info(logger,"## PID : <%d> - Inicio de IO",pid);            

            log_info(logger,"## PID: <%d> - <%d>",pid,cadena_aImprimir);

            printf("%d",cadena_aImprimir);


            fflush(stdout);

            t_paquete* fin_io= crear_paquete_op(FIN_IO_STDOUT);

            agregar_entero_a_paquete(fin_io,pid);

            enviar_paquete(fin_io,conexion);
            eliminar_paquete(fin_io);
            log_info(logger,"## PID : <%d> - Fin de IO",pid);
            
            break;
        default:
            break;
        }
    }
}


