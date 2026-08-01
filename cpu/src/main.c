#include <utils/hello.h>
#include <cpu.h>
#include <commons/collections/dictionary.h>

t_log* logger;
t_config* config;
t_contexto_ejecucion* contexto_ejecutando = NULL;

int hay_interrupcion = 0;
int pid_ejecutando = 0;
int pid_interrupcion = 0;
int seguir_ejecutando = 0;

int conexion_kernel_memory = -1;
int conexion_mem_stk = -1;

t_list* puertos_sticks_activos;

t_cpu cpu;
uint32_t tam_max_segmento;
t_dictionary* conexiones_mem_sticks;
int conexion_kernel_scheduler_dispatch;
int conexion_kernel_scheduler_interrupt;

pthread_mutex_t mutex_interrupcion;
pthread_mutex_t mutex_sticks ;

int main(int argc, char* argv[]) {
    saludar("cpu");
    pthread_mutex_init(&mutex_interrupcion,NULL);
    pthread_mutex_init(&mutex_sticks,NULL);
    if (argc < 3) {
        fprintf (stderr, "Error: Faltan parámetros.\nUso: %s [Archivo Config] [Identificador]\n", argv[0]);
        return EXIT_FAILURE;
    }

    //logger=iniciar_logger(CPU); // Es una funcion generica de utils, si queremos inicializarlo desde ahí se cambia el utils para todos(?)
    char* id_cpu = argv[2]; // "1", "2"
    char nombre_log[40];
    snprintf(nombre_log,sizeof(nombre_log), "cpu_%s.log", id_cpu); // "cpu_1.log", "cpu_2.log" . . .
    char nombre_proceso[20];
    snprintf(nombre_proceso,sizeof(nombre_proceso), "CPU_%s", id_cpu);
    logger = log_create(nombre_log, nombre_proceso, true, LOG_LEVEL_INFO);
    config=iniciar_config(argv[1]);
    cpu=iniciar_cpu(argv[2]);
    
    log_info(logger, "Mori antes de crear el diccionario de sticks \n");
    conexiones_mem_sticks = dictionary_create();
    log_info(logger, "Mori dsp de crear el diccionario de sticks \n");

    conexion_kernel_scheduler_dispatch = realizar_handshake(cpu.ip_kernel_scheduler,cpu.puerto_escucha_dispatch,"CPU","Kenrel_planif");
    t_paquete* paquete_inicial_KS = crear_paquete_op(MENSAJE);
    agregar_entero_a_paquete(paquete_inicial_KS, cpu.identificador); // CPU envia cpu.identificador a KS
    enviar_paquete(paquete_inicial_KS, conexion_kernel_scheduler_dispatch);
    eliminar_paquete(paquete_inicial_KS);
    printf("CONEXION KERNEL DISPATCH HECHO");

    conexion_kernel_scheduler_interrupt = realizar_handshake(cpu.ip_kernel_scheduler,cpu.puerto_escucha_interrupt,"CPU","Kenrel_interr");
    printf("CONEXION KERNEL INTERRUPT HECHO");

    conexion_kernel_memory=realizar_handshake(cpu.ip_kernel_memory,cpu.puerto_kernel_memory,"CPU","Kenrel_Memory");
    printf("CONEXION KERNEL MEMORY HECHO");
    t_paquete* paquete_inicial_KM = crear_paquete_op(CPU_OPERACION);
    agregar_entero_a_paquete(paquete_inicial_KM, cpu.identificador); // CPU envia cpu.identificador a KM
    enviar_paquete(paquete_inicial_KM, conexion_kernel_memory);
    eliminar_paquete(paquete_inicial_KM);
    printf("despues de eliminar paquete de iniciar KM\n");
    // a partir de aca se solicita la lista de sticks
    puertos_sticks_activos = list_create();
    printf("despues de crear la lista para puertos sticks activos\n");
    recibir_tabla_sticks_en_cpu(conexion_kernel_memory) ;
    printf("fuera ya de recibir tabla de sticks\n");
    
    pedir_tam_max_segmento();
    
    printf("despues de pedir tam max\n");

    //TESTEO DEEP
    int conexion_km_notif=realizar_handshake(cpu.ip_kernel_memory,cpu.puerto_kernel_memory,"CPU notif", "Kernel_MEME");
    t_paquete* p_testeo = crear_paquete_op(CPU_NOTIFICACION);
    agregar_entero_a_paquete(p_testeo, cpu.identificador); // CPU envia cpu.identificador a KM
    enviar_paquete(p_testeo, conexion_km_notif);
    eliminar_paquete(p_testeo);

    //conexion_mem_stk=realizar_handshake(cpu.ip_mem_stk,cpu.puerto_mem_stk,"CPU","Memory_STK");
    
    // int server_dispatch = iniciar_servidor(cpu.puerto_escucha_dispatch);
    //log_info(logger, "INICIO SERVIDOR DISPATCH \n");
    //log_info(logger, "SUIIII \n");
    //int server_interrupt = iniciar_servidor(cpu.puerto_escucha_interrupt);
    // log_info(logger, "INICIO SERVIDOR INTERRUPT \n");
    // log_info(logger, "kekito \n");
    // socket_kernel_dispatch = esperar_cliente(server_dispatch); // ESPERAMOS CONEXIONES
    // log_info(logger, "espero cliente dispatch \n");
    // socket_kernel_interrupt = esperar_cliente(server_interrupt);
    // log_info(logger, "espero cliente interrupt \n");

    pthread_t thread_dispatch, thread_interrupt, thread_kernel_memory;

    log_info(logger, "hilos declarados \n");

    //pthread_create(&thread_dispatch, NULL, recibir_kernel_dispatch, (void*)(intptr_t)socket_kernel_dispatch);
    pthread_create(&thread_dispatch, NULL, recibir_kernel_dispatch, (void*)(intptr_t)conexion_kernel_scheduler_dispatch);
    printf ("hilo dispatch listo \n");
    
    //pthread_create(&thread_interrupt, NULL, recibir_kernel_interrupt, (void*)(intptr_t)socket_kernel_interrupt);
    pthread_create(&thread_interrupt, NULL, recibir_kernel_interrupt, (void*)(intptr_t)conexion_kernel_scheduler_interrupt);
    printf ("hilo interrupt listo \n");

    //pthread_create(&thread_kernel_memory, NULL, escuchar_cambios_KM, (void*)(intptr_t)conexion_kernel_memory); // Para atender aviso NUEVO_STICK
    printf ("hilo km listo \n");
    
    pthread_create(&thread_kernel_memory,NULL,escuchar_cambios_KM,(void*)(intptr_t)conexion_km_notif);

    pthread_join(thread_dispatch, NULL);
    pthread_join(thread_interrupt, NULL);
    pthread_join(thread_kernel_memory, NULL);

    // close(conexion_kernel_scheduler_dispatch);
    // close(conexion_kernel_scheduler_interrupt);
    // close(conexion_kernel_memory);

    dictionary_destroy_and_destroy_elements(conexiones_mem_sticks, (void*)close);
    log_destroy(logger);
    config_destroy(config);
    list_destroy(puertos_sticks_activos);
    printf ("Cerre todo y soy libre al fin \n");

    return 0;
}

