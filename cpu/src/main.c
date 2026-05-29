#include <utils/hello.h>
#include <cpu.h>
t_cpu cpu;
t_log* logger_obligatorio;


int main(int argc, char* argv[]) {
    saludar("cpu");
    logger=iniciar_logger(CPU);
    config=iniciar_config(argv[1]);
    cpu=iniciar_cpu(argv[2]);

    int conexion_kernel_scheduler=realizar_handshake(cpu.ip_kernel_scheduler,cpu.puerto_kernel_scheduler,"CPU","Kenrel_planif");
 
    conexion_kernel_memory=realizar_handshake(cpu.ip_kernel_memory,cpu.puerto_kernel_memory,"CPU","Kenrel_Memory");

    int conexion_mem_stk=realizar_handshake(cpu.ip_mem_stk,cpu.puerto_mem_stk,"CPU","Memory_STK");

    int server_dispatch = iniciar_servidor(cpu.puerto_kernel_memory);
    log_info(logger, "INICIO SERVIDOR DISPATCH");
    int server_interrupt = iniciar_servidor(cpu.puerto_escucha_interrupt);
    log_info(logger, "INICIO SERVIDOR INTERRUPT");

    socket_kernel_dispatch = esperar_cliente(server_dispatch); // ESPERAMOS CONEXIONES
    socket_kernel_interrupt = esperar_cliente(server_interrupt);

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

    while(noFinalizar != -1){
        int codigo_operacion = recibir_operacion(SOCKET_CLIENTE_KERNEL_DISPATCH);

        switch(codigo_operacion){
            case MENSAJE:
                recibir_mensaje(SOCKET_CLIENTE_KERNEL_DISPATCH);
                break;

            case EXEC:
                pid_ejecutando = recibir_entero(SOCKET_CLIENTE_KERNEL_DISPATCH);

                t_paquete* paquete_a_memoria = crear_paquete_op(CONTEXTO_EJECUCION);
                agregar_entero_a_paquete(paquete_a_memoria, pid_ejecutando);
                enviar_paquete(paquete_a_memoria, conexion_kernel_memory);
                eliminar_paquete(paquete_a_memoria);

                int respuesta = recibir_operacion(conexion_kernel_memory);
                respuesta = respuesta + 0;

                contexto_ejecutando = recibir_entero_contexto(conexion_kernel_memory);

                ejecutar_ciclo_instruccion();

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

    while(noFinalizar != -1){
        int codigo_operacion = recibir_operacion(SOCKET_CLIENTE_KERNEL_INTERRUPT);

        switch(codigo_operacion){
            case MENSAJE:
                recibir_mensaje(SOCKET_CLIENTE_KERNEL_INTERRUPT);
                break;

            case FIN_QUANTUM:
			    //LOGGER OBLIGATORIO
                log_info(logger_obligatorio,"## Interrupción recibida");
                pid_interrupcion = recibir_entero(SOCKET_CLIENTE_KERNEL_INTERRUPT);
			    hay_interrupcion = 1;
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

void ejecutar_ciclo_instruccion(){
	seguir_ejecutando = 1;
    while(seguir_ejecutando){
    
    t_instruccion* instruccion = fetch(); 

    //LOGGER OBLIGATORIO
    log_info(logger_obligatorio,"## PID: <%d> - FETCH - Program Counter: <%d>", pid_ejecutando, contexto_ejecutando->pc);

    op_code instruccion_nombre = decode(instruccion->parametros1);

	contexto_ejecutando->pc++;

    execute(instruccion_nombre, instruccion);

    if(seguir_ejecutando){
        checkInturrupt();
    }

    }
}

t_instruccion* fetch() {
    t_paquete* paquete = crear_paquete_op(PEDIR_INSTRUCCION);
    agregar_enterou32_a_paquete(paquete, contexto_ejecutando->pc);
    agregar_entero_a_paquete(paquete, pid_ejecutando);

    enviar_paquete(paquete, conexion_kernel_memory);
    eliminar_paquete(paquete);

    int operacion_recibida = recibir_operacion(conexion_kernel_memory);
    operacion_recibida = operacion_recibida + 0;

    t_instruccion* instruccion;
    instruccion = recibir_instruccion(conexion_kernel_memory);
    return instruccion;
}

op_code decode(char* nombre_instruccion) {
    if (strcmp(nombre_instruccion, "SET") == 0) {
        return SET;
    } else if (strcmp(nombre_instruccion, "COPY_MEM") == 0) {
        return COPY_MEM;
    } else if (strcmp(nombre_instruccion, "SUM") == 0) {
        return SUM;
    } else if (strcmp(nombre_instruccion, "SUB") == 0) {
        return SUB;
    } else if (strcmp(nombre_instruccion, "JNZ") == 0) {
        return JNZ;
    } else if (strcmp(nombre_instruccion, "MUTEX_CREATE") == 0) {
        return MUTEX_CREATE;
    } else if (strcmp(nombre_instruccion, "MUTEX_LOCK") == 0) {
        return MUTEX_LOCK;
    } else if (strcmp(nombre_instruccion, "MUTEX_UNLOCK") == 0) {
        return MUTEX_UNLOCK;
    } else if (strcmp(nombre_instruccion, "NOOP") == 0) {
        return NOOP;
    } else if (strcmp(nombre_instruccion, "MOV_IN") == 0) {
        return MOV_IN;
    } else if (strcmp(nombre_instruccion, "MOV_OUT") == 0) {
        return MOV_OUT;
    } else if (strcmp(nombre_instruccion, "MEM_ALLOC") == 0) {
        return MEM_ALLOC;
    } else if (strcmp(nombre_instruccion, "MEM_FREE") == 0) {
        return MEM_FREE;
    } else if (strcmp(nombre_instruccion, "SLEEP") == 0) {
        return SLEEP;
    } else if (strcmp(nombre_instruccion, "STDOUT") == 0) {
        return STDOUT;
    } else if (strcmp(nombre_instruccion, "STDIN") == 0) {
        return STDIN;
    } else if (strcmp(nombre_instruccion, "INIT_PROC") == 0) {
        return INIT_PROC;
    } else if (strcmp(nombre_instruccion, "EXIT") == 0) {
        return EXIT;
    } 
    return -1;
}

void checkInturrupt() {
    if(hay_interrupcion){
        hay_interrupcion = 0;
        if(pid_ejecutando == pid_interrupcion) {
            seguir_ejecutando = 0;

            t_paquete* paquete_memoria = crear_paquete_op(ACTUALIZAR_CONTEXTO);

            agregar_entero_a_paquete(paquete_memoria, pid_ejecutando);
            agregar_contexto(paquete_memoria, contexto_ejecutando);

            enviar_paquete(paquete_memoria, conexion_kernel_memory);
            eliminar_paquete(paquete_memoria);

            
            t_paquete* paquete_kernel = crear_paquete_op(INTERRUPCION);

            agregar_entero_a_paquete(paquete_kernel, pid_ejecutando);

            enviar_paquete(paquete_kernel, socket_kernel_dispatch);
            eliminar_paquete(paquete_kernel);
        }
    }
}

void execute(op_code instruccion_nombre, t_instruccion* instruccion){
	switch (instruccion_nombre)
	{
	case SET:
        //LOGGER OBLIGATORIO
        log_info(logger_obligatorio, "## PID: <%d> - Ejecutando <SET>: <%s> - <%s>", pid_ejecutando, instruccion->parametros2, instruccion->parametros3);
		ejecutar_SET(instruccion->parametros2, instruccion->parametros3);
		break;
    
    case COPY_MEM:
        //LOGGER OBLIGATORIO
        log_info(logger_obligatorio, "## PID: <%d> - Ejecutando <COPY_MEM>: <%s>", pid_ejecutando, instruccion->parametros2);
		ejecutar_COPY_MEM(instruccion->parametros2);
		break;
        
	case SUM:
        //LOGGER OBLIGATORIO
        log_info(logger_obligatorio, "## PID: <%d> - Ejecutando <SUM>: <%s> - <%s>", pid_ejecutando, instruccion->parametros2, instruccion->parametros3);
        ejecutar_SUM(instruccion->parametros2, instruccion->parametros3);
		break;

	case SUB:
        //LOGGER OBLIGATORIO
        log_info(logger_obligatorio, "## PID: <%d> - Ejecutando <SUB>: <%s> - <%s>", pid_ejecutando, instruccion->parametros2, instruccion->parametros3);
		ejecutar_SUB(instruccion->parametros2, instruccion->parametros3);
		break;

	case JNZ:
        //LOGGER OBLIGATORIO
        log_info(logger_obligatorio, "## PID: <%d> - Ejecutando <JNZ>: <%s> - <%s>", pid_ejecutando, instruccion->parametros2, instruccion->parametros3);
        ejecutar_JNZ(instruccion->parametros2, instruccion->parametros3);
		break;

	case MUTEX_CREATE:
        //LOGGER OBLIGATORIO
        log_info(logger_obligatorio, "## PID: <%d> - Ejecutando <MUTEX_CREATE>: <%s>", pid_ejecutando, instruccion->parametros2);
        ejecutar_MUTEX_CREATE(instruccion->parametros2);
		break;

	case MUTEX_LOCK:
        //LOGGER OBLIGATORIO
        log_info(logger_obligatorio, "## PID: <%d> - Ejecutando <MUTEX_LOCK>: <%s>", pid_ejecutando, instruccion->parametros2);
		ejecutar_MUTEX_LOCK(instruccion->parametros2);
		break;

	case MUTEX_UNLOCK:
        //LOGGER OBLIGATORIO
        log_info(logger_obligatorio, "## PID: <%d> - Ejecutando <MUTEX_UNLOCK>: <%s>", pid_ejecutando, instruccion->parametros2);
		ejecutar_MUTEX_UNLOCK(instruccion->parametros2);
		break;

    case NOOP:
        //LOGGER OBLIGATORIO
        log_info(logger_obligatorio, "## PID: <%d> - Ejecutando <NOOP>", pid_ejecutando);
		ejecutar_NOOP();
		break;

    case MOV_IN:
        //LOGGER OBLIGATORIO
        log_info(logger_obligatorio, "## PID: <%d> - Ejecutando <MOVE_IN>: <%s>", pid_ejecutando, instruccion->parametros2);
		ejecutar_MOV_IN(instruccion->parametros2);
		break;

    case MOV_OUT:
        //LOGGER OBLIGATORIO
        log_info(logger_obligatorio, "## PID: <%d> - Ejecutando <MOVE_OUT>: <%s>", pid_ejecutando, instruccion->parametros2);
		ejecutar_MOV_OUT(instruccion->parametros2);
		break;

    case MEM_ALLOC:
        //LOGGER OBLIGATORIO
        log_info(logger_obligatorio, "## PID: <%d> - Ejecutando <MEM_ALLOC>: <%s> - <%s>", pid_ejecutando, instruccion->parametros2, instruccion->parametros3);
        ejecutar_MEM_ALLOC(instruccion->parametros2, instruccion->parametros3);
		break;

    case MEM_FREE:
        //LOGGER OBLIGATORIO
        log_info(logger_obligatorio, "## PID: <%d> - Ejecutando <MEM_FREE>: <%s>", pid_ejecutando, instruccion->parametros2);
		ejecutar_MEM_FREE(instruccion->parametros2);
		break;

    case SLEEP:
        //LOGGER OBLIGATORIO
        log_info(logger_obligatorio, "## PID: <%d> - Ejecutando <SLEEP>: <%s>", pid_ejecutando, instruccion->parametros2);
		ejecutar_SLEEP(instruccion->parametros2);
		break;

    case STDOUT:
        //LOGGER OBLIGATORIO
        log_info(logger_obligatorio, "## PID: <%d> - Ejecutando <STDOUT>: <%s> - <%s>", pid_ejecutando, instruccion->parametros2, instruccion->parametros3);
        ejecutar_STDOUT(instruccion->parametros2, instruccion->parametros3);
		break;
    
    case STDIN:
        //LOGGER OBLIGATORIO
        log_info(logger_obligatorio, "## PID: <%d> - Ejecutando <STDIN>: <%s> - <%s>", pid_ejecutando, instruccion->parametros2, instruccion->parametros3);
        ejecutar_STDIN(instruccion->parametros2, instruccion->parametros3);
		break;

    case INIT_PROC:
        //LOGGER OBLIGATORIO
        log_info(logger_obligatorio, "## PID: <%d> - Ejecutando <INIT_PROC>: <%s> - <%s>", pid_ejecutando, instruccion->parametros2, instruccion->parametros3);
        ejecutar_INIT_PROC(instruccion->parametros2, instruccion->parametros3);
		break;

    case EXIT:
        //LOGGER OBLIGATORIO
        log_info(logger_obligatorio, "## PID: <%d> - Ejecutando <EXIT>", pid_ejecutando);
		ejecutar_EXIT();
		break;

	default:
		log_info(logger, "Instrucción desconocida\n");
		break;
	}
}

uint32_t obtener_valor_registro (char* parametro) {
    uint32_t valor_registro;
    if (strcmp(parametro, "AX") == 0) {
        valor_registro = contexto_ejecutando->ax;
    } else if (strcmp(parametro, "BX") == 0) {
        valor_registro = contexto_ejecutando->bx;
    } else if (strcmp(parametro, "CX") == 0) {
        valor_registro = contexto_ejecutando->cx;
    } else if (strcmp(parametro, "DX") == 0) {
        valor_registro = contexto_ejecutando->dx;
    } else if (strcmp(parametro, "EAX") == 0) {
        valor_registro = contexto_ejecutando->eax;
    } else if (strcmp(parametro, "EBX") == 0) {
        valor_registro = contexto_ejecutando->ebx;
    } else if (strcmp(parametro, "ECX") == 0) {
        valor_registro = contexto_ejecutando->ecx;
    } else if (strcmp(parametro, "EDX") == 0) {
        valor_registro = contexto_ejecutando->edx;
    } else {
        printf("Registro desconocido: %s\n", parametro);
        return 0;
    } 
    return valor_registro;
}

void setear_registro (char* registro, uint32_t valor) {
    if (strcmp(registro, "AX") == 0) {
        contexto_ejecutando->ax = (uint8_t) valor;
    } else if (strcmp(registro, "BX") == 0) {
        contexto_ejecutando->bx = (uint8_t) valor;
    } else if (strcmp(registro, "CX") == 0) {
        contexto_ejecutando->cx = (uint8_t) valor;
    } else if (strcmp(registro, "DX") == 0) {
        contexto_ejecutando->dx = (uint8_t) valor;
    } else if (strcmp(registro, "EAX") == 0) {
        contexto_ejecutando->eax = valor;
    } else if (strcmp(registro, "EBX") == 0) {
        contexto_ejecutando->ebx = valor;
    } else if (strcmp(registro, "ECX") == 0) {
        contexto_ejecutando->ecx = valor;
    } else if (strcmp(registro, "EDX") == 0) {
        contexto_ejecutando->edx = valor;
    } else {
        printf("Registro desconocido: %s\n", registro);
        return;
    } 
}

void ejecutar_SET (char* parametro1, char* parametro2) {
    uint32_t valor = atoi(parametro2);
    if (strcmp (parametro1, "PC") == 0) {
        contexto_ejecutando->pc = valor;
    } else {
        setear_registro(parametro1, valor);
    }
}
void ejecutar_SUM(char* reg_destino, char* reg_origen) {
    uint32_t valor_origen = obtener_valor_registro (reg_origen);
    uint32_t valor_destino = obtener_valor_registro (reg_destino);
    setear_registro (reg_destino, valor_origen + valor_destino);
}

void ejecutar_SUB (char* reg_destino, char* reg_origen) {
    uint32_t valor_origen = obtener_valor_registro (reg_origen);
    uint32_t valor_destino = obtener_valor_registro (reg_destino);
    setear_registro (reg_destino, valor_destino - valor_origen);
}

void ejecutar_JNZ (char* registro, char* instruccion) {
    uint32_t reg_valor = obtener_valor_registro (registro);
    if (reg_valor != 0) {
        contexto_ejecutando->pc = atoi(instruccion);
    }
}

void ejecutar_NOOP () {
    // no hace nada
}

void enviar_syscall_a_kernel(op_code codigo, void* buffer, int size) {

    t_paquete* paquete_memoria = crear_paquete_op(ACTUALIZAR_CONTEXTO);
    agregar_entero_a_paquete(paquete_memoria, pid_ejecutando);
    agregar_contexto(paquete_memoria, contexto_ejecutando);
    enviar_paquete(paquete_memoria, conexion_kernel_memory);
    eliminar_paquete(paquete_memoria);

    t_paquete* paquete_kernel = crear_paquete_op(codigo);
    agregar_entero_a_paquete(paquete_kernel, pid_ejecutando);

    if(buffer != NULL && size > 0){
        agregar_a_paquete(paquete_kernel, buffer, size); // Este if hace que funcione para cualquiera de las funciones, si tiene otro parametro lo agrega y sino sale y envía el paquete solo con el pid
    }

    enviar_paquete(paquete_kernel, socket_kernel_dispatch);
    eliminar_paquete(paquete_kernel);

    seguir_ejecutando = 0;
}

void ejecutar_MUTEX_CREATE(char* nombre){
    enviar_syscall_a_kernel(MUTEX_CREATE, nombre, strlen(nombre)+1); //+1 por el \0
}

void ejecutar_MUTEX_LOCK(char* nombre){
    enviar_syscall_a_kernel(MUTEX_LOCK, nombre, strlen(nombre)+1);
}

void ejecutar_MUTEX_UNLOCK(char* nombre){
    enviar_syscall_a_kernel(MUTEX_UNLOCK, nombre, strlen(nombre)+1);
}

void ejecutar_MEM_ALLOC(char* id_segmento, char* tamanio){
    t_paquete* buffer = crear_paquete_op(0);
    agregar_a_paquete(buffer, id_segmento, strlen(id_segmento)+1);
    agregar_a_paquete(buffer, tamanio, strlen(tamanio)+1);

    enviar_syscall_a_kernel(MEM_ALLOC, buffer->buffer->stream, buffer->buffer->size);
    eliminar_paquete(buffer);
}

void ejecutar_MEM_FREE(char* id_segmento){
    enviar_syscall_a_kernel(MEM_FREE, id_segmento, strlen(id_segmento)+1);
}

void ejecutar_SLEEP(char* tiempo){
    enviar_syscall_a_kernel(SLEEP, tiempo, strlen(tiempo)+1);
}

void ejecutar_STDOUT(char* dir_logica, char* tamanio){
    t_paquete* buffer = crear_paquete_op(0);
    agregar_a_paquete(buffer, dir_logica, strlen(dir_logica)+1);
    agregar_a_paquete(buffer, tamanio, strlen(tamanio)+1);

    enviar_syscall_a_kernel(STDOUT, buffer->buffer->stream, buffer->buffer->size);
    eliminar_paquete(buffer);
}

void ejecutar_STDIN(char* dir_logica, char* tamanio){
    t_paquete* buffer = crear_paquete_op(0);
    agregar_a_paquete(buffer, dir_logica, strlen(dir_logica)+1);
    agregar_a_paquete(buffer, tamanio, strlen(tamanio)+1);

    enviar_syscall_a_kernel(STDIN, buffer->buffer->stream, buffer->buffer->size);
    eliminar_paquete(buffer);
}

void ejecutar_INIT_PROC(char* archivo, char* prioridad){
    t_paquete* buffer = crear_paquete_op(0);
    agregar_a_paquete(buffer, archivo, strlen(archivo)+1);
    agregar_a_paquete(buffer, prioridad, strlen(prioridad)+1);

    enviar_syscall_a_kernel(INIT_PROC, buffer->buffer->stream, buffer->buffer->size);
    eliminar_paquete(buffer);
}

void ejecutar_EXIT(){
    enviar_syscall_a_kernel(EXIT, NULL, 0);
}

uint32_t mmu_traducir_direccion (uint32_t dir_logica, uint32_t tam_max_segmento, uint32_t tamanio_a_operar) {

    uint32_t num_segmento = floor(dir_logica/tam_max_segmento);
    uint32_t desplazamiento_segmento = dir_logica % tam_max_segmento;
    
    estructura_del_segmento* segmento = NULL;
    int tam_lista = list_size(contexto_ejecutando->tabla_segmentos);

    for (int i = 0; i < tam_lista; i++) { // Buscamos segmento
        estructura_del_segmento* seg = list_get(contexto_ejecutando->tabla_segmentos, i);
        if (seg->id_segmento == num_segmento) {
            segmento = seg;
            break; // encontramos el segmento y salimos del bucle
        }
    }    

    if(segmento == NULL) {
        log_error(logger_obligatorio, "## PID: <%d> - Error: Segmento %d no existe", pid_ejecutando, num_segmento);
        enviar_syscall_a_kernel(EXIT, NULL, 0);
        seguir_ejecutando = 0;
        return (uint32_t)-1;
    }


    if(desplazamiento_segmento + tamanio_a_operar > segmento->tamanio_segmento ) {
        log_error(logger_obligatorio, "## PID: <%d> - Error: Segmentation Fault(SEG_FAULT)", pid_ejecutando);
        enviar_syscall_a_kernel(EXIT, NULL, 0);
        seguir_ejecutando = 0;
        return (uint32_t)-1;
    }

    uint32_t dir_fisica = segmento->base_direccion + desplazamiento_segmento;

    return dir_fisica;
}