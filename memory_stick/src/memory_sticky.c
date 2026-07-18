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
    logger = iniciar_logger(MEMORY_STK);
    config = iniciar_config(argv[1]);
    tamanio_stk = argv[2];
    memory_stk = iniciar_memory_stc();

    // int socket_cpu = iniciar_servidor(memory_stk.puerto_cpu);
    // int esperar_cpu = esperar_cliente(socket_cpu);
    // int conexion_cpu = realizar_handshake(memory_stk.ip_cpu, memory_stk.puerto_cpu, "MEME_STICKY","CPU");

    // int socket_memoria = iniciar_servidor(memory_stk.puerto_memoria);

    printf("El tamaño es: <%s>\n", tamanio_stk);
    printf("El tamaño con atoi es: <%d>\n", atoi(tamanio_stk));
    buffer_de_la_memoria = malloc(atoi(tamanio_stk));
    
    printf("Puerto escucha <%s>\n", memory_stk.puerto_memoria);

    int conexion_memoria_main = realizar_handshake(memory_stk.ip_memoria, memory_stk.puerto_memoria, "Memory_stick", "Kernel memory");
    int control_de_vivo = realizar_handshake(memory_stk.ip_memoria, memory_stk.puerto_memoria_control, "Memory stick reportandose vivo", "Kernel memory");
    
    log_info(logger, "## Conectado a Kernel Memory \n");

    t_paquete* keke=crear_paquete_op(OK);
    int kekito=atoi(tamanio_stk);
  
    agregar_entero_a_paquete(keke,kekito);
    int kekito_=atoi(memory_stk.puerto_cpu);
   
    agregar_entero_a_paquete(keke,kekito_);
    enviar_paquete(keke,conexion_memoria_main);
    eliminar_paquete(keke);
    printf("enviando tamanio del stick\n");
   
    printf("enviando puerto escucha de cpu\n");
    //identificador = recibir_entero(conexion_memoria_main);
    int r=recibir_operacion(conexion_memoria_main);
    printf("El OP <%d>\n", r);
    if(r==OK){
        int identificador=recibir_entero(conexion_memoria_main);
        printf("El identificador es: <%d>\n", identificador);

    }
    else{
        printf("El identificador es: <%d> TODO MAL TE VOY A  MNATER\n", identificador);
    }
    
    printf("El identificador es: <%d>\n", identificador);

    int socket_servidor_cpu = iniciar_servidor(memory_stk.puerto_cpu);
   
    pthread_t  atiende_memoria_stk, hilo_servidor_cpu;
   
    pthread_create(&atiende_memoria_stk, NULL, (void*) recibir_instrucciones_de_kernel_memory, (void*)(uintptr_t) conexion_memoria_main);
    pthread_join(&atiende_memoria_stk,NULL);
    printf("post crear hilo memoria\n");
    //Por que hay un join yluego un detach? 
    pthread_create(&hilo_servidor_cpu, NULL, esperar_conexiones_cpu, (void*)(uintptr_t)socket_servidor_cpu);
    pthread_detach(&hilo_servidor_cpu);

    // pthread_create(&atiende_cpu_stk, NULL, (void*) recibir_instrucciones_de_cpu, (void*) socket_cpu);
    
    // pthread_detach(atiende_cpu_stk);
    //int basura;
    //recv(control_de_vivo, &basura, sizeof(int), MSG_WAITALL);

    
    printf("antes de destruir el mutex de memoria");
    pthread_mutex_destroy(&mutex_memoria);
    printf("fin del juego");
    return 0;
}

void* esperar_conexiones_cpu(void* arg_socket_servidor) {
    int socket_servidor = (int)(uintptr_t)arg_socket_servidor;
    
    printf("Esperando conexiones de CPU en el puerto <%s>\n", memory_stk.puerto_cpu);
    while (1) {
        int socket_cliente = esperar_cliente(socket_servidor);
        if (socket_cliente != -1) {
            log_info(logger, "## CPU %d Conectada \n", socket_cliente);
            pthread_t hilo_cpu;
            pthread_create(&hilo_cpu, NULL, (void*) recibir_instrucciones_de_cpu, (void*)(uintptr_t) socket_cliente);
            pthread_join(&hilo_cpu,NULL);
        }
    }
   // return NULL;
}