t_cpu iniciar_cpu(char* identificador){
    t_cpu c;

    c.identificador=atoi(identificador);
    c.ip_kernel_memory=config_get_string_value(config,"IP_KERNEL_MEMORY");
    c.ip_kernel_scheduler=config_get_string_value(config,"IP_KERNEL_SCHEDULER");
    c.ip_mem_stk=config_get_string_value(config,"IP_MEMORY_STICK");
    c.puerto_kernel_memory=config_get_string_value(config,"PUERTO_MEMORIA");
    //c.puerto_kernel_scheduler=config_get_string_value(config,"PUERTO_KERNEL_PLANIF");
    c.puerto_escucha_dispatch=config_get_string_value(config,"PUERTO_KERNEL_SCHEDULER");
    c.puerto_mem_stk=config_get_string_value(config,"PUERTO_MEMORY_STICK");
    
    c.puerto_escucha_interrupt = config_get_string_value(config, "PUERTO_ESCUCHA_INTERRUPT");

    return c;

}

void recibir_tabla_sticks_en_cpu(int conexion_kernel_memory) {
    t_paquete* paquete_consultar_tabla = crear_paquete_op(PEDIR_TABLA_STICKS);
    enviar_paquete(paquete_consultar_tabla, conexion_kernel_memory);
    eliminar_paquete(paquete_consultar_tabla);

    // rta de KM por consulta de tabla:
    // int cod_op = recibir_operacion(conexion_kernel_memory);
    // if(cod_op != ENVIAR_TABLA_STICKS) {
    //     log_error(logger, "Error: No se pudo recibir la tabla de sticks \n");
    //     return;
    // }
    //t_list* paquete_de_KM = recibir_paquete(conexion_kernel_memory);
    //int cantidad_sticks = (int*)list_get(conexion_kernel_memory, 0);
    int cantidad_sticks=0;
    cantidad_sticks=recibir_entero_crudo(conexion_kernel_memory);
    list_clean(puertos_sticks_activos);
    for(int i = 0; i < cantidad_sticks; i++) {
        
        int puerto_stick_id = recibir_entero_crudo(conexion_kernel_memory);
        pthread_mutex_lock(&mutex_sticks);
        list_add(puertos_sticks_activos, (void*)(intptr_t)puerto_stick_id);
        pthread_mutex_unlock(&mutex_sticks);
        log_info(logger, "Stick registrado en CPU por Puerto: %d \n", puerto_stick_id);
        // 1. Convertimos el puerto a string (para el handshake y como clave del diccionario)
        char puerto_str[10];
        snprintf(puerto_str, sizeof(puerto_str), "%d", puerto_stick_id);
        log_info(logger, "agregando el puerto al diccionario %s \n", puerto_str);
        // 2. Realizamos el handshake con este stick inicial
        int socket_stick = realizar_handshake(cpu.ip_mem_stk, puerto_str, "CPU", "Memory_STK");
        log_info(logger, "Conexión establecida con STK inicial en puerto %s (Socket: %d)\n", puerto_str, socket_stick);

        // 3. Lo guardamos en el diccionario global de la CPU
        pthread_mutex_lock(&mutex_sticks);
        dictionary_put(conexiones_mem_sticks, puerto_str, (void*)(intptr_t)socket_stick);
        pthread_mutex_unlock(&mutex_sticks);
        printf("post diccionario put\n");
    }
    printf("fuera del for de recibir tabal sticks en cpu\n");
}

void registrar_nuevo_stick_en_cpu (int conexion_kernel_memory) {
    int puerto_stick_id = recibir_entero (conexion_kernel_memory);
    pthread_mutex_lock(&mutex_sticks);
    list_add(puertos_sticks_activos, (void*)(intptr_t)puerto_stick_id);
    pthread_mutex_unlock(&mutex_sticks);
    log_info(logger, "## Actualización: Nuevo stick registrado en Puerto %d \n", puerto_stick_id);
    /*char* puerto_del_stick[6];
    printf("pasando de entero a char*\n");
    snprintf(puerto_del_stick, sizeof(puerto_del_stick), "%d", puerto_del_stick);
    printf("post conversion\n");
    int nuevo_socket = realizar_handshake(cpu.ip_mem_stk, puerto_del_stick, "CPU", "Memory_STK");
    printf("handshake con nuevo stick realizado, socket: %d \n", nuevo_socket);*/
}

void* escuchar_cambios_KM(void* conexion_a_kernel) {
    int conexion_km = (int)(intptr_t)conexion_a_kernel;
    int conectado = 1;
    while(conectado) {
        int cod_op = recibir_operacion(conexion_km);
        
        switch(cod_op) {
            case NUEVO_STICK:
                registrar_nuevo_stick_en_cpu(conexion_km);
                break;
            case -1:
                log_error(logger, "Terminando hilo de escucha de sticks, perdida de conexión con Kernel Memory \n");
                conectado = 0;
                break;
            default:
                log_warning(logger, "Hilo asíncronico recibe codigo de operacion no valido: %d \n", cod_op);
                break;
        }
    }
    return NULL;
}

int obtener_socket_mem_stick(int puerto_id){
    printf("dentro de obtener mem stick\n");
    char puerto_str[10];
    sprintf(puerto_str, "%d", puerto_id); // puerto_id -> int a char
    printf("puerto str: %s\n", puerto_str);
    char key[50];
    sprintf(key, "%s", puerto_str);
    printf("la Key joven: %s\n", key);
    pthread_mutex_lock(&mutex_sticks);
    if (dictionary_has_key(conexiones_mem_sticks, key)) {
        printf("dentro del if de dictionary has key\n");
        //pthread_mutex_unlock(&mutex_sticks);
        
        int socket_encontrado = (int)(intptr_t)dictionary_get(conexiones_mem_sticks, puerto_str);
        pthread_mutex_unlock(&mutex_sticks);
        printf("post mutex de obtener mem stick\n");
        //return (int)(intptr_t)dictionary_get(conexiones_mem_sticks, key);
        return socket_encontrado;
    } 

    else {
        printf("falló el if de obtener socket mem y entro al else\n");
        int nuevo_socket = realizar_handshake(cpu.ip_mem_stk, puerto_str, "CPU", "Memory_STK");
        printf("handshake realizado al nuevo socket de stick por alguna razón\n");
        pthread_mutex_lock(&mutex_sticks);
        dictionary_put(conexiones_mem_sticks, key, (void*)(intptr_t)nuevo_socket);
        pthread_mutex_unlock(&mutex_sticks);
        return nuevo_socket;
    }
}

