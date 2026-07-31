#include <utils/hello.h>
#include <memory_sticky.h>


t_memory_stc memory_stk;
t_log* logger;
t_config* config;
char* tamanio_stk;
int identificador;
void* buffer_de_la_memoria;
pthread_mutex_t mutex_memoria = PTHREAD_MUTEX_INITIALIZER;

//falta chequear el como alojar los procesos acá al final
int main(int argc, char* argv[]) {
    saludar("memory_stick");
    config = iniciar_config(argv[1]);
    tamanio_stk = argv[2];
    memory_stk = iniciar_memory_stc();

    char nombre_log[60];
    snprintf(nombre_log, sizeof(nombre_log), "memory_stick_%s.log", memory_stk.puerto_cpu);

    char nombre_proceso[30];
    snprintf(nombre_proceso, sizeof(nombre_proceso), "STICK_%s", memory_stk.puerto_cpu);
    // int socket_cpu = iniciar_servidor(memory_stk.puerto_cpu);
    // int esperar_cpu = esperar_cliente(socket_cpu);
    // int conexion_cpu = realizar_handshake(memory_stk.ip_cpu, memory_stk.puerto_cpu, "MEME_STICKY","CPU");

    // int socket_memoria = iniciar_servidor(memory_stk.puerto_memoria);
    logger = log_create(nombre_log, nombre_proceso, true, LOG_LEVEL_INFO);
    printf("El tamaño es: <%s>\n", tamanio_stk);
    printf("El tamaño con atoi es: <%d>\n", atoi(tamanio_stk));
    buffer_de_la_memoria = malloc(atoi(tamanio_stk));
    
    printf("Puerto escucha <%s>\n", memory_stk.puerto_memoria);

    int conexion_memoria_main = realizar_handshake(memory_stk.ip_memoria, memory_stk.puerto_memoria, "Memory_stick", "Kernel memory");
    int control_de_vivo = realizar_handshake(memory_stk.ip_memoria, memory_stk.puerto_memoria_control, "Memory stick reportandose vivo", "Kernel memory");
    
    log_info(logger, "## Conectado a Kernel Memory \n");
    
    
    int tamanio =atoi(tamanio_stk);
    
    
    t_paquete* p1=crear_paquete_op(OK);
    agregar_entero_a_paquete(p1, tamanio);
    printf("enviando tamanio del stick %d\n",tamanio);
    enviar_paquete(p1,conexion_memoria_main);
    eliminar_paquete(p1);

    identificador = atoi(memory_stk.puerto_cpu);

    printf("enviando puerto de escucha\n");
    enviar_string(conexion_memoria_main,memory_stk.puerto_cpu,OK);
    
    printf("post enviar String\n");

    printf("el identificador es: %d\n", identificador);
    

    int socket_servidor_cpu = iniciar_servidor(memory_stk.puerto_cpu);
   
    pthread_t  atiende_memoria_stk, hilo_servidor_cpu;
   
    pthread_create(&hilo_servidor_cpu, NULL, esperar_conexiones_cpu, (void*)(intptr_t)socket_servidor_cpu);
    pthread_create(&atiende_memoria_stk, NULL, (void*) recibir_instrucciones_de_kernel_memory, (void*)(intptr_t)conexion_memoria_main);
    pthread_join(hilo_servidor_cpu, NULL);
    
    //pthread_detach(&hilo_servidor_cpu);

    
    pthread_join(atiende_memoria_stk,NULL);
    printf("post crear hilo memoria\n");
    //Por que hay un join yluego un detach? 


    // pthread_create(&atiende_cpu_stk, NULL, (void*) recibir_instrucciones_de_cpu, (void*) socket_cpu);
    
    // pthread_detach(atiende_cpu_stk);
    //int basura;
    //recv(control_de_vivo, &basura, sizeof(int), MSG_WAITALL);

    log_destroy(logger);
    config_destroy(config);
    printf("antes de destruir el mutex de memoria\n");
    pthread_mutex_destroy(&mutex_memoria);
    printf("fin del juego\n");
     // Cerrar sockets
    if (socket_servidor_cpu >= 0) close(socket_servidor_cpu);
    if (conexion_memoria_main >= 0) close(conexion_memoria_main);

    // Destruir listas o diccionarios
    if (mi_lista != NULL) list_destroy(mi_lista);
    return 0;
}

