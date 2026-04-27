#include <utils/hello.h>
#include <cpu.h>
t_cpu cpu;
t_log* logger_oblig;
int main(int argc, char* argv[]) {
    saludar("cpu");
    logger=iniciar_logger(CPU);
    config=iniciar_config(argv[1]);
    cpu=iniciar_cpu(argv[2]);

    int conexion_kernel_scheduler=realizar_handshake(cpu.ip_kernel_scheduler,cpu.puerto_kernel_scheduler,"CPU","Kenrel_planif");
 //listo 
    conexion_kernel_memory=realizar_handshake(cpu.ip_kernel_memory,cpu.puerto_kernel_memory,"CPU","Kenrel_Memory");
//LISTO
    int conexion_mem_stk=realizar_handshake(cpu.ip_mem_stk,cpu.puerto_mem_stk,"CPU","Memory_STK");

    int server_dispatch = iniciar_servidor(cpu.puerto_kernel_memory);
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
    
    c.puerto_escucha_interrupt = config_get_string_value(config, "PUERTO_ESCUCHA_INTERRUPT");

    return c;

}

int recibir_kernel_dispatch(int SOCKET_CLIENTE_KERNEL_DISPATCH) {
    int noFinalizar = 0;

    while(noFinalizar =! -1){
        int codigo_operacion = recibir_operacion(SOCKET_CLIENTE_KERNEL_DISPATCH);

        switch(codigo_operacion){
            case MENSAJE:
                recibir_mensaje(SOCKET_CLIENTE_KERNEL_DISPATCH);
                break;

            case EXEC:
                int ejecucion = recibir_entero(SOCKET_CLIENTE_KERNEL_DISPATCH);

                t_paquete* paquete_a_memoria = crear_paquete_op(CONTEXTO_EJECUCION);
                agregar_entero_a_paquete(paquete_a_memoria, ejecucion);
                enviar_paquete(paquete_a_memoria, conexion_kernel_memory);
                eliminar_paquete(paquete_a_memoria);

                int respuesta = recibir_operacion(conexion_kernel_memory);
                respuesta = respuesta + 0;

                contexto_ejecutando = recibir_entero_contexto(conexion_kernel_memory);

                //ejecutar_ciclo_instruccion();

                break;

		    case -1:
                noFinalizar = codigo_operacion;
			    log_error(logger, "El cliente se desconecto. Terminando servidor con kernel por dispatch");
                break;

		    default:
			    log_warning(logger,"Operacion desconocida");
			    break;
        }
    }

    return 0;
}

int recibir_kernel_interrupt(int SOCKET_CLIENTE_KERNEL_INTERRUPT) {
    int noFinalizar = 0;

    while(noFinalizar =! -1){
        int codigo_operacion = recibir_operacion(SOCKET_CLIENTE_KERNEL_INTERRUPT);

        switch(codigo_operacion){
            case MENSAJE:
                recibir_mensaje(SOCKET_CLIENTE_KERNEL_INTERRUPT);
                break;

            case FIN_QUANTUM:
                // solo recibo el pid y depende de mi estructura que este usando para el execute matcheo con el pid y lo ejecuto


			    //LOGGER OBLIGATORIO
                log_info(logger_oblig,"## Interrupción recibida");

			    int interrupcion = recibir_entero(SOCKET_CLIENTE_KERNEL_INTERRUPT);
			    hay_interrupcion = 1;
			    break;
            
            case -1:
                noFinalizar = codigo_operacion;
			    log_error(logger, "El cliente se desconecto. Terminando servidor con kernel por dispatch");
                break;

		    default:
			    log_warning(logger,"Operacion desconocida");
			    break;

        
    return 0;
}
/*
void ejecutar_ciclo_instruccion(){
	seguir_ejecutando = 1;
    while(seguir_ejecutando){
    
    t_instruccion* instruccion = fetch(); //FALTA FETCH

    //LOGGER OBLIGATORIO
    log_info(logger_obligatorio,"## TID: <%d> - FETCH - Program Counter: <%d>", tid_ejecutando, contexto_ejecutando->pc);

    op_code instruccion_nombre = decode(instruccion->parametros1); //FALTA DECODE

	contexto_ejecutando->pc++;

    execute(instruccion_nombre, instruccion); //FALTA EXECUTE

    if(seguir_ejecutando){
        checkInturrupt(); //FALTA checkInturrupt
    }

    }
}*/