void recibir_instrucciones_de_cpu(int conexion){ //aca estuvo el zorro
    printf("recibir instrucciones de cpu\n");
    t_list* lista;
    while (1) {
		int codigo_operacion = recibir_operacion(conexion);
        int posicion;
        int tamanio;
		switch (codigo_operacion) {
            case MENSAJE:
                recibir_mensaje(conexion);
                break;

            case ESCRITURA_DE_DATOS:
                lista = recibir_paquete(conexion);
                posicion = *(int*) list_get(lista, 0);
                tamanio = *(int*) list_get(lista, 1);
                void* dato = list_get(lista, 2);

                log_info(logger, "Me llegaron los siguientes valores:\n");
                list_iterate(lista, (void*) iterator);

                escribir_datos(posicion, tamanio, dato);
                printf(tamanio_stk);
                list_remove(lista, 2);
                list_destroy_and_destroy_elements(lista, free);
                free(dato);
                break;

            case LECTURA_DE_DATOS:
                lista = recibir_paquete(conexion);
                posicion = *(int*) list_get(lista, 0);
                tamanio = *(int*) list_get(lista, 1);

                log_info(logger, "Me llegaron los siguientes valores:\n");
                list_iterate(lista, (void*) iterator);

                void* dato_leido = leer_dato(posicion, tamanio);

                t_paquete* el_paquete = crear_paquete_op(RESPUESTA_LECTURA_DATOS);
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

void recibir_instrucciones_de_kernel_memory(int conexion){ //aca estuvo el zorro
    printf("recibir instrucciones de kernel memory\n");
    int codigo_operacion =0;
    t_list* lista;
    int n=0;
    while (1) {
         printf("MUERO 1iteracion : %d \n",n);
         n++;
	    codigo_operacion = recibir_operacion(conexion);
        int posicion;
        int tamanio;
		switch (codigo_operacion) {
            case OK:
                break;

            case MENSAJE:
                recibir_mensaje(conexion);
                break;

            case ESCRITURA_DE_DATOS:
                lista = recibir_paquete(conexion);
                posicion = *(int*) list_get(lista, 0);
                tamanio = *(int*) list_get(lista, 1);
                void* dato = list_get(lista, 2);

                log_info(logger, "Me llegaron los siguientes valores:\n");
                list_iterate(lista, (void*) iterator);

                escribir_datos(posicion, tamanio, dato);
                printf(tamanio_stk);

                list_remove(lista, 2);

                list_destroy_and_destroy_elements(lista, free);
                free(dato);
                break;

            case LECTURA_DE_DATOS:
                lista = recibir_paquete(conexion);
                posicion = *(int*) list_get(lista, 0);
                tamanio = *(int*) list_get(lista, 1);

                log_info(logger, "Me llegaron los siguientes valores:\n");
                list_iterate(lista, (void*) iterator);

                void* dato_leido = leer_dato(posicion, tamanio);

                t_paquete* el_paquete = crear_paquete_op(RESPUESTA_LECTURA_DATOS);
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

    pthread_mutex_lock(&mutex_memoria);
    memcpy(buffer_de_la_memoria + posicion, dato, tamanio_del_dato);
    usleep(atoi(memory_stk.memory_delay));
    pthread_mutex_unlock(&mutex_memoria);
    
    log_info(logger,"##Escritura de %d bytes\n", tamanio_del_dato);
    
}

void* leer_dato(int posicion, int tamanio_de_lectura){
    
    void* dato = malloc(tamanio_de_lectura);

    pthread_mutex_lock(&mutex_memoria);
    memcpy(dato, buffer_de_la_memoria + posicion, tamanio_de_lectura);
    usleep(atoi(memory_stk.memory_delay));
    pthread_mutex_unlock(&mutex_memoria);

    log_info(logger, "## Lectura de %d bytes\n", tamanio_de_lectura);
    return dato;
}
//TO DO: chequear
/* // 1. Declarar globalmente arriba de todo:
void* espacio_de_almacenamiento;

// 2. En el main, después de leer tamanio_stk:
espacio_de_almacenamiento = malloc(atoi(tamanio_stk));

// 3. En tus funciones, sumarle la posición al espacio real:
void escribir_datos(int posicion, int tamanio_del_dato, void* dato){
    memcpy(espacio_de_almacenamiento + posicion, dato, tamanio_del_dato);
    log_info(logger,"##Escritura de <%d> bytes", tamanio_del_dato);
}

void* leer_dato(int posicion, int tamanio_de_lectura){
    void* dato = malloc(tamanio_de_lectura);
    memcpy(dato, espacio_de_almacenamiento + posicion, tamanio_de_lectura);
    log_info(logger, "## Lectura de <%d> bytes", tamanio_de_lectura);
    return dato;
} */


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