void* esperar_conexiones_cpu(void* arg_socket_servidor) {
    int socket_servidor = arg_socket_servidor;
    
    printf("Esperando conexiones de CPU en el puerto <%s>\n", memory_stk.puerto_cpu);
    while (1) {
        printf("En espera de CPU\n");
        int socket_cliente = esperar_cliente(socket_servidor);
        printf("socket cliente: %d\n", socket_cliente);
        if (socket_cliente != -1) {
            log_info(logger, "## CPU %d Conectada \n", socket_cliente);
            pthread_t hilo_cpu;
            pthread_create(&hilo_cpu, NULL, (void*) recibir_instrucciones_de_cpu, (void*)(intptr_t)socket_cliente);
            pthread_detach(&hilo_cpu);
        }
    }
    return NULL;
}

void recibir_instrucciones_de_cpu(int conexion){ //aca estuvo el zorro
    printf("recibir instrucciones de cpu\n");
  
    while (1) {
        t_list* lista;
        
		int codigo_operacion = recibir_operacion(conexion);
        printf("quien quiere keke Operacion %d  de CPU \n",codigo_operacion);
        int posicion;
        int tamanio;
		switch (codigo_operacion) {
            case MENSAJE:
                printf("Caso mensaje \n");
                recibir_mensaje(conexion);
                break;

            case ESCRITURA_DE_DATOS:
                printf("caso escritura_de_datos CPU \n");
                lista = recibir_paquete(conexion);
                printf("el tamaño del paquete recibido es de: %d\n", list_size(lista));
                posicion = *(int*)list_get(lista, 0);
                tamanio = *(int*)list_get(lista, 1);
                void* dato = list_get(lista, 2);

                log_info(logger, "Me llegaron los siguientes valores: Posicion %d y Tamanio %d\n",posicion, tamanio);
                //list_iterate(lista, (void*) iterator);

                escribir_datos(posicion, tamanio, dato);
                printf("el tamaño es: %d \n", atoi(tamanio_stk));
                //list_remove(lista, 2);
                printf("preparando paquete de OK a CPU\n");
                t_paquete* p_ok = crear_paquete_op(OK);
                enviar_paquete(p_ok, conexion);
                eliminar_paquete(p_ok);
                printf("paquete OK a CPU enviado\n");
                list_destroy_and_destroy_elements(lista, free);

                break;

            case LECTURA_DE_DATOS:
                printf("caso lectura_de_datos");
                lista = recibir_paquete(conexion);
                //int pid_lectura_datos = (int)(uintptr_t)list_get(lista,0);
                posicion =*(int*)list_get(lista, 0);
                tamanio = *(int*)list_get(lista, 1);

                log_info(logger, "Me llegaron los siguientes valores: posicion: %d y Tamanio: %d\n", posicion, tamanio);
                //list_iterate(lista, (void*) iterator);

                void* dato_leido = leer_dato(posicion, tamanio);

                t_paquete* el_paquete = crear_paquete_op(RESPUESTA_LECTURA_DATOS);
                agregar_a_paquete(el_paquete, dato_leido, tamanio);
                enviar_paquete(el_paquete, conexion);

                eliminar_paquete(el_paquete);
                free(dato_leido);//toda cosa creada debe ser eliminada :3
                list_destroy_and_destroy_elements(lista, free);
                break;

            case -1:
                printf("caso -1 error bad");
                log_error(logger, "el cliente se desconecto. Terminando servidor\n");
                return ;

            default:
                printf("caso default");
                log_warning(logger,"Operacion desconocida. No quieras meter la pata\n");
                break;

		}
	}
}

