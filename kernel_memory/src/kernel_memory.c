#include <utils/utils.h>
#include <kernel_memory.h>

t_config* config;
t_log* logger;
t_list* sticks;
t_kernel_memory kernel_memory;
int memoria_Total = 0;
t_list* estructura_de_tamanios; 
t_list* lista_de_procesos;
t_list* conexiones_cpu; //To do: hacer las conexiones con cpus (HECHO)
pthread_mutex_t mutex_conexiones_cpu = PTHREAD_MUTEX_INITIALIZER;
int tamanio_bloque;//están inicializados porque sino, rompe por C
int tamanio_del_file;
int cantidad_de_bloques;
estructura_bloques* array_de_bloques;
int swapito;
int conexion_KS;
int cliente_KS;

//t_list** lista_instrucciones_pid ;

int main(int argc, char* argv[]) {
    saludar("kernel_memory");
    logger=iniciar_logger(KERNEL_MEMORY);
    config=iniciar_config(argv[1]);

    kernel_memory = iniciar_kernel_memory();

    //lista_instrucciones_pid =NULL;

    sticks = list_create();

    estructura_de_tamanios = list_create();
    lista_de_procesos = list_create();
    conexiones_cpu=list_create();

    pthread_mutex_init(&mutex_estructuras_memoria, NULL);
    pthread_mutex_init(&mutex_conexion_swapito, NULL);


    pthread_t atiende_cpu, atiende_memory_stk, atiende_scheduler, atiende_swap;



    pthread_create(&atiende_memory_stk, NULL, (void*) manejo_de_stick, NULL);

    pthread_create(&atiende_swap, NULL, (void*) recibir_swap, NULL);
    
    pthread_create(&atiende_scheduler, NULL, (void*) recibir_KS, NULL);

    pthread_create(&atiende_cpu, NULL, (void*) manejo_de_cpu, NULL);

    pthread_join(atiende_memory_stk, NULL);
    pthread_join(atiende_swap, NULL);
    pthread_join(atiende_scheduler, NULL);
    pthread_join(atiende_cpu, NULL);

    pthread_mutex_destroy(&mutex_estructuras_memoria);
    pthread_mutex_destroy(&mutex_conexiones_cpu);
    pthread_mutex_destroy(&mutex_conexion_swapito);
    log_destroy(logger);
    config_destroy(config);
     if (sticks) {
        while (!list_is_empty(sticks)) {
            stk_estructura* s = list_remove(sticks, 0);
            if (s) {
                close(s->socket);
                close(s->socket_vivo);
                free(s);
            }
        }
        list_destroy(sticks);
    }
    if (lista_de_procesos) {
        while (!list_is_empty(lista_de_procesos)) {
            estructura_del_proceso* p = list_remove(lista_de_procesos, 0);
            // liberar segmentos, instrucciones, etc. (puedes usar la función borrar_proceso)
            borrar_proceso(p);
        }
        list_destroy(lista_de_procesos);
    }

    // 4. Liberar estructura_de_tamanios
    if (estructura_de_tamanios) {
        list_destroy_and_destroy_elements(estructura_de_tamanios, free);
    }

    // 5. Liberar conexiones_cpu
    if (conexiones_cpu) {
        while (!list_is_empty(conexiones_cpu)) {
            t_cpu_km* c = list_remove(conexiones_cpu, 0);
            if (c) {
                close(c->conexion_cpu);
                free(c);
            }
        }
        list_destroy(conexiones_cpu);
    }

    // 6. Liberar array_de_bloques
    if (array_de_bloques) free(array_de_bloques);
    close(cliente_KS);
    return 0;
}

void manejo_de_stick(){

    int socket_servidor_mem = iniciar_servidor(kernel_memory.puerto_memoria_sticky);
    int socket_de_control = iniciar_servidor(kernel_memory.puerto_memoria_sticky_control);

    while(1){
        int socket_datos = esperar_cliente(socket_servidor_mem);
        printf("\n Puerto escucha <%s>\n", kernel_memory.puerto_memoria_sticky);
        int cliente_vivo = esperar_cliente(socket_de_control);
        printf("conexion de control hecha");
        int r = recibir_operacion(socket_datos);
        printf("operacion recibida: %d\n", r);  
        //t_list* data_de_stick = recibir_paquete(socket_datos);
        int tamanio_memory_stick = 0;
         tamanio_memory_stick= recibir_entero(socket_datos);
        
       
        // recv(socket_datos, &tamanio_memory_stick, sizeof(int), MSG_WAITALL);
        //tamanio_memory_stick = recibir_tamanio_stk(socket_datos);
        printf("\n ## Memory Stick de <%d> bytes Conectada\n",tamanio_memory_stick);
        //int puerto_escucha_cpu = recibir_tamanio_stk(socket_datos);
        //int puerto_escucha_cpu = 0;
        //printf("antes de recibir puerto escucha de CPU %d \n", puerto_escucha_cpu);
       // recv(socket_datos, &puerto_escucha_cpu, sizeof(int), MSG_WAITALL);
        int r2=recibir_operacion(socket_datos);
        
        printf("operacion recibida parte 2: %d\n", r2);  
        char* el_puerto_en_string = recibir_string(socket_datos);
        int puerto_escucha_cpu = atoi(el_puerto_en_string);
        //puerto_escucha_cpu = recibir_entero(socket_datos);
        printf("puerto eschucha de CPU: %d\n", puerto_escucha_cpu);
        free(el_puerto_en_string);
        //TO DO LISTDESTYo
        printf("antes del sleep\n");

        pthread_mutex_lock(&mutex_conexiones_cpu);
        printf("entrando al cpu mutex\n");
        if(list_size(conexiones_cpu) != 0){
            
            t_list_iterator* iterador_de_cpus = list_iterator_create(conexiones_cpu);
            
            while(list_iterator_has_next(iterador_de_cpus)){
                t_cpu_km* la_cpu = list_iterator_next(iterador_de_cpus);
                t_paquete* informar_nuevo_stick = crear_paquete_op(NUEVO_STICK);
                agregar_entero_a_paquete(informar_nuevo_stick, puerto_escucha_cpu);
                pthread_mutex_lock(&(la_cpu->mutex_envio));
                enviar_paquete(informar_nuevo_stick, la_cpu->conexion_cpu);
                pthread_mutex_unlock(&(la_cpu->mutex_envio));
                eliminar_paquete(informar_nuevo_stick);
                
            }
            list_iterator_destroy(iterador_de_cpus);
            
        }
        pthread_mutex_unlock(&mutex_conexiones_cpu);
        //informamos tambien al KS que hay un nuevo stick
        printf("ANTES DE informamos al KS que hay un nuevo stick\n");
        t_paquete* paquete_para_KS = crear_paquete_op(MEMORIA_DISPONIBLE);
        enviar_paquete(paquete_para_KS, cliente_KS);
        eliminar_paquete(paquete_para_KS);
        printf("informamos al KS que hay un nuevo stick\n");


        pthread_mutex_lock(&mutex_estructuras_memoria);
        memoria_Total += tamanio_memory_stick;
        printf("tamanio total antes de agregar el stick: %d\n", memoria_Total);
        stk_estructura* sticky = malloc(sizeof(stk_estructura));
        sticky->id = puerto_escucha_cpu;
        sticky->socket_vivo = cliente_vivo;
        sticky->socket = socket_datos;
        sticky->tama_stk = tamanio_memory_stick;
        list_add(sticks, sticky);

        printf("en la parte donde se agrega el tamanio del stick a espacios libre\n");
        
        agregar_espacio_libre(tamanio_memory_stick);

        pthread_mutex_unlock(&mutex_estructuras_memoria);

        //enviar_string(socket_datos,el_puerto_en_string,OK);
        
       

        log_info(logger, "El stick <%d> está conectado y tiene tamaño <%d>\n", sticky->id, tamanio_memory_stick);
        
        
        pthread_t hilo_vigilante;
        pthread_create(&hilo_vigilante, NULL, monitorear_stick_conectado, (void*) sticky);
        pthread_detach(hilo_vigilante);



        log_info(logger, "El stick <%d> está conectado y tiene tamaño <%d>\n", sticky->id, tamanio_memory_stick);
        


    }
}

void recibir_swap(){
    swapito = realizar_handshake_persistente(kernel_memory.ip_swap,kernel_memory.puerto_swap,"KERNEL MEMORY","SWAP");

    int r = recibir_operacion(swapito);
    //t_list* paquete_de_swap = recibir_paquete(swapito);
    t_list* paquete_de_swap = recibir_2enteros(swapito);

    if (paquete_de_swap == NULL) {
        log_error(logger, "Error: recibir_paquete devolvió NULL.");
        return;
    }

    if (list_size(paquete_de_swap) < 2) {
        log_error(logger, "Error: Paquete de SWAP recibido está incompleto (Tamaño: %d)", list_size(paquete_de_swap));
        list_destroy_and_destroy_elements(paquete_de_swap, free); // Limpia antes de salir
        return;
    }
    printf("paquete de swap recibido\n");
    tamanio_bloque = (int*) list_get(paquete_de_swap, 0);
    tamanio_del_file = (int*) list_get(paquete_de_swap, 1);
    printf("antes del calculo de la cantidad de bloques\n");
    cantidad_de_bloques = tamanio_del_file / tamanio_bloque;
    pthread_mutex_lock(&mutex_estructuras_memoria);
    printf("antes del malloc del swap %d\n", cantidad_de_bloques);
    array_de_bloques = malloc(cantidad_de_bloques * sizeof(estructura_bloques));
    pthread_mutex_unlock(&mutex_estructuras_memoria);
    inicializar_array_de_bloques();
    printf("antes de destruir paquete swap\n");
    list_destroy(paquete_de_swap);
    printf("soy el destructor de paquetito swapy\n");
}

