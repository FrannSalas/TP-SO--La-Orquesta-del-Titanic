#include <utils/hello.h>
#include <kernel_memory.h>

//para el checkpoint de memoria
//devolver lista de instruccion
//cpu en base a un pid, la instruccion que tiene (tener en cuenta el PC y la funcion que abra el archivo y haga todo eso(? )
//tiene que estar desarrollada el "devolver lista de instrucciones"
//debe enviar a cpu set bx cx
//tengo que poder enviar la direccion de memoria cuando reciba lo de stdin y stdout
//devolver un valor..... investiguen dijo la pizza


t_config* config;
t_log* logger;
t_list* sticks;
t_kernel_memory kernel_memory;
int memoria_Total = 0;
t_list* estructura_de_tamanios; 

int main(int argc, char* argv[]) {
    saludar("kernel_memory");
    logger=iniciar_logger(KERNEL_MEMORY);
    config=iniciar_config(argv[1]);

    kernel_memory = iniciar_kernel_memory();

    sticks = list_create();


    // int conexion_swap=realizar_handshake(kernel_memory.ip_swap,kernel_memory.puerto_swap,"Kernel_MEMORIA","SWAP");

    // int conexion_cpu = realizar_handshake(kernel_memory.ip_cpu,kernel_memory.puerto_cpu,"Kernel_MEMORIA","CPU");

    // int conexion_memory_sticky = realizar_handshake(kernel_memory.ip_memory_stick,kernel_memory.puerto_swap,"KERNEL_MEMORY","MEMORY_STICK");

    // int conexion_scheduler = realizar_handshake(kernel_memory.ip_scheduler, kernel_memory.puerto_scheduler, "Kernel_MEMORIA", "KERNEL_SCHEDULER");

    pthread_t atiende_cpu, atiende_memory_stk, atiende_scheduler;

    // pthread_create(&atiende_cpu, NULL, (void*) recibir_instrucciones_del_cpu, (void*) conexion_cpu);

    pthread_create(&atiende_memory_stk, NULL, (void*) manejo_de_stick, NULL);
    int  socket_servidor_mem = iniciar_servidor(string_itoa(5000));
    int cliente_swap = esperar_cliente(socket_servidor_mem);

    // pthread_create(&atiende_scheduler, NULL, (void*) recibir_instrucciones_del_planificador, (void*) conexion_scheduler);

    // pthread_detach(atiende_cpu);
    // pthread_detach(atiende_memory_stk);
    // pthread_detach(atiende_scheduler);

    return 0;
}
//Plantear posible tabla/lista auxiliar para poner ahi los procesos que vuelvan del swap en caso de que no haya espacio en los memory sticks

/*-----------------Funciones-------------------*/
//hay que chequear como hacer que detecte que se desconectó cualquier memory stick
void manejo_de_stick(){

    int socket_servidor_mem = iniciar_servidor(kernel_memory.puerto_memoria_sticky);

    while(1){
        int cliente_stk = esperar_cliente(socket_servidor_mem);
        printf("Puerto escucha <%s>", kernel_memory.puerto_memoria_sticky);

        int tamanio_memory_stick;
        tamanio_memory_stick = recibir_tamanio_stk(cliente_stk);
        printf("El tamanio del memory stick es: <%d>",tamanio_memory_stick);
        memoria_Total += tamanio_memory_stick;

        stk_estructura sticky;
        sticky.socket = cliente_stk;
        sticky.tama_stk = tamanio_memory_stick;
        list_add(sticks, &sticky);

        // estructura_de_tamanios a agregar los tamaños disponibles y mantener ese espacio de los que ya existen

        log_info(logger, "El stick <%d> está conectado y tiene tamaño <%d>\n", cliente_stk, tamanio_memory_stick);
    }
}


