#include <utils/hello.h>
#include <utils/utils.h>
#include <io.h>

t_io io;
int main(int argc, char* argv[]) {
    printf("%s ",argv[1]);
    saludar("io");

    logger= iniciar_logger(IO);
    printf("precofing"); 
    config= iniciar_config(argv[1]);
    printf("pre IO");
    io= iniciar_io(argv[2]);

    printf("Pre Handshake");
    int conexion_kernel_sche= realizar_handshake(io.ip_kernel_sche,io.puerto_kernel_sche,"IO","Kernel Planif");
    
    if(conexion_kernel_sche <= 0){
        log_error(logger,"No se puede conectar a Kernel Scheduler \n");
        close(conexion_kernel_sche);
        exit(1);
    }

    log_info(logger,"## Conectado a Kernel Scheduler \n");


    enviar_string(conexion_kernel_sche,io.tipo_io,TIPO_IO);
    printf("Envié el string %s \n", io.tipo_io);

    pthread_t ejecutar_kernel_scheduler;
    pthread_create(&ejecutar_kernel_scheduler,NULL,(void*)exect_request_kernel_sch,(void*)conexion_kernel_sche);
    printf("JOINEAMOS HILO \n");
    pthread_join(&ejecutar_kernel_scheduler,NULL);
    printf("Hilo JOINEADO. Cerrando conexion \n");
    close(conexion_kernel_sche);
    printf("Mandamos a ejecutar a KS \n");
    free((io.tipo_io));
    free(io.ip_kernel_sche);
    log_destroy(logger);
    config_destroy(config);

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
        
        uint32_t pid =0;
         
        int operacion=recibir_operacion(conexion);
        printf("Recibi la operacion %d",operacion);
        if(operacion<=0){
            break;
        }
        
        switch (operacion)
        {
            case SLEEP:

                t_list* pid_sleep=recibir_2enteros(conexion);
                pid=(uint32_t)list_get(pid_sleep,0);

                log_info(logger,"## PID: %d - Inicio de IO \n",pid);
                
                uint ejecutar_sleep=(uint)list_get(pid_sleep,1);

                log_info(logger,"## PID: %d - Haciendo sleep por %d milisegundos \n",pid,ejecutar_sleep);

                usleep((useconds_t)ejecutar_sleep * 1000);
                
                log_info(logger,"## PID: %d - Fin de IO \n",pid);

                t_paquete* fin_io = crear_paquete_op(FIN_IO_SLEEP);

                agregar_entero_a_paquete(fin_io,pid);
                
                enviar_paquete(fin_io,conexion);
                
                eliminar_paquete(fin_io);

                list_destroy(pid_sleep);

                break;
        case STDIN:

            t_list * pid_conTam = recibir_2enteros(conexion);

            pid =(uint32_t) list_get(pid_conTam,0);

            uint32_t  tamanio = (uint32_t)list_get(pid_conTam,1);

            log_info(logger,"## PID: %d - Inicio de IO \n",pid);

            destruir_lista_solo_enteros(pid_conTam);

            log_info(logger,"## PID: %d - Ingrese %d caracteres: \n",pid,tamanio);

            char* teclado = readline("> ");
            if(teclado==NULL){
                teclado=strdup("");
            }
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

            t_paquete* fin_iost = crear_paquete_op(FIN_IO_STDIN);

            agregar_a_paquete(fin_iost,teclado_recortado_o_llenado,tamanio); // Ks read_mem => write_mem

            agregar_entero_a_paquete(fin_iost,pid);

            enviar_paquete(fin_iost,conexion);
            
            eliminar_paquete(fin_iost);

            free(teclado);

            free(teclado_recortado_o_llenado);

            log_info(logger,"## PID: %d - Fin de IO \n",pid);

            break;
        case STDOUT:
            log_info(logger," ENTRE AL STDOUT AL FIN\n");  
            t_list* imprimir_pid= recibir_string_entero(conexion);

            //uint32_t cadena_aImprimir = (uint32_t)list_get(imprimir_pid, 0);
            char* cadena_aImprimir = (char*)list_get(imprimir_pid, 0);
            printf("a ver que traje aqui %s\n", cadena_aImprimir);
            //pid = *(int*)list_get(imprimir_pid, 1);
            pid = (uint32_t)(uintptr_t)list_get(imprimir_pid, 1);
            
            log_info(logger,"## PID: %d - Inicio de IO \n",pid);            

            printf("%s\n", cadena_aImprimir);

            log_info(logger,"## PID: %d - <%s> \n",pid,cadena_aImprimir);

            t_paquete* fin_iosto = crear_paquete_op(FIN_IO_STDOUT);

            agregar_entero_a_paquete(fin_iosto,pid); // Ks read_mem => write_mem

            enviar_paquete(fin_iosto,conexion);

            eliminar_paquete(fin_iosto);

            free(cadena_aImprimir);
            list_destroy(imprimir_pid);
            //list_destroy_and_destroy_elements(imprimir_pid, free);

            log_info(logger,"## PID: %d - Fin de IO \n",pid);
            
            break;
        case -1:
            break;

        default:
            break;
        }
    }
}