void recibir_KS(){
    conexion_KS = iniciar_servidor(kernel_memory.puerto_scheduler);
    cliente_KS = esperar_cliente(conexion_KS);
    log_info(logger, "## Kernel Scheduler Conectado - FD del socket: %d \n", cliente_KS);

    while(1){
        int codigo_operacion = recibir_operacion(cliente_KS);
        log_info(logger, "Recibiendo solicitud de Kernel Scheduler - Código de instrucción: %d \n", codigo_operacion);
        if (codigo_operacion < 0) {
            log_error(logger, "Kernel Scheduler se desconectó. Cerrando hilo.");
            break; 
        }
        switch(codigo_operacion){
            case CREACION_DE_SEGMENTO:
                log_info(logger, "Recibiendo solicitud de creación de segmento desde el scheduler\n");
                t_list* elementos_paquete = recibir_3enteros(cliente_KS);
                printf("elementos del paquete recibidos\n");
                int pidDelProceso = (int)(uintptr_t) list_get(elementos_paquete, 0);
                int idDelSegmento = (int)(uintptr_t) list_get(elementos_paquete, 1);
                int tamanioDelNuevoSegmento = (int)(uintptr_t) list_get(elementos_paquete, 2);
                //printf("pid del proceso %d, id del segmento %d, tamaño del nuevo segmento %d\n", pidDelProceso, idDelSegmento, tamanioDelNuevoSegmento);
                log_info(logger, "pid del proceso %d, id del segmento %d, tamaño del nuevo segmento %d\n", pidDelProceso, idDelSegmento, tamanioDelNuevoSegmento);
                estructura_tamanios* espacio_disponible = buscar_espacio(tamanioDelNuevoSegmento);
                if(espacio_disponible == NULL){
                    printf("no encontramos el espacio disponible\n");
                    int memoria_libre_total = calcular_memoria_libre_total();
                    printf("memoria libre total: %d \n", memoria_libre_total);
                    if(memoria_libre_total >= tamanioDelNuevoSegmento){
                        printf("envie a KS COMPACTAR\n");
                        t_paquete* paquete = crear_paquete_op(COMPACTAR);
                        enviar_paquete(paquete, cliente_KS);
                        eliminar_paquete(paquete);
                        
                    } else {
                        printf("no hay espacio suficiente para crear el proceso, que hacemo?\n");
                        t_paquete* paquete = crear_paquete_op(MEMORIA_INSUFICIENTE);//acá es enviarle cualquier cosa, solo para que lo mande al chancho
                        enviar_paquete(paquete, cliente_KS);
                        eliminar_paquete(paquete);
                
                    }
                    destruir_lista_solo_enteros(elementos_paquete);
                    break;

                }
                log_info(logger, "ALOCACIÓN (%s): Seg %d | Req: %dB | Hueco elegido -> Dir: %d (Capacidad: %dB | Sobrante: %dB)\n",
                         kernel_memory.estrategia_alocacion,
                         idDelSegmento,
                         tamanioDelNuevoSegmento,
                         espacio_disponible->direccion_memoria_disp,
                         espacio_disponible->tamanio_espacio_disp,
                         espacio_disponible->tamanio_espacio_disp - tamanioDelNuevoSegmento);
                void* bytes_a_escribir = malloc(tamanioDelNuevoSegmento);
                printf("bytes a escribir \n");
                memset(bytes_a_escribir, 0, tamanioDelNuevoSegmento);

                printf("Antes de crear el segmento\n");
                crear_segmento(pidDelProceso, idDelSegmento, tamanioDelNuevoSegmento, bytes_a_escribir, espacio_disponible);
                free(bytes_a_escribir);
                t_paquete* p=crear_paquete_op(OK);
                enviar_paquete(p,cliente_KS);
                eliminar_paquete(p);
                printf("paquete enviado  A KS y eliminado\n");
                printf("limpiando elementos del paquete original\n");
                destruir_lista_solo_enteros(elementos_paquete);
                printf("fin de creacion de segmento\n");
                break;
            case FINALIZACION_DE_PROCESO:
                printf("## Recibiendo solicitud de finalización de proceso desde el scheduler\n");
                int pid_a_liberar=recibir_entero(cliente_KS);
                printf("pid a liberar %d\n",pid_a_liberar);
                //deberia buscara l proceso y liberar todos los segmenteos asociados
                finalizacion_de_proceso(pid_a_liberar);
                printf("proceso finalizado\n");
                //logear_finalizacion de proceso
              
                printf("paquete de respuesta enviado\n");
                break;
            case OK_DESALOJO:
                printf("nos mandaron a compactar muchachos\n");
                compactacion();
                usleep((atoi(kernel_memory.compactacion_delay))*1000);

                t_paquete* b=crear_paquete_op(FIN_COMPACTACION);
                enviar_paquete(b,cliente_KS);
                eliminar_paquete(b);

                    break;
            case CREACION_DE_PROCESO:
                t_list* pid_archivo= recibir_string_entero(cliente_KS);
                char* nombre_archivo= list_get(pid_archivo,0);
                printf("nombre del archivo a crear %s\n", nombre_archivo);
                int pid = (int)(uintptr_t)list_get(pid_archivo,1);
                log_info(logger,"## Proceso <Creado> -  PID: %d \n",pid);
                
                crear_proceso(pid); //La instruccion que puede ser es el INITPROC pq ese test crea 3 procesos
                printf("antes de cargar instrucciones\n");
                //pthread_mutex_lock(&mutex_estructuras_memoria);
                //printf("dentro del mutex\n");
                estructura_del_proceso* proceso_nuevo = buscar_proceso(pid);
                //int cantidad_procesos = list_size(lista_de_procesos);
                //lista_instrucciones_pid =realloc(lista_instrucciones_pid ,sizeof(t_list*)* cantidad_procesos);
                //printf("post realloc\n");
                //int indice_nuevo = cantidad_procesos - 1;
                //lista_instrucciones_pid [indice_nuevo] = list_create();
                //log_info(logger," %s",nombre_archivo); //make 
                //cargar_instrucciones_desde_archi(nombre_archivo,lista_instrucciones_pid [indice_nuevo]);
                if(proceso_nuevo != NULL){
                    cargar_instrucciones_desde_archi(nombre_archivo, proceso_nuevo);
                    printf("carga instrucciones desde archivo\n");
                }else{
                    log_info(logger, "SE ROMPIO EN LA CREACION DE PROCESOS MUCACHOS´\n");
                }
                
                
                //pthread_mutex_unlock(&mutex_estructuras_memoria);
                printf("post mutex\n");
                t_paquete* paquete_res=crear_paquete_op(OK);
                printf("creando paquete de respuesta\n");
                enviar_paquete(paquete_res,cliente_KS);
                printf("enviando paquete de respuesta\n");
                eliminar_paquete(paquete_res);
                printf("eliminando paquete de respuesta\n");
                
                destruir_lista_string_enteros(pid_archivo);
                printf("despues de destruir la lista de pid y archivo\n");
                printf("fin\n");
                break;
            case LECTURA_DE_DATOS:
                    t_list*  pid_dr_fis_tam_leer = recibir_3enteros(cliente_KS);
                    int pid_lectura_datos=(int)(uintptr_t)list_get(pid_dr_fis_tam_leer,0); //no lo usa para que lo tiene?
                    int drFis=(int)(uintptr_t)list_get(pid_dr_fis_tam_leer,1);
                    int tamanio=(int)(uintptr_t)list_get(pid_dr_fis_tam_leer,2);
                    
                    
                    void* buf = leer_datos(drFis,tamanio);

                    log_info(logger, "##PID: %d - Lectura - Dir. Física: %d - Tamaño: %d \n,", pid_lectura_datos, drFis, tamanio);
                    
                    t_paquete* p_lectura=crear_paquete_op(OK);
                    agregar_void_a_paquete(p_lectura,buf,tamanio);
                    enviar_paquete(p_lectura,cliente_KS);
                    eliminar_paquete(p_lectura);
                    free(buf);
                    destruir_lista_solo_enteros(pid_dr_fis_tam_leer);
                    log_info(logger, "post borrar el paquete jeje \n,");
                    break;
            case ESCRITURA_DE_DATOS:
                    t_list* elementos_a_escribir = recibir_string_3enteros(cliente_KS);
                    printf("LIST SIZE DE ELEMENTO pid %d \n",list_size(elementos_a_escribir));
                    int pid_escritura_datos =list_get(elementos_a_escribir,1);
                    printf("pid %d \n",pid_escritura_datos);
                    int dir_fisic = list_get(elementos_a_escribir,2);
                    printf("DIR FISI %d \n",dir_fisic);
                    int tam =  list_get(elementos_a_escribir, 3);
                    printf("TAM %d \n",tam);
                    void* contenido = list_get(elementos_a_escribir, 0);
                    printf("Solicitu escritura pid %d, la dir fisica que me mandaron es %d \n",pid_escritura_datos,dir_fisic);
                    escritura_datos(dir_fisic, tam, contenido);


                    log_info(logger, "##PID: %d - Escritura - Dir. Física: %d - Tamaño: %d \n,", pid_escritura_datos, dir_fisic, tam);

                    t_paquete* p_okito=crear_paquete_op(OK);
                    enviar_paquete(p_okito,cliente_KS);
                    eliminar_paquete(p_okito);
                    destruir_lista_string_enteros(elementos_a_escribir);
                   
                    break;
            case ELIMINACION_DE_SEGMENTO:
                t_list* pid_id_segmento = recibir_2enteros(cliente_KS);
                printf("el tamaño de la lista es de: %d\n",list_size(pid_id_segmento));
                int pid_eliminacion_segmento = (int)list_get(pid_id_segmento,0);
                printf("el PID a eliminar el segmento: %d\n",pid_eliminacion_segmento);
                int id_seg = (int)list_get(pid_id_segmento,1);
                printf("el segmento a eliminar tiene el siguiente ID: %d\n",id_seg);
                eliminar_segmento(pid_eliminacion_segmento,id_seg);
                destruir_lista_solo_enteros(pid_id_segmento);

                t_paquete* p_okas_weon =crear_paquete_op(OK);
                enviar_paquete(p_okas_weon ,cliente_KS);
                eliminar_paquete(p_okas_weon );
                printf("se envió a KS el OK post mem free\n");

                break;
            case DES_SUSPENCION_DE_PROCESO:
                //t_list* pid_desuspencion_proceso =recibir_paquete(cliente_KS);
                //int pid_des_suspension=*(int*)list_get(pid_desuspencion_proceso,0);
                log_info(logger, "dentro de desuspender proceso \n");
                int pid_des_suspension = recibir_entero(cliente_KS);
                log_info(logger, "el pid para desuspender es: %d\n", pid_des_suspension);
                des_suspencion_de_proceso(pid_des_suspension);
                //list_destroy(pid_des_suspension);
                
                t_paquete * paquete_okito=crear_paquete_op(OK);
                enviar_paquete(paquete_okito,cliente_KS);
                eliminar_paquete(paquete_okito);
                log_info(logger, "Finalizó la des-suspencion de proceso \n");


                    break;
            case SUSPECION_DE_PROCESO:
                //t_list* pid_dessuspencion_proceso =recibir_paquete(cliente_KS);
                log_info(logger, "dentro de suspender proceso \n");
                int pid__suspension = recibir_entero(cliente_KS);
                //int pid__suspension= *(int*)list_get(pid_dessuspencion_proceso,0);
                log_info(logger, "el pid para suspender es: %d\n", pid__suspension);
                suspencion_de_procesos(pid__suspension);
                log_info(logger, "Finalizó la suspencion de proceso \n");
                //list_destroy(pid__suspension);
                break;

            case HAY_ESPACIO:
                log_info(logger, "dentro de HAY ESPACIO WEY\n");
                int pid_a_verificar = recibir_entero(cliente_KS);
                log_info(logger, "Lo que me mandaron a chequear weon %d\n", pid_a_verificar);
                int memoria_necesaria = memoria_necesaria_para_desuspender(pid_a_verificar);
                // 2. Obtenemos cuánta memoria libre queda en la RAM
                int memoria_libre = calcular_memoria_libre_total();
                
                // 3. Comparamos y le respondemos al Scheduler
                t_paquete* p_respuesta;
                if (memoria_libre >= memoria_necesaria) {
                    p_respuesta = crear_paquete_op(OK);
                    log_info(logger, "Sí hay espacio para des-suspender al PID %d (Necesita %d, Libre %d)\n", pid_a_verificar, memoria_necesaria, memoria_libre);
                } else {
                    p_respuesta = crear_paquete_op(SIN_ESPACIO); // Código de error genérico para que KS lo ignore
                    log_info(logger, "No hay espacio para des-suspender al PID %d (Necesita %d, Libre %d)\n", pid_a_verificar, memoria_necesaria, memoria_libre);
                }
                
                enviar_paquete(p_respuesta, cliente_KS);
                eliminar_paquete(p_respuesta);
                
                break;
            
        }
    }

}

int memoria_necesaria_para_desuspender(int pid_a_verificar){
    int memoria_necesaria = 0;
    t_list* segmentos_ya_sumados = list_create();
    // 1. Calcular cuánta memoria total necesita el proceso rescatando sus datos de SWAP
    pthread_mutex_lock(&mutex_estructuras_memoria);
    for(int i = 0; i < cantidad_de_bloques; i++){
        if(array_de_bloques[i].pid_process == pid_a_verificar){
            int id_seg = array_de_bloques[i].id_segmento;
                
            // Verificamos si ya sumamos el tamaño de este segmento
            bool ya_sumado = false;
            for(int j = 0; j < list_size(segmentos_ya_sumados); j++){
                int* id_guardado = list_get(segmentos_ya_sumados, j);
                if(*id_guardado == id_seg){
                    ya_sumado = true;
                    break;
                }
            }
            // Si es un segmento que aún no contabilizamos, lo sumamos
                if(!ya_sumado){
                    memoria_necesaria += array_de_bloques[i].tamanio_del_segmento;
                    int* nuevo_id = malloc(sizeof(int));
                    *nuevo_id = id_seg;
                    list_add(segmentos_ya_sumados, nuevo_id);
                }
            }
        }
        pthread_mutex_unlock(&mutex_estructuras_memoria);
        //free(segmentos_ya_sumados);
        //list_destroy(segmentos_ya_sumados);
        list_destroy_and_destroy_elements(segmentos_ya_sumados, free);
    return memoria_necesaria;
}
/*
t_instruccion* buscar_instruccion(uint32_t pc_insturccion,int pid_instruccion){
    
    t_instruccion *devolver=NULL;
    printf("dentro de Buscar instruccion \n");
    pthread_mutex_lock(&mutex_estructuras_memoria);    
   
    for(int i =0; i<list_size(lista_de_procesos);i++){
        estructura_del_proceso* pr = list_get(lista_de_procesos,i);
        if(pr->pid_proceso==pid_instruccion){
            printf("dentro del if de si el pid_proceso == pid instruccion\n");
            devolver= list_get(lista_instrucciones_pid [i],pc_insturccion);
            printf("instruccion encontrada %s\n",devolver->parametros1);
        }
    }
    printf("fuera del for de buscar instruccion\n");
    pthread_mutex_unlock(&mutex_estructuras_memoria);
    printf("el valor de devolver es %s\n",devolver->parametros1);
    return devolver;
}
*/
t_instruccion* buscar_instruccion(uint32_t pc_insturccion, int pid_instruccion){
    t_instruccion *devolver = NULL;
    
    //pthread_mutex_lock(&mutex_estructuras_memoria);    
    estructura_del_proceso* pr = buscar_proceso(pid_instruccion);
    
    if(pr != NULL) {
        // Bloqueamos ahora para leer la lista de forma segura
        pthread_mutex_lock(&mutex_estructuras_memoria);    
        if (pc_insturccion < list_size(pr->instrucciones)) {
            devolver = list_get(pr->instrucciones, pc_insturccion);
        }
        pthread_mutex_unlock(&mutex_estructuras_memoria);
    }
    //pthread_mutex_unlock(&mutex_estructuras_memoria);
    
    return devolver;
}

/*
void cargar_instrucciones_desde_archi(char* nombre_archivo, t_list* lista_instrucciones){
    char final_archivo[256];
    //strcat(&final_archivo,"../kernel_memory/prueba/");
    //strcat(&final_archivo, nombre_archivo);
    strcpy(final_archivo,"../kernel_memory/prueba/");
    strcat(final_archivo,nombre_archivo);
    printf("final_archivo: %s \n",final_archivo);
    //snprintf(final_archivo, sizeof(final_archivo), "%s%s", kernel_memory.script_base, nombre_archivo);
    free(nombre_archivo);
    
    FILE* archivo =fopen(final_archivo, "r");
    printf("el archivo es %s \n",final_archivo);
    if (archivo == NULL) {
        log_error(logger, "No se pudo abrir el archivo de pseudocódigo: %s", final_archivo);
        return; 
    }
    
    int indice_instruccion=0;

    char linea [200];

    while(fgets(linea,200,archivo)!=NULL && indice_instruccion<200){

        if (linea[0] == '\n' || linea[0] == '\r') continue;

        t_instruccion* instruccion =malloc(sizeof(t_instruccion));
        
        instruccion->parametros1 = NULL;
        instruccion->parametros2 = NULL;
        instruccion->parametros3 = NULL;

        char* tokken =strtok(linea," \t\n\r");

        int param_count=0;

        while (tokken != NULL && param_count < 3) {
            switch (param_count) {
                case 0:
                    instruccion->parametros1 = strdup(tokken);
                    break;
                case 1:
                    instruccion->parametros2 = strdup(tokken);
                    break;
                case 2:
                    instruccion->parametros3 = strdup(tokken);
                    break;
                default:
                    break;
            }
            tokken = strtok(NULL, " \t\n\r");
            param_count++;
        }
        if (instruccion->parametros1 != NULL) {
            list_add(lista_instrucciones, instruccion);
            indice_instruccion++;
        } else {
            free(instruccion); 
        }
    }
    fclose(archivo);

}
*/
void cargar_instrucciones_desde_archi(char* nombre_archivo, estructura_del_proceso* proceso){
    
    char final_archivo[256];
    //strcat(&final_archivo,"../kernel_memory/prueba/");
    //strcat(&final_archivo, nombre_archivo);
    strcpy(final_archivo,"../kernel_memory/prueba/");
    strcat(final_archivo,nombre_archivo);
    printf("final_archivo: %s \n",final_archivo);
    //snprintf(final_archivo, sizeof(final_archivo), "%s%s", kernel_memory.script_base, nombre_archivo);
    //free(nombre_archivo);
    
    FILE* archivo =fopen(final_archivo, "r");
    printf("el archivo es %s \n",final_archivo);
    if (archivo == NULL) {
        log_error(logger, "No se pudo abrir el archivo de pseudocódigo: %s", final_archivo);
        return; 
    }
    
    
    int indice_instruccion = 0;
    char linea[200];

    while(fgets(linea, 200, archivo) != NULL && indice_instruccion < 200){

        if (linea[0] == '\n' || linea[0] == '\r') continue;

        t_instruccion* instruccion = malloc(sizeof(t_instruccion));
        instruccion->parametros1 = NULL;
        instruccion->parametros2 = NULL;
        instruccion->parametros3 = NULL;

        char* tokken = strtok(linea," \t\n\r");
        int param_count = 0;

        while (tokken != NULL && param_count < 3) {
            switch (param_count) {
                case 0: instruccion->parametros1 = strdup(tokken); break;
                case 1: instruccion->parametros2 = strdup(tokken); break;
                case 2: instruccion->parametros3 = strdup(tokken); break;
            }
            tokken = strtok(NULL, " \t\n\r");
            param_count++;
        }
        
        if (instruccion->parametros1 != NULL) {
            // 2. Se inyecta la instrucción directamente a la lista privada del proceso
            list_add(proceso->instrucciones, instruccion);
            indice_instruccion++;
        } else {
            free(instruccion); 
        }
    }
    fclose(archivo);
}