// esto ya ta solo recibir segmento, falta chequear (todo funciona en nuestra imaginación)
//checkpoints internos
//inicializar la estructura de la lista de los espacios libres
//liberar los espacios
//manejar los sticks
void* recibir_segmento(int pidDelProceso, int idDelSegmento, int tamanioDelNuevoSegmento, void* bytes_a_escribir){
    estructura_tamanios* espacio_disponible = buscar_espacio(tamanioDelNuevoSegmento);  
    //tomar desde el inicio del espacio hasta el limite del segmento, modificando estructura_de_tamanios
    //escribir en ese espacio 
    //if(espacio_disponible->tamanio_espacio_disp == tamanioDelNuevoSegmento){
    //    t_list_iterator* iterador = list_iterator_create(estructura_de_tamanios);
    //    estructura_tamanios* tamanio_limite = list_iterador_next(iterador);
    //    int i = 0;
    //    while(list_iterator_has_next(iterador)){
    //        
    //    }
    //    list_remove_and_destroy_element(estructura_de_tamanios,)
    //} terminar esto, es para borrar el caso de que el tamaño y el espacio disponible sea el mismo, dando que al restar, de el tamaño disponible = 0, y esto en la teoría nunca decrese y está mal

    t_list_iterator* iterador = list_iterador_create(sticks);
    stk_estructura* el_estick = list_iterator_next(iterador); 
    int suma_sticks = 0;
    while(list_iterator_has_next(iterador)){
        suma_sticks += el_estick->tama_stk;
        if(suma_sticks > espacio_disponible-> direccion_memoria_disp){

            if(suma_sticks >= espacio_disponible->direccion_memoria_disp + tamanioDelNuevoSegmento){
                toca_escribir(espacio_disponible->direccion_memoria_disp - (suma_sticks - espacio_disponible-> tamanio_espacio_disp), tamanioDelNuevoSegmento, el_estick->socket, bytes_a_escribir);
                log_info(logger, "enviando data desde primera mano :)");
            }
            else{
                int bytes_enviados = 0;
                while (bytes_enviados < tamanioDelNuevoSegmento)
                {                                //tamaño del espacio de LA memoria stick 
                    int tamanio_a_enviar =  fmin(suma_sticks - (espacio_disponible->direccion_memoria_disp + bytes_enviados), tamanioDelNuevoSegmento - bytes_enviados);
                    toca_escribir(espacio_disponible->direccion_memoria_disp + bytes_enviados - (suma_sticks - espacio_disponible-> tamanio_espacio_disp), tamanio_a_enviar, el_estick->socket, bytes_a_escribir + bytes_enviados);
                    log_info(logger, "enviando data desde el deep loop :D");
                    bytes_enviados += tamanio_a_enviar;
                    if(memoria_Total == espacio_disponible->direccion_memoria_disp + bytes_enviados){
                        el_estick = list_iterator_next(iterador);
                        suma_sticks += el_estick->tama_stk;
                        log_info(logger, "se agregó stick :3");
                    }
                }
                
            }
        }
        el_estick = list_iterator_next(iterador);
    }

    list_iterator_destroy(iterador);
   
    espacio_disponible->direccion_memoria_disp += tamanioDelNuevoSegmento;
    espacio_disponible->tamanio_espacio_disp -= tamanioDelNuevoSegmento; 
    
}

void toca_escribir(int direccion, int tamanio_segmento, int conexion, void* faltan_los_bytes){
    t_paquete* un_nombre = crear_paquete();
    agregar_entero_a_paquete(un_nombre, direccion);
    agregar_entero_a_paquete(un_nombre, tamanio_segmento);
    agregar_a_paquete(un_nombre, faltan_los_bytes, tamanio_segmento);
    enviar_paquete(un_nombre, conexion);
    log_info(logger, "paquete de segmento a memory stick :b");
    eliminar_paquete(un_nombre);
}

estructura_tamanios* buscar_espacio(int tamanio){
    if(strcmp(kernel_memory.estrategia_alocacion, "BEST") == 0){
        
        return buscar_menor_espacio(tamanio, estructura_de_tamanios);
    }
    else{
        return buscar_mayor_espacio(tamanio, estructura_de_tamanios);
    }
}

estructura_tamanios* buscar_menor_espacio(int tamanio, t_list* lista_tamanios){
    t_list_iterator* iterador = list_iterator_create(lista_tamanios);
    estructura_tamanios* menor_tamanio = list_iterator_next(iterador);//adquiere el proximo elemento de la lista
    while(list_iterator_has_next(iterador)){ // entra al while tomando el siguiente elemento del ya tomado en la linea 99
        estructura_tamanios* el_tamanio = list_iterator_next(iterador);
        if(el_tamanio->tamanio_espacio_disp < menor_tamanio->tamanio_espacio_disp && el_tamanio->tamanio_espacio_disp >= tamanio){ // el_tamanio menor que el tamaño minimo y mayor igual al tamaño (más que el minimo y suficiente para alojar el segmento)
            menor_tamanio = el_tamanio;            
        } 
    }
    list_iterator_destroy(iterador);
    return menor_tamanio;
} 

estructura_tamanios* buscar_mayor_espacio(int tamanio, t_list* lista_tamanios){
    t_list_iterator* iterador = list_iterator_create(lista_tamanios);
    estructura_tamanios* mayor_tamanio = list_iterator_next(iterador);//adquiere el proximo elemento de la lista
    while(list_iterator_has_next(iterador)){ // entra al while tomando el siguiente elemento del ya tomado en la linea 111
        estructura_tamanios* el_tamanio = list_iterator_next(iterador);
        if(el_tamanio->tamanio_espacio_disp > mayor_tamanio->tamanio_espacio_disp && el_tamanio->tamanio_espacio_disp >= tamanio){ // el_tamanio menor que el tamaño minimo y mayor igual al tamaño (más que el minimo y suficiente para alojar el segmento)
            mayor_tamanio = el_tamanio;            
        } 
    }
    list_iterator_destroy(iterador);
    return mayor_tamanio;
}