void* recibir_kernel_dispatch(void* args) {
    printf("dentro de recibir kernel dispatch y antes del socket\n");
    int SOCKET_CLIENTE_KERNEL_DISPATCH = (int)(intptr_t)args;

    printf("LLego a recibir kernel dispatch y espero a kernel\n");

    int noFinalizar = 0;
    printf("antes del while de recibir kernel dispatch\n");
    while(noFinalizar != -1){
        printf("dentro del while de recibir kernel dispatch\n");
        int codigo_operacion = recibir_operacion(SOCKET_CLIENTE_KERNEL_DISPATCH);
        printf("codigo de operacion recibido: %d  de KS\n", codigo_operacion);
        switch(codigo_operacion){
            case MENSAJE:
                recibir_mensaje(SOCKET_CLIENTE_KERNEL_DISPATCH);
                break;

            case CASO_DE_PRUEBA:
                log_info(logger, "----HOLA PUTOOOOOOO \n");
                break;

            case EXEC:
                pid_ejecutando = recibir_entero(SOCKET_CLIENTE_KERNEL_DISPATCH);
                printf("Solicito Contexto_ejecucion el pid %d\n",pid_ejecutando);
                t_paquete* paquete_a_memoria = crear_paquete_op(CONTEXTO_EJECUCION);
                agregar_entero_a_paquete(paquete_a_memoria, pid_ejecutando);
                enviar_paquete(paquete_a_memoria, conexion_kernel_memory);
                eliminar_paquete(paquete_a_memoria);
                
                int respuesta = recibir_operacion(conexion_kernel_memory);
                printf("Espero contexto respesta es %d\n",respuesta);
                respuesta = respuesta + 0;
                
                if (contexto_ejecutando != NULL) { //Libero el contexto anterior antes de pisarlo (me evito memory leaks)
                    free(contexto_ejecutando);
                    contexto_ejecutando = NULL;
                }
                
                t_list* xd =recibir_entero_contexto(conexion_kernel_memory);
                int basura=(int)(intptr_t)list_get(xd,0);
                contexto_ejecutando = (t_contexto_ejecucion*)list_get(xd,1);
                printf("Recibi el conexto_ejecucuoion \n");
                list_destroy(xd);
                printf("se destruye lista");
                pthread_mutex_lock(&mutex_interrupcion);
                hay_interrupcion = 0; 
                pthread_mutex_unlock(&mutex_interrupcion);
                
                ejecutar_ciclo_instruccion();

                break;

		    case -1:
                noFinalizar = codigo_operacion;
			    log_error(logger, "El cliente se desconecto. Terminando servidor con kernel por dispatch \n");
                break;

		    default:
			    log_warning(logger,"Operacion desconocida \n");
			    break;
        }
    }

    return 0;
}

void* recibir_kernel_interrupt(void* args) {
    int SOCKET_CLIENTE_KERNEL_INTERRUPT = (int)(intptr_t)args;
    int noFinalizar = 0;

    while(noFinalizar != -1){
        int codigo_operacion = recibir_operacion(SOCKET_CLIENTE_KERNEL_INTERRUPT);

        switch(codigo_operacion){
            case MENSAJE:
                recibir_mensaje(SOCKET_CLIENTE_KERNEL_INTERRUPT);
                break;

            case CASO_DE_PRUEBA:
                log_info(logger, "----HOLA PUTO \n");
                break;

            case FIN_QUANTUM:
                pthread_mutex_lock(&mutex_interrupcion);
                hay_interrupcion = 1;
                log_info(logger,"FIN DE QUANTUM PROCESO: %d\n",pid_ejecutando);
                pid_interrupcion = recibir_entero(SOCKET_CLIENTE_KERNEL_INTERRUPT);
                log_info(logger,"## Interrupción recibida %d\n",pid_interrupcion);//LOGGER OBLIGATORIO
                pthread_mutex_unlock(&mutex_interrupcion);
			    break;
            
            case -1:
                noFinalizar = codigo_operacion;
			    log_error(logger, "El cliente se desconecto. Terminando servidor con kernel por interrupt \n");
                break;

		    default:
			    log_warning(logger,"Operacion desconocida \n");
			    break;

        }
    }
    return 0;
}

void ejecutar_ciclo_instruccion(){
	seguir_ejecutando = 1;
               

    while(seguir_ejecutando){
        printf("quiero keke (pre fetch)");
        t_instruccion* instruccion = fetch(); 
        if (instruccion == NULL) {
            log_error(logger, "Error al traer la instrucción (Fetch vació) \n");
            break;
        } 

        //LOGGER OBLIGATORIO
        log_info(logger,"## PID: %d - FETCH - Program Counter: %d \n", pid_ejecutando, contexto_ejecutando->pc);

        contexto_ejecutando->pc++;

        op_code instruccion_nombre = decode(instruccion->parametros1);

        execute(instruccion_nombre, instruccion);

        printf("TERMINO LA INSTRUCCION  %d  y el estado de Seguir_ejecutando es %d \n",instruccion_nombre,seguir_ejecutando);
        if(seguir_ejecutando){
            checkInturrupt();
        }

        destruir_instruccion(instruccion);
    }
}

void destruir_instruccion(t_instruccion* instr) {
    if (instr != NULL) {
        if (instr->parametros1 != NULL) free(instr->parametros1);
        if (instr->parametros2 != NULL) free(instr->parametros2);
        if (instr->parametros3 != NULL) free(instr->parametros3);
        free(instr);
    }
}