void* monitorear_stick_conectado(void* arg) {
    stk_estructura* el_stick = (stk_estructura*) arg;
    int trash;
    
    int status = recv(el_stick->socket_vivo, &trash, sizeof(int), MSG_WAITALL);
    
    if (status <= 0) {
        log_info(logger, "El Memory Stick en socket %d se desconectó!\n", el_stick->socket);
        
        t_paquete* paquete_corrupcion = crear_paquete_op(MEMORIA_CORRUPTA); 
        enviar_paquete(paquete_corrupcion, cliente_KS); 
        eliminar_paquete(paquete_corrupcion);
        log_info(logger, "Enviando el paquete de la muerte a KS\n");
        close(el_stick->socket);
        close(el_stick->socket_vivo);

        pthread_mutex_lock(&mutex_estructuras_memoria);
        
        if (estructura_de_tamanios) {
            list_destroy_and_destroy_elements(estructura_de_tamanios, free);
        }

        if (lista_de_procesos) {
            while (!list_is_empty(lista_de_procesos)) {
                estructura_del_proceso* p = list_remove(lista_de_procesos, 0);
                borrar_proceso(p);
            }
            list_destroy(lista_de_procesos);
        }
        
        if (conexiones_cpu) {
            while (!list_is_empty(conexiones_cpu)) {
                t_cpu_km* c = list_remove(conexiones_cpu, 0);
                if (c) free(c);
            }
            list_destroy(conexiones_cpu);
        }
        
        if (sticks) {
            while (!list_is_empty(sticks)) {
                stk_estructura* s = list_remove(sticks, 0);
                if (s) free(s);
            }
            list_destroy(sticks);
        }
        
        if (array_de_bloques) free(array_de_bloques);
        
        pthread_mutex_unlock(&mutex_estructuras_memoria);
        
        log_info(logger, "Todo limpiado antes de decir adios :,)\n");
        log_destroy(logger);
        config_destroy(config);
        
        exit(0);
    }
    
    return NULL;
}

void inicializar_array_de_bloques(){
    pthread_mutex_lock(&mutex_estructuras_memoria);
    for(int i = 0; i < cantidad_de_bloques ; i++){
        array_de_bloques[i].pid_process = -1;
    }
    pthread_mutex_unlock(&mutex_estructuras_memoria);
}

/*void manejo_de_cpu(){
     printf("dentro de manejo de cpu\n");
     int socket_servidor_mem = iniciar_servidor(kernel_memory.puerto_cpu);
     printf("despues de iniciar servidor para recibir a las cpu's\n");
     while(1){
        printf("antes de recibir a la cpu's\n");
        int conexion_cpu_n= esperar_cliente(socket_servidor_mem);
        printf("despues de recibir a la cpu's\n");
        int r= recibir_operacion(conexion_cpu_n);
        printf("recibiendo operacion de cpu\n");
        int id_cpu=recibir_entero(conexion_cpu_n);
        printf("recibiendo su ID de la cpu\n");
        t_cpu_km* cpu_n=malloc(sizeof(t_cpu_km));
        cpu_n->conexion_cpu=conexion_cpu_n;
        cpu_n->identificador_cpu=id_cpu;
        pthread_mutex_lock(&mutex_conexiones_cpu);
        printf("dentro del mutex conexiones cpu\n");
        list_add(conexiones_cpu,cpu_n);
        pthread_mutex_unlock(&mutex_conexiones_cpu);
        log_info(logger,"## CPU %d Conectada\n", id_cpu);
    
        pthread_t atender_peticiones_cpu;
        printf("antes de crear el hilo, solo declararlo\n");
        pthread_create(&atender_peticiones_cpu,NULL,(void*) recibir_peticiones_de_cpu,(void*) cpu_n);
        printf("antes del detach de atender peticiones cpu\n");
        pthread_detach(&atender_peticiones_cpu);

        }
}*/



void manejo_de_cpu(){
    int socket_servidor_mem = iniciar_servidor(kernel_memory.puerto_cpu);
    
    while(1){
        int conexion_cpu_n = esperar_cliente(socket_servidor_mem);
        int r = recibir_operacion(conexion_cpu_n);
        int id_cpu = recibir_entero(conexion_cpu_n);
        
        t_cpu_km* cpu_n = malloc(sizeof(t_cpu_km));
        cpu_n->conexion_cpu = conexion_cpu_n;
        cpu_n->identificador_cpu = id_cpu;

        if (r == CPU_OPERACION) {
            log_info(logger,"## CPU %d Conectada - Canal Operaciones (Síncrono)", id_cpu);
            // Inicia escucha de peticiones. NO SE AGREGA A LA LISTA DE STICKS.
            pthread_t atender_peticiones_cpu;
            pthread_create(&atender_peticiones_cpu, NULL, (void*) recibir_peticiones_de_cpu, (void*) cpu_n);
            pthread_detach(atender_peticiones_cpu);
            
        } else if (r == CPU_NOTIFICACION) {
            log_info(logger,"## CPU %d Conectada - Canal Notificaciones (Asíncrono)", id_cpu);
            // Se agrega a la lista de broadcast. NO SE INICIA ESCUCHA DE PETICIONES.
            pthread_mutex_lock(&mutex_conexiones_cpu);
            list_add(conexiones_cpu, cpu_n);
            pthread_mutex_unlock(&mutex_conexiones_cpu);
            
            pthread_t vigilar_notif;
            pthread_create(&vigilar_notif, NULL, vigilar_conexion_notif, (void*) cpu_n);
            pthread_detach(vigilar_notif);
            
        } else {
            log_error(logger, "Intento de conexión desconocido en el puerto CPU");
            close(conexion_cpu_n);
            free(cpu_n);
        }
    }
}
void recibir_peticiones_de_cpu(void* arg){
    printf("dentro recibir peticiones de cpu\n");
    t_cpu_km* cpu=(t_cpu_km*) arg;
    int conexion=cpu->conexion_cpu;
    printf("una vez armado la conexión con cpu para el while\n");
    while (1)
    {
        printf("dentro del while de recibir peticiones de cpu\n");
        int cod_op=recibir_operacion(conexion);
        printf("código de operacion en el while de recibir operaciones %d\n", cod_op);
        if (cod_op < 0) {
            log_error(logger, "CPU se desconectó.");
            
            // ELIMINAR DE LA LISTA ANTES DE LIBERAR (Para evitar el Double Free que explico abajo)
            pthread_mutex_lock(&mutex_conexiones_cpu);
            bool es_esta_cpu(void* e) { 
                return ((t_cpu_km*)e)->identificador_cpu == cpu->identificador_cpu; 
                }
            list_remove_by_condition(conexiones_cpu, es_esta_cpu);
            pthread_mutex_unlock(&mutex_conexiones_cpu);
            
            free(cpu);
            break;
        }
        switch (cod_op)
        {
            case PEDIR_INSTRUCCION:
                printf("dentro de pedir instruccion\n");
                t_list* prg_counter_pid=recibir_2enteros(conexion);
                uint32_t pc=(uint32_t*)list_get(prg_counter_pid,0);
                int pid= (int*)list_get(prg_counter_pid,1);
                log_info(logger,"## CPU %d - PID: %d - PC: %d \n", cpu->identificador_cpu, pid, pc);
                destruir_lista_solo_enteros(prg_counter_pid);
                printf("luego de liberar\n");
                t_instruccion* instruccion_ = buscar_instruccion(pc,pid);
                printf("pre buscar instruccion\n");
                printf("antes de los if's de Pedir instruccion\n");
                log_info(logger,"%s instruccion",instruccion_->parametros1);
                printf("fuera de los ifs, antes del usleep\n");
                int delay = kernel_memory.intruccion_delay;   // con 'r' extra
                usleep((useconds_t)delay * 1000);
                printf("paquete de pedir instruccione dentro de pedir instruccion\n");
                t_paquete* paquete_instruccion_cpu= crear_paquete_op(PEDIR_INSTRUCCION);
                printf("despues de crear paquete de pedir instruccion\n");
                agregar_instruccion_a_paquete(paquete_instruccion_cpu,instruccion_);
                printf("instrucciones agregado a paquete\n");
                enviar_paquete(paquete_instruccion_cpu,conexion);
                printf("reenviando el paquete a cpu de pedir instruccion\n");
                eliminar_paquete(paquete_instruccion_cpu);
                printf("luego de eliminar el paquete de pedir instruccion\n");
                
                break;
            case ACTUALIZAR_CONTEXTO:
                    printf("dentro de ACTUALIZAR_CONTEXTO\n");
                    t_list* pid_contexto_actualizada=recibir_entero_contexto(conexion);
                    int pid_actualizar_contexo= list_get(pid_contexto_actualizada,0);
                    printf("pid_actualizar_contexto pid : %d \n",pid_actualizar_contexo);
                    t_contexto_ejecucion* context=list_get(pid_contexto_actualizada,1);
                    actualizar_contexto(pid_actualizar_contexo,context);
                    destruir_lista_entero_contexto(pid_contexto_actualizada);
                break;
            case CONTEXTO_EJECUCION:
                    printf("dentro de contexto de ejecución\n");
                    int pid_ejecutando=recibir_entero(conexion);
                    printf("pid_ejecutando de contexto de ejecucion del pid %d \n",pid_ejecutando);
                    estructura_del_proceso* pepe= buscar_proceso(pid_ejecutando);
                    printf("proceso encontrado pid del proceso %d  dentro de acontexto ejecucion\n",pepe->pid_proceso);
                    t_paquete* p_context=crear_paquete_op(CONTEXTO_EJECUCION);
                    printf("paquete creado de contexto de ejecucion como respuesta\n");
                    agregar_entero_a_paquete(p_context,pid);
                    agregar_contexto(p_context,pepe->registros);
                    printf("contexto de registros agregado al paquete\n");
                    enviar_paquete(p_context,conexion);
                    printf("paquete enviado contexto de ejecucion\n");
                    eliminar_paquete(p_context);
                    printf("paquete eliminado contexto de ejecucion\n");

                break;
            case PEDIR_TAM_MAX_SEGMENTO:
                    log_info(logger, "CPU solicitó el tamaño máximo de segmento\n");
                    int tam_max_segmento = atoi(kernel_memory.segmento_max);
                    t_paquete * mechi=crear_paquete_op(OK);
                    agregar_entero_a_paquete(mechi,tam_max_segmento);
                    enviar_paquete(mechi,conexion);
                    eliminar_paquete(mechi);
                    // enviar_entero(tam_max_segmento, conexion);
                    log_info(logger, "Se envió el tamaño máximo de segmento: %d \n", tam_max_segmento);
                    break;

            case CONSULTAR_SEGMENTO:
                    printf("dentro de consultar segmento\n");
                    t_list* paquetito = recibir_2enteros(conexion);
                    printf("el tamaño de la cantidad de cosas recibidas: %d\n", list_size(paquetito));
                    int pid_en_ejecucion = (int*)list_get(paquetito,0);
                    int numero_de_segmento = (int*)list_get(paquetito,1);
                    printf("pid de ejecutar segmento %d \n",pid_en_ejecucion);
                    printf("el Numero de segmento %d \n",numero_de_segmento);
                    estructura_del_proceso* process = buscar_proceso(pid_en_ejecucion);
                    estructura_del_segmento* el_seg = buscar_segmento(numero_de_segmento, process);
                    if (el_seg == NULL) {
                        log_warning(logger, "El segmento %d no existe. Lanzando SEG_FAULT a CPU.", numero_de_segmento);
                        t_paquete* p_error = crear_paquete_op(SEG_FAULT);
                        enviar_paquete(p_error, conexion);
                        eliminar_paquete(p_error);
                        list_destroy(paquetito);
                        break;
                    }
                    int pos_ini_stick = posicion_inicial_del_stick(el_seg);
                    printf("pos del stick es %d \n",pos_ini_stick);
                    stk_estructura* el_stick = buscar_stick_por_direccion(el_seg->base_direccion);
                    printf("el puerto es %d \n",el_stick->id);
                    int direccion_base = el_seg->base_direccion;
                    int tamanio_del_seg = el_seg->tamanio_segmento;
                    
                    printf("el Tam del stick es %d \n",el_stick->tama_stk);
                    printf("el Tam del segm es %d \n",tamanio_del_seg);printf("el Dir Base es %d \n",direccion_base);
                    

                    printf("Pre paquete de r de segmento al stick \n");
                    t_paquete* paquete_con_identificador = crear_paquete_op(RESPUESTA_SEGMENTO);
                    agregar_entero_a_paquete(paquete_con_identificador, el_stick->id);
                    
                    agregar_entero_a_paquete(paquete_con_identificador, direccion_base);
                    agregar_entero_a_paquete(paquete_con_identificador, tamanio_del_seg);
                    agregar_entero_a_paquete(paquete_con_identificador, pos_ini_stick);
                    agregar_entero_a_paquete(paquete_con_identificador, el_stick->tama_stk);
                    enviar_paquete(paquete_con_identificador, conexion);
                    eliminar_paquete(paquete_con_identificador);
                    destruir_lista_solo_enteros(paquetito);
                break;

            case PEDIR_TABLA_STICKS:
                    log_info(logger, "CPU solicitó el stick \n");
                    t_list_iterator* iterador_de_sticks = list_iterator_create(sticks);
                    // t_paquete* paquete_de_sticks = crear_paquete_op(ENVIAR_TABLA_STICKS);
                    // agregar_entero_a_paquete(paquete_de_sticks, list_size(sticks)); 
                    int total_stick=list_size(sticks);
                    send(conexion,&total_stick,sizeof(int),0);
                    while(list_iterator_has_next(iterador_de_sticks)){
                        stk_estructura* el_sticky = list_iterator_next(iterador_de_sticks);
                        // agregar_entero_a_paquete(paquete_de_sticks, el_sticky->id);
                        send(conexion,&el_sticky->id,sizeof(int),0);
                        printf( "%d \n",el_sticky->id);
                    }
                    list_iterator_destroy(iterador_de_sticks);
                    //enviar_paquete(paquete_de_sticks, conexion);
                    //eliminar_paquete(paquete_de_sticks);
                    log_info(logger, "paquete con todos los sticks enviados \n");
                    
                    break;
            
            case -1:
                    log_info(logger, "se rompió la conexion de cpu che, corta cortá\n");
                    break;
            default:
                break;
            }
        /*if (cod_op==-1){
            log_info(logger, "se rompió la conexion de cpu che, corta cortá x2\n");
            free(cpu);
            break;
        }*/
    }
    
}