void recibir_instrucciones_de_kernel_memory(int conexion){ //aca estuvo el zorro
    printf("recibir instrucciones de kernel memory\n");
    int codigo_operacion =0;
    t_list* lista;
    int n=0;
     int posicion;
    while (1) {
         printf("MUERO 1iteracion : %d \n",n);
         n++;
         t_list* lista;
	    codigo_operacion = recibir_operacion(conexion);
        printf("Muero con la operacion %d  de Memoria Jajaja\n",codigo_operacion);
       
        //printf("Operacion pinchada");
        int tamanio;
		switch (codigo_operacion) {

            case MENSAJE:
                printf("Codigo recibido de KM MENSAJE \n");
                recibir_mensaje(conexion);
                break;

            case ESCRITURA_DE_DATOS:
                lista = recibir_paquete(conexion);
                posicion = *(int*) list_get(lista, 0);
                tamanio = *(int*) list_get(lista, 1);
                void* dato = list_get(lista, 2);

                log_info(logger, "Me llegaron los siguientes valores: %d y %d\n", posicion, tamanio);
                //list_iterate(lista, (void*) iterator);

                escribir_datos(posicion, tamanio, dato);
                printf("tamanio stick?: %d\n", atoi(tamanio_stk));

                //list_remove(lista, 2);
                printf("preparando paquete de OK a KM\n");
                t_paquete* p_ok = crear_paquete_op(OK);
                enviar_paquete(p_ok, conexion);
                eliminar_paquete(p_ok);
                printf("paquete OK a KM enviado\n");

                list_destroy_and_destroy_elements(lista, free);
                
                break;

            case LECTURA_DE_DATOS:
                lista = recibir_paquete(conexion);
                posicion = *(int*) list_get(lista, 0);
                tamanio = *(int*) list_get(lista, 1);

                log_info(logger, "Me llegaron los siguientes valores:\n");
                //list_iterate(lista, (void*) iterator);

                void* dato_leido = leer_dato(posicion, tamanio);

                t_paquete* el_paquete = crear_paquete_op(OK);
                agregar_a_paquete(el_paquete, dato_leido, tamanio);
                enviar_paquete(el_paquete, conexion);

                eliminar_paquete(el_paquete);
                free(dato_leido);//toda cosa creada debe ser eliminada :3
                list_destroy_and_destroy_elements(lista, free);
                break;

            case -1:
                log_error(logger, "el cliente se desconecto. Terminando servidor\n");
                return ;

            default:
                log_warning(logger,"Operacion desconocida. No quieras meter la pata\n");
                break;

		}
	}
}

//el indice (cual memory stick), la posicion inicial donde se guardaria , el dato y el tamaño del dato
void escribir_datos(int posicion, int tamanio_del_dato, void* dato){

    printf("Jajaja Pobre mutex\n");
    pthread_mutex_lock(&mutex_memoria);
     printf("Jajaja in mutex\n");
    log_info(logger,"se escribirá en la siguiente direccion: %d\n",posicion);
    //buffer_de_la_memoria+=posicion;
    
    memcpy((char*)buffer_de_la_memoria + posicion, dato, tamanio_del_dato);
    usleep((useconds_t)atoi(memory_stk.memory_delay) * 1000);
    printf("Sali del SLEEP sticky\n");
    pthread_mutex_unlock(&mutex_memoria);
    log_info(logger,"se escribió con tanto tamnio de dato: %d\n",tamanio_del_dato);
    printf("escrito en memoria sticky\n");
    
    
    log_info(logger,"##Escritura de %d bytes\n", tamanio_del_dato);
    
}

void* leer_dato(int posicion, int tamanio_de_lectura){
    
    void* dato = malloc(tamanio_de_lectura);

    pthread_mutex_lock(&mutex_memoria);
    log_info(logger,"se leerá en la siguiente direccion: %d\n",posicion);
    memcpy(dato, (char*)buffer_de_la_memoria + posicion, tamanio_de_lectura);
    log_info(logger,"se leyó tanto tamanio de lectura: %d\n",tamanio_de_lectura);
    usleep((useconds_t)atoi(memory_stk.memory_delay) * 1000);
    printf("desbloqueando mutex memoria sticky\n");
    pthread_mutex_unlock(&mutex_memoria);

    log_info(logger, "## Lectura de %d bytes\n", tamanio_de_lectura);
    return dato;
}


t_memory_stc iniciar_memory_stc(){
   t_memory_stc mt;
    
    mt.memory_delay = config_get_string_value(config,"MEMORY_DELAY");
    mt.puerto_cpu = config_get_string_value(config,"PUERTO_CPU");
    mt.ip_cpu = config_get_string_value(config,"IP_CPU");
    mt.ip_memoria = config_get_string_value(config, "IP_KERNEL_MEMORY");
    mt.puerto_memoria = config_get_string_value(config, "PUERTO_MEMORIA_DATA");
    mt.puerto_memoria_control = config_get_string_value(config, "PUERTO_MEMORIA_CONTROL");

    return mt;
}