t_instruccion* fetch() {
    printf("quiero keke (fetch)\n");
    t_paquete* paquete = crear_paquete_op(PEDIR_INSTRUCCION);
    printf("quiero keke (fetch) 2\n");
    agregar_enterou32_a_paquete(paquete, contexto_ejecutando->pc);
    printf("quiero keke (fetch) 3\n");
    agregar_entero_a_paquete(paquete, pid_ejecutando);
    printf("quiero keke (fetch) 3.5\n");
    enviar_paquete(paquete, conexion_kernel_memory);
    eliminar_paquete(paquete);
    printf("quiero keke (fetch) 4\n");
    int operacion_recibida = recibir_operacion(conexion_kernel_memory);
    printf("la operacion recibida es %d \n",operacion_recibida);
    operacion_recibida = operacion_recibida;
    printf("RECIBI LA OPERACION %d \n",operacion_recibida);
    t_instruccion* instruccion;
    printf("SE PREPARA PARA RECIBIR INSTRUCCION\n");
    instruccion = recibir_instruccion(conexion_kernel_memory);
    printf("SE RECIBIO LA INSTRUCCION\n");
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
/*
void checkInturrupt() {
    pthread_mutex_lock(&mutex_interrupcion);
    if(hay_interrupcion){
        hay_interrupcion = 0;
        if(pid_ejecutando == pid_interrupcion) {
            seguir_ejecutando = 0;
            hay_interrupcion = 0;

            pthread_mutex_unlock(&mutex_interrupcion);

            t_paquete* paquete_memoria = crear_paquete_op(ACTUALIZAR_CONTEXTO);
            agregar_entero_a_paquete(paquete_memoria, pid_ejecutando);
            agregar_contexto(paquete_memoria, contexto_ejecutando);
            enviar_paquete(paquete_memoria, conexion_kernel_memory);
            eliminar_paquete(paquete_memoria);

            t_paquete* paquete_kernel = crear_paquete_op(INTERRUPCION);
            agregar_entero_a_paquete(paquete_kernel, pid_ejecutando);
            enviar_paquete(paquete_kernel, conexion_kernel_scheduler_dispatch);
            eliminar_paquete(paquete_kernel);

            return;
        }
         pthread_mutex_unlock(&mutex_interrupcion);
    }
     pthread_mutex_unlock(&mutex_interrupcion);
   
}*/
void checkInturrupt() {
    // 1. Leemos y limpiamos atómicamente
    pthread_mutex_lock(&mutex_interrupcion);
    int local_interrupcion = hay_interrupcion;
    int local_pid = pid_interrupcion;
    hay_interrupcion = 0; // Limpiamos la bandera inmediatamente
    pthread_mutex_unlock(&mutex_interrupcion);

    if (local_interrupcion && pid_ejecutando == local_pid) {
        seguir_ejecutando = 0;

        t_paquete* paquete_memoria = crear_paquete_op(ACTUALIZAR_CONTEXTO);
        agregar_entero_a_paquete(paquete_memoria, pid_ejecutando);
        agregar_contexto(paquete_memoria, contexto_ejecutando);
        enviar_paquete(paquete_memoria, conexion_kernel_memory);
        eliminar_paquete(paquete_memoria);

        t_paquete* paquete_kernel = crear_paquete_op(INTERRUPCION);
        agregar_entero_a_paquete(paquete_kernel, pid_ejecutando);
        enviar_paquete(paquete_kernel, conexion_kernel_scheduler_dispatch);
        eliminar_paquete(paquete_kernel);
    }
}

void execute(op_code instruccion_nombre, t_instruccion* instruccion){
	switch (instruccion_nombre)
	{
	case SET:
        //LOGGER OBLIGATORIO
        log_info(logger, "## PID: %d - Ejecutando SET: %s - %s \n", pid_ejecutando, instruccion->parametros2, instruccion->parametros3);
		ejecutar_SET(instruccion->parametros2, instruccion->parametros3);
		break;
    
    case COPY_MEM:
        //LOGGER OBLIGATORIO
        log_info(logger, "## PID: %d - Ejecutando COPY_MEM: %s \n", pid_ejecutando, instruccion->parametros2);
		ejecutar_COPY_MEM(instruccion->parametros2);
		break;
        
	case SUM:
        //LOGGER OBLIGATORIO
        log_info(logger, "## PID: %d - Ejecutando SUM: %s - %s \n", pid_ejecutando, instruccion->parametros2, instruccion->parametros3);
        ejecutar_SUM(instruccion->parametros2, instruccion->parametros3);
		break;

	case SUB:
        //LOGGER OBLIGATORIO
        log_info(logger, "## PID: %d - Ejecutando SUB: %s - %s \n", pid_ejecutando, instruccion->parametros2, instruccion->parametros3);
		ejecutar_SUB(instruccion->parametros2, instruccion->parametros3);
		break;

	case JNZ:
        //LOGGER OBLIGATORIO
        log_info(logger, "## PID: %d - Ejecutando JNZ: %s - %s \n", pid_ejecutando, instruccion->parametros2, instruccion->parametros3);
        ejecutar_JNZ(instruccion->parametros2, instruccion->parametros3);
		break;

	case MUTEX_CREATE:
        //LOGGER OBLIGATORIO
        log_info(logger, "## PID: %d - Ejecutando MUTEX_CREATE: %s \n", pid_ejecutando, instruccion->parametros2);
        ejecutar_MUTEX_CREATE(instruccion->parametros2);
		break;

	case MUTEX_LOCK:
        //LOGGER OBLIGATORIO
        log_info(logger, "## PID: %d - Ejecutando MUTEX_LOCK: %s \n", pid_ejecutando, instruccion->parametros2);
		ejecutar_MUTEX_LOCK(instruccion->parametros2);
		break;

	case MUTEX_UNLOCK:
        //LOGGER OBLIGATORIO
        log_info(logger, "## PID: %d - Ejecutando MUTEX_UNLOCK: %s \n", pid_ejecutando, instruccion->parametros2);
		ejecutar_MUTEX_UNLOCK(instruccion->parametros2);
		break;

    case NOOP:
        //LOGGER OBLIGATORIO
        log_info(logger, "## PID: %d - Ejecutando NOOP \n", pid_ejecutando);
		ejecutar_NOOP();
		break;

    case MOV_IN:
        //LOGGER OBLIGATORIO
        log_info(logger, "## PID: %d - Ejecutando MOV_IN: %s \n", pid_ejecutando, instruccion->parametros2);
		ejecutar_MOV_IN(instruccion->parametros2);
		break;

    case MOV_OUT:
        //LOGGER OBLIGATORIO
        log_info(logger, "## PID: %d - Ejecutando MOV_OUT: %s \n", pid_ejecutando, instruccion->parametros2);
		ejecutar_MOV_OUT(instruccion->parametros2);
		break;

    case MEM_ALLOC:
        //LOGGER OBLIGATORIO
        log_info(logger, "## PID: %d - Ejecutando MEM_ALLOC: %s - %s \n", pid_ejecutando, instruccion->parametros2, instruccion->parametros3);
        ejecutar_MEM_ALLOC(instruccion->parametros2, instruccion->parametros3);
		break;

    case MEM_FREE:
        //LOGGER OBLIGATORIO
        log_info(logger, "## PID: %d - Ejecutando MEM_FREE: %s \n", pid_ejecutando, instruccion->parametros2);
		ejecutar_MEM_FREE(instruccion->parametros2);
		break;

    case SLEEP:
        //LOGGER OBLIGATORIO
        log_info(logger, "## PID: %d - Ejecutando SLEEP: %s \n", pid_ejecutando, instruccion->parametros2);
		ejecutar_SLEEP(instruccion->parametros2);
		break;

    case STDOUT:
        //LOGGER OBLIGATORIO
        log_info(logger, "## PID: %d - Ejecutando STDOUT: %s - %s \n", pid_ejecutando, instruccion->parametros2, instruccion->parametros3);
        ejecutar_STDOUT(instruccion->parametros2, instruccion->parametros3);
		break;
    
    case STDIN:
        //LOGGER OBLIGATORIO
        log_info(logger, "## PID: %d - Ejecutando STDIN: %s - %s \n", pid_ejecutando, instruccion->parametros2, instruccion->parametros3);
        printf("PRE ENTRAR A STDIN\n");
        ejecutar_STDIN(instruccion->parametros2, instruccion->parametros3);
		break;

    case INIT_PROC:
        //LOGGER OBLIGATORIO
        log_info(logger, "## PID: %d - Ejecutando INIT_PROC: %s - %s \n", pid_ejecutando, instruccion->parametros2, instruccion->parametros3);
        ejecutar_INIT_PROC(instruccion->parametros2, instruccion->parametros3);
		break;

    case EXIT:
        //LOGGER OBLIGATORIO
        log_info(logger, "## PID: %d - Ejecutando EXIT \n", pid_ejecutando);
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
    } else if (strcmp(parametro, "SI") == 0) {
        valor_registro = contexto_ejecutando -> si;
    } else if (strcmp(parametro, "DI") == 0) {
        valor_registro = contexto_ejecutando -> di;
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
        contexto_ejecutando->edx = valor; // SISISI ya deberia 
    } else if (strcmp(registro, "SI") == 0) { 
        contexto_ejecutando->si = valor;
    } else if (strcmp(registro, "DI") == 0) {
        contexto_ejecutando->di = valor;
    } else {
        printf("Registro desconocido: %s\n", registro);
        return;
    } 
}

uint32_t tamanio_registro(char* reg){

    if(strcmp(reg,"AX")== 0 || strcmp(reg,"BX")== 0 || strcmp(reg,"CX")== 0 || strcmp(reg,"DX")== 0){
        return sizeof(uint8_t);
    } else if (strcmp(reg, "EAX") == 0 || strcmp(reg, "EBX") == 0 || strcmp(reg, "ECX") == 0 || strcmp(reg, "EDX") == 0 || strcmp(reg, "SI") == 0 || strcmp(reg, "DI") == 0) {
        return sizeof(uint32_t);
    }

    return 0; // registro invalido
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
/*
void enviar_syscall_a_kernel(op_code codigo, void* buffer, int size) {
    if(codigo!=EXIT && codigo!=INIT_PROC){
    t_paquete* paquete_memoria = crear_paquete_op(ACTUALIZAR_CONTEXTO);
    agregar_entero_a_paquete(paquete_memoria, pid_ejecutando);
    agregar_contexto(paquete_memoria, contexto_ejecutando);
    enviar_paquete(paquete_memoria, conexion_kernel_memory);
    eliminar_paquete(paquete_memoria);
    printf("Envie a memoria y estoy por enviar el codigo %d \n",codigo);
    }
    

    t_paquete* paquete_kernel = crear_paquete_op(codigo);
  
    if(buffer != NULL && size > 0){
        agregar_a_paquete(paquete_kernel, buffer, (uint32_t*)size); // Este if hace que funcione para cualquiera de las funciones, si tiene otro parametro lo agrega y sino sale y envía el paquete solo con el pid
    }
    agregar_entero_a_paquete(paquete_kernel, pid_ejecutando);

    printf("Llego a enviar el paquete \n");
    enviar_paquete(paquete_kernel, conexion_kernel_scheduler_dispatch);
    eliminar_paquete(paquete_kernel);
    
    printf("TE ENVIE ALGO A KERNEL S con el codigo %d \n",codigo);
    seguir_ejecutando = 0;
    pthread_mutex_lock(&mutex_interrupcion);
    hay_interrupcion=codigo==EXIT?1:0;
    pthread_mutex_unlock(&mutex_interrupcion);
}*/

void enviar_syscall_a_kernel(op_code codigo, void* buffer, int size) {
    if(codigo != EXIT && codigo != INIT_PROC){
        t_paquete* paquete_memoria = crear_paquete_op(ACTUALIZAR_CONTEXTO);
        agregar_entero_a_paquete(paquete_memoria, pid_ejecutando);
        agregar_contexto(paquete_memoria, contexto_ejecutando);
        enviar_paquete(paquete_memoria, conexion_kernel_memory);
        eliminar_paquete(paquete_memoria);
        printf("Envie a memoria y estoy por enviar el codigo %d \n",codigo);
    }
    
    t_paquete* paquete_kernel = crear_paquete_op(codigo);
  
    if(buffer != NULL && size > 0){
        agregar_a_paquete(paquete_kernel, buffer, (uint32_t*)size); 
    }
    agregar_entero_a_paquete(paquete_kernel, pid_ejecutando);

    printf("Llego a enviar el paquete \n");
    enviar_paquete(paquete_kernel, conexion_kernel_scheduler_dispatch);
    eliminar_paquete(paquete_kernel);
    
    printf("TE ENVIE ALGO A KERNEL S con el codigo %d \n",codigo);
    
    // Frenamos el ciclo. La interrupción (si la hubo) morirá sola 
    // cuando el Kernel mande un nuevo EXEC con hay_interrupcion = 0.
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
    int id = atoi(id_segmento);
    int tam = atoi(tamanio);
    printf("id segmento: %d\n", id);
    printf("tamanio %d\n", tam);

    t_paquete* paquete_memoria = crear_paquete_op(ACTUALIZAR_CONTEXTO);
    agregar_entero_a_paquete(paquete_memoria, pid_ejecutando);
    agregar_contexto(paquete_memoria, contexto_ejecutando);
    enviar_paquete(paquete_memoria, conexion_kernel_memory);
    eliminar_paquete(paquete_memoria);

    // 2. Enviamos los dos enteros limpios al Scheduler
    t_paquete* paquete_kernel = crear_paquete_op(MEM_ALLOC);
    agregar_entero_a_paquete(paquete_kernel, id);
    agregar_entero_a_paquete(paquete_kernel, tam);
    enviar_paquete(paquete_kernel, conexion_kernel_scheduler_dispatch);
    eliminar_paquete(paquete_kernel);
    //t_paquete* buffer = crear_paquete_op(MEM_ALLOC);
    //agregar_a_paquete(buffer, id_segmento, strlen(id_segmento)+1);
    //printf("ID segmento agregado al paquete \n");
    //agregar_a_paquete(buffer, tamanio, strlen(tamanio)+1);
    //printf("tamanio agregado al paquete \n");
    //enviar_paquete(buffer, conexion_kernel_scheduler_dispatch);
   // enviar_syscall_a_kernel(MEM_ALLOC, buffer->buffer->stream, buffer->buffer->size);
    //eliminar_paquete(buffer);
    /*int operacion_de_KS = recibir_operacion(conexion_kernel_scheduler_dispatch);
    log_info(logger, "operacion de KS recibida por el mem alloc: %d \n", operacion_de_KS);
    if(operacion_de_KS == OK){
        // LEER LOS 4 BYTES DE TAMAÑO PARA VACIAR EL SOCKET
        int size_basura;
        recv(conexion_kernel_scheduler_dispatch, &size_basura, sizeof(int), MSG_WAITALL); 
        log_info(logger, "MEM ALLOC COMPLETADO MUCHACHOS \n");
    }else{
        log_info(logger, "SE PUDRIO TODO EN EL MEM ALLOC GENTE \n");
    }
    */

    seguir_ejecutando = 0;

}

void ejecutar_MEM_FREE(char* id_segmento){
    //enviar_syscall_a_kernel(MEM_FREE, id_segmento, strlen(id_segmento)+1);
    int id = atoi(id_segmento);
    printf("el id a enviar para mem Free es: %d\n", id);
    t_paquete* paquete_kernel = crear_paquete_op(MEM_FREE);
    agregar_entero_a_paquete(paquete_kernel, id);
    enviar_paquete(paquete_kernel, conexion_kernel_scheduler_dispatch);
    eliminar_paquete(paquete_kernel);

    //seguir_ejecutando = 0;

}

void ejecutar_SLEEP(char* tiempo){
    int x_sexo=atoi(tiempo);
    t_paquete* paquete_memoria = crear_paquete_op(ACTUALIZAR_CONTEXTO);
    agregar_entero_a_paquete(paquete_memoria, pid_ejecutando);
    agregar_contexto(paquete_memoria, contexto_ejecutando);
    enviar_paquete(paquete_memoria, conexion_kernel_memory);
    eliminar_paquete(paquete_memoria);
    
    printf("Envie a memoria y estoy por enviar el codigo %d \n",SLEEP);

    t_paquete* paquete_kernel = crear_paquete_op(SLEEP);
    agregar_entero_a_paquete(paquete_kernel, x_sexo); //// Este if hace que funcione para cualquiera de las funciones, si tiene otro parametro lo agrega y sino sale y envía el paquete solo con el pid
   
    agregar_entero_a_paquete(paquete_kernel, pid_ejecutando);

    printf("Llego a enviar el paquete \n");
    enviar_paquete(paquete_kernel, conexion_kernel_scheduler_dispatch);
    eliminar_paquete(paquete_kernel);
    
    printf("TE ENVIE ALGO A KERNEL S con el codigo desde sleep casero %d \n",SLEEP);
    seguir_ejecutando = 0;

    //enviar_syscall_a_kernel(SLEEP, x_sexo, sizeof(int));
}

void ejecutar_STDOUT(char* dir_logica_reg, char* tamanio_reg){
    log_info(logger, "dentro de ejecutar STDOUT \n");
    uint32_t dir_logica = obtener_valor_registro(dir_logica_reg);
    uint32_t tamanio = obtener_valor_registro(tamanio_reg);

    int socket_mem_stick;
    uint32_t bytes_disp = 0;
    uint32_t dir_fisica = mmu_traducir_direccion(dir_logica, tamanio, &socket_mem_stick, &bytes_disp);
    if (dir_fisica == UINT32_MAX) {
        return;
    }
	printf("ENVIE A MEMORIA ACTUALIZAR CONTEXTO desde STDOUT\n");
    t_paquete* paquete_memoria = crear_paquete_op(ACTUALIZAR_CONTEXTO);
    agregar_entero_a_paquete(paquete_memoria, pid_ejecutando);
    agregar_contexto(paquete_memoria, contexto_ejecutando);
    enviar_paquete(paquete_memoria, conexion_kernel_memory);
    eliminar_paquete(paquete_memoria);
    log_info(logger, "Armando el paquete de  STDOUT \n");
    t_paquete* buffer = crear_paquete_op(STDOUT);
    //agregar_enterou32_a_paquete(buffer, tamanio);
    //agregar_enterou32_a_paquete(buffer, dir_fisica);
    agregar_entero_a_paquete(buffer, (int)tamanio);
    agregar_entero_a_paquete(buffer, (int)dir_fisica);
    agregar_entero_a_paquete(buffer, pid_ejecutando);
    enviar_paquete(buffer, conexion_kernel_scheduler_dispatch);
    log_info(logger,"enviando paquete de STDOUT a KS \n");
    //agregar_a_paquete(buffer, dir_fisica, strlen(dir_fisica)+1);
    //agregar_a_paquete(buffer, tamanio, strlen(tamanio)+1);

//    enviar_syscall_a_kernel(STDOUT, buffer->buffer->stream, buffer->buffer->size);
    printf("TE ENVIE ALGO A KERNEL S con el codigo desde STDOUT casero %d \n",STDOUT);
    seguir_ejecutando = 0;
    eliminar_paquete(buffer);
}

void ejecutar_STDIN(char* dir_logica_reg, char* tamanio_reg){
    printf("Dentro de STDIN \n");

    uint32_t dir_logica = obtener_valor_registro(dir_logica_reg);
    uint32_t tamanio = obtener_valor_registro(tamanio_reg);


    int socket_mem_stick;
    uint32_t bytes_disp = 0;
    uint32_t dir_fisica = mmu_traducir_direccion(dir_logica, tamanio, &socket_mem_stick, &bytes_disp);
     printf("Pre evaluacion de dir_fisica == UINT32_max %d \n", dir_fisica);
    if(dir_fisica==UINT32_MAX){return ;}
    printf("POST evaluacion de dir_fisica == UINT32_max \n");
    printf("ENVIE A MEMORIA ACTUALIZAR CONTEXTO \n");
    t_paquete* paquete_memoria = crear_paquete_op(ACTUALIZAR_CONTEXTO);
    agregar_entero_a_paquete(paquete_memoria, pid_ejecutando);
    agregar_contexto(paquete_memoria, contexto_ejecutando);
    enviar_paquete(paquete_memoria, conexion_kernel_memory);
    eliminar_paquete(paquete_memoria);

    printf("ENVIANDO EL KEKE DE STDIN \n");

    t_paquete* buffer = crear_paquete_op(STDIN);
    agregar_entero_a_paquete(buffer, (int)tamanio);
    agregar_entero_a_paquete(buffer, (int)dir_fisica);
    agregar_entero_a_paquete(buffer, pid_ejecutando);
    printf("enviando paquete de STDIN a KS\n");
    enviar_paquete(buffer, conexion_kernel_scheduler_dispatch);
    eliminar_paquete(buffer);
    //agregar_a_paquete(buffer, dir_logica, strlen(dir_logica)+1);
    //agregar_a_paquete(buffer, tamanio, strlen(tamanio)+1);
    printf("Envie a KS EL stdin");
    //enviar_syscall_a_kernel(STDIN, buffer->buffer->stream, buffer->buffer->size);
    seguir_ejecutando = 0;
   
}

void ejecutar_INIT_PROC(char* archivo, char* prioridad){
    
    printf("Envie a memoria y estoy por enviar el INIT PROC \n");


    t_paquete* p_kernel = crear_paquete_op(INIT_PROC);
    agregar_a_paquete(p_kernel, archivo, strlen(archivo)+1);
    int prioridad_modif=atoi(prioridad);
    printf("PRIORIDAD MODIF %d \n",prioridad_modif);
    agregar_entero_a_paquete(p_kernel, prioridad_modif);
    agregar_entero_a_paquete(p_kernel,pid_ejecutando);
    enviar_paquete(p_kernel, conexion_kernel_scheduler_dispatch);
    eliminar_paquete(p_kernel);
    
    
    //enviar_syscall_a_kernel(INIT_PROC, buffer->buffer->stream, buffer->buffer->size);
    printf("Fin de ejecutar init proc \n");
}

void ejecutar_EXIT(){
    enviar_syscall_a_kernel(EXIT, NULL, 0);
}

void pedir_tam_max_segmento(){
    t_paquete* paquete = crear_paquete_op(PEDIR_TAM_MAX_SEGMENTO);
    
    enviar_paquete(paquete, conexion_kernel_memory);
    eliminar_paquete(paquete);
    int r =recibir_operacion(conexion_kernel_memory);//NO 
    tam_max_segmento = recibir_entero(conexion_kernel_memory);
    log_info(logger, "Tamaño máximo de segmento recibido: %d \n", tam_max_segmento); // esto es algo que tengo que recibir de kernel memory
}

uint32_t mmu_traducir_direccion(uint32_t dir_logica, uint32_t tamanio_operacion, int* socket_memory_stick, uint32_t* bytes_disp_stick){

    printf("dentro de traducir direccion\n");
    uint32_t num_segmento =(uint32_t) floor(dir_logica /tam_max_segmento);
    printf("el numero de segmento %d \n", num_segmento);
    uint32_t desplazamiento = dir_logica % tam_max_segmento;
    printf("el desplazamiento es: %d \n", desplazamiento);
    
    t_paquete* paquete = crear_paquete_op(CONSULTAR_SEGMENTO);
    printf("paquete de consulta segmento hecho\n");
    agregar_entero_a_paquete(paquete, pid_ejecutando);
    agregar_entero_a_paquete(paquete, (int)num_segmento);
    enviar_paquete(paquete, conexion_kernel_memory);
    printf("paquete a KM enviado\n");
    eliminar_paquete(paquete);

    int cod_op = recibir_operacion(conexion_kernel_memory);
    printf("el codigo operacion raro que hacen acá %d \n",cod_op);
    if (cod_op != RESPUESTA_SEGMENTO) {
        log_error(logger, "Error: No se pudo recibir respuesta de segmento \n");
        return UINT32_MAX;
    }
    printf("post if raro\n");
    t_list* kekito=recibir_5enteros(conexion_kernel_memory);
    printf("el tamaño de la lista %d \n",list_size(kekito));
    int puerto_id_stick = list_get(kekito,0); 
    int base_direccion = list_get(kekito,1);
    int tamanio_segmento = list_get(kekito,2);
    int base_stick_actual = list_get(kekito,3); // KM debe enviar base de stick y tamanio para calcular el limite
    int tamanio_stick_actual = list_get(kekito,4);
    list_destroy(kekito);
    printf("Puerto del stick %d y Base del stick es %d",puerto_id_stick,base_stick_actual);
    printf("Base de dir %d y tamanio es %d \n",base_direccion,tamanio_stick_actual);
    printf("Tam del segmento %d \n",tamanio_segmento);
    int limite_stick_actual = base_stick_actual + tamanio_stick_actual; // Se calcula max limite para el stick
    printf("el limite stcik actual calculado en cpu %d \n", limite_stick_actual);
    if((desplazamiento + tamanio_operacion) > tamanio_segmento || desplazamiento >= tamanio_segmento){
        printf("para hacer la syscall de segmentation fault\n");
        enviar_syscall_a_kernel(SEG_FAULT, NULL, 0);
        printf("syscall de segmentation fault enviada\n");
        return UINT32_MAX;
    }
    printf("previo a asignar \n");
    *socket_memory_stick = obtener_socket_mem_stick(puerto_id_stick);


    *bytes_disp_stick = limite_stick_actual - desplazamiento; // Calculamos cant bytes disponibles en este tramo fisico del stick

    uint32_t dir_fisica = base_direccion + desplazamiento;

    /*
    t_paquete* paquete_kernel = crear_paquete_op(DIRECCION_FISICA_TRADUCIDA); // Se envia dir_fisica a kernel_memory
    agregar_entero_a_paquete(paquete_kernel, dir_fisica);
    enviar_paquete(paquete_kernel, conexion_kernel_memory);
    eliminar_paquete(paquete_kernel);*/

    return dir_fisica;
}

void ejecutar_MOV_IN(char* registro_datos){
    printf("Dentro de ejecutar MOV IN\n");
    uint32_t dir_logica = contexto_ejecutando->si;
    uint32_t tamanio = tamanio_registro(registro_datos); // para que sea según el tamaño del registro y no uno fijo

    //int socket_mem_stick;

    uint32_t valor_final = 0;
    uint32_t bytes_leidos = 0;

    while (bytes_leidos < tamanio) {
        printf("dentro del while de MOV IN\n");
        int socket_mem_stick;
        uint32_t bytes_disp = 0;
        uint32_t dir_logica_actual = dir_logica + bytes_leidos;
        uint32_t tamanio_parcial = tamanio - bytes_leidos;

        uint32_t dir_fisica = mmu_traducir_direccion(dir_logica_actual, tamanio_parcial, &socket_mem_stick, &bytes_disp);
        printf("posterior a la traducción de direccion de MOV IN\n");
        if(dir_fisica == UINT32_MAX){
            return;
        }

        uint32_t leer_ahora = (tamanio_parcial > bytes_disp) ? bytes_disp : tamanio_parcial;
        
        t_paquete* paquete = crear_paquete_op(LECTURA_DE_DATOS);
        agregar_a_paquete(paquete, &dir_fisica, sizeof(uint32_t));
        //agregar_entero_a_paquete(paquete, (int)dir_fisica);
        printf("la direccion fisica que se está enviando %d\n", dir_fisica);
        agregar_a_paquete(paquete, &leer_ahora, sizeof(uint32_t));
        //agregar_entero_a_paquete(paquete, (int)leer_ahora);
        printf("lo que se quiere leer %d\n", leer_ahora);
        enviar_paquete(paquete, socket_mem_stick);
        printf("paquete enviado\n");
        eliminar_paquete(paquete);

        int op = recibir_operacion(socket_mem_stick);
        printf("Operacion recibida post lectura de datos: %d\n", op);
        uint32_t valor_parcial = 0;
        if(op == RESPUESTA_LECTURA_DATOS || op == OK) {
            t_list* lista_lectura = recibir_paquete(socket_mem_stick);
            void* data_leida = list_get(lista_lectura, 0);
            memcpy(&valor_parcial, data_leida, leer_ahora);
            list_destroy_and_destroy_elements(lista_lectura, free);
        }
        /*
        printf("Operacion recibida post lectura de datos: %d\n", op);
        uint32_t valor_parcial = 0;
        int size_recibido;
        void* stream_parcial = recibir_buffer(&size_recibido, socket_mem_stick);
        memcpy(&valor_parcial, stream_parcial, size_recibido);
        free(stream_parcial);
        */
        log_info(logger, "## PID: %d - Acción: LEER - Dirección Física: %u - Valor: %u \n", pid_ejecutando, dir_fisica, valor_parcial);

        uint8_t* puntero_dest = (uint8_t*) &valor_final;
        memcpy(puntero_dest + bytes_leidos, &valor_parcial, leer_ahora);
        
        bytes_leidos += leer_ahora;

    }


    setear_registro(registro_datos, valor_final);
}

void ejecutar_MOV_OUT(char* registro_datos){

    uint32_t valor = obtener_valor_registro(registro_datos);
    uint32_t dir_logica = contexto_ejecutando->di;
    uint32_t tamanio = tamanio_registro(registro_datos); // para que sea según el tamaño del registro y no uno fijo

    //int socket_mem_stick;

    uint32_t bytes_escritos = 0;

    while(bytes_escritos < tamanio) {
        int socket_mem_stick;
        uint32_t bytes_disp = 0;
        uint32_t dir_logica_actual = dir_logica + bytes_escritos;
        uint32_t tamanio_parcial = tamanio - bytes_escritos;

        uint32_t dir_fisica = mmu_traducir_direccion(dir_logica_actual, tamanio_parcial, &socket_mem_stick, &bytes_disp);
        if(dir_fisica == UINT32_MAX){
            return;
        }
        uint32_t escribir_ahora = (tamanio_parcial > bytes_disp) ? bytes_disp : tamanio_parcial;

        uint8_t* puntero_bytes = (uint8_t*) &valor;
        uint32_t valor_parcial = 0;
        memcpy(&valor_parcial, puntero_bytes + bytes_escritos, escribir_ahora);
        log_info(logger, "## PID: %d - Acción: ESCRIBIR - Dirección Física: %u - Valor: %u \n", pid_ejecutando, dir_fisica, valor_parcial);

        t_paquete* paquete = crear_paquete_op(ESCRITURA_DE_DATOS);
        //agregar_entero_a_paquete(paquete, (int) dir_fisica);
        agregar_a_paquete(paquete, &dir_fisica, sizeof(uint32_t));
        printf("la direccion física enviada a escribir: %d\n",dir_fisica);
        agregar_a_paquete(paquete, &escribir_ahora, sizeof(uint32_t));
        //agregar_entero_a_paquete(paquete, (int)escribir_ahora); // tamanio fragmento
        printf("lo que tiene que escribir ahora: %d\n",escribir_ahora);
        agregar_a_paquete(paquete, &valor_parcial, escribir_ahora);
        enviar_paquete(paquete, socket_mem_stick);
        eliminar_paquete(paquete);

        int respuesta = recibir_operacion(socket_mem_stick);
        printf("RECIBI EL OK (%d) DE STICKY y SALIENDO DE MOV_OUT \n", respuesta);
        if(respuesta == OK){
            int size_basura;
            recv(socket_mem_stick, &size_basura, sizeof(int), MSG_WAITALL);
        }
        printf("RECIBI EL OK DE STICKY y SALIENDO DE MOV_OUT \n");
        bytes_escritos += escribir_ahora;
    }

}

void ejecutar_COPY_MEM(char* registro_tamanio){

    uint32_t cantidad = obtener_valor_registro(registro_tamanio);
    uint32_t origen_logico = contexto_ejecutando->si;
    uint32_t destino_logico = contexto_ejecutando->di;

    if(cantidad == 0) return;

    void* buffer_intermedio = malloc(cantidad);
    if (buffer_intermedio == NULL) {
        log_error(logger, "ERror al asignar memoria para buffer intermedio \n");
        return;
    }
//int socket_mem_stick_origen;
    // LECTURA
    uint32_t bytes_leidos = 0;
    while (bytes_leidos < cantidad) {
        int socket_mem_stick_origen;
        uint32_t bytes_disp_origen = 0;
        uint32_t dir_logica_actual = origen_logico + bytes_leidos;
        uint32_t tamanio_parcial = cantidad - bytes_leidos;

        uint32_t dir_fisica_origen = mmu_traducir_direccion(dir_logica_actual, tamanio_parcial, &socket_mem_stick_origen, &bytes_disp_origen);

        if (dir_fisica_origen == UINT32_MAX) {
            free(buffer_intermedio);
            return; // SEG_FAULT de mmu
        }
        uint32_t leer_ahora = (tamanio_parcial > bytes_disp_origen) ? bytes_disp_origen : tamanio_parcial;
        printf("mandando lectura de datos a memory stick\n");
        t_paquete* lectura = crear_paquete_op(LECTURA_DE_DATOS);
        agregar_a_paquete(lectura, &dir_fisica_origen, sizeof(uint32_t));
        agregar_a_paquete(lectura, &leer_ahora, sizeof(uint32_t));
        //agregar_entero_a_paquete(lectura, (int)dir_fisica_origen);
        //agregar_entero_a_paquete(lectura, (int)leer_ahora);
        enviar_paquete(lectura, socket_mem_stick_origen);
        eliminar_paquete(lectura);

        int op = recibir_operacion(socket_mem_stick_origen);
        if(op == RESPUESTA_LECTURA_DATOS || op == OK) {
            t_list* lista_lectura = recibir_paquete(socket_mem_stick_origen);
            void* data_leida = list_get(lista_lectura, 0);
            memcpy((uint8_t*)buffer_intermedio + bytes_leidos, data_leida, leer_ahora);
            list_destroy_and_destroy_elements(lista_lectura, free);
        }
        /*
        int size_recibido;
        void* stream_parcial = recibir_buffer(&size_recibido, socket_mem_stick_origen);
        memcpy((uint8_t*)buffer_intermedio + bytes_leidos, stream_parcial, size_recibido);
        free(stream_parcial);
        */
        log_info(logger, "## PID: %d - Acción: COPY_MEM(LEER) - Dirección Física: %u - Bytes: %u \n", pid_ejecutando, dir_fisica_origen, leer_ahora);
        bytes_leidos += leer_ahora;
    }
    // ESCRITURA A DESTINO
    
    uint32_t bytes_escritos = 0;
    while (bytes_escritos < cantidad) {
        int socket_mem_stick_destino;
        uint32_t bytes_disp_destino = 0;
        uint32_t dir_logica_actual = destino_logico + bytes_escritos;
        uint32_t tamanio_parcial = cantidad - bytes_escritos;
        
        uint32_t dir_fisica_destino = mmu_traducir_direccion(dir_logica_actual, tamanio_parcial, &socket_mem_stick_destino, &bytes_disp_destino);
        if (dir_fisica_destino == UINT32_MAX) {
            free (buffer_intermedio);
            return;
        }
        uint32_t escribir_ahora = (tamanio_parcial > bytes_disp_destino) ? bytes_disp_destino : tamanio_parcial;
        printf("enviando escritura de datos a memory stick de copy_mem\n");
        t_paquete* escritura = crear_paquete_op(ESCRITURA_DE_DATOS);
        agregar_entero_a_paquete(escritura, (int)dir_fisica_destino);
        agregar_entero_a_paquete(escritura, (int)escribir_ahora);
        agregar_a_paquete(escritura, (uint8_t*)buffer_intermedio + bytes_escritos, escribir_ahora);
        enviar_paquete(escritura, socket_mem_stick_destino);
        eliminar_paquete(escritura);

        int respuesta = recibir_operacion(socket_mem_stick_destino);
        if(respuesta == OK){
            int size_basura;
            recv(socket_mem_stick_destino, &size_basura, sizeof(int), MSG_WAITALL);
        }
        //recibir_operacion(socket_mem_stick_destino);
        
        log_info(logger, "## PID: %d - Acción: COPY_MEM(ESCRIBIR) - Dirección Física: %u - Bytes: %u \n", pid_ejecutando, dir_fisica_destino, escribir_ahora);
        bytes_escritos += escribir_ahora;
    }
    free(buffer_intermedio);

}