void* vigilar_conexion_notif(void* arg) {
    t_cpu_km* cpu = (t_cpu_km*) arg;
    int trash;
    
    // Se bloquea esperando datos. Si devuelve <= 0, la CPU cerró su hilo de notificaciones.
    if (recv(cpu->conexion_cpu, &trash, sizeof(int), MSG_WAITALL) <= 0) {
        pthread_mutex_lock(&mutex_conexiones_cpu);
        bool es_esta_cpu(void* e) { return ((t_cpu_km*)e)->conexion_cpu == cpu->conexion_cpu; }
        list_remove_by_condition(conexiones_cpu, es_esta_cpu);
        pthread_mutex_unlock(&mutex_conexiones_cpu);
        
        close(cpu->conexion_cpu);
        free(cpu);
    }
    return NULL;
}
/*
stk_estructura* stick_buscado(int id_buscado) {
    printf("dentro de stick buscado\n");
    bool el_stick_buscado(void* elemento_lista) {
        stk_estructura* stick = (stk_estructura*) elemento_lista;
        return stick->id == id_buscado;
    };
    pthread_mutex_lock(&mutex_estructuras_memoria);

    stk_estructura* stick_encontrado = list_find(sticks, el_stick_buscado);
    pthread_mutex_unlock(&mutex_estructuras_memoria);
    if(stick_encontrado!=NULL){
        printf("Encontre el stick \n");

    }
    return stick_encontrado;
}*/

stk_estructura* buscar_stick_por_direccion(int direccion_base) {
    int suma_sticks = 0;
    stk_estructura* stick_encontrado = NULL;

    pthread_mutex_lock(&mutex_estructuras_memoria);
    t_list_iterator* iterador = list_iterator_create(sticks);

    while(list_iterator_has_next(iterador)){
        stk_estructura* el_stick = list_iterator_next(iterador);
        suma_sticks += el_stick->tama_stk;

        // Si la suma acumulada supera la dirección base, significa que 
        // el segmento comienza dentro de este stick.
        if(suma_sticks > direccion_base){
            stick_encontrado = el_stick;
            break;
        }
    }
    
    list_iterator_destroy(iterador);
    pthread_mutex_unlock(&mutex_estructuras_memoria);

    return stick_encontrado;
}

int posicion_inicial_del_stick(estructura_del_segmento* el_segmento){
    printf("dentro de posicion inicial del stick jaje\n");
    int direccion_base = el_segmento->base_direccion;
    int suma_sticks = 0;
    printf("valor de direccion base %d\n", direccion_base);
    pthread_mutex_lock(&mutex_estructuras_memoria);
    t_list_iterator* iterador = list_iterator_create(sticks);
    stk_estructura* el_stick;
    while(list_iterator_has_next(iterador)){
        el_stick = list_iterator_next(iterador);
        suma_sticks += el_stick->tama_stk;

        if(suma_sticks > direccion_base){
            suma_sticks -= el_stick->tama_stk;
            list_iterator_destroy(iterador);
            pthread_mutex_unlock(&mutex_estructuras_memoria);
            printf("el valor a retornar es: %d\n", suma_sticks);
            return suma_sticks;
        }
    }
    pthread_mutex_unlock(&mutex_estructuras_memoria);

    list_iterator_destroy(iterador);
    printf("el valor a retornar v2 es: %d\n", suma_sticks);
    return suma_sticks;
}


// void agregar_espacio_libre(int tamanio_del_stick){
//     estructura_tamanios* mas_espacio = malloc(sizeof(estructura_tamanios));
//     if(list_is_empty(estructura_de_tamanios)){
//         mas_espacio->direccion_memoria_disp = 0;
//         mas_espacio->tamanio_espacio_disp = tamanio_del_stick;

//         list_add(estructura_de_tamanios, mas_espacio);
//     }
//     else{
//         int indice_del_ultimo_elemento = list_size(estructura_de_tamanios)-1;
//         estructura_tamanios* ultimo_elemento_de_la_lista = list_get(estructura_de_tamanios, indice_del_ultimo_elemento);
//         mas_espacio->direccion_memoria_disp = ultimo_elemento_de_la_lista -> direccion_memoria_disp + ultimo_elemento_de_la_lista->tamanio_espacio_disp;
//         mas_espacio->tamanio_espacio_disp = tamanio_del_stick;
//         list_add(estructura_de_tamanios, mas_espacio);
//     }
    
// }
void agregar_espacio_libre(int tamanio_del_stick) {
 // 1. Calculamos la dirección física real donde arranca este stick
 // (Como memoria_Total ya se incrementó antes de entrar acá, restamos el tamaño)
 int direccion_base_nuevo_stick = memoria_Total - tamanio_del_stick;
 // 2. Si no hay huecos libres registrados, creamos el nodo directamente
 if (list_is_empty(estructura_de_tamanios)) {
  estructura_tamanios* mas_espacio = malloc(sizeof(estructura_tamanios));
  mas_espacio->direccion_memoria_disp = direccion_base_nuevo_stick;
  mas_espacio->tamanio_espacio_disp = tamanio_del_stick;
  list_add(estructura_de_tamanios, mas_espacio);
  return;
 }
// 3. Buscamos si algún hueco libre existente termina exactamente donde empieza el nuevo stick
bool fusionado = false;
int cantidad_huecos = list_size(estructura_de_tamanios);
for (int i = 0; i < cantidad_huecos; i++) {
estructura_tamanios* hueco = list_get(estructura_de_tamanios, i);
int fin_del_hueco = hueco->direccion_memoria_disp + hueco->tamanio_espacio_disp;
if (fin_del_hueco == direccion_base_nuevo_stick) {
// CONSOLIDACIÓN (Coalescing): El nuevo stick es adyacente a un hueco libre.
// Simplemente expandimos el tamaño del hueco existente.
hueco->tamanio_espacio_disp += tamanio_del_stick;
fusionado = true;
break;
}
}
 if (!fusionado) {
estructura_tamanios* mas_espacio = malloc(sizeof(estructura_tamanios));
mas_espacio->direccion_memoria_disp = direccion_base_nuevo_stick;
mas_espacio->tamanio_espacio_disp = tamanio_del_stick;
list_add(estructura_de_tamanios, mas_espacio);
}
}


//Segmentos
void crear_segmento(int pidDelProceso, int idDelSegmento, int tamanioDelNuevoSegmento, void* bytes_a_escribir, estructura_tamanios* espacio_disponible){
    printf("dentro de crear segmento\n");
    
    printf("espacio encontrado\n");
    agregar_procesos_a_lista(pidDelProceso, idDelSegmento, tamanioDelNuevoSegmento, espacio_disponible -> direccion_memoria_disp);
    printf("proceso agregado a la lista\n");
    printf("id del segmento %d direccion a escribir %d y tamanio a escribir %d\n",idDelSegmento, espacio_disponible->direccion_memoria_disp, tamanioDelNuevoSegmento);
    printf("(ANTES)direccion del espacio disponible %d y el tamanio de espacio disponible %d\n", espacio_disponible->direccion_memoria_disp, espacio_disponible->tamanio_espacio_disp);
    escribir_segmento_en_memoria(tamanioDelNuevoSegmento, bytes_a_escribir, espacio_disponible->direccion_memoria_disp, espacio_disponible->tamanio_espacio_disp);
    printf("post de escribir segmento en memoria\n");

    espacio_disponible->direccion_memoria_disp += tamanioDelNuevoSegmento;
    
    espacio_disponible->tamanio_espacio_disp -= tamanioDelNuevoSegmento; 
    printf("(DESPUES)direccion del espacio disponible %d y el tamanio de espacio disponible %d\n", espacio_disponible->direccion_memoria_disp, espacio_disponible->tamanio_espacio_disp);
    log_info(logger,"## PID: %d - Segmento Creado %d - Tamaño: %d \n", pidDelProceso, idDelSegmento, tamanioDelNuevoSegmento);
}

void agregar_procesos_a_lista(int pidDelProceso, int idDelSegmento, int tamanioDelNuevoSegmento, int direccion_memoria){
    
    estructura_del_proceso* proceso = buscar_proceso(pidDelProceso);
    estructura_del_segmento* segmento = malloc(sizeof(estructura_del_segmento));

    if(proceso == NULL){
        proceso = malloc(sizeof(estructura_del_proceso));
        proceso->pid_proceso = pidDelProceso;
        proceso->segmentosss = list_create();
        pthread_mutex_lock(&mutex_estructuras_memoria);
        list_add(lista_de_procesos, proceso);
        pthread_mutex_unlock(&mutex_estructuras_memoria);
    }

    segmento->id_segmento = idDelSegmento;
    segmento->tamanio_segmento = tamanioDelNuevoSegmento;
    segmento->base_direccion = direccion_memoria;

    list_add(proceso->segmentosss, segmento);
}

void escribir_segmento_en_memoria(int tamanioDelNuevoSegmento, void* bytes_a_escribir, int direccion_espacio, int tamanio_espacio){
    printf("dentro de escribir de segmento ");
    t_list_iterator* iterador = list_iterator_create(sticks);
    printf("iterador armado de stick\n");
    stk_estructura* el_estick;
    int suma_sticks = 0; //sumando tamaños para saber en qué sticks estoy
    while(list_iterator_has_next(iterador)){
        printf("dentro del iterador falofa\n");
        el_estick = list_iterator_next(iterador);
        suma_sticks += el_estick->tama_stk;
        if(suma_sticks > direccion_espacio){
            int base_del_stick = suma_sticks - el_estick->tama_stk;
            int offset_interno = direccion_espacio - base_del_stick;
            printf("suma de sticks mayor que la direccion espacio\n");
            if(suma_sticks >= direccion_espacio + tamanioDelNuevoSegmento){
                printf("antes de escribir dato\n");
                escribir_dato(offset_interno, tamanioDelNuevoSegmento, el_estick->socket, bytes_a_escribir);
                log_info(logger, "enviando data desde primera mano :)\n");
                break;
            }
            else{
                int bytes_enviados = 0;
                while (bytes_enviados < tamanioDelNuevoSegmento){   
                    //tamaño del espacio de LA memoria stick 
                    printf("dentro del while de bytes enviados menor al tamanio del nuevo segmento\n");
                    int tamanio_a_enviar =  fmin(suma_sticks - (direccion_espacio + bytes_enviados), tamanioDelNuevoSegmento - bytes_enviados);
                    printf("declarando nuevo offset\n");
                    int nuevo_offset = (direccion_espacio + bytes_enviados) - base_del_stick;
                    printf("antes de escribir dato v2\n");
                    escribir_dato(nuevo_offset, tamanio_a_enviar, el_estick->socket, bytes_a_escribir + bytes_enviados);
                    log_info(logger, "enviando data desde el deep loop :D\n");
                    bytes_enviados += tamanio_a_enviar;
                    printf("bytes a escribir sumado ya\n");
                    //if(bytes_enviados < tamanioDelNuevoSegmento && suma_sticks == direccion_espacio + bytes_enviados){
                    if(bytes_enviados < tamanioDelNuevoSegmento ){
                        if(list_iterator_has_next(iterador)){
                            printf("patata v1\n");
                            el_estick = list_iterator_next(iterador);
                            printf("patata v2\n");
                            suma_sticks += el_estick->tama_stk;
                            log_info(logger, "se agregó stick :3\n");
                            base_del_stick = suma_sticks - el_estick -> tama_stk;
                        } else {
                            log_error(logger, "NO TENGO MAS STICKS PARA ESCRIBIR WEY \n");
                            break; 
                        }
                    }
                }
                break;
            }
        }

        //break;
    }
    printf("patata v5\n");
    list_iterator_destroy(iterador);
    printf("post iterator destroy de escribir segmento en memoria\n");
}

void escribir_dato(int direccion, int tamanio_segmento, int conexion, void* faltan_los_bytes){
    printf("enviandole escritura de datos\n");
    t_paquete* un_nombre = crear_paquete_op(ESCRITURA_DE_DATOS);
    log_info(logger,"se escribirá en la siguiente direccion: %d\n",direccion);
    //agregar_entero_a_paquete(un_nombre, direccion);
    agregar_a_paquete(un_nombre, &direccion, sizeof(int));
   log_info(logger,"se escribirá con el siguiente tamanio de segment: %d\n",tamanio_segmento);
    //agregar_entero_a_paquete(un_nombre, tamanio_segmento);
    agregar_a_paquete(un_nombre, &tamanio_segmento, sizeof(int));
    printf("preparando wea 3\n");
    agregar_a_paquete(un_nombre, faltan_los_bytes, tamanio_segmento);
    printf("preparando wea 4\n");
    enviar_paquete(un_nombre, conexion);
    log_info(logger, "paquete de segmento a memory stick :b \n");
    eliminar_paquete(un_nombre);
    printf("preparando wea 5\n");

    int respuesta = recibir_operacion(conexion);
    log_info(logger, "OPERACION RESPUESTA DE STICK %d \n", respuesta);
    if(respuesta == OK){
        int size_basura;
        recv(conexion, &size_basura, sizeof(int), MSG_WAITALL);
        log_info(logger, "Escritura confirmada por el Memory Stick %d\n", respuesta);
    }
}

void escritura_datos(int direccion_fisica, int tamanio, void* contenido) {
    t_list_iterator* iterador = list_iterator_create(sticks);
    
    int suma_sticks = 0;
    int bytes_escritos = 0;
    stk_estructura* el_estick = NULL;

    while(list_iterator_has_next(iterador)) {
        el_estick = list_iterator_next(iterador);
        if (suma_sticks + el_estick->tama_stk > direccion_fisica) {
            break; // Encontramos el stick de inicio
        }
        suma_sticks += el_estick->tama_stk;
    }

    while (bytes_escritos < tamanio && el_estick != NULL) {
        int dir_actual = direccion_fisica + bytes_escritos;
        int bytes_disponibles_en_stick = (suma_sticks + el_estick->tama_stk) - dir_actual;
        int bytes_restantes_por_escribir = tamanio - bytes_escritos;

        int bytes_a_escribir = (bytes_disponibles_en_stick < bytes_restantes_por_escribir) 
                            ? bytes_disponibles_en_stick 
                            : bytes_restantes_por_escribir;
                            
        void* contenido_parcial = (char*)contenido + bytes_escritos;

        int offset_interno = dir_actual - suma_sticks;
        log_info(logger, "el offset interno real a escribir es de : %d\n", offset_interno);
        escribir_dato(offset_interno, bytes_a_escribir, el_estick->socket, contenido_parcial);

        bytes_escritos += bytes_a_escribir;

        if (bytes_escritos < tamanio) {
            suma_sticks += el_estick->tama_stk;
            if (list_iterator_has_next(iterador)) {
                el_estick = list_iterator_next(iterador);
            } else {
                el_estick = NULL; // Nos quedamos sin espacio físico
            }
        }
    }

    list_iterator_destroy(iterador);

    if (bytes_escritos < tamanio) {
        log_error(logger, "Error: Se intentó escribir más allá de la memoria física disponible \n");
    }
}

estructura_tamanios* buscar_espacio(int tamanio){
    printf("dentro de buscar espacio\n");
    if(strcmp(kernel_memory.estrategia_alocacion, "BEST") == 0){
        log_info(logger,"SE USO BEST FIT ACA\n");
        return buscar_menor_espacio(tamanio, estructura_de_tamanios);
    }
    else{
        log_info(logger,"SE USO WORST FIT ACA\n");
        return buscar_mayor_espacio(tamanio, estructura_de_tamanios);
    }
}

estructura_tamanios* buscar_menor_espacio(int tamanio, t_list* lista_tamanios){

    t_list_iterator* iterador = list_iterator_create(lista_tamanios);
    printf("declarando el iterador del menor espacio\n");
    estructura_tamanios* menor_tamanio = NULL;
    printf("declarando el menor_tamanio del menor espacio\n");
    while(list_iterator_has_next(iterador)){ // entra al while tomando el siguiente elemento del ya tomado en la linea 99
        printf("dentro del while de buscar_menor_espacio\n");
        estructura_tamanios* el_tamanio = list_iterator_next(iterador);
        if(el_tamanio->tamanio_espacio_disp >= tamanio){ // el_tamanio menor que el tamaño minimo y mayor igual al tamaño (más que el minimo y suficiente para alojar el segmento)
            if(menor_tamanio == NULL || el_tamanio->tamanio_espacio_disp < menor_tamanio->tamanio_espacio_disp ){
                menor_tamanio = el_tamanio; 
                
            }           
        } 
    }
    list_iterator_destroy(iterador);
    return menor_tamanio;
} 

estructura_tamanios* buscar_mayor_espacio(int tamanio, t_list* lista_tamanios){
    t_list_iterator* iterador = list_iterator_create(lista_tamanios);
    estructura_tamanios* mayor_tamanio = NULL;
    while(list_iterator_has_next(iterador)){ // entra al while tomando el siguiente elemento del ya tomado en la linea 111
        estructura_tamanios* el_tamanio = list_iterator_next(iterador);
        if(el_tamanio->tamanio_espacio_disp >= tamanio){ // el_tamanio menor que el tamaño minimo y mayor igual al tamaño (más que el minimo y suficiente para alojar el segmento)
            if(mayor_tamanio == NULL || el_tamanio->tamanio_espacio_disp > mayor_tamanio->tamanio_espacio_disp) {
                mayor_tamanio = el_tamanio;            
            }
        } 
    }
    list_iterator_destroy(iterador);
    return mayor_tamanio;
}

int calcular_memoria_libre_total() {
    int total = 0;
    pthread_mutex_lock(&mutex_estructuras_memoria);
    t_list_iterator* iterador = list_iterator_create(estructura_de_tamanios);
    while(list_iterator_has_next(iterador)) {
        estructura_tamanios* espacio = list_iterator_next(iterador);
        total += espacio->tamanio_espacio_disp;
    }
    pthread_mutex_unlock(&mutex_estructuras_memoria);
    list_iterator_destroy(iterador);
    
    return total;
}

void eliminar_segmento(int pidDelProceso, int id_seg) {
    printf("dentro de eliminar segmento\n");
    estructura_del_proceso* proceso = buscar_proceso(pidDelProceso);
    printf("proceso encontrado\n");
    bool id_del_segmento(void* ptr){
        estructura_del_segmento* segmento0 = (estructura_del_segmento*) ptr;
        return segmento0->id_segmento == id_seg;
    };
    printf("antes de encontrar el segmento \n");
    estructura_del_segmento* segmento = list_remove_by_condition(proceso->segmentosss, id_del_segmento);
    if (segmento == NULL) {
        log_warning(logger, "El segmento %d ya fue eliminado del proceso %d\n", id_seg, pidDelProceso);
        return;
    } 
    printf("Por entrar a Gestion eliminar_segmento\n");
    gestion_eliminar_segmentos(segmento);
    printf("sin free\n");
    //free(segmento);
}
/*
void gestion_eliminar_segmentos(estructura_del_segmento* segmento){
    printf("dentro de gestion eliminar segmento\n");
    pthread_mutex_lock(&mutex_estructuras_memoria);
    t_list_iterator* iterador = list_iterator_create(estructura_de_tamanios);
    pthread_mutex_unlock(&mutex_estructuras_memoria);
    printf("Fallo en sacar del iterador de estructuras de tamanios\n");
    estructura_tamanios* espacio_actual = list_iterator_next(iterador);
    estructura_tamanios* espacio_anterior = NULL;
    int i = 0;

    while (list_iterator_has_next(iterador)){
         printf("Dentro del while y pre caso 2\n");
        if (segmento->base_direccion < espacio_actual-> direccion_memoria_disp){

            if (espacio_anterior == NULL){ //el segmento esta antes del primer espacio_vacio
                //CASO 2
                if((segmento->base_direccion + segmento->tamanio_segmento)== espacio_actual->direccion_memoria_disp){ //esto significa que el segmento esta contiguo a espacio_actual
                    espacio_actual->direccion_memoria_disp -= segmento->tamanio_segmento; //espacio_actual empieza donde estaba el segmento
                    espacio_actual->tamanio_espacio_disp += segmento->tamanio_segmento; //espacio_actual recupera espacio del segmento
                }
                //CASO 4
                else{ //segmento esta antes del primer espacio_vacio + no estan contiguos
                    estructura_tamanios* nuevo_espacio = malloc(sizeof(estructura_tamanios)); //creas nuevo espacio
                    nuevo_espacio-> direccion_memoria_disp = segmento->base_direccion;
                    nuevo_espacio->tamanio_espacio_disp = segmento->tamanio_segmento;
                    list_add_in_index(estructura_de_tamanios, i, nuevo_espacio); //insertas espacio en posicion anterior a espacio_actual
                }
            }
            else{ //segmento esta entre espacios vacios
                //CASO 1
                if(segmento->base_direccion + segmento->tamanio_segmento == espacio_actual->direccion_memoria_disp){ //esto significa que el segmento esta contiguo a espacio_actual
                    espacio_anterior->tamanio_espacio_disp += segmento->tamanio_segmento + espacio_actual->tamanio_espacio_disp; //espacio_anterior recupera el espacio de segmento y espacio_actual
                    list_remove_and_destroy_element(estructura_de_tamanios, i+1, free); //eliminas espacio actual
                }
                else{//segmento no esta contiguo a espacio_actual
                    //CASO 3
                    if(segmento->base_direccion == espacio_anterior->direccion_memoria_disp + espacio_anterior->tamanio_espacio_disp){ //espacio_anterior contiguo al segmento
                        espacio_anterior->tamanio_espacio_disp += segmento->tamanio_segmento; //recuperas espacio segmento
                        //eliminar el segmento
                    }
                    //CASO 5
                    else{ //espacio_anterior no es contiguo a segmento, se tiene que crear un nuevo espacio
                        estructura_tamanios* nuevo_espacio = malloc(sizeof(estructura_tamanios));
                        nuevo_espacio->direccion_memoria_disp = segmento->base_direccion;
                        nuevo_espacio->tamanio_espacio_disp = segmento->tamanio_segmento;
                        list_add_in_index(estructura_de_tamanios, i, nuevo_espacio);
                    }
                }
            }
        }
        i++;
        espacio_anterior = espacio_actual;
        espacio_actual = list_iterator_next(iterador);
    }
    list_iterator_destroy(iterador);
}
*/
void gestion_eliminar_segmentos(estructura_del_segmento* segmento) {
    printf("Dentro de gestion eliminar segmento (PID Libre)\n");
    
    int seg_base = segmento->base_direccion;
    printf("el seg base %d\n", seg_base);
    int seg_tam = segmento->tamanio_segmento;
    printf("el seg tam %d\n", seg_tam);
    bool consolidado_o_insertado = false;
    printf("dentro de gestionar eliminar segmentos Free a segmento\n");
    free(segmento);
    // 1. Bloqueo total de la estructura de memoria
    pthread_mutex_lock(&mutex_estructuras_memoria);
    printf("dentro del mutex wey\n");
    for (int i = 0; i < list_size(estructura_de_tamanios); i++) {
        estructura_tamanios* hueco_derecho = list_get(estructura_de_tamanios, i);
        
        // Encontramos el primer hueco que está físicamente DESPUÉS del segmento
        if (seg_base < hueco_derecho->direccion_memoria_disp) {
            
            estructura_tamanios* hueco_izquierdo = (i > 0) ? list_get(estructura_de_tamanios, i - 1) : NULL;

            // Fórmulas de Contigüidad estricta
            bool pega_izq = (hueco_izquierdo != NULL) && 
                            (hueco_izquierdo->direccion_memoria_disp + hueco_izquierdo->tamanio_espacio_disp == seg_base);
                            
            bool pega_der = (seg_base + seg_tam == hueco_derecho->direccion_memoria_disp);

            if (pega_izq && pega_der) {
                // CASO 1: Atrapado entre dos huecos. Se fusionan los 3.
                printf("CASO 1 de Gestionar memoria :3\n");
                hueco_izquierdo->tamanio_espacio_disp += seg_tam + hueco_derecho->tamanio_espacio_disp;
                list_remove_and_destroy_element(estructura_de_tamanios, i, free);
                
            } else if (pega_izq) {
                // CASO 3: Solo toca al hueco de la izquierda
                printf("CASO 3 de Gestionar memoria :3\n");
                hueco_izquierdo->tamanio_espacio_disp += seg_tam;
                
            } else if (pega_der) {
                // CASO 2: Solo toca al hueco de la derecha
                printf("CASO 2 de Gestionar memoria :3\n");
                hueco_derecho->direccion_memoria_disp = seg_base;
                hueco_derecho->tamanio_espacio_disp += seg_tam;
                
            } else {
                // CASO 4: Está aislado en el medio, se crea un hueco nuevo
                printf("CASO 4 de Gestionar memoria :3\n");
                estructura_tamanios* nuevo_espacio = malloc(sizeof(estructura_tamanios));
                nuevo_espacio->direccion_memoria_disp = seg_base;
                nuevo_espacio->tamanio_espacio_disp = seg_tam;
                list_add_in_index(estructura_de_tamanios, i, nuevo_espacio);
            }

            consolidado_o_insertado = true;
            break; // Salimos inmediatamente del for, la RAM ya está estructurada
        }
    }

    // CONDICIÓN DE BORDE (CASO 5): El segmento está al final de toda la RAM física
    if (!consolidado_o_insertado) {
        printf("CASO 5 de Gestionar memoria :3\n");
        int ultimo_index = list_size(estructura_de_tamanios) - 1;
        estructura_tamanios* ultimo_hueco = (ultimo_index >= 0) ? list_get(estructura_de_tamanios, ultimo_index) : NULL;

        bool pega_izq = (ultimo_hueco != NULL) && 
                        (ultimo_hueco->direccion_memoria_disp + ultimo_hueco->tamanio_espacio_disp == seg_base);

        if (pega_izq) {
            // Se fusiona con el último hueco existente
            printf("Fusion de espacio vacioooooo\n");
            ultimo_hueco->tamanio_espacio_disp += seg_tam;
        } else {
            // RAM llena sin huecos, o segmento totalmente aislado al final
            printf("creando un espacio vacio al final de todo muchachin\n");
            estructura_tamanios* nuevo_espacio = malloc(sizeof(estructura_tamanios));
            nuevo_espacio->direccion_memoria_disp = seg_base;
            nuevo_espacio->tamanio_espacio_disp = seg_tam;
            list_add(estructura_de_tamanios, nuevo_espacio);
        }
    }
    printf("antes del unlock salinedo de gestionar memoria :3\n");
    // Liberamos el mutex al final
    pthread_mutex_unlock(&mutex_estructuras_memoria);
}

void compactacion(){
    printf("dentro de compactacion wey\n");
    t_list* segmentos_totales = list_create();
    pthread_mutex_lock(&mutex_estructuras_memoria);
    t_list_iterator* iterador = list_iterator_create(lista_de_procesos);
   

    while(list_iterator_has_next(iterador)){
        estructura_del_proceso* proceso = list_iterator_next(iterador);
        list_add_all(segmentos_totales, proceso->segmentosss);
    }

    list_iterator_destroy(iterador);

    list_sort(segmentos_totales, menor_direccion);

    t_list_iterator* iterador2 = list_iterator_create(segmentos_totales);

    int desplazamiento_libre = 0;

    
    estructura_del_segmento* segmento_anterior = NULL;

    while(list_iterator_has_next(iterador2)){
        estructura_del_segmento* segmento_actual = list_iterator_next(iterador2);
            if(segmento_actual->base_direccion != desplazamiento_libre){
                void* bytes_a_escribir = leer_segmento(segmento_actual);
                escribir_segmento_en_memoria(segmento_actual->tamanio_segmento, bytes_a_escribir, desplazamiento_libre, segmento_actual->tamanio_segmento);
                
                segmento_actual->base_direccion = desplazamiento_libre;
                free(bytes_a_escribir); 
            }
        desplazamiento_libre += segmento_actual->tamanio_segmento;
    }
    list_iterator_destroy(iterador2);

    list_destroy(segmentos_totales);
    list_clean_and_destroy_elements(estructura_de_tamanios, free);

    estructura_tamanios* nuevo_espacio_disponible = malloc(sizeof(estructura_tamanios));
    
    nuevo_espacio_disponible->direccion_memoria_disp = desplazamiento_libre; 
    nuevo_espacio_disponible->tamanio_espacio_disp = memoria_Total - desplazamiento_libre;
    
    list_add(estructura_de_tamanios, nuevo_espacio_disponible);
  pthread_mutex_unlock(&mutex_estructuras_memoria);

}
 
bool menor_direccion(void* seg1, void* seg2) {
    estructura_del_segmento* segmento1 = (estructura_del_segmento*) seg1;
    estructura_del_segmento* segmento2 = (estructura_del_segmento*) seg2;
    return segmento1->base_direccion <= segmento2->base_direccion;
}

void* leer_segmento(estructura_del_segmento* segmento){
    
    log_info(logger, "Iniciando lectura del segmento completo... \n");
    
    return leer_datos(segmento->base_direccion, segmento->tamanio_segmento);
}

void* leer_datos(int direccion_fisica, int tamanio) {
    printf("dentro de leer datos\n");
    t_list_iterator* iterador = list_iterator_create(sticks);
    printf("iterador de sticks creado\n");
    void* en_la_bolsa_de_doraemon = malloc(tamanio);
    int suma_sticks = 0;
    int bytes_leidos = 0;
    stk_estructura* el_estick = NULL;
    printf("todo declarado sargento\n");

    while(list_iterator_has_next(iterador)) {
        el_estick = list_iterator_next(iterador);
        if (suma_sticks + el_estick->tama_stk > direccion_fisica) {
            break;
        }
        suma_sticks += el_estick->tama_stk;
    }

    while (bytes_leidos < tamanio && el_estick != NULL) {
        int dir_actual = direccion_fisica + bytes_leidos;
        int bytes_disponibles_en_stick = (suma_sticks + el_estick->tama_stk) - dir_actual;
        int bytes_restantes_por_leer = tamanio - bytes_leidos;

        int bytes_a_leer = (bytes_disponibles_en_stick < bytes_restantes_por_leer) 
                            ? bytes_disponibles_en_stick 
                            : bytes_restantes_por_leer;

        int offset_interno = dir_actual - suma_sticks;
        log_info(logger, "el offset interno real a leer es de : %d\n", offset_interno);
        void* datos_stick = auxiliar_leer_datos(offset_interno, bytes_a_leer, el_estick->socket);
        log_info(logger, "posterior del auxiliar leer datos mano\n");
        memcpy((char*)en_la_bolsa_de_doraemon + bytes_leidos, datos_stick, bytes_a_leer);
        free(datos_stick);
        log_info(logger, "post free creo\n");
        bytes_leidos += bytes_a_leer;

        if (bytes_leidos < tamanio) {
            suma_sticks += el_estick->tama_stk;
            if (list_iterator_has_next(iterador)) {
                el_estick = list_iterator_next(iterador);
            } else {
                el_estick = NULL;
            }
        }
    }

    list_iterator_destroy(iterador);

    if (bytes_leidos < tamanio) {
        log_error(logger, "Error: Se intentó leer más allá de la memoria física disponible \n");
    }

    return en_la_bolsa_de_doraemon;
}

void envio_paquete_a_cpu(int direccion_segmento, int tamanio, int conexion){
    t_paquete* paquete = crear_paquete_op(CALCULAR_DIRECCION);
    agregar_entero_a_paquete(paquete, direccion_segmento);
    agregar_entero_a_paquete(paquete, tamanio);
    enviar_paquete(paquete, conexion),
    eliminar_paquete(paquete);
}

void* auxiliar_leer_datos(int direccion, int tamanio, int conexion){
    printf("dentro de auxiliar leer datos\n");
    t_paquete* datos_a_leer = crear_paquete_op(LECTURA_DE_DATOS);
    //agregar_entero_a_paquete(datos_a_leer, direccion);
    //agregar_entero_a_paquete(datos_a_leer, tamanio);
    agregar_a_paquete(datos_a_leer, &direccion, sizeof(int));
    printf("se esta enviando la siguiente direccion: %d\n", direccion);
    agregar_a_paquete(datos_a_leer, &tamanio, sizeof(int));
    printf("se esta enviando el siguiente tamanio: %d\n", tamanio);
    enviar_paquete(datos_a_leer, conexion);
    log_info(logger, "paquete de datos que queremos leer a memory stick :b \n");
    eliminar_paquete(datos_a_leer);

    void* bytes = NULL;

    int respuesta = recibir_operacion(conexion);
    if(respuesta == OK){
        log_info(logger, "Lectura confirmada por el Memory Stick %d \n", respuesta);
        t_list* elementos_paquete = recibir_paquete(conexion);
        void* bytes_recibidos = list_get(elementos_paquete, 0);
        bytes = malloc(tamanio);
        memcpy(bytes, bytes_recibidos, tamanio);
        list_clean_and_destroy_elements(elementos_paquete, free);
        list_destroy(elementos_paquete);
        log_info(logger, "Lectura completada, enviada y eliminada \n");
        //list_destroy_and_destroy_elements(elementos_paquete, free);
    }else{
        log_error(logger, "Error: Respuesta inesperada del Memory Stick: %d \n", respuesta);
    }
    /*if(respuesta == OK){
        log_info(logger, "Lectura confirmada por el Memory Stick %d \n", respuesta);
        t_list* elementos_paquete = recibir_paquete(conexion);
        
        if (elementos_paquete != NULL && !list_is_empty(elementos_paquete)) {
            void* bytes_recibidos = list_remove(elementos_paquete, 0); 
            bytes = malloc(tamanio);
            memcpy(bytes, bytes_recibidos, tamanio);
            
            free(bytes_recibidos); 
            list_destroy(elementos_paquete); 
        } else if (elementos_paquete != NULL) {
            list_destroy(elementos_paquete);
        }
        log_info(logger, "Lectura completada, enviada y eliminada \n");
    } else {
        log_error(logger, "Error: Respuesta inesperada del Memory Stick: %d \n", respuesta);
    }*/
    
    return bytes;
}

void crear_proceso(int pid){ 
    printf("antes del malloc\n");
    estructura_del_proceso* patata = malloc(sizeof(estructura_del_proceso));
    patata->registros = malloc(sizeof(t_contexto_ejecucion)); 
    printf("dentro del proceso, antes de asignar registros\n");
    patata->registros->ax = 0;
    patata->registros->bx = 0;
    patata->registros->cx = 0;
    patata->registros->dx = 0;
    patata->registros->pc = 0;
    patata->registros->di = 0;
    patata->registros->eax = 0;
    patata->registros->ebx = 0;
    patata->registros->ecx = 0;
    patata->registros->edx = 0;
    patata->registros->si = 0;
    printf("dentro de creacion del proceso, despues de asignar registros\n");
    patata->pid_proceso = pid;
    patata->segmentosss = list_create();
    patata->instrucciones = list_create();
    printf("pid y lista de segmentos creados en proceso\n");
    pthread_mutex_lock(&mutex_estructuras_memoria);
    list_add(lista_de_procesos, patata);
    pthread_mutex_unlock(&mutex_estructuras_memoria);
    printf("proceso encolado\n");
}

void actualizar_contexto(int pid, t_contexto_ejecucion* contexto){
    printf("dentro de actualizar contexto (la funcion) pid: %d \n",pid);
    estructura_del_proceso* batata = buscar_proceso(pid); // al ser un listado con los punteros a esos procesos, simplemente modifico el proceso
    printf("proceso encontrado v1\n");
    batata->registros->ax = contexto->ax;
    batata->registros->bx = contexto->bx;
    batata->registros->cx = contexto->cx;
    batata->registros->dx = contexto->dx;
    batata->registros->pc = contexto->pc;
    batata->registros->di = contexto->di;
    batata->registros->eax = contexto->eax;
    batata->registros->ebx = contexto->ebx;
    batata->registros->ecx = contexto->ecx;
    batata->registros->edx = contexto->edx;
    batata->registros->si = contexto->si;
    printf("contexto actualizado\n");
}

estructura_del_proceso* buscar_proceso(int pid){
    printf("dentro de buscar proceso\n");
    bool pid_del_proceso(void* ptr){
        estructura_del_proceso* proceso_ = (estructura_del_proceso*) ptr;
        return proceso_->pid_proceso == pid;
    };
    printf("antes del mutex de buscar proceso\n");
    pthread_mutex_lock(&mutex_estructuras_memoria);
    estructura_del_proceso* proceso = list_find(lista_de_procesos, (void*) pid_del_proceso);
    pthread_mutex_unlock(&mutex_estructuras_memoria);
    if(proceso!=NULL){
     printf("el proceso fue encontrado y tiene pid %d \n",proceso->pid_proceso);
    
    return proceso;
    }else {
        printf("NO SE ENCONTRO EL PROCESO con el PID %d \n",pid);
        return NULL;
    }
    
}

// bool id_del_segmento(void* ptr){
//         estructura_del_segmento* segmento0 = (estructura_del_segmento*) ptr;
//         return segmento0->id_segmento == id_seg;
//     };
estructura_del_segmento* buscar_segmento(int numero_segmento, estructura_del_proceso* proceso){
    printf("dentro de buscar segmento weon\n");
    estructura_del_segmento* segmento_encontrado = NULL;
    if (proceso == NULL) {
        printf("Error: Se intentó buscar un segmento en un proceso NULL\n");
        return NULL;
    }
    if (proceso->segmentosss == NULL) {
        printf("Error: La lista de segmentos del proceso %d es NULL\n", proceso->pid_proceso);
        return NULL;
    }
    pthread_mutex_lock(&mutex_estructuras_memoria);
    // Iteramos de forma segura dentro del mutex
    printf("anntes del for jeje\n");
    for (int i = 0; i < list_size(proceso->segmentosss); i++) {
        estructura_del_segmento* seg = list_get(proceso->segmentosss, i);
        
        if (seg != NULL && seg->id_segmento == numero_segmento) {
            segmento_encontrado = seg;
            printf("el ID del segmento encontrado es: %d\n", segmento_encontrado->id_segmento);
            break; 
        }
    }
    pthread_mutex_unlock(&mutex_estructuras_memoria);
    printf("no se encontr{o tal segmento, hubo fallo\n");
    return segmento_encontrado;
}

/*
estructura_del_segmento* buscar_segmento(int numero_segmento, estructura_del_proceso* proceso){
    printf("dentro de buscar segmento weon\n");
    estructura_del_segmento* segmento_encontrado = NULL;
    if (proceso == NULL) {
        printf("Error: Se intentó buscar un segmento en un proceso NULL\n");
        return NULL;
    }
    if (proceso->segmentosss == NULL) {
        printf("Error: La lista de segmentos del proceso %d es NULL\n", proceso->pid_proceso);
        return NULL;
    }
    pthread_mutex_lock(&mutex_estructuras_memoria);
    // Iteramos de forma segura dentro del mutex
    printf("antes del bul jeje\n");
    bool id_del_segmento(void* ptr){
        estructura_del_segmento* segmento0 = (estructura_del_segmento*) ptr;
        return segmento0->id_segmento == numero_segmento;
    };
    segmento_encontrado = list_find(proceso->segmentosss, id_del_segmento);
    pthread_mutex_unlock(&mutex_estructuras_memoria);
    printf("saliendo de buscar_segmento victorioso\n");
    return segmento_encontrado;
}*/


t_instruccion instruccion_a_mandar(char* linea){
    char *buffer = strdup(linea);
    t_instruccion instruccion;

    instruccion.parametros1 = NULL;
    instruccion.parametros2 = NULL;
    instruccion.parametros3 = NULL;

    char* centinela = strtok(buffer, " \n");
    
    if (centinela != NULL) {
        instruccion.parametros1 = strdup(centinela); // strdup hace una copia segura en memoria dinámica del centinela, para evitar problemas con el buffer original que se va a liberar al salir de la función.
        centinela = strtok(NULL, " \n");

        if (centinela != NULL) {
            instruccion.parametros2 = strdup(centinela);
            centinela = strtok(NULL, " \n");

            if (centinela != NULL) {
                instruccion.parametros3 = strdup(centinela);
                centinela = strtok(NULL, " \n");
            }
        }
    }
    free(buffer);
    return instruccion;
}