int recibir_instrucciones_del_cpu(int conexion_cpu){ //
//Esto tiene que recibir instrucciones o lo que llegue del cpu
// que corno va aca? un struct de algo? o que corno iria?
//De cpu recibo el codigo de Operacion y contenido ()
//paquete del socket (pid, contexto de ejecucion)  
//nos llega el paquete, tenemos el pid, buscar en el pcb 


    while (1) {
            int codigo_operacion = recibir_operacion(conexion_cpu);
            
            switch (codigo_operacion) {
            case MENSAJE:
                recibir_mensaje(conexion_cpu); //aca solo muestra el mensaje que recibe
                break;

            // case CONTEXTO_EJECUCION:
            //     int pid = recibir_entero(conexion_cpu);
            //     t_list* lista;
                
            //     log_info(logger, "Me llegaron los siguientes valores:\n");
            //     list_iterate(lista, (void*) iterator);

            //     free(lista);
            //     break;

            case -1:
                log_error(logger, "el cliente se desconecto. Terminando servidor");
                return EXIT_FAILURE;

            default:
                log_warning(logger,"Operacion desconocida. No quieras meter la pata");
                break;
            }
        }

}

//Cada memory stick se va apilando 
//


int recibir_instrucciones_de_la_stick(int conexion_memory_sticky){ //
    t_list* lista;
    while (1) {
		int codigo_operacion = recibir_operacion(conexion_memory_sticky);
		switch (codigo_operacion) {
		case MENSAJE:
			recibir_mensaje(conexion_memory_sticky);
			break;

		case PAQUETE:
			lista = recibir_paquete(conexion_memory_sticky);
			log_info(logger, "Me llegaron los siguientes valores:\n");
			list_iterate(lista, (void*) iterator);
			break;

        // case CONECTAR_STICK:
            //recibir tamaño del stick, y sumar a la memoria total
            //meter el hilo? para estar pendiente de si se conecta (crear un hilo interno para chequear? aca dentro?)
            //meter un while de tipo handshake todo el tiempo de ejecucion ? 

		case -1:
			log_error(logger, "el cliente se desconecto. Terminando servidor");
			return EXIT_FAILURE;

		default:
			log_warning(logger,"Operacion desconocida. No quieras meter la pata");
			break;
		}
	}
}

//Kernel nos indica cuando un proceso va a ir a swap


int recibir_instrucciones_del_planificador(int conexion_scheduler){ // aca recibo instrucciones

//aca recibo syscall de que se genera un proceso
// basicamente empiezo con la tabla
// list_find
    t_list* lista;
    while (1) {
		int codigo_operacion = recibir_operacion(conexion_scheduler);
		switch (codigo_operacion) {
		case MENSAJE:
			recibir_mensaje(conexion_scheduler);
			break;
		case CREACION_DE_PROCESO:
        //modificar el recibir, agregar el recibir entero contexto archivo
			lista = recibir_entero_contexto(conexion_scheduler); //me llega un char (seria el archivo), PID, y el contexto (inicializamos en cero)
            //tengo espacio?
            //si tengo espacio en las memory sticks, entonces lo guardo
            //si no, mando un paquete diciendo que no hay memoria a Kernel
			log_info(logger, "Me llegaron los siguientes valores:\n");
			list_iterate(lista, (void*) iterator);
			break;
		case -1:
			log_error(logger, "el cliente se desconecto. Terminando servidor");
			return EXIT_FAILURE;
		default:
			log_warning(logger,"Operacion desconocida. No quieras meter la pata");
			break;
		}
	}
}




// ------------------------------ahezthethik---------------

t_kernel_memory  iniciar_kernel_memory(){
    t_kernel_memory k;

    k.segmento_max=config_get_string_value(config,"SEGMENT_MAX_SIZE");
    k.estrategia_alocacion=config_get_string_value(config,"ALLOCATION_STRATEGY");
    k.ip_memory_stick=config_get_string_value(config,"IP_MEMORY_STICK");
    k.ip_swap=config_get_string_value(config,"IP_MEMORY_SWAP");
    k.puerto_escucha=config_get_string_value(config,"PUERTO_ESCUCHA");
    //Ints
    k.puerto_swap=config_get_string_value(config,"PUERTO_SWAP");
    k.puerto_memoria_sticky=config_get_string_value(config,"PUERTO_ESCUCHA_MEMORY_STICKY");
    k.script_base=config_get_string_value(config,"SCRIPTS_BASEPATH");
    k.compactacion_delay=config_get_string_value(config,"COMPACTION_DELAY");
    k.intruccion_delay=atoi(config_get_string_value(config,"INSTRUCTION_DELAY"));
    k.puerto_cpu=config_get_string_value(config,"PUERTO_CPU");
    k.ip_cpu=config_get_string_value(config,"IP_CPU");

    return k;
 }


 