int buscar_hueco_en_array(){
    int i = 0;
    while(array_de_bloques[i].pid_process != -1 && i < cantidad_de_bloques){
        i++;
    }
    if( i == cantidad_de_bloques){
        return -1;
    }

    return i;
}
/*
void suspencion_de_procesos(int swapito, int pidDelProceso){
    printf("dentro de la funcion de suspencion de proceso\n");
    estructura_del_proceso* proceso = buscar_proceso(pidDelProceso);
    t_list_iterator* iterador = list_iterator_create(proceso->segmentosss);
    estructura_del_segmento* segmento = list_iterator_next(iterador);

    while(list_iterator_has_next(iterador)){
        void* bytes = leer_segmento(segmento);
        int indice_donde_guardar_bloque = buscar_hueco_en_array();
            int bytes_leidos;
            void* buffer = malloc(tamanio_bloque);
            int contador_parte_segmento = 0;
            for(bytes_leidos=0; bytes_leidos < segmento->tamanio_segmento; bytes_leidos += tamanio_bloque){
                if(indice_donde_guardar_bloque == -1){
                    printf("NO HAY MÁS HUECOS PARA TERMINAR DE SUSPENDER EL PROCESO, YO TIRO ERROCITO CON AMOR");
                    break;//en el enunciado no dice nada, fingimos demencia sobre qué hacer al respecto jaja
                }
                array_de_bloques[indice_donde_guardar_bloque].pid_process = pidDelProceso;
                array_de_bloques[indice_donde_guardar_bloque].id_segmento = segmento->id_segmento;
                array_de_bloques[indice_donde_guardar_bloque].parte_segmento = contador_parte_segmento;
                array_de_bloques[indice_donde_guardar_bloque].tamanio_del_segmento = segmento->tamanio_segmento;
                array_de_bloques[indice_donde_guardar_bloque].numero_de_bloque = indice_donde_guardar_bloque;
                
                int bytes_restantes = segmento->tamanio_segmento - bytes_leidos;
        
                int bytes_a_copiar = (bytes_restantes < tamanio_bloque) ? bytes_restantes : tamanio_bloque;

                memset(buffer, 0, tamanio_bloque);

                memcpy(buffer, bytes + bytes_leidos, bytes_a_copiar);
                t_paquete* paquete_a_swap = crear_paquete_op(WRITE_BLOCK);
                agregar_a_paquete(paquete_a_swap, &indice_donde_guardar_bloque, sizeof(int));
                agregar_a_paquete(paquete_a_swap, buffer, tamanio_bloque);

                enviar_paquete(paquete_a_swap, swapito);

                int codigo_operacion = recibir_operacion(swapito);
                while(codigo_operacion != OK){
                    enviar_paquete(paquete_a_swap, swapito);
                    codigo_operacion = recibir_operacion(swapito);
                }
                eliminar_paquete(paquete_a_swap);
                indice_donde_guardar_bloque = buscar_hueco_en_array();
                contador_parte_segmento++;
            }
        eliminar_segmento(pidDelProceso, segmento->id_segmento);
        free(buffer);

        segmento = list_iterator_next(iterador);    
    }
    
    list_iterator_destroy(iterador);

}*/

void suspencion_de_procesos(int pidDelProceso){
    estructura_del_proceso* proceso = buscar_proceso(pidDelProceso);
    if(proceso == NULL || proceso->segmentosss == NULL) return;
    log_info(logger, "dentro de la funcion de suspencion de procesos \n");
    while(!list_is_empty(proceso->segmentosss)){
        // 1. Tomamos siempre el primer segmento de la lista
        estructura_del_segmento* segmento = list_get(proceso->segmentosss, 0);
        void* bytes = leer_segmento(segmento);

        int contador_parte_segmento = 0;
        void* buffer = malloc(tamanio_bloque);

        for(int bytes_leidos = 0; bytes_leidos < segmento->tamanio_segmento; bytes_leidos += tamanio_bloque){
            int indice_donde_guardar_bloque = buscar_hueco_en_array();
            if(indice_donde_guardar_bloque == -1){
                log_error(logger, "No hay más bloques libres en SWAP!");
                break;
            }

            // Registramos metadatos en la tabla de bloques de KM
            array_de_bloques[indice_donde_guardar_bloque].pid_process = pidDelProceso;
            array_de_bloques[indice_donde_guardar_bloque].id_segmento = segmento->id_segmento;
            array_de_bloques[indice_donde_guardar_bloque].parte_segmento = contador_parte_segmento;
            array_de_bloques[indice_donde_guardar_bloque].tamanio_del_segmento = segmento->tamanio_segmento;
            array_de_bloques[indice_donde_guardar_bloque].numero_de_bloque = indice_donde_guardar_bloque;

            int bytes_restantes = segmento->tamanio_segmento - bytes_leidos;
            int bytes_a_copiar = (bytes_restantes < tamanio_bloque) ? bytes_restantes : tamanio_bloque;

            memset(buffer, 0, tamanio_bloque);
            memcpy(buffer, (char*)bytes + bytes_leidos, bytes_a_copiar);
            log_info(logger, "antes de crear el paquete a swap \n");
            t_paquete* paquete_a_swap = crear_paquete_op(WRITE_BLOCK);
            agregar_a_paquete(paquete_a_swap, &indice_donde_guardar_bloque, sizeof(int));
            agregar_a_paquete(paquete_a_swap, buffer, tamanio_bloque);
            pthread_mutex_lock(&mutex_conexion_swapito);
            enviar_paquete(paquete_a_swap, swapito);
            
            eliminar_paquete(paquete_a_swap);
            log_info(logger, "paquete enviado a swap \n");

            // Esperamos confirmación simple sin bucles de reenvío
            int codigo_operacion = recibir_operacion(swapito);
            
            log_info(logger, "recibiendo el cod de operacion de swap %d \n", codigo_operacion);
            if(codigo_operacion == OK){
                int size_basura;
                recv(swapito, &size_basura, sizeof(int), MSG_WAITALL); 
            } else {
                log_error(logger, "Error al confirmar escritura en SWAP: %d", codigo_operacion);
            }
            pthread_mutex_unlock(&mutex_conexion_swapito);
            contador_parte_segmento++;
        }

        free(buffer);
        free(bytes); 

        int id_seg_a_borrar = segmento->id_segmento;
        log_info(logger, "listo para borrar el segmento correspondiente \n");
        eliminar_segmento(pidDelProceso, segmento->id_segmento);
    }
}
/*
void des_suspencion_de_proceso(int swapito, int pid){

    estructura_del_proceso* proceso = buscar_proceso(pid);
    t_list* lista_de_los_bloques = list_create(); 
    
    int i = 0;
    pthread_mutex_lock(&mutex_estructuras_memoria);
    while( i < cantidad_de_bloques){ 
        
        if(array_de_bloques[i].pid_process == proceso->pid_proceso){
            list_add_sorted(lista_de_los_bloques, &(array_de_bloques[i]),ete_va_ante);
        }
        i++;
    }
    pthread_mutex_unlock(&mutex_estructuras_memoria); 

    if(list_is_empty(lista_de_los_bloques)){
        printf("no hay nada en swap");
        list_destroy(lista_de_los_bloques);
        return; 
    }

    // Tomamos el tamaño del segmento del primer bloque de forma segura (sin avanzar iteradores)

    t_list* grupo_de_segmento=list_create();

    t_list_iterator* it=list_iterator_create(lista_de_los_bloques);
    
    while(list_iterator_has_next(it)){
        estructura_bloques* bloque= list_iterator_next(it);
       
         bool mismo_id(void* elem){
            t_grupo_segmento*g = (t_grupo_segmento*)elem;
            return g->id_segmento==bloque->id_segmento;
        }
        t_grupo_segmento * grupo_seg = list_find(grupo_de_segmento,mismo_id);
        if(grupo_seg==NULL){
            grupo_seg=malloc(sizeof(t_grupo_segmento));
            grupo_seg->id_segmento=bloque->id_segmento;
            grupo_seg->bloques=list_create();
            list_add(grupo_de_segmento, grupo_seg);
        }
        list_add(grupo_seg->bloques,bloque);
    }
    list_iterator_destroy(it);

    t_list_iterator* it_grupo_de_segm=list_iterator_create(grupo_de_segmento);
    while(list_iterator_has_next(it_grupo_de_segm)){

        t_grupo_segmento* grupo=list_iterator_next(it_grupo_de_segm);

        list_sort(grupo->bloques,comparar_por_parte);

        estructura_bloques* f_bloque=list_get(grupo->bloques,0);
        int tam_segm=f_bloque->tamanio_del_segmento;
        void* buffer=malloc(tam_segm);
        int offset=0;

        t_list_iterator* it_bloques= list_iterator_create(grupo->bloques);
        while(list_iterator_has_next(it_bloques)){
            estructura_bloques* blk=list_iterator_next(it_bloques);
            t_paquete* pa=crear_paquete_op(READ_BLOCK);
            agregar_entero_a_paquete(pa,blk->numero_de_bloque);
            enviar_paquete(pa,swapito);
            eliminar_paquete(pa);
            int co=recibir_operacion(swapito);
            if(co==FIN_READ_BLOCK){
                int size_payload = 0; 
                // Se pasa la dirección de memoria de size_payload y el socket
                void* beaf = recibir_buffer(&size_payload, swapito); 
                if (beaf != NULL && size_payload > 0) {
                    int bytes_a_copiar = (tam_segm - offset < tamanio_bloque) ? tam_segm - offset : tamanio_bloque;
                    int bytes_reales = (size_payload < bytes_a_copiar) ? size_payload : bytes_a_copiar;
                    memcpy((char*)buffer + offset, beaf, bytes_reales);
                    offset += bytes_reales;
                    free(beaf);
                } else {
                    log_error(logger, "Error al recibir payload del bloque \n");

                }
            }
            blk->pid_process = -1;
        }
        list_iterator_destroy(it_bloques);
        estructura_tamanios* hueco=buscar_espacio(tam_segm);
        
        if(hueco==NULL){
            log_info(logger,"No hay espacio para restaurar segmento %d del PID %d \n",grupo->id_segmento,pid);
            free(buffer);
            continue;
        }
        agregar_procesos_a_lista(pid,grupo->id_segmento,tam_segm,hueco->direccion_memoria_disp);

        escribir_segmento_en_memoria(tam_segm,buffer,hueco->direccion_memoria_disp,hueco->tamanio_espacio_disp);
        hueco->direccion_memoria_disp+=tam_segm;
        hueco->tamanio_espacio_disp -= tam_segm;

        free(buffer);
        

    }
    list_iterator_destroy(it_grupo_de_segm);
    list_destroy(grupo_de_segmento);
    list_destroy(lista_de_los_bloques);

    
}
*/
void destruir_grupo_segmento(void* elemento) {
    t_grupo_segmento* grupo = (t_grupo_segmento*) elemento;
    if (grupo->bloques != NULL) {
        list_destroy(grupo->bloques); // Destruye la cabecera de la sub-lista
    }
    free(grupo); // Libera la estructura del grupo
}

void des_suspencion_de_proceso(int pid){
    estructura_del_proceso* proceso = buscar_proceso(pid);
    if (proceso == NULL) {
        log_error(logger, "Error: Proceso PID %d no encontrado en des-suspensión \n", pid);
        return;
    }

    t_list* lista_de_los_bloques = list_create(); 
    
    int i = 0;
    pthread_mutex_lock(&mutex_estructuras_memoria);
    while(i < cantidad_de_bloques){ 
        if(array_de_bloques[i].pid_process == proceso->pid_proceso){

            estructura_bloques* copia_bloque = malloc(sizeof(estructura_bloques));

            memcpy(copia_bloque, &(array_de_bloques[i]), sizeof(estructura_bloques));
            
            list_add_sorted(lista_de_los_bloques, copia_bloque, ete_va_ante);
        }
        i++;
    }
    pthread_mutex_unlock(&mutex_estructuras_memoria);

    if(list_is_empty(lista_de_los_bloques)){
        log_warning(logger, "No hay bloques en SWAP para el PID %d \n", pid);
        list_destroy_and_destroy_elements(lista_de_los_bloques, free); // <-- Usar free
        return; 
    }

    t_list* grupo_de_segmento = list_create();
    t_list_iterator* it = list_iterator_create(lista_de_los_bloques);
    
    while(list_iterator_has_next(it)){
        estructura_bloques* bloque = list_iterator_next(it);
       
        bool mismo_id(void* elem){
            t_grupo_segmento* g = (t_grupo_segmento*) elem;
            return g->id_segmento == bloque->id_segmento;
        }
        
        t_grupo_segmento* grupo_seg = list_find(grupo_de_segmento, mismo_id);
        if(grupo_seg == NULL){
            grupo_seg = malloc(sizeof(t_grupo_segmento));
            grupo_seg->id_segmento = bloque->id_segmento;
            grupo_seg->bloques = list_create();
            list_add(grupo_de_segmento, grupo_seg);
        }
        list_add(grupo_seg->bloques, bloque);
    }
    list_iterator_destroy(it);

    t_list_iterator* it_grupo_de_segm = list_iterator_create(grupo_de_segmento);
    while(list_iterator_has_next(it_grupo_de_segm)){
        t_grupo_segmento* grupo = list_iterator_next(it_grupo_de_segm);
        list_sort(grupo->bloques, comparar_por_parte);

        estructura_bloques* f_bloque = list_get(grupo->bloques, 0);
        int tam_segm = f_bloque->tamanio_del_segmento;
        void* buffer = malloc(tam_segm);
        int offset = 0;

        t_list_iterator* it_bloques = list_iterator_create(grupo->bloques);
        while(list_iterator_has_next(it_bloques)){
            estructura_bloques* blk = list_iterator_next(it_bloques);
            t_paquete* pa = crear_paquete_op(READ_BLOCK);
            //agregar_entero_a_paquete(pa, blk->numero_de_bloque);
            agregar_a_paquete(pa, &(blk->numero_de_bloque), sizeof(int));
            pthread_mutex_lock(&mutex_conexion_swapito);
            enviar_paquete(pa, swapito);
            log_info(logger, "paquete enviado a swap de lectura wey %d V2\n", blk->numero_de_bloque );
            eliminar_paquete(pa);

            int co = recibir_operacion(swapito);
            pthread_mutex_unlock(&mutex_conexion_swapito);
            log_info(logger, "la operacion recibida de swap V2 %d\n", co);
            if(co == FIN_READ_BLOCK){
                /*int size_payload = 0; 
                void* beaf = recibir_buffer(&size_payload, swapito); 
                if (beaf != NULL && size_payload > 0) {
                    int bytes_a_copiar = (tam_segm - offset < tamanio_bloque) ? tam_segm - offset : tamanio_bloque;
                    int bytes_reales = (size_payload < bytes_a_copiar) ? size_payload : bytes_a_copiar;
                    memcpy((char*)buffer + offset, beaf, bytes_reales);
                    offset += bytes_reales;
                    free(beaf);*/
                int size_payload = 0; 
                void* beaf = recibir_buffer(&size_payload, swapito); 
                
                // Verificamos que el payload recibido tenga al menos los 4 bytes de cabecera
                if (beaf != NULL && size_payload > (int)sizeof(int)) {
                    int bytes_a_copiar = (tam_segm - offset < tamanio_bloque) ? tam_segm - offset : tamanio_bloque;
                    
                    // 1. Desplazamos el puntero de lectura 4 bytes (sizeof(int)) para esquivar 
                    //    el entero de tamaño que insertó agregar_a_paquete() en SWAP.
                    void* datos_reales = (char*)beaf + sizeof(int); 
                    
                    // 2. Calculamos los bytes útiles reales del bloque
                    int bytes_utiles = size_payload - sizeof(int);
                    int bytes_reales = (bytes_utiles < bytes_a_copiar) ? bytes_utiles : bytes_a_copiar;
                    
                    // 3. Copiamos únicamente el contenido limpio al buffer de restauración
                    memcpy((char*)buffer + offset, datos_reales, bytes_reales);
                    offset += bytes_reales;
                    free(beaf);
                } else {
                    log_error(logger, "Error al recibir payload del bloque \n");
                }
            }
           
        }
        list_iterator_destroy(it_bloques); 

        estructura_tamanios* hueco = buscar_espacio(tam_segm);
        
        if(hueco == NULL){
            log_error(logger, "No hay espacio para restaurar segmento %d del PID %d \n", grupo->id_segmento, pid);
            free(buffer);
            continue; 
        }

        agregar_procesos_a_lista(pid, grupo->id_segmento, tam_segm, hueco->direccion_memoria_disp);
        escribir_segmento_en_memoria(tam_segm, buffer, hueco->direccion_memoria_disp, hueco->tamanio_espacio_disp);
        
        hueco->direccion_memoria_disp += tam_segm;
        hueco->tamanio_espacio_disp -= tam_segm;
        free(buffer);


        pthread_mutex_lock(&mutex_estructuras_memoria);
        for(int j = 0; j < list_size(grupo->bloques); j++) {
            estructura_bloques* b_copia = list_get(grupo->bloques, j);
            // Usamos el índice original guardado en la copia para limpiar el array global
            int idx = b_copia->numero_de_bloque;
            array_de_bloques[idx].pid_process = -1;
        }
        pthread_mutex_unlock(&mutex_estructuras_memoria);
    }
    list_iterator_destroy(it_grupo_de_segm);


    list_destroy_and_destroy_elements(grupo_de_segmento, destruir_grupo_segmento);
    list_destroy_and_destroy_elements(lista_de_los_bloques, free);
}

bool comparar_por_parte(void* a, void* b) {
    estructura_bloques* blk1 = (estructura_bloques*) a;
    estructura_bloques* blk2 = (estructura_bloques*) b;
    return blk1->parte_segmento < blk2->parte_segmento;
}

void finalizacion_de_proceso(int pid){
    printf("dentro de finalizacion de proceso, pid: %d \n",pid);
    estructura_del_proceso* el_proceso = buscar_proceso(pid);
    printf("proceso encontrado, pid: %d \n",el_proceso->pid_proceso);
    estructura_del_segmento* el_segmento; 
    printf("eliminando segmentos del proceso, pid: %d \n",el_proceso->pid_proceso);
    while(!list_is_empty(el_proceso->segmentosss)){
        el_segmento = list_get(el_proceso->segmentosss, 0);
        printf("eliminando segmento, id: %d \n",el_segmento->id_segmento);
        // como eliminar Segmento elimina el elemento/segmento, me mueve el resto de ubicacion, es decir, si borro el que estaba en cero
        // el que estaba en 1 pasa ahora al lugar del 0, y si hago un iterador acá, se pone a mover al siguiente, por eso lo mejor es borrar el primer elemento
        //hasta que quede vacía
        eliminar_segmento(pid, el_segmento->id_segmento);
        printf("segmento eliminado\n");
    }
    printf("eliminando proceso de la lista, pid: %d \n",el_proceso->pid_proceso);
    pthread_mutex_lock(&mutex_estructuras_memoria);
    int indice_proceso = buscar_indice_del_proceso(pid);
    pthread_mutex_unlock(&mutex_estructuras_memoria);
    if(indice_proceso != -1) {
        printf("proceso encontrado en la lista, eliminando, pid: %d \n",el_proceso->pid_proceso);
        pthread_mutex_lock(&mutex_estructuras_memoria);
        list_remove_and_destroy_element(lista_de_procesos, indice_proceso, borrar_proceso);
        pthread_mutex_unlock(&mutex_estructuras_memoria);
        printf("proceso eliminado de la lista, pid: %d \n", pid);
    }
    pthread_mutex_lock(&mutex_estructuras_memoria);
    printf("antes del for, pid: %d \n",pid);
    for (int i=0;i<cantidad_de_bloques;i++){
        if (array_de_bloques[i].pid_process==pid){
            printf("eliminando bloque de swap, pid: %d, bloque: %d \n",pid,i);
            array_de_bloques[i].pid_process=-1;
            printf("bloque de swap eliminado, pid: %d, bloque: %d \n",pid,i);
        }
    }
    printf("post for, pid: %d \n",pid);
    pthread_mutex_unlock(&mutex_estructuras_memoria);
    log_info(logger, "Proceso finalizado correctamente, pid: %d \n",pid);
}

int buscar_indice_del_proceso(int pid_buscado){
    int index_a_remover = -1;
    int cantidad_procesos = list_size(lista_de_procesos);
    
    for(int i = 0; i < cantidad_procesos; i++) {
        estructura_del_proceso* proceso = list_get(lista_de_procesos, i);
        if(proceso->pid_proceso == pid_buscado) {
            index_a_remover = i;
            break;
        }
    }
    return index_a_remover;
}

void destruir_instruccion(t_instruccion* instr) {
    if (instr != NULL) {
        if (instr->parametros1 != NULL) free(instr->parametros1);
        if (instr->parametros2 != NULL) free(instr->parametros2);
        if (instr->parametros3 != NULL) free(instr->parametros3);
        free(instr);
    }
}

void borrar_proceso(void* elemento) {    
    estructura_del_proceso* proceso = (estructura_del_proceso*) elemento;        

    if (proceso->segmentosss != NULL) {        
        list_destroy(proceso->segmentosss);    }    
  
    if (proceso->instrucciones != NULL) {       
    list_destroy_and_destroy_elements(proceso->instrucciones, destruir_instruccion);  
    }
  
    if (proceso->registros != NULL) {       
    free(proceso->registros);    
    }    

    free(proceso);
}
bool ete_va_ante(estructura_bloques* bloque1, estructura_bloques* bloque2){
    if(bloque1->id_segmento < bloque2->id_segmento){
        return true;
    }
    else if(bloque1->id_segmento == bloque2->id_segmento && bloque1->parte_segmento < bloque2->parte_segmento){
        return true;
    }
    else{
        return false;
    }
    
}

int traduccion_log_to_fisica(int direccion_logica, estructura_del_proceso* proceso){
    t_list_iterator* iterador = list_iterator_create(proceso->segmentosss);
    estructura_del_segmento* segmento = list_iterator_next(iterador);

    while(list_iterator_has_next(iterador)){
        if(direccion_logica < segmento->tamanio_segmento){
            int direccion_fisica = segmento->base_direccion + direccion_logica;
            list_iterator_destroy(iterador);
            return direccion_fisica;
        }
        else{
            direccion_logica -= segmento->tamanio_segmento;
            segmento = list_iterator_next(iterador);
        }
    }
    list_iterator_destroy(iterador);
    return -1; 
}

void agregar_instruccion_a_paquete(t_paquete *paquete, t_instruccion *instruccion_nueva)
{
    agregar_a_paquete(paquete, instruccion_nueva->parametros1, strlen(instruccion_nueva->parametros1) + 1);

    if(strcmp(instruccion_nueva->parametros1,"NOOP")==0){}

    if (strcmp(instruccion_nueva->parametros1, "SET") == 0)
    {
        agregar_a_paquete(paquete, instruccion_nueva->parametros2, strlen(instruccion_nueva->parametros2) + 1);
        agregar_a_paquete(paquete, instruccion_nueva->parametros3, strlen(instruccion_nueva->parametros3) + 1);
    }
    if (strcmp(instruccion_nueva->parametros1, "SUM") == 0)
    {
        agregar_a_paquete(paquete, instruccion_nueva->parametros2, strlen(instruccion_nueva->parametros2) + 1);
        agregar_a_paquete(paquete, instruccion_nueva->parametros3, strlen(instruccion_nueva->parametros3) + 1);
    }
    if (strcmp(instruccion_nueva->parametros1, "SUB") == 0)
    {
        agregar_a_paquete(paquete, instruccion_nueva->parametros2, strlen(instruccion_nueva->parametros2) + 1);
        agregar_a_paquete(paquete, instruccion_nueva->parametros3, strlen(instruccion_nueva->parametros3) + 1);
    }
    if (strcmp(instruccion_nueva->parametros1, "MOV_IN") == 0)
    {
        agregar_a_paquete(paquete, instruccion_nueva->parametros2, strlen(instruccion_nueva->parametros2) + 1);
    }
    if (strcmp(instruccion_nueva->parametros1, "MOV_OUT") == 0)
    {
        agregar_a_paquete(paquete, instruccion_nueva->parametros2, strlen(instruccion_nueva->parametros2) + 1);
    }
    
    if (strcmp(instruccion_nueva->parametros1, "JNZ") == 0)
    {
        agregar_a_paquete(paquete, instruccion_nueva->parametros2, strlen(instruccion_nueva->parametros2) + 1);
        agregar_a_paquete(paquete, instruccion_nueva->parametros3, strlen(instruccion_nueva->parametros3) + 1);
    }
    if (strcmp(instruccion_nueva->parametros1, "STDOUT") == 0)
    {
        agregar_a_paquete(paquete, instruccion_nueva->parametros2, strlen(instruccion_nueva->parametros2) + 1);
        agregar_a_paquete(paquete, instruccion_nueva->parametros3, strlen(instruccion_nueva->parametros3) + 1);
    }
    if (strcmp(instruccion_nueva->parametros1, "STDIN") == 0)
    {
        agregar_a_paquete(paquete, instruccion_nueva->parametros2, strlen(instruccion_nueva->parametros2) + 1);
        agregar_a_paquete(paquete, instruccion_nueva->parametros3, strlen(instruccion_nueva->parametros3) + 1);
    }
    if (strcmp(instruccion_nueva->parametros1, "SLEEP") == 0)
    {
        agregar_a_paquete(paquete, instruccion_nueva->parametros2, strlen(instruccion_nueva->parametros2) + 1);
    }
    if (strcmp(instruccion_nueva->parametros1, "INIT_PROC") == 0)
    {
        agregar_a_paquete(paquete, instruccion_nueva->parametros2, strlen(instruccion_nueva->parametros2) + 1);
        agregar_a_paquete(paquete, instruccion_nueva->parametros3, strlen(instruccion_nueva->parametros3) + 1);
       
    }
    
    if (strcmp(instruccion_nueva->parametros1, "MUTEX_CREATE") == 0)
    {
        agregar_a_paquete(paquete, instruccion_nueva->parametros2, strlen(instruccion_nueva->parametros2) + 1);
    }
    if (strcmp(instruccion_nueva->parametros1, "MUTEX_LOCK") == 0)
    {
        agregar_a_paquete(paquete, instruccion_nueva->parametros2, strlen(instruccion_nueva->parametros2) + 1);
    }
    if (strcmp(instruccion_nueva->parametros1, "MUTEX_UNLOCK") == 0)
    {
        agregar_a_paquete(paquete, instruccion_nueva->parametros2, strlen(instruccion_nueva->parametros2) + 1);
    }
    if (strcmp(instruccion_nueva->parametros1, "MEM_ALLOC") == 0)
    {
        agregar_a_paquete(paquete, instruccion_nueva->parametros2, strlen(instruccion_nueva->parametros2) + 1);
        agregar_a_paquete(paquete, instruccion_nueva->parametros3, strlen(instruccion_nueva->parametros3) + 1);
    }
    if (strcmp(instruccion_nueva->parametros1, "MEM_FREE") == 0)
    {
        agregar_a_paquete(paquete, instruccion_nueva->parametros2, strlen(instruccion_nueva->parametros2) + 1);
        
    }
    if (strcmp(instruccion_nueva->parametros1, "COPY_MEM") == 0)
    {
        agregar_a_paquete(paquete, instruccion_nueva->parametros2, strlen(instruccion_nueva->parametros2) + 1);
        
    }
}

//
void agregar_void_a_paquete(t_paquete* p,void* contenido,int tamanio){
    p->buffer->stream=realloc(p->buffer->stream,p->buffer->size+tamanio);
    memcpy(p->buffer->stream+p->buffer->size,contenido,tamanio);
    p->buffer->size+=tamanio;
}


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
    k.puerto_memoria_sticky_control=config_get_string_value(config,"PUERTO_ESCUCHA_MEMORY_STICKY_CONTROL");
    k.script_base=config_get_string_value(config,"SCRIPTS_BASEPATH");
    k.compactacion_delay=config_get_string_value(config,"COMPACTION_DELAY");
    k.intruccion_delay=atoi(config_get_string_value(config,"INSTRUCTION_DELAY"));
    k.puerto_cpu=config_get_string_value(config,"PUERTO_CPU");
    k.ip_cpu=config_get_string_value(config,"IP_CPU");
    k.puerto_scheduler=config_get_string_value(config, "PUERTO_KERNEL_SCHEDULER");

    return k;
}
