#include <utils/hello.h>
#include <kernel.h>
t_log* logger;
t_log* logger_obligatorio;
t_config* config;
t_kernel kernel_scheduler;
bool se_compacto;
pthread_cond_t cond_block=PTHREAD_COND_INITIALIZER;
int conexion_memoria;   //La declaro globalmente para el resto de funciones
//variables temporales para el manejo de compactacion
pthread_mutex_t mutex_compactacion;
sem_t sem_compactacion;
t_list* procesos_desaoljados;
t_pcb*proceso_primero_compactado;
bool memoria_reservada_para_alloc_en_curso =false;
sem_t sem_respuesta_memoria;
int respuesta_memoria_global;
pthread_mutex_t mutex_comunicacion_memoria;
void* payload_memoria_global;
//int id_segmento_KM_MA;
//int tamanio_segmento_KM_MA;



int main(int argc, char* argv[]) {
    saludar("kernel_scheduler");
    
    logger=iniciar_logger(KERNEL_PLANI);
    logger_obligatorio=iniciar_logger(KERNEL_PLANI);
    config=config_create(argv[1]);
    
    //Aca va la t_kernel
    kernel_scheduler=iniciar_kernel();
    procesos_desaoljados=list_create();
    se_compacto=false;
    proceso_primero_compactado=NULL;
    //int conexion_io=realizar_handshake(kernel_scheduler.ip_io,kernel_scheduler.puerto_io,"KERNEL PLANIF","IO_TIPOX");
    conexion_memoria = realizar_handshake(kernel_scheduler.ip_kernel_memory,kernel_scheduler.puerto_memoria,"Kernel","Memoria");
    log_info(logger_obligatorio,"## Conectado a Kernel Memory \n");
    iniciar_planificacion();
    payload_memoria_global = NULL;

    crear_proceso_init(argv[2],0);
    
    iniciar_serv_io();

    iniciar_serv_cpu();
 
    
 
    
    
    
  
    

    sem_wait(&sem_termina_kernel);
    config_destroy(config);
    log_destroy(logger_obligatorio);
    log_destroy(logger);


    return 0;
}
//================================== SERVIDORES 

void iniciar_serv_io(){
   
    
    int socket_io=iniciar_servidor(kernel_scheduler.puerto_io);
    //printf("Servidor IO iniciado en puerto %s \n",kernel_scheduler.puerto_io);
    ///EEE depende el peor caso esd LEAN 
    //int conexion_IO = esperar_cliente(socket_io);
    //y dentro del hilo hay un esperar cliente
    // Hola bienvenido al tutorial de youtube hoy mi primera demencial pre senil 
    // Paso 1: anotarse a Soo 
    // Paso 2: recursarla 3 veces
    // Paso 2.4: aprobar el tp y repobrar los parciales
    // Paso 3: darte de baja y ser uber
    //tengo el FAT64 (usb killer) 
    pthread_t hilo_io_acepct;
    //printf("hilo creado, armando hilos\n");
    // NO ENTRA EN EL IO TIRA ERROR 
    pthread_create(&hilo_io_acepct,NULL,aceptar_io,(void *)(intptr_t)socket_io);

    pthread_detach(&hilo_io_acepct);
  
    // PROBA sino me mato pls! 
} 

void* aceptar_io(int socket_io){
    //printf("Esperando IO \n");
    while(1){
        //printf("dentro del while \n"); 
        t_io_k* io_a_conectada = malloc(sizeof(t_io_k));
        //printf("IO conectado con malloc \n");
        int conexion_io_n=esperar_cliente(socket_io);
        //printf("Conexion IO aceptada \n");
        int r =recibir_operacion(conexion_io_n);
        //printf("Operacion IO recibida %d \n",r);
        io_a_conectada->tipo_io =recibir_string(conexion_io_n);
        //printf("TIPO IO %s \n",io_a_conectada->tipo_io);
        io_a_conectada->conexion_io_k=conexion_io_n;
        //printf("conexion IO guardada \n");
        log_info(logger_obligatorio,"## IO de tipo %s Conectada \n",io_a_conectada->tipo_io);
        //Agrego a la lista de IO conect

        pthread_mutex_lock(&mutex_entrada_salida);
        list_add(lista_entrada_salida,io_a_conectada);
        pthread_mutex_unlock(&mutex_entrada_salida);


         pthread_t atiende_ios;
    
        pthread_create(&atiende_ios, NULL, (void*) ejecutar_entrada_salida,(void* ) io_a_conectada );
    
        pthread_detach(&atiende_ios);
    }
    return NULL;
}
void iniciar_serv_cpu(){
   
    int socket_cpu=iniciar_servidor(kernel_scheduler.puerto_cpu);
    int socket_inter=iniciar_servidor(kernel_scheduler.puerto_inter);
    odio_op* pcausa=malloc((sizeof(odio_op)));
    pcausa->sokete_dis=socket_cpu;
    pcausa->sokete_inter=socket_inter;
    pthread_t hilo_cpu_acepct;
    pthread_create(&hilo_cpu_acepct,NULL,(void*) aceptar_cpu,(void*) pcausa);
    pthread_detach(&hilo_cpu_acepct);
}

void* aceptar_cpu(void* sockete){

    odio_op* esta_locura=(odio_op*)sockete;

    while(1){
        //printf("Esperando CPU \n");
        int conexion_cpu_n=esperar_cliente(esta_locura->sokete_dis);
        int conexion_cpu_inter=esperar_cliente(esta_locura->sokete_inter);

        int r = recibir_operacion(conexion_cpu_n);
        uint32_t id_cpu = recibir_entero(conexion_cpu_n);
        log_info(logger_obligatorio,"## CPU %d Conectada \n",id_cpu);

        bool buscar_cpu_por_id(t_cpu_k* c){
            return c->id == id_cpu;
        }
         pthread_mutex_lock(&mutex_cpu);
         t_cpu_k* cpu_existente = list_find(lista_de_cpu, (void*)buscar_cpu_por_id);
         pthread_mutex_unlock(&mutex_cpu);

        if(cpu_existente == NULL){ //Asumimos DISPATCH
            t_cpu_k* cpu_conectada = malloc(sizeof(t_cpu_k));
            cpu_conectada->conexion_ks = conexion_cpu_n;
            cpu_conectada->conexion_interrupt = conexion_cpu_inter;
            cpu_conectada->id = id_cpu;
            cpu_conectada->ocupada = false;
            cpu_conectada->pid_actual = -1;
            cpu_conectada->pendiente_compactacion=false;
          
            pthread_mutex_lock(&mutex_cpu);
            list_add(lista_de_cpu, cpu_conectada);
            pthread_mutex_unlock(&mutex_cpu);
            sem_post(&sem_cpu_libre);
            log_info(logger, "## CPU %d - Conexion Dispatch recibida \n", id_cpu);

            pthread_t hilo_atiende_cpu_dispatch;

            //printf("pre hilo\n");

            pthread_create(&hilo_atiende_cpu_dispatch,NULL,(void*)recibir_cpu_dispatch,(void*) cpu_conectada);
            //printf("antes del detach\n");

            pthread_detach(&hilo_atiende_cpu_dispatch);
        }else {continue;
        }
    }
    return NULL;
}

//====================Atender CPU=====


void reasignar_misma_cpu(t_cpu_k* cpu, t_pcb* proceso) {
    cpu->pid_actual = proceso->pid;
    t_paquete* paquete = crear_paquete_op(EXEC);
    agregar_entero_a_paquete(paquete, proceso->pid);
    enviar_paquete(paquete, cpu->conexion_ks);
    eliminar_paquete(paquete);
     if(strcmp(kernel_scheduler.algoritmo_planificador,"RR")==0){
            iniciar_q_x_cpu(cpu,proceso->pid);
        }
        else if(strcmp(kernel_scheduler.algoritmo_planificador,"CMN")==0 && strcmp(colas_cmn[proceso->prioridad_actual]->algorit,"RR")==0){
            //printf("INICIO EL CLOCK \n");
             iniciar_q_x_cpu(cpu,(int*)proceso->pid);
            }
}


void* recibir_cpu_dispatch(void* arg){ //esto es el servidor
    //printf("entro a recibir cpu dispatch \n");
    t_cpu_k* cpu=(t_cpu_k*) arg;
    //printf("CPU %d conectada \n",cpu->id);
    int conexion=cpu->conexion_ks;
    //printf("conexion %d \n",conexion);
    bool cpu_encontrada = false;
    //printf("antes del while \n");
    //int codigo_operacion = recibir_operacion(conexion);
    ////printf("codigo operacion %d \n",codigo_operacion);
   

    while (1) {
        //printf("entro al while \n");
		int codigo_operacion = recibir_operacion(conexion);
        //printf("codigo operacion %d \n",codigo_operacion);
        if(codigo_operacion == -1){
            log_info(logger, "CPU %d desconectada \n", cpu->id);
            pthread_mutex_lock(&mutex_cpu);
            
            for(int i = 0; i < list_size(lista_de_cpu); i++){
                t_cpu_k* c = list_get(lista_de_cpu, i);
                if(c->id == cpu->id){
                    t_cpu_k* cpu_remov = list_remove(lista_de_cpu, i);
                    free(cpu_remov);
                    cpu_encontrada = true;
                    break;
                }
            }
            pthread_mutex_unlock(&mutex_cpu);
            if(!cpu_encontrada){
                log_warning(logger, "No se encontró la CPU %d en la lista \n", cpu->id);
            }
            break;
        }
    
        switch (codigo_operacion) {
            case INIT_PROC:
                //printf("Recibi el keke \n");
        
                t_list * archivo_prioridad= recibir_string_2enteros(conexion);
                
                //printf("Tamanio del archivo %d \n",list_size(archivo_prioridad));

                char* archivo=list_get(archivo_prioridad,0);
                //printf("archivo recibido %s \n",archivo);
                int prioridad= (int)(uintptr_t)list_get(archivo_prioridad,1);
                //printf("prioridad recibida %d \n",prioridad);
                int _=list_get(archivo_prioridad,2);
                
                //printf("me llego el init_proc con prioridad %d con el pid %d",prioridad,_);

                t_pcb* proceso=crear_pcb(archivo,prioridad);

            
                //printf("antes del mutex \n");
                pthread_mutex_lock(&mutex_cola_new);
                
                list_add(cola_new,proceso);    
                //printf("Agregue a la cola new el proceso \n");
                pthread_mutex_unlock(&mutex_cola_new);
                list_destroy(archivo_prioridad);
                free(archivo);
                sem_post(&sem_procesos_en_new);
                
                break;
            case EXIT:
               
               
                int numero_pid = recibir_entero(conexion);
                 //printf("Caso EXIT %d \n",numero_pid);
                 bool buscar_pcb_x_pid_nigga(t_pcb* p1){
                    return p1->pid==numero_pid;
                }
                //printf("Recibí el PID \n");
               
                pthread_mutex_lock(&mutex_cola_exec);
                //printf("dentro del mutex caquita\n");
                t_pcb* proceso_a_exit = list_remove_by_condition(cola_exec, buscar_pcb_x_pid_nigga);
                //t_pcb* proceso_a_exit = NULL;

                // Búsqueda segura manual (evita bugs de funciones anidadas)
                /*for(int i = 0; i < list_size(cola_exec); i++) {
                    t_pcb* p = list_get(cola_exec, i);
                    if(p->pid == numero_pid) {
                        proceso_a_exit = list_remove(cola_exec, i);
                        break;
                    }
                }*/

        
                pthread_mutex_unlock(&mutex_cola_exec);
                
                //printf("Salí de la seccion critica \n");
                //Poner LOG de exec a exit
                pthread_mutex_lock(&mutex_cola_exit);
                list_add(cola_exit, proceso_a_exit);
                pthread_mutex_unlock(&mutex_cola_exit);
                log_info(logger_obligatorio,"## (%d) Proceso pasa del estado EXEC al estado EXIT \n",proceso_a_exit->pid);
                /*
                t_paquete* paquete_fin_proceso = crear_paquete_op(FINALIZACION_DE_PROCESO);
                //printf("Paquete fin proceso creado\n");    
                agregar_entero_a_paquete(paquete_fin_proceso,numero_pid);
                //printf("Entero agregado al paquete\n");    
                enviar_paquete(paquete_fin_proceso, conexion_memoria);
                //printf("ACABO DE ENVIAR %d \n", conexion_memoria);
                    
                eliminar_paquete(paquete_fin_proceso);*/
                    
                sem_post(&sem_listos_para_exit);
                    
                liberar_cpu(cpu);
                    /* else {
                        log_error(logger, "El proceso PID %d no fue encontrado en EXEC al hacer EXIT", numero_pid);
                    }

                    liberar_cpu(cpu);*/
            
                break;
            case INTERRUPCION:
                int pid_devuelto = recibir_entero(conexion);
                // Lo comento para no borrar -> manejar_fin_quantum(pid);

                //Buscar PID en EXEC
                bool buscar_pcb_x_pid_rr(t_pcb* pr_x){
                    return pr_x->pid == pid_devuelto;
                }

                pthread_mutex_lock(&mutex_cola_exec);
                t_pcb* proceso_rr = list_remove_by_condition(cola_exec, buscar_pcb_x_pid_rr);
                pthread_mutex_unlock(&mutex_cola_exec);
                if(proceso_rr!=NULL){
                //PONER LOG
                log_info(logger_obligatorio, "## (%d) - Desalojado por fin de quantum \n", proceso_rr->pid);
                pthread_mutex_lock(&mutex_compactacion);
                if (se_compacto&&proceso_primero_compactado!=NULL)
                {  
                    
                    if( proceso_rr->pid==proceso_primero_compactado->pid&&cpu->pendiente_compactacion){
                        sem_post(&sem_compactacion);
                    }
                    else{
                    list_add(procesos_desaoljados,proceso_rr);
                    sem_post(&sem_compactacion);}
                    
                }else {
                    //Encolar nuevamente
                    agregar_proceso_a_ready(proceso_rr);
                }
                pthread_mutex_unlock(&mutex_compactacion);

                
        

                //Liberar CPU
                liberar_cpu(cpu);
                

                }
                break;
            case MUTEX_CREATE:
                t_list*pr_m_created= recibir_string_entero(conexion);
                char* recurso_create = list_get(pr_m_created,0);
                int pid_qpidio_syscall=list_get(pr_m_created,1);
                t_mutex_k * n_mutex=malloc(sizeof(t_mutex_k));
                n_mutex->nombre=strdup(recurso_create);
                free(recurso_create);
                list_destroy((pr_m_created));
                n_mutex->estado=1;
                n_mutex->p_blocked=list_create();
                
                pthread_mutex_lock(&mutex_lista_mutex);

                list_add(lista_mutex,n_mutex);

                pthread_mutex_unlock(&mutex_lista_mutex);

                log_info(logger_obligatorio,"## (%d) - Solicitó syscall: MUTEX_CREATE \n",cpu->pid_actual);
                
                bool pid_busqueda(t_pcb* p_mc){
                    return p_mc->pid == cpu->pid_actual;
                }
                pthread_mutex_lock(&mutex_cola_exec);
                t_pcb* p_ejecutand=list_find(cola_exec,pid_busqueda);
                pthread_mutex_unlock(&mutex_cola_exec);
                if(p_ejecutand!=NULL){
                
                    reasignar_misma_cpu(cpu,p_ejecutand);
                   
                }
            break; 
        
            case MUTEX_LOCK:
                t_list* recurso__pid=recibir_string_entero(conexion);
                char* recurso=list_get(recurso__pid,0);
                int pid=list_get(recurso__pid,1);
                bool es_actual(t_pcb* p_de_list){return p_de_list->pid==cpu->pid_actual;} 

                pthread_mutex_lock(&mutex_cola_exec);
                t_pcb* proceso_actual=list_find(cola_exec,es_actual);
                pthread_mutex_unlock(&mutex_cola_exec);
                
                
                
                log_info(logger_obligatorio,"## (%d) - Solicitó syscall: MUTEX_LOCK \n",cpu->pid_actual);
                pthread_mutex_lock(&mutex_lista_mutex);
                t_mutex_k*mutex = buscar_mutex_n(recurso);
                pthread_mutex_unlock(&mutex_lista_mutex);
                free(recurso);
                list_destroy(recurso__pid);
                if(mutex->estado){
                    mutex->estado=0;
                    mutex->proceso_propietario=proceso_actual;
                    log_info(logger_obligatorio,"## (%d)  Toma el Mutex %s \n",proceso_actual->pid,mutex->nombre);
                    reasignar_misma_cpu(cpu,proceso_actual);
                    break;
                }
            
                else {
                t_pcb* prop=mutex->proceso_propietario;
                
                pthread_mutex_lock(&mutex_cola_exec);
                proceso_actual=list_remove_by_condition(cola_exec,es_actual);
                pthread_mutex_unlock(&mutex_cola_exec);
                
                if(proceso_actual!=NULL){

                list_add(mutex->p_blocked,proceso_actual);

                    pthread_mutex_lock(&mutex_cola_block);

                    list_add(cola_block, proceso_actual);

                    pthread_mutex_unlock(&mutex_cola_block);

                    pthread_cond_signal(&cond_block);

                    proceso_actual->tiempo_block = temporal_create();
                    if(prop!=NULL){
                        log_info(logger_obligatorio, "DEBUG: dueño PID %d prio %d, solicitante PID %d prio %d",
                         prop->pid, prop->prioridad_actual, proceso_actual->pid, proceso_actual->prioridad_actual);
                    if(prop->prioridad_actual>proceso_actual->prioridad_actual){
                        cambiar_prioridad_proceso(prop,proceso_actual->prioridad_actual);
                        reubicar_proceso_en_ready(prop);
                    }
                  }
                    
                    log_info(logger_obligatorio,"## (%d) Pasa del estado EXEC al estado BLOCK \n",cpu->pid_actual);
                    liberar_cpu(cpu);
                // pthread_mutex_unlock(&mutex_lista_mutex);
                }
                }
                
                
                break;
            case MUTEX_UNLOCK:

                t_list* recurso_con_pid_desbloqueado=recibir_string_entero(conexion);

                char* recurso_ = list_get(recurso_con_pid_desbloqueado,0);
                int pipito=list_get(recurso_con_pid_desbloqueado,1);
                pthread_mutex_lock(&mutex_lista_mutex);

                t_mutex_k* mutex_paraLiberar = buscar_mutex_n(recurso_);

                pthread_mutex_unlock(&mutex_lista_mutex);

                free(recurso_);
                list_destroy(recurso_con_pid_desbloqueado);
                bool es_actual_(t_pcb* p_m_lock) { return p_m_lock->pid == cpu->pid_actual;}

                pthread_mutex_lock(&mutex_cola_exec);

                t_pcb* proceso_liberador = list_find(cola_exec, (void*)es_actual_);

                pthread_mutex_unlock(&mutex_cola_exec);

                if (mutex_paraLiberar->estado || mutex_paraLiberar->proceso_propietario != proceso_liberador) {
                log_error(logger, "Intento de liberar mutex %s no poseído por el proceso %d \n", mutex_paraLiberar->nombre, cpu->pid_actual);
                liberar_cpu(cpu);
                break;
                }
                log_info(logger_obligatorio,"## (%d) - Solicitó syscall: MUTEX_UNLOCK \n",cpu->pid_actual);
                log_info(logger_obligatorio, "## (%d) Libera el Mutex %s \n", cpu->pid_actual, mutex_paraLiberar->nombre);

    
                if (!list_is_empty(mutex_paraLiberar->p_blocked)) {
        
                    t_pcb* despertado = list_remove(mutex_paraLiberar->p_blocked, 0);
                    bool es_despertado(t_pcb* p_de_lista_mlock) { return p_de_lista_mlock->pid == despertado->pid; }
            
                    pthread_mutex_lock(&mutex_cola_block);
                    t_pcb* p_va_despertarse = list_remove_by_condition(cola_block, es_despertado);
                    pthread_mutex_unlock(&mutex_cola_block);

            if (p_va_despertarse) {

                if (p_va_despertarse->tiempo_block != NULL) {
                    temporal_destroy(p_va_despertarse->tiempo_block);
                    p_va_despertarse->tiempo_block = NULL;
                }
                uint32_t nueva_prioridad=recalcular_prioridad_propietario(p_va_despertarse);
                if(p_va_despertarse->prioridad_actual!=nueva_prioridad){
                    cambiar_prioridad_proceso(p_va_despertarse,nueva_prioridad);
                }
                mutex_paraLiberar->proceso_propietario = p_va_despertarse;
                mutex_paraLiberar->estado = 0; 
                agregar_proceso_a_ready(p_va_despertarse);
                //recalcular_prioridad_propietario
                log_info(logger_obligatorio, "## (%d) Finalizó espera de mutex y pasa a READY \n", p_va_despertarse->pid);
                log_info(logger_obligatorio,"## (%d) Pasa del estado BLOCK al estado READY \n", p_va_despertarse->pid);

            } else {
            
                pthread_mutex_lock(&mutex_cola_susp_block);

                t_pcb* p_suspblock = list_remove_by_condition(cola_susp_block, es_despertado);

                pthread_mutex_unlock(&mutex_cola_susp_block);

                if (p_suspblock) {// si rinde a las 11:30 
                    if(p_suspblock->timestamp_susp == 0){
                        p_suspblock->timestamp_susp = obtener_timestamp_actual();
                    }

                    pthread_mutex_lock(&mutex_cola_susp_ready);

                    list_add(cola_susp_ready, p_suspblock);

                    pthread_mutex_unlock(&mutex_cola_susp_ready);

                    log_info(logger_obligatorio, "## (%d) Finalizó espera de mutex y pasa a SUSP. READY \n", p_suspblock->pid);
                    log_info(logger_obligatorio,"## (%d) pasa del estado EXEC al estado SUSP. READY \n", p_suspblock->pid);


                    sem_post(&sem_hay_block_a_suspReady);
                    mutex_paraLiberar->proceso_propietario=p_suspblock;
                    mutex_paraLiberar->estado=0;
                }
            }
            
                 }else{
                    mutex_paraLiberar->estado=1;
                    mutex_paraLiberar->proceso_propietario=NULL;
                    }
                
             pthread_mutex_unlock(&mutex_lista_mutex);
            if(proceso_liberador!=NULL){
                uint32_t prioridad_de_pepe=recalcular_prioridad_propietario(proceso_liberador);
                //log_info(logger_obligatorio, "LIBERADOR: PID %d, prioridad ANTES %d, DESPUES %d, BASE %d \n",
                /*proceso_liberador->pid,
                proceso_liberador->prioridad_actual,
                prioridad_de_pepe,
                proceso_liberador->prioridad_base);
                if(prioridad_de_pepe!= proceso_liberador->prioridad_actual){
                        
                        cambiar_prioridad_proceso(proceso_liberador, prioridad_de_pepe);
                        reubicar_proceso_en_ready(proceso_liberador);
                }*/
				cambiar_prioridad_proceso(proceso_liberador, prioridad_de_pepe);
               	reubicar_proceso_en_ready(proceso_liberador);
                reasignar_misma_cpu(cpu,proceso_liberador);
            }
               
                break;
            /*case MEM_ALLOC:
                //printf("entro al caso MEM_ALLOC \n");
                t_list* id_seg_tam=recibir_2enteros(conexion);
                //printf("recibi los enteros \n");
                int pid_pre_compactacion=cpu->pid_actual;
                //printf("pid_pre_compactacion \n");
                int id_segmento_KM_MA = (int)(uintptr_t)list_get(id_seg_tam,0);
                int tamanio_segmento_KM_MA = (int)(uintptr_t)list_get(id_seg_tam,1);
                //printf("id %d tam %d \n",id_segmento_KM_MA,tamanio_segmento_KM_MA);
                bool es_estePID(t_pcb* p){return p->pid== cpu->pid_actual;}
                //printf("antes del mutex \n");   
                pthread_mutex_lock(&mutex_cola_exec);
                t_pcb * proceso_actual__ =list_remove_by_condition(cola_exec,es_estePID);
                //printf("proceso_actual");
                pthread_mutex_unlock(&mutex_cola_exec);
                //printf("despues del mutex \n");
                if(proceso_actual__){
                    //printf("hay proceso actual \n");
                    list_destroy(id_seg_tam);
                    
                    proceso_primero_compactado=proceso_actual__;
                    //printf("armando paquete de creacion de segmento \n");
                    t_paquete* paque=crear_paquete_op(CREACION_DE_SEGMENTO);

                    agregar_entero_a_paquete(paque,proceso_actual__->pid);
                    
                    agregar_entero_a_paquete(paque,id_segmento_KM_MA);

                    agregar_entero_a_paquete(paque,tamanio_segmento_KM_MA);
                   
                    //printf("Blindamos para que nadie mas hable con memo ochoa \n");

                    //printf("operacion que recibe antes del logger de mem_alloc %d \n",respuesta_memoria_global);
                   
                    pthread_mutex_lock(&mutex_comunicacion_memoria);

                    enviar_paquete(paque,conexion_memoria);
                    //printf("enviando paquetito\n");
                    
                    eliminar_paquete(paque); 
                    log_info(logger_obligatorio,"## (%d) - Solicitó syscall: MEM_ALLOC \n",cpu->pid_actual);
                    
                    //printf("solicitud de compactacion OK el numero deberia ser 46 para compactar robado sin utilizar en solicitud_variable: %d\n", respuesta_memoria_global);
                    
                    sem_wait(&sem_respuesta_memoria);

                    int solicitud_de_Compactacion_OK = respuesta_memoria_global;
                    
                    pthread_mutex_unlock(&mutex_comunicacion_memoria);

                    //printf("solicitud de compactacion OK el numero deberia ser 46 para compactar por entrar al if : %d\n", solicitud_de_Compactacion_OK);
                    
                    ////printf("entrando al elif del MEM ALLOC desde aca en KS\n");
                    if (solicitud_de_Compactacion_OK==OK){
                        agregar_proceso_a_ready(proceso_actual__); 
                        log_info(logger_obligatorio,"## (%d) Pasa del estado EXECT al estado READY \n",cpu->pid_actual);
                        /*t_paquete* paquete_para_cpu = crear_paquete_op(OK);
                        enviar_paquete(paquete_para_cpu,conexion);
                        //printf("paquete OK enviado a CPU para continuar con las instrucciones :3 \n");
                        eliminar_paquete(paquete_para_cpu);*
                        liberar_cpu(cpu);
                       break;
                        }
                    else{
                        pthread_mutex_lock(&mutex_cola_exit);
                        list_add(cola_exit,proceso_actual__);
                        pthread_mutex_unlock(&mutex_cola_exit);
                        
                        log_info(logger_obligatorio,"## (%d) Pasa del estado EXECT al estado EXIT \n",cpu->pid_actual);
                        log_info(logger_obligatorio,"## (%d) Finalizo su ejecucción con motivo de SEGFAULT \n",cpu->pid_actual);

                        sem_post(&sem_listos_para_exit);
                        liberar_cpu(cpu);
                    }
                   
                }
                break;*/
            case MEM_ALLOC:
                //printf("entro al caso MEM_ALLOC \n");
                memoria_reservada_para_alloc_en_curso=true;
                t_list* id_seg_tam=recibir_2enteros(conexion);
                //printf("recibi los enteros \n");
                int pid_pre_compactacion=cpu->pid_actual;
                //printf("pid_pre_compactacion \n");
                int id = (int)(uintptr_t)list_get(id_seg_tam,0);

                int tam = (int)(uintptr_t)list_get(id_seg_tam,1);
                //printf("id %d tam %d \n",id,tam);

                list_destroy(id_seg_tam);
                bool es_estePID(t_pcb* p){return p->pid== cpu->pid_actual;}
                //printf("antes del mutex \n");   
                pthread_mutex_lock(&mutex_cola_exec);
                t_pcb * proceso_actual__ =list_find(cola_exec,es_estePID);
                //printf("proceso_actual");
                pthread_mutex_unlock(&mutex_cola_exec);
                //printf("despues del mutex \n");
                if(proceso_actual__){
                    //printf("hay proceso actual \n");
                    

                    proceso_primero_compactado=proceso_actual__;
                    //printf("armando paquete de creacion de segmento \n");
                    t_paquete* paque=crear_paquete_op(CREACION_DE_SEGMENTO);

                    agregar_entero_a_paquete(paque,proceso_actual__->pid);

                    agregar_entero_a_paquete(paque,id);

                    agregar_entero_a_paquete(paque,tam);

                    //printf("Blindamos para que nadie mas hable con memo ochoa \n");
                    while(sem_trywait(&sem_respuesta_memoria) == 0);
                    //printf("operacion que recibe antes del logger de mem_alloc %d \n",respuesta_memoria_global);

                    pthread_mutex_lock(&mutex_comunicacion_memoria);

                    enviar_paquete(paque,conexion_memoria);
                    //printf("enviando paquetito\n");

                    eliminar_paquete(paque); 
                    log_info(logger_obligatorio,"## (%d) - Solicitó syscall: MEM_ALLOC \n",cpu->pid_actual);

                    
                    //printf("solicitud de compactacion OK el numero deberia ser 46 para compactar : %d\n", respuesta_memoria_global);
                    
                    sem_wait(&sem_respuesta_memoria);
                    //int solicitud_de_Compactacion_OK= recibir_operacion(conexion_memoria);

                    int solicitud_de_Compactacion_OK = respuesta_memoria_global;
                    
                    pthread_mutex_unlock(&mutex_comunicacion_memoria);

                    //printf("solicitud de : %d\n", solicitud_de_Compactacion_OK);
                    
                    if (solicitud_de_Compactacion_OK==COMPACTAR){

                        log_info(logger_obligatorio,"## Inicio de compactación \n");

                        //printf("INICIA LA COMPACTACION \n");

                        pthread_mutex_lock(&mutex_compactacion);
                        se_compacto=true;
                        pthread_mutex_unlock(&mutex_compactacion);

                        int  cpus_ocupadas=0;

                        //Saco las cps que estan en exec por medio de una interrupcion
                        pthread_mutex_lock(&mutex_cpu);
                        t_list_iterator* it_cpu=list_iterator_create(lista_de_cpu);

                        while(list_iterator_has_next(it_cpu)){
                            t_cpu_k* cpu_iterada=list_iterator_next(it_cpu);


                            if(cpu_iterada->ocupada && cpu_iterada->id!=cpu->id){
                                cpus_ocupadas++;
                                cpu_iterada->pendiente_compactacion = true;
                                //printf(" MANDO A una INTERRUPCION A LAS CPUs \n ");
                                enviar_interrupcion_rr(cpu_iterada,cpu_iterada->pid_actual);
                            }
                           // if(cpu->ocupada){
                            //    cpus_ocupadas++;
                             //   cpu->pendiente_compactacion=true;
                              //  enviar_interrupcion_rr(cpu,cpu->pid_actual);
                            //}
                        }
                        list_iterator_destroy(it_cpu);


                        pthread_mutex_unlock(&mutex_cpu);

                        for (int i = 0; i < cpus_ocupadas; i++) {
                            sem_wait(&sem_compactacion);
                        }

                        //printf(" Le mande OK DESALOJO  \n ");

                        t_paquete* ok_desa=crear_paquete_op(OK_DESALOJO);
                        enviar_paquete(ok_desa,conexion_memoria);
                        eliminar_paquete(ok_desa);

                        sem_wait(&sem_respuesta_memoria);
                        int fin = respuesta_memoria_global;
                        pthread_mutex_unlock(&mutex_comunicacion_memoria);

                        // int fin=recibir_operacion(conexion_memoria);

                        if (fin==FIN_COMPACTACION)
                        {
                            log_info(logger,"## Fin de compactación \n");
                            //sem_post(&sem_hay_block_a_suspReady);
                        }

                        //
                        t_paquete* crear_seg2=crear_paquete_op(CREACION_DE_SEGMENTO);
                        agregar_entero_a_paquete(crear_seg2,proceso_primero_compactado->pid);

                        agregar_entero_a_paquete(crear_seg2,id);

                        agregar_entero_a_paquete(crear_seg2,tam);
                        pthread_mutex_lock(&mutex_comunicacion_memoria);
                        enviar_paquete(crear_seg2,conexion_memoria);

                        eliminar_paquete(crear_seg2);

                        sem_wait(&sem_respuesta_memoria);
                        int f_ok=respuesta_memoria_global;
                        //printf("holisssss %d\n",f_ok);
                        pthread_mutex_unlock(&mutex_comunicacion_memoria);
                        if (f_ok==OK)
                        {
                            if(strcmp(kernel_scheduler.algoritmo_planificador,"CMN")==0 && colas_cmn!=NULL){
                                int prioridad = proceso_primero_compactado->prioridad_actual;
                                if (prioridad < niveles_cola) {
                                    pthread_mutex_lock(&colas_cmn[prioridad]->mutex_cola);
                                    list_add_in_index(colas_cmn[prioridad]->cola_procesos, 0, proceso_primero_compactado);
                                    pthread_mutex_unlock(&colas_cmn[prioridad]->mutex_cola);
                                    log_info(logger, "Compactación: reinsertado PID %d en cola CMN prioridad %d (frente)", proceso_primero_compactado->pid, prioridad);
                                }
                            } 
                            else {
                                pthread_mutex_lock(&mutex_cola_ready);
                                list_add_in_index(cola_ready, 0, proceso_primero_compactado);
                                pthread_mutex_unlock(&mutex_cola_ready);
                            } 

                            sem_post(&sem_esperando_en_ready);
                            sem_post(&sem_listos_para_exec);
                            if (fin == FIN_COMPACTACION) {
                                sem_post(&sem_hay_block_a_suspReady);
                }
                            }

                        pthread_mutex_lock(&mutex_compactacion);
                        t_list_iterator* it2 = list_iterator_create(procesos_desaoljados);
                        //printf("Por entrar al reinsertado de elementos a la lista \n");
                        while (list_iterator_has_next(it2)) {
                                        t_pcb* p = list_iterator_next(it2);
                                        // Insertar al principio según algoritmo
                                        if (strcmp(kernel_scheduler.algoritmo_planificador, "CMN") == 0 && colas_cmn!=NULL) {
                                        // Insertar en la cola de su prioridad (índice 0)
                                        int prioridad = p->prioridad_actual;
                                        if (prioridad < niveles_cola) {
                                        pthread_mutex_lock(&colas_cmn[prioridad]->mutex_cola);
                                        list_add_in_index(colas_cmn[prioridad]->cola_procesos, 0, p);
                                        pthread_mutex_unlock(&colas_cmn[prioridad]->mutex_cola);
                                        }
                                        } else 
                                        {
                                        // FIFO o RR los paso a ready 
                                        pthread_mutex_lock(&mutex_cola_ready);
                                        list_add_in_index(cola_ready, 0, p);
                                        pthread_mutex_unlock(&mutex_cola_ready);
                                        }
                                        sem_post(&sem_esperando_en_ready);
                                        sem_post(&sem_listos_para_exec);
                            }
                        list_iterator_destroy(it2);
                        list_clean(procesos_desaoljados); 
                        se_compacto = false;
                        pthread_mutex_unlock(&mutex_compactacion);

                        proceso_primero_compactado=NULL;
                        log_info(logger_obligatorio,"## (%d) Pasa del estado EXEC al estado READY \n", cpu->pid_actual);
                        liberar_cpu(cpu);
                            
                        }
                    ////printf("entrando al elif del MEM ALLOC desde aca en KS\n");
                    else if (solicitud_de_Compactacion_OK==OK){
                        pthread_mutex_unlock(&mutex_comunicacion_memoria);
                        
                        /*t_paquete* paquete_para_cpu = crear_paquete_op(OK);
                        enviar_paquete(paquete_para_cpu,conexion);
                        //printf("paquete OK enviado a CPU para continuar con las instrucciones :3 \n");
                        eliminar_paquete(paquete_para_cpu);*/
                         reasignar_misma_cpu(cpu,proceso_actual__);
                        
                        }
                    else{
                        pthread_mutex_unlock(&mutex_comunicacion_memoria);
                        pthread_mutex_lock(&mutex_cola_exit);
                        list_add(cola_exit,proceso_actual__);
                        pthread_mutex_unlock(&mutex_cola_exit);

                        log_info(logger_obligatorio,"## (%d) Pasa del estado EXECT al estado EXIT \n",cpu->pid_actual);
                        log_info(logger_obligatorio,"## (%d) Finalizo su ejecucción con motivo de SEGFAULT \n",cpu->pid_actual);

                        sem_post(&sem_listos_para_exit);
                         liberar_cpu(cpu);
                    }

                }
                 memoria_reservada_para_alloc_en_curso = false;
                break;
            case MEM_FREE:
                int segmento= recibir_entero(conexion);
                log_info(logger_obligatorio,"## (%d) - Solicitó syscall: MEM_FREE \n",cpu->pid_actual);


                t_paquete* paquete_mem=crear_paquete_op(ELIMINACION_DE_SEGMENTO);
                //printf("se creo el paquete de eliminacion de segmento a KM\n");
                agregar_entero_a_paquete(paquete_mem,cpu->pid_actual);
                //printf("proceso: %d\n",cpu->pid_actual );
                agregar_entero_a_paquete(paquete_mem,segmento);
                printf("id del segmento a borrar es: %d\n", segmento);

                pthread_mutex_lock(&mutex_comunicacion_memoria);
                enviar_paquete(paquete_mem, conexion_memoria);
                eliminar_paquete(paquete_mem);

                sem_wait(&sem_respuesta_memoria);
                int r_free = respuesta_memoria_global;
                pthread_mutex_unlock(&mutex_comunicacion_memoria);

                if (r_free != OK) {
                    log_error(logger, "Error al eliminar segmento %d en KM para PID %d\n", segmento, cpu->pid_actual);
                }

                sem_post(&sem_hay_block_a_suspReady);
                break;    
            case SLEEP:
                
               
                t_list* tiempo_pid = recibir_2enteros(conexion);
                int tiempo =list_get(tiempo_pid,0);
                int kekito=list_get(tiempo_pid,1);
                t_io_k* io = buscar_io("SLEEP");
                
                //printf("encontre el io\n");
                
                list_destroy(tiempo_pid);
                //t_pcb* proceso_a_bloquear;
                bool es_estePID___(t_pcb* p){return p->pid== cpu->pid_actual;};

                pthread_mutex_lock(&mutex_cola_exec);
                t_pcb* proceso_a_bloquear = list_remove_by_condition(cola_exec, es_estePID___);
                pthread_mutex_unlock(&mutex_cola_exec);
                proceso_a_bloquear->tiempo_block = temporal_create();

                log_info(logger_obligatorio,"## (%d) - Solicitó syscall: SLEEP \n",kekito);
                pthread_mutex_lock(&mutex_cola_block);
                list_add(cola_block,proceso_a_bloquear);
                pthread_mutex_unlock(&mutex_cola_block);
                pthread_cond_signal(&cond_block);
                
                
                

                log_info(logger_obligatorio,"## (%d) Pasa del estado EXEC al estado BLOCK \n",cpu->pid_actual);
                
                liberar_cpu(cpu);

                t_paquete* paquete_sleep = crear_paquete_op(SLEEP);
                
                agregar_entero_a_paquete(paquete_sleep,kekito);

                agregar_entero_a_paquete(paquete_sleep,tiempo);

                enviar_paquete(paquete_sleep,io->conexion_io_k);

                eliminar_paquete(paquete_sleep);
                
                break;
            case SEG_FAULT:
                //printf("CPU ME ENVIO SEG_FAULT \n");
                int pepito_pid=recibir_entero(conexion);
                bool pid_de_pepito(t_pcb*pr_executand){
                    return pr_executand->pid==pepito_pid;
                }
                
                pthread_mutex_lock(&mutex_cola_exec);
                t_pcb* proceso_seg=list_remove_by_condition(cola_exec,pid_de_pepito);
                pthread_mutex_unlock(&mutex_cola_exec);

                
                //log_error(logger_obligatorio,"Error al leer memoria para STDOUT, Finalizando Proceso %d \n",proceso_seg->pid);
                log_info(logger_obligatorio,"## (%d) Finalizo su ejecucion con movito de SEGFAULT \n",pepito_pid);
                pthread_mutex_lock(&mutex_cola_exit);
                list_add(cola_exit,proceso_seg);
                pthread_mutex_unlock(&mutex_cola_exit);
                sem_post(&sem_listos_para_exit);
                liberar_cpu(cpu);
            break;
            case STDIN:
                //printf("BUSCO SI EXISTE STDIN SINO F\n");
                t_io_k* io_ = buscar_io("STDIN");

                
            
                //printf("entraré a STDIN\n");


                t_list*  tam_leer_y_dr_fis= recibir_3enteros(conexion);
                //printf(" size del cpu es %d\n",list_size(tam_leer_y_dr_fis));
                uint32_t tam_leer= list_get(tam_leer_y_dr_fis,0);
                
                uint32_t dr_fis= list_get(tam_leer_y_dr_fis,1);

                uint32_t pid__ = list_get(tam_leer_y_dr_fis,2);
                //printf("los valorees son: tam a leer %d, dir fis: %d, pid: %d \n", tam_leer, dr_fis, pid__);
                list_destroy(tam_leer_y_dr_fis);



                ///PROCESO DE EXECT TO BOLOCK
                bool buscar_pcb_x_pid__(t_pcb* p1){
                    //printf("dentro del bool de stdin \n");
                    return p1->pid==pid__;
                }
                
                pthread_mutex_lock(&mutex_cola_exec);
                //printf("dentro del mutex de stdin\n");
                t_pcb* proceso_a_bloquear_ = list_remove_by_condition(cola_exec,buscar_pcb_x_pid__);
                //printf("obtenido el proceso a bloquear\n");
                pthread_mutex_unlock(&mutex_cola_exec);

                //Verificar que el IO está conectado
                if(io_ ==NULL){
                    log_error(logger, "No hay IO de tipo STDIN conectado \n");
                    pthread_mutex_lock(&mutex_cola_exit);
                    list_add(cola_exit, proceso_a_bloquear_);
                    pthread_mutex_unlock(&mutex_cola_exit);
                    
                    sem_post(&sem_listos_para_exit);
                    liberar_cpu(cpu);
                    break;
                }
                proceso_a_bloquear_->dir_fisica=dr_fis;
                proceso_a_bloquear_->max_stdin=tam_leer;
                //printf("DIR fiscisa: %d, MAX_STDIN %d \n", proceso_a_bloquear_->dir_fisica,tam_leer );
                
                


                log_info(logger_obligatorio,"## (%d) - Solicitó syscall: STDIN \n",cpu->pid_actual);

                proceso_a_bloquear_->tiempo_block=temporal_create();
                //printf("el temporal create de stdin\n");
                pthread_mutex_lock(&mutex_cola_block);
                
                list_add(cola_block,proceso_a_bloquear_);
                //printf("proceso a bloquear agregado a cola de block\n");
                pthread_mutex_unlock(&mutex_cola_block);
                pthread_cond_signal(&cond_block);
                
                log_info(logger_obligatorio,"## (%d) Pasa del estado EXEC al estado BLOCK \n",cpu->pid_actual);

                
            
                //GESTION IO
                

                t_paquete* paquete_io = crear_paquete_op(STDIN);
    
                agregar_entero_a_paquete(paquete_io,cpu->pid_actual);
                
                agregar_enterou32_a_paquete(paquete_io,tam_leer);
                
                enviar_paquete(paquete_io,io_->conexion_io_k);
                
                eliminar_paquete(paquete_io);

                liberar_cpu(cpu);

                break;
            case STDOUT:
                log_info(logger_obligatorio,"Dentro del case de STDOUT \n");
                t_list*  tam_leer_y_dr_fis_= recibir_3enteros(conexion);
                
                uint32_t tam_leer_= list_get(tam_leer_y_dr_fis_,0);
                log_info(logger_obligatorio,"Tamanio a leer de STDOUT %d \n",tam_leer_);
                uint32_t dr_fis_= list_get(tam_leer_y_dr_fis_,1);
                log_info(logger_obligatorio,"direccion fisica a leer de STDOUT %d\n",dr_fis_);
                uint32_t __= list_get(tam_leer_y_dr_fis_,2);
                log_info(logger_obligatorio,"PID a leer de STDOUT %d\n",__);
                ///PROCESO DE EXECT TO BOLOCK
                list_destroy(tam_leer_y_dr_fis_);

                //BUSCA el procseso a parti de la cpu

                t_io_k* io_stdout = buscar_io("STDOUT");

                bool buscar_pcb_x_pid___(t_pcb* p1){
                    return p1->pid==cpu->pid_actual;
                }
                
                pthread_mutex_lock(&mutex_cola_exec);
                t_pcb* proceso_a_bloquear__ = list_remove_by_condition(cola_exec,buscar_pcb_x_pid___);
                pthread_mutex_unlock(&mutex_cola_exec);

                if(proceso_a_bloquear__!=NULL){
                    log_info(logger_obligatorio,"## (%d) - Solicitó syscall: STDOUT \n",cpu->pid_actual);

                    proceso_a_bloquear__->tiempo_block=temporal_create();
                    pthread_mutex_lock(&mutex_cola_block);
                    list_add(cola_block,proceso_a_bloquear__);
                    pthread_mutex_unlock(&mutex_cola_block);
                    pthread_cond_signal(&cond_block);
                    

                    log_info(logger_obligatorio,"## (%d) Pasa del estado EXEC al estado BLOCK \n",proceso_a_bloquear__->pid);
                    
                    t_paquete* paquete_mem=crear_paquete_op(LECTURA_DE_DATOS);
                    agregar_entero_a_paquete( paquete_mem,proceso_a_bloquear__->pid);
                    agregar_enterou32_a_paquete(paquete_mem,dr_fis_);
                    agregar_enterou32_a_paquete(paquete_mem,tam_leer_);
                    pthread_mutex_lock(&mutex_comunicacion_memoria);
                    enviar_paquete(paquete_mem,conexion_memoria);
                    log_info(logger_obligatorio,"Se envió el paquete de lectura de datos a KM \n");
                    eliminar_paquete(paquete_mem);
                    sem_wait(&sem_respuesta_memoria);
                    
                    int r =respuesta_memoria_global;
                    log_info(logger_obligatorio,"respuesta recibida para seguir el STDOUT %d \n", r);
                    //printf("en stdout esperando OK de KM\n");
                    if(r==OK){
                        //int tam_x=0;
                        void* dir_f = payload_memoria_global;
                        pthread_mutex_unlock(&mutex_comunicacion_memoria);
                    //GESTION IO
                    
                    
                    

                        //Verificar que el IO está conectado
                        if(io_stdout==NULL){
                            log_error(logger, "No hay IO de tipo STDOUT conectado \n");
                            pthread_mutex_lock(&mutex_cola_exit);
                            list_add(cola_exit, proceso_a_bloquear__);
                            pthread_mutex_unlock(&mutex_cola_exit);
                            
                            sem_post(&sem_listos_para_exit);
                            liberar_cpu(cpu);
                            free(dir_f);
                            break;
                        }

                        char* string_seguro = calloc(1, tam_leer_ + 1);
                        memcpy(string_seguro, dir_f, tam_leer_);

                        log_info(logger_obligatorio,"enviando a IO el STDOUT\n");
                        t_paquete* paquete_io_stdout= crear_paquete_op(STDOUT);
                        //agregar_a_paquete(paquete_io_stdout,tam_leer,sizeof(int));
                        agregar_a_paquete(paquete_io_stdout, string_seguro, tam_leer_ + 1);
                        //agregar_a_paquete(paquete_io_stdout,dir_f,tam_leer);
                        log_info(logger_obligatorio,"cargando la dir_f \n");
                        agregar_entero_a_paquete(paquete_io_stdout,cpu->pid_actual);
                        log_info(logger_obligatorio,"cargando el pid_actual %d \n", cpu->pid_actual);
                        enviar_paquete(paquete_io_stdout,io_stdout->conexion_io_k);
                        log_info(logger_obligatorio,"paquete enviado a IO para STDOUT \n");           
                        eliminar_paquete(paquete_io_stdout);   
                        free(string_seguro);
                        free(dir_f);
                        liberar_cpu(cpu);
                        
                        }
                    else if(r==SEG_FAULT) {
                        pthread_mutex_unlock(&mutex_comunicacion_memoria);
                        log_error(logger,"Error al leer memoria para STDOUT, Finalizando Proceso %d \n",proceso_a_bloquear__->pid);
                        log_info(logger_obligatorio,"## (%d) Finalizo su ejecucion con movito de SEGFAULT \n",cpu->pid_actual);
                        pthread_mutex_lock(&mutex_cola_exit);
                        list_add(cola_exit,proceso_a_bloquear__);
                        pthread_mutex_unlock(&mutex_cola_exit);
                        sem_post(&sem_listos_para_exit);
                        liberar_cpu(cpu);
                    }
                    else {
                        //printf("Liberamos mutex porque nos llego algo raro \n");
                        pthread_mutex_unlock(&mutex_comunicacion_memoria);
                        log_error(logger, "Respuesta inesperada de Kernel Memory para STDOUT: %d", r);
                        pthread_mutex_lock(&mutex_cola_exit);
                        list_add(cola_exit, proceso_a_bloquear__);
                        pthread_mutex_unlock(&mutex_cola_exit);
                        sem_post(&sem_listos_para_exit);
                        liberar_cpu(cpu);
                        }
                }

                break;
            default:
                log_warning(logger,"Operacion desconocida. No quieras meter la pata \n");
                break;
            }
	}
}

//Otra funcion aux
void liberar_cpu(t_cpu_k* cpu){
    //printf("dentro de liberar_cpu\n");
    pthread_mutex_lock(&mutex_cpu);
    //printf("entro al mutex\n");
    cpu->ocupada = false;
    cpu->pid_actual = -1;
    //printf("cpu %d liberada \n",cpu->id);
    bool pendiente_de_compactacion=cpu->pendiente_compactacion;
    cpu->pendiente_compactacion=false;
    pthread_mutex_unlock(&mutex_cpu);
    sem_post(&sem_cpu_libre);
    pthread_mutex_lock(&mutex_compactacion);

    if(se_compacto&&pendiente_de_compactacion){
        pthread_mutex_unlock(&mutex_compactacion);
        sem_post(&sem_compactacion);
        return;
        
    }
    else{
        
        pthread_mutex_unlock(&mutex_compactacion);
        return;
    
    }


}

// FUN AUx
t_io_k* buscar_io(char* tipo){

    char* pepito_del_pipo=strdup((tipo));
    log_debug(logger_obligatorio,"BUSCANDO A %s . . . \n",tipo);
    bool es_tipo_x(t_io_k* io){

        return strcmp(io->tipo_io,pepito_del_pipo) == 0;       //TRUE si son iguales
    }


    pthread_mutex_lock(&mutex_entrada_salida);
    t_io_k* io_tipo = list_find(lista_entrada_salida,es_tipo_x);
    pthread_mutex_unlock(&mutex_entrada_salida);
    if(io_tipo!=NULL){//printf("IO ENCONTRADA ES DE TIPO %s \n",io_tipo->tipo_io);
        free(pepito_del_pipo);
    return io_tipo;}
    else{
        //printf("IO DE tipo %s \n",pepito_del_pipo);
        free(pepito_del_pipo);
        return NULL;
    }
}

void cambiar_prioridad_proceso (t_pcb* pcb,uint32_t nuevaPrioridad){
   if(pcb->prioridad_actual==nuevaPrioridad) return;

   uint32_t anterior= pcb->prioridad_actual;
   pcb->prioridad_actual=nuevaPrioridad;
   log_info(logger_obligatorio,"## %d Cambio de prioridad: %d - %d \n",pcb->pid,anterior,pcb->prioridad_actual);

}

t_mutex_k* buscar_mutex_n(char* nombre){
   
    bool encontar_mutex(t_mutex_k *m ){return strcmp(nombre,m->nombre)==0;}
    return list_find(lista_mutex,(void*)encontar_mutex);
}

uint32_t recalcular_prioridad_propietario(t_pcb* propietario){
    uint32_t max_prio=propietario->prioridad_base;
    pthread_mutex_lock(&mutex_lista_mutex);
    t_list_iterator* it=list_iterator_create(lista_mutex);
    while(list_iterator_has_next(it)){
        t_mutex_k* m = list_iterator_next(it);
        if(!m->estado&&m->proceso_propietario!=NULL&&m->proceso_propietario->pid==propietario->pid){
            if(!list_is_empty(m->p_blocked)){
                t_list_iterator* it2=list_iterator_create(m->p_blocked);
                while(list_iterator_has_next(it2)){
                    t_pcb* p=list_iterator_next(it2);
                    if(p->prioridad_actual<max_prio){
                        max_prio=p->prioridad_actual;
                    }
                }
                list_iterator_destroy(it2);            
            }
        } 
    }
    list_iterator_destroy(it);
    pthread_mutex_unlock(&mutex_lista_mutex);
    
    log_info(logger_obligatorio, "## (%d) Recalculo: base %d, max encontrado %d", 
             propietario->pid, propietario->prioridad_base, max_prio);


    return max_prio;
}

//====================INIT Procesos

t_pcb* crear_pcb(char* archivo, int prioridad){
   
    t_pcb* pcb = malloc(sizeof(t_pcb));

    pcb->archivo=strdup(archivo);
   
    pcb->pid=pid_generador;
    
    pthread_mutex_lock(&mutex_iniciar_pid);
    pid_generador++;
    pthread_mutex_unlock(&mutex_iniciar_pid);
    t_paquete* pid_arc=crear_paquete_op(CREACION_DE_PROCESO);

    //printf("ENVIE EL PID a MEME  %d \n",pcb->pid);
    agregar_a_paquete(pid_arc,archivo,strlen(archivo)+1);

    agregar_entero_a_paquete(pid_arc,pcb->pid);
    pthread_mutex_lock(&mutex_comunicacion_memoria);
    enviar_paquete(pid_arc,conexion_memoria);

    eliminar_paquete(pid_arc);
    sem_wait(&sem_respuesta_memoria);
    pthread_mutex_unlock(&mutex_comunicacion_memoria);

    pcb->prioridad_base=prioridad;
    pcb->prioridad_actual=prioridad;
    pcb->tiempo_block=NULL;
    pcb->timestamp_susp = 0;
    log_info(logger_obligatorio,"## (%d) Se crea el proceso - Estado : NEW \n",pcb->pid);
    
    return pcb;

}

uint64_t obtener_timestamp_actual(){
    t_temporal* temp = temporal_create();
    uint64_t timestamp = (uint64_t)(temporal_gettime(temp) * 1000000);
    temporal_destroy(temp);

    return timestamp;
}

t_contexto_ejecucion iniciar_registro(){
    t_contexto_ejecucion ce;
    ce.ax=0,ce.bx=0,ce.dx=0,ce.pc=0,ce.di=0,ce.eax=0,ce.ebx=0,ce.ecx=0,ce.edx=0,ce.si=0;
    return ce;
}

void crear_proceso_init(char*archivo, int p){
    
    t_pcb* pcb = crear_pcb(archivo,p);
   
    pthread_mutex_lock(&mutex_cola_new);
    list_add(cola_new,pcb);
    pthread_mutex_unlock(&mutex_cola_new);

    sem_post(&sem_procesos_en_new);
}

t_kernel iniciar_kernel(){
     t_kernel k;
    //strings
    k.ip_kernel_memory=config_get_string_value(config,"IP_KERNEL_MEMORY");
    k.log_level=config_get_string_value(config,"LOG_LEVEL");
    k.algoritmo_planificador=config_get_string_value(config,"PLANIFICATION_ALGORITHM");
    k.ip_cpu=config_get_string_value(config,"IP_CPU");
    k.puerto_inter=config_get_string_value(config,"PUERTO_ESCUCHA_INTERRUPT");
    //Ints
    k.puerto_cpu=config_get_string_value(config,"PUERTO_CPU");
    k.puerto_memoria=config_get_string_value(config,"PUERTO_KERNEL_MEMORIA");
    k.quantum=config_get_int_value(config,"RR_QUANTUM");
 
    k.suspension_timeout=atoi(config_get_string_value(config,"SUSPENSION_TIMEOUT"));
    k.ip_io=config_get_string_value(config,"IP_IO");
    k.puerto_io=config_get_string_value(config,"PUERTO_IO");
    colas_cmn=NULL;

    if(strcmp(k.algoritmo_planificador,"CMN")==0){
        //lo pongo aca el k.colas aunque puede estar arriba no afecta en nada sino que son configs unicas de CMNs
        
        k.cola_algoritmo=config_get_string_value(config,"QUEUES_ALGORITHMS");
        
        char* keke=config_get_string_value(config,"QUEUE_PREEMPTION");
        k.queue_preemption=(strcmp(keke,"TRUE")==0)? true:false;
        char** lista_cmn=string_get_string_as_array(k.cola_algoritmo);
        
        int num_list = string_array_size(lista_cmn);

        colas_cmn = malloc(num_list* sizeof(t_cmn_k*));

        for (int i = 0; i < num_list; i++)
        {
            colas_cmn[i]=malloc(sizeof(t_cmn_k));
            colas_cmn[i]->prioridad=i;
            colas_cmn[i]->algorit = strdup(lista_cmn[i]);
            colas_cmn[i]->cola_procesos=list_create();
            pthread_mutex_init(&colas_cmn[i]->mutex_cola,NULL);
        }
        niveles_cola = num_list;

        //Liberamos cada string del array antes de liberar el array entero :)
        for(int i = 0; i < num_list; i++){
            free(lista_cmn[i]);
        }

        free(lista_cmn);
        




    }

    ////////
    sem_init(&sem_respuesta_memoria, 0, 0);
    pthread_mutex_init(&mutex_comunicacion_memoria, NULL);
    cola_new=list_create();
   
    cola_ready=list_create();
    cola_exec=list_create();
    cola_exit=list_create();
    cola_block=list_create();
    cola_susp_block=list_create();
    cola_susp_ready=list_create();
    lista_entrada_salida=list_create();
    lista_de_cpu=list_create();
    lista_mutex=list_create();
    pthread_mutex_init(&mutex_lista_mutex,NULL);
    pthread_mutex_init(&mutex_iniciar_pid,NULL);
    pthread_mutex_init(&mutex_compactacion,NULL);
    pthread_mutex_init( &mutex_cola_new,NULL);
    pthread_mutex_init( &mutex_probador,NULL);
    pthread_mutex_init( &mutex_cola_ready,NULL);
    pthread_mutex_init( &mutex_cola_exec,NULL);
    pthread_mutex_init( &mutex_cola_exit,NULL);
    pthread_mutex_init( &mutex_cola_block,NULL);
    pthread_mutex_init( &mutex_entrada_salida,NULL);
    pthread_mutex_init(&mutex_cola_susp_block,NULL);
    pthread_mutex_init(&mutex_cola_susp_ready,NULL);
    pthread_mutex_init(&mutex_cpu,NULL);
    sem_init(&sem_compactacion,0,0);
    
    sem_init(&sem_cpu_libre,0,0);
    sem_init(&sem_procesos_en_new, 0, 0);
    sem_init(&sem_listos_para_exec, 0, 0);
    sem_init(&sem_listos_para_exit, 0, 0);
    sem_init(&sem_esperar_finalizacion_proceso, 0, 0);
    sem_init(&sem_hay_entrada_salida, 0, 0);
    sem_init(&sem_esperando_en_ready, 0, 0);
    sem_init(&sem_termina_kernel, 0, 0);
    sem_init(&sem_hay_block_a_suspReady,0,0);

    return k;
}

//==================PLANIFICADORES

void* ejecutar_entrada_salida(void* arg){
    int se_desconecto = 0;
    t_io_k* io=(t_io_k*)arg;
    int conexion_io = io->conexion_io_k;
    while (1)
    {   int operacion=recibir_operacion(conexion_io);
        switch (operacion)
        {
        case FIN_IO_SLEEP:
            
            int pid= recibir_entero(conexion_io);
            
            t_pcb* proceso_a_quitar;

             bool es_estePid(t_pcb* p){

                return pid==p->pid;
            }

            pthread_mutex_lock(&mutex_cola_block);

            proceso_a_quitar = list_remove_by_condition(cola_block,es_estePid);
            
            pthread_mutex_unlock(&mutex_cola_block);
            
            if(proceso_a_quitar!=NULL){
                if(proceso_a_quitar->tiempo_block != NULL){
                    temporal_destroy(proceso_a_quitar->tiempo_block);
                    proceso_a_quitar->tiempo_block = NULL;
                }
                log_info(logger_obligatorio,"##(%d) Pasa del estado BLOCK al estado READY \n",proceso_a_quitar->pid);
                log_info(logger_obligatorio,"## (%d) Finalizo IO y pasa a READY \n",proceso_a_quitar->pid);
            
                agregar_proceso_a_ready(proceso_a_quitar);

            }
            else if(proceso_a_quitar==NULL){
                
                pthread_mutex_lock(&mutex_cola_susp_block);

                proceso_a_quitar=list_remove_by_condition(cola_susp_block,es_estePid);

                pthread_mutex_unlock(&mutex_cola_susp_block);

                //logger de SuspBlock 
                log_info(logger_obligatorio,"## (%d) Pasa de SUSP_BLOCK a SUSP_READY \n",proceso_a_quitar->pid);
                log_info(logger_obligatorio,"## (%d) Finalizo IO y pasa a SUSP_READY \n",proceso_a_quitar->pid);

                if(proceso_a_quitar->timestamp_susp == 0){
                    proceso_a_quitar->timestamp_susp = obtener_timestamp_actual();
                }

                pthread_mutex_lock(&mutex_cola_susp_ready);

                list_add(cola_susp_ready,proceso_a_quitar);

                pthread_mutex_unlock(&mutex_cola_susp_ready);

                sem_post(&sem_hay_block_a_suspReady);
            }

            
            break;
        case FIN_IO_STDIN:

            t_pcb*proceso_a_quitar_=NULL;
            t_list* entero_string=recibir_string_entero(conexion_io);
            //printf("tam del FIN_IO_STDIN %d \n",list_size(entero_string));
            char* caracter_leer= list_get(entero_string,0);
             //printf("Se asigno el %s \n",caracter_leer);
            int pid_fios = list_get(entero_string,1);
            //printf("Se asigno el %d al pID \n",pid_fios);
            bool es_estePid__(t_pcb* p){

                return pid_fios==p->pid;
            }
             
            //printf("Pre mutex \n");
            pthread_mutex_lock(&mutex_cola_block);
            //printf("Evaluando proceso a q \n");
            proceso_a_quitar_ = list_remove_by_condition(cola_block,es_estePid__);
             
            pthread_mutex_unlock(&mutex_cola_block);
            //printf("post mutex \n");



          
            //printf("Pre If !NULL\n");
            if(proceso_a_quitar_!=NULL){
            
                if(proceso_a_quitar_->tiempo_block != NULL){
                    temporal_destroy(proceso_a_quitar_->tiempo_block);
                    proceso_a_quitar_->tiempo_block = NULL;
                }
                agregar_proceso_a_ready(proceso_a_quitar_);
                //printf("pid %d desde el FIN_STDIN  \n",proceso_a_quitar_->pid);
                log_info(logger_obligatorio,"## (%d) Proceso pasa de BLOCK al estado  READY \n",proceso_a_quitar_->pid);
                log_info(logger_obligatorio,"## (%d) Finalizo IO y pasa a READY \n",proceso_a_quitar_->pid);
                

                //printf("ENVIANDO EL OPCODE %d \n",ESCRITURA_DE_DATOS);
                    
                t_paquete * p_meme=crear_paquete_op(ESCRITURA_DE_DATOS);
                
                agregar_a_paquete(p_meme,caracter_leer, strlen(caracter_leer)+1);
                //agregar_a_paquete(p_meme, caracter_leer, proceso_a_quitar_->max_stdin);

                agregar_entero_a_paquete(p_meme,pid_fios);

                agregar_enterou32_a_paquete(p_meme,proceso_a_quitar_->dir_fisica);

                agregar_enterou32_a_paquete(p_meme,proceso_a_quitar_->max_stdin);

                pthread_mutex_lock(&mutex_comunicacion_memoria);

                enviar_paquete(p_meme,conexion_memoria);

                eliminar_paquete(p_meme);
                    ////printf("ESPERO EL OK DE MEM\n");
                free(caracter_leer);
                sem_wait(&sem_respuesta_memoria);
                int r_keke=respuesta_memoria_global;
                //printf("ESPERO EL OK DE MEM %d\n",r_keke);
                pthread_mutex_unlock(&mutex_comunicacion_memoria);
              
              

            }
            else if(proceso_a_quitar_==NULL){
                
                pthread_mutex_lock(&mutex_cola_susp_block);

                proceso_a_quitar_=list_remove_by_condition(cola_susp_block,es_estePid__);

                pthread_mutex_unlock(&mutex_cola_susp_block);

                //logger de SuspBlock 
                log_info(logger_obligatorio,"## ( %d ) Proceso pasa de SUSP_BLOCK al estado SUSP_READY \n",proceso_a_quitar_->pid);
                log_info(logger_obligatorio,"## (%d) Finalizo IO y pasa a SUSP_READY \n",proceso_a_quitar_->pid);

                if(proceso_a_quitar_->timestamp_susp == 0){
                    proceso_a_quitar_->timestamp_susp = obtener_timestamp_actual();
                }

                pthread_mutex_lock(&mutex_cola_susp_ready);

                list_add(cola_susp_ready,proceso_a_quitar_);

                pthread_mutex_unlock(&mutex_cola_susp_ready);

                sem_post(&sem_hay_block_a_suspReady);
                free(caracter_leer);
            }
                        

            //logger_obligatorio

           

            //
           list_destroy(entero_string);


            break;
        case FIN_IO_STDOUT:
            int pid_= recibir_entero(conexion_io);
            
            t_pcb* proceso_a_quitar__;

             bool es_estePid_(t_pcb* pr){

                return pid_==pr->pid;
            }

            pthread_mutex_lock(&mutex_cola_block);

            proceso_a_quitar__ = list_remove_by_condition(cola_block,es_estePid_);
            
            pthread_mutex_unlock(&mutex_cola_block);
            
            if(proceso_a_quitar__!=NULL){
                
                if(proceso_a_quitar__->tiempo_block != NULL){
                    temporal_destroy(proceso_a_quitar__->tiempo_block);
                    proceso_a_quitar__->tiempo_block = NULL;
                }

                log_info(logger_obligatorio,"## (%d) Proceso pasa de BLOCK al estado READY \n",proceso_a_quitar__->pid);
                log_info(logger_obligatorio,"## (%d) Finalizo IO y pasa a READY \n",proceso_a_quitar__->pid);

                agregar_proceso_a_ready(proceso_a_quitar__);

            }
            else if(proceso_a_quitar__==NULL){
                
                pthread_mutex_lock(&mutex_cola_susp_block);

                proceso_a_quitar__=list_remove_by_condition(cola_susp_block,es_estePid);

                pthread_mutex_unlock(&mutex_cola_susp_block);

                //logger de SuspBlock 
                log_info(logger_obligatorio,"##  (%d) Proceso pasa de Suspblock al estado SuspReady \n",proceso_a_quitar__->pid);
                log_info(logger_obligatorio,"## (%d) Finalizo IO y pasa a SUSP_READY \n",proceso_a_quitar__->pid);

                if(proceso_a_quitar__->timestamp_susp == 0){
                    proceso_a_quitar__->timestamp_susp = obtener_timestamp_actual();
                }

                pthread_mutex_lock(&mutex_cola_susp_ready);

                list_add(cola_susp_ready,proceso_a_quitar__);

                pthread_mutex_unlock(&mutex_cola_susp_ready);

                sem_post(&sem_hay_block_a_suspReady);
            }

            break;
        
        case -1:
            log_info(logger,"IO %s Desconetado \n",io->tipo_io);
            se_desconecto = 1;
            break;
        }

        if(se_desconecto){
            break;
        }
    }
    pthread_mutex_lock(&mutex_entrada_salida);
    bool es_io(t_io_k* i){return i->conexion_io_k==conexion_io;}
    t_io_k* io_rem = list_remove_by_condition(lista_entrada_salida, es_io);
    pthread_mutex_unlock(&mutex_entrada_salida);
    if (io_rem) {
        free(io_rem->tipo_io);
        free(io_rem);
    }
    close(conexion_io);

    
}

void iniciar_planificacion(){
    planificar_largo_plazo();
    planificar_mediano_plazo();// io bloqueante   mutex cola_block mutex  
    planificar_corto_plazo();
}

void planificar_largo_plazo(){
     pthread_t manejar_new;
    
     pthread_create(&manejar_new,NULL,(void*) ready_process,NULL);
     pthread_detach(manejar_new);


    pthread_t manejar_exit;

     pthread_create(&manejar_exit,NULL,(void*) exit_process,NULL);
     pthread_detach(manejar_exit);

}

void planificar_mediano_plazo(){
    pthread_t hilo_mediano_plazo;
    pthread_create(&hilo_mediano_plazo, NULL, (void *)block_process, NULL); //pid = 4 timer > kerne_scher.timesus Suspblock
    pthread_detach(hilo_mediano_plazo);
     pthread_t hilo_mediano_plazo_sus;
    pthread_create(&hilo_mediano_plazo_sus, NULL, (void *)suspReady, NULL); //pid = 4 timer > kerne_scher.timesus Suspblock
    pthread_detach(hilo_mediano_plazo_sus);
}

void planificar_corto_plazo(){
    pthread_t hilo_corto_plazo;
    pthread_create(&hilo_corto_plazo, NULL, (void *)exect_process, NULL);
    //printf("Laburó el plani de corto plazo \n");
    pthread_detach(hilo_corto_plazo);

    pthread_t hilo_bs;
    pthread_create(&hilo_bs,NULL,(void *)operaciones_de_memoria,NULL);
    pthread_detach(&hilo_bs);
}

void* operaciones_de_memoria(){
    while(1){

        int r = recibir_operacion(conexion_memoria);
        //printf("LA OPERACION DE MEMORIA ES %d \n",r);

        int size_payload = 0;
        recv(conexion_memoria, &size_payload, sizeof(int), MSG_WAITALL);
        
        void* buffer = NULL;
        if(size_payload > 0){
            buffer = malloc(size_payload);
            recv(conexion_memoria, buffer, size_payload, MSG_WAITALL);
        }
    switch (r)
    {
   
    
       case MEMORIA_CORRUPTA:
            //PASAR TODOS LOS READY,EXECT;BLOCK;SUSPBLOC;SUSPREADY => COLA DE EXIT
            
            log_error(logger, "Blue Screen of Death - Finalizando todos los procesos \n");
 
            pthread_mutex_lock(&mutex_cola_block);
            while(!list_is_empty(cola_block)){
                t_pcb* p=list_remove(cola_block,0);
                pthread_mutex_lock(&mutex_cola_exit);
                list_add(cola_exit,p);
                pthread_mutex_unlock(&mutex_cola_exit);
            }
            pthread_mutex_unlock(&mutex_cola_block);
            

            pthread_mutex_lock(&mutex_cola_ready);
            while(!list_is_empty(cola_ready)){
                t_pcb* p=list_remove(cola_ready,0);
                pthread_mutex_lock(&mutex_cola_exit);
                list_add(cola_exit,p);
                pthread_mutex_unlock(&mutex_cola_exit);
            }
            pthread_mutex_unlock(&mutex_cola_ready);
            

            pthread_mutex_lock(&mutex_cola_new);
            while(!list_is_empty(cola_new)){
                t_pcb* p=list_remove(cola_new,0);
                pthread_mutex_lock(&mutex_cola_exit);
                list_add(cola_exit,p);
                pthread_mutex_unlock(&mutex_cola_exit);
            }
            pthread_mutex_unlock(&mutex_cola_new);
            

            pthread_mutex_lock(&mutex_cola_susp_block);
            while(!list_is_empty(cola_susp_block)){
                t_pcb* p=list_remove(cola_susp_block,0);
                pthread_mutex_lock(&mutex_cola_exit);
                list_add(cola_exit,p);
                pthread_mutex_unlock(&mutex_cola_exit);
            }
            pthread_mutex_unlock(&mutex_cola_susp_block);
            

            pthread_mutex_lock(&mutex_cola_susp_ready);
            while(!list_is_empty(cola_susp_ready)){
                t_pcb* p=list_remove(cola_susp_ready,0);
                pthread_mutex_lock(&mutex_cola_exit);
                list_add(cola_exit,p);
                pthread_mutex_unlock(&mutex_cola_exit);
            }
            pthread_mutex_unlock(&mutex_cola_susp_ready);
            

            pthread_mutex_lock(&mutex_cola_exec);
            while(!list_is_empty(cola_exec)){
                t_pcb* p=list_remove(cola_exec,0);
                pthread_mutex_lock(&mutex_cola_exit);
                list_add(cola_exit,p);
                pthread_mutex_unlock(&mutex_cola_exit);
            }
            pthread_mutex_unlock(&mutex_cola_exec);

            //ola
            sem_post(&sem_listos_para_exit);

            sem_post(&sem_termina_kernel);
            break;
        case MEMORIA_DISPONIBLE:
            //sem_post(&sem_hay_block_a_suspReady);
    
            printf("Operacion de memoria recibida y guardada en r global MEMORIA DISPONIBLE %d \n",respuesta_memoria_global);
            sem_post(&sem_hay_block_a_suspReady);
            break;     
       
        case -1:
            sem_post(&sem_termina_kernel);
    
            break;
        /*case COMPACTAR:
            
                    log_info(logger_obligatorio,"## Inicio de compactación \n");

                    //printf("INICIA LA COMPACTACION \n");

                    pthread_mutex_lock(&mutex_compactacion);
                    se_compacto=true;
                    pthread_mutex_unlock(&mutex_compactacion);

                    int  cpus_ocupadas=0;

                        //Saco las cps que estan en exec por medio de una interrupcion
                    pthread_mutex_lock(&mutex_cpu);
                    t_list_iterator* it_cpu=list_iterator_create(lista_de_cpu);
                    
                    while(list_iterator_has_next(it_cpu)){
                            t_cpu_k* cpu_iterada=list_iterator_next(it_cpu);


                        if(cpu_iterada->ocupada ){
                                cpus_ocupadas++;
                                cpu_iterada->pendiente_compactacion = true;
                                //printf(" MANDO A una INTERRUPCION A LAS CPUs \n ");
                                enviar_interrupcion_rr(cpu_iterada,cpu_iterada->pid_actual);
                                //printf("post mandar interrupcion a las cpus\n");
                            }
                           // if(cpu->ocupada){
                            //    cpus_ocupadas++;
                             //   cpu->pendiente_compactacion=true;
                              //  enviar_interrupcion_rr(cpu,cpu->pid_actual);
                            //}
                        }
                    list_iterator_destroy(it_cpu);
                    //printf("llegue despues del destroy de una vez mandado a las cpus interrupcion\n");

                    pthread_mutex_unlock(&mutex_cpu);

                        for (int i = 0; i < cpus_ocupadas; i++) {
                            sem_wait(&sem_compactacion);
                        }

                        //printf(" Le mande OK DESALOJO  \n ");

                        t_paquete* ok_desa=crear_paquete_op(OK_DESALOJO);
                        pthread_mutex_lock(&mutex_comunicacion_memoria);

                        enviar_paquete(ok_desa,conexion_memoria);
                        eliminar_paquete(ok_desa);
                        pthread_mutex_unlock(&mutex_comunicacion_memoria);
            break;
                        //sem_wait(&sem_respuesta_memoria);
                        //int fin = r;
                        //pthread_mutex_unlock(&mutex_comunicacion_memoria);
                        
                        // int fin=recibir_operacion(conexion_memoria);

        case FIN_COMPACTACION:
                        //sem_wait(&sem_respuesta_memoria);
                        log_info(logger,"## Fin de compactación \n");
                        //sem_post(&sem_hay_block_a_suspReady);
                        

                        //
                        t_paquete* crear_seg2=crear_paquete_op(CREACION_DE_SEGMENTO);
                        agregar_entero_a_paquete(crear_seg2,proceso_primero_compactado->pid);
                    
                        agregar_entero_a_paquete(crear_seg2,id_segmento_KM_MA);

                        agregar_entero_a_paquete(crear_seg2,tamanio_segmento_KM_MA);
                        
                        enviar_paquete(crear_seg2,conexion_memoria);
                        
                        eliminar_paquete(crear_seg2);
                        
                        int f_ok=recibir_operacion(conexion_memoria);
                        int size_basura = 0;
                        recv(conexion_memoria, &size_basura, sizeof(int), MSG_WAITALL);
                        if (size_basura > 0) {
                            void* temp = malloc(size_basura);
                            recv(conexion_memoria, temp, size_basura, MSG_WAITALL);
                            free(temp);
                        }
                        if (f_ok==OK)
                        {
                            if(strcmp(kernel_scheduler.algoritmo_planificador,"CMN")==0){
                            int prioridad = proceso_primero_compactado->prioridad_actual;
                            if (prioridad < niveles_cola) {
                                pthread_mutex_lock(&colas_cmn[prioridad]->mutex_cola);
                                list_add_in_index(colas_cmn[prioridad]->cola_procesos, 0, proceso_primero_compactado);
                                pthread_mutex_unlock(&colas_cmn[prioridad]->mutex_cola);
                            }
                            } else {
                                pthread_mutex_lock(&mutex_cola_ready);
                                list_add_in_index(cola_ready, 0, proceso_primero_compactado);
                                pthread_mutex_unlock(&mutex_cola_ready);
                            } 

                            sem_post(&sem_esperando_en_ready);
                            sem_post(&sem_listos_para_exec);
                            }
                            pthread_mutex_lock(&mutex_compactacion);
                        t_list_iterator* it2 = list_iterator_create(procesos_desaoljados);
                        while (list_iterator_has_next(it2)) {
                            t_pcb* p = list_iterator_next(it2);
                        // Insertar al principio según algoritmo
                            if (strcmp(kernel_scheduler.algoritmo_planificador, "CMN") == 0) {
                            // Insertar en la cola de su prioridad (índice 0)
                                int prioridad = p->prioridad_actual;
                                if (prioridad < niveles_cola) {
                                    pthread_mutex_lock(&colas_cmn[prioridad]->mutex_cola);
                                    list_add_in_index(colas_cmn[prioridad]->cola_procesos, 0, p);
                                    pthread_mutex_unlock(&colas_cmn[prioridad]->mutex_cola);
                                    }
                        } else {
                        // FIFO o RR los paso a ready 
                            pthread_mutex_lock(&mutex_cola_ready);
                            list_add_in_index(cola_ready, 0, p);
                            pthread_mutex_unlock(&mutex_cola_ready);
                            }
                        
                        sem_post(&sem_esperando_en_ready);
                        sem_post(&sem_listos_para_exec);
                        }
                        list_iterator_destroy(it2);
                        list_clean(procesos_desaoljados); 
                        se_compacto = false;
                        pthread_mutex_unlock(&mutex_compactacion);
                        
                        proceso_primero_compactado=NULL;
    
                break;    */
        
        case MEMORIA_INSUFICIENTE:
            log_error(logger, "MEMORIA INSUFICIENTE PARA ALOJAR NUEVO SEGMENTO !!!! \n");

            break;
        default:
            respuesta_memoria_global = r;
            //printf("OPeracion de memoria recibida y guardada en r global %d \n",respuesta_memoria_global);
            payload_memoria_global = buffer; 
            sem_post(&sem_respuesta_memoria);
        break;
    
        }
    }
    return NULL;
}

void* ready_process(){
    while(1){

        sem_wait(&sem_procesos_en_new);


        pthread_mutex_lock(&mutex_cola_new);
        t_pcb* pcb=list_remove(cola_new,0);
        pthread_mutex_unlock(&mutex_cola_new);

        log_info(logger,"## (%d) pasa del estado NEW al estado READY \n",pcb->pid);

        agregar_proceso_a_ready(pcb);

        
    }
    return NULL;
}

void agregar_proceso_a_ready(t_pcb* pcb){
   
    if (strcmp(kernel_scheduler.algoritmo_planificador,"CMN")==0 && colas_cmn!=NULL)
        {   
            bool soy_salame=true;
           int prioridad_pcb=pcb->prioridad_actual;
           //printf("PRIORIDAD DEL PCB %d \n",prioridad_pcb);
           if(prioridad_pcb<niveles_cola){
               if(kernel_scheduler.queue_preemption && list_size(cola_exec)>0){
                bool es_menor_prio(t_pcb* proceso){return proceso->prioridad_actual>prioridad_pcb;}
                
              
                pthread_mutex_lock(&mutex_cola_exec);
                pthread_mutex_lock(&mutex_cpu);
             
                
                t_pcb* proceso_ejecutando=(t_pcb*)list_find(cola_exec,es_menor_prio);
               // //printf("proceso encontrando PID %d y PRIO %d \n",proceso_ejecutando->pid, proceso_ejecutando->prioridad_actual);
                
                bool es_cpu_de_pid(t_cpu_k* c){return c->pid_actual == proceso_ejecutando->pid;}
            
                if(proceso_ejecutando!=NULL){
                   
                    t_cpu_k* cpu_a_interrumpir = list_find(lista_de_cpu,es_cpu_de_pid);
                   
                    if(cpu_a_interrumpir!=NULL && cpu_a_interrumpir->ocupada){
                        
                        enviar_interrupcion_rr(cpu_a_interrumpir,proceso_ejecutando->pid);
                    
                        log_info(logger_obligatorio,"## (%d) Prioridad:  %d - Desalojado por cola más prioritaria por el proceso %d con prioridad %d \n",proceso_ejecutando->pid,proceso_ejecutando->prioridad_actual,pcb->pid,pcb->prioridad_actual);
                    }
                    if(soy_salame){
                        pthread_mutex_unlock(&mutex_cpu);
                        pthread_mutex_unlock(&mutex_cola_exec);
                        soy_salame=false;
                    }
                }
                    if(soy_salame){
                    pthread_mutex_unlock(&mutex_cpu);
                    pthread_mutex_unlock(&mutex_cola_exec);
                    }    
                  
               }
                
              
               pthread_mutex_lock(&colas_cmn[prioridad_pcb]->mutex_cola);
             
               list_add(colas_cmn[prioridad_pcb]->cola_procesos,pcb);
              
               pthread_mutex_unlock(&colas_cmn[prioridad_pcb]->mutex_cola);
              
            }
           else{
                log_error(logger,"Prioridad %d Fuera del Rango de Prioridad \n",prioridad_pcb);
                pthread_mutex_lock(&colas_cmn[niveles_cola-1]->mutex_cola);
               list_add(colas_cmn[niveles_cola-1]->cola_procesos,pcb);
               pthread_mutex_unlock(&colas_cmn[niveles_cola-1]->mutex_cola);
           }
        }
        else{
           
            pthread_mutex_lock(&mutex_cola_ready);
            list_add(cola_ready,pcb);
            pthread_mutex_unlock(&mutex_cola_ready);
        }
        

        sem_post(&sem_esperando_en_ready);
        sem_post(&sem_listos_para_exec);


}

void *exect_process(){
    while(1){
         sem_wait(&sem_esperando_en_ready);
         sem_wait(&sem_listos_para_exec);
         sem_wait(&sem_cpu_libre);
         pthread_mutex_lock(&mutex_compactacion);
         if(se_compacto){
            
             sem_post(&sem_cpu_libre);
             sem_post(&sem_listos_para_exec);
            sem_post(&sem_esperando_en_ready);
            pthread_mutex_unlock(&mutex_compactacion); 
             continue;
             
         }
         
         t_pcb* proceso_exect = obtener_proceso_segunPlanificador();
         if(proceso_exect!=NULL){
           ejecutar_proceso(proceso_exect);
          
         } else{
            sem_post(&sem_cpu_libre);
            sem_post(&sem_listos_para_exec);
            sem_post(&sem_esperando_en_ready);
         }
          pthread_mutex_unlock(&mutex_compactacion); 

    }
   
  return NULL;
}

t_pcb* obtener_proceso_segunPlanificador(){
    t_pcb* proceso_a_elegir;
    if(strcmp(kernel_scheduler.algoritmo_planificador,"FIFO")==0){
        proceso_a_elegir=buscar_primero_ready();
        
    }
    if(strcmp(kernel_scheduler.algoritmo_planificador,"RR")==0){
        proceso_a_elegir=buscar_primero_ready();
    }
    if(strcmp(kernel_scheduler.algoritmo_planificador,"CMN")==0){
        proceso_a_elegir=buscar_segunCMN_ready();
    }
    if(proceso_a_elegir!=NULL){
    log_info(logger,"## (%d) pasa del estado READY al estado EXEC \n",proceso_a_elegir->pid);
    }
    
    return proceso_a_elegir;
}

t_pcb* buscar_primero_ready(){
    
    pthread_mutex_lock(&mutex_cola_ready);
    t_pcb* proceso_f=list_remove(cola_ready,0);

    pthread_mutex_unlock(&mutex_cola_ready);
   if (proceso_f!=NULL)
   {
    pthread_mutex_lock(&mutex_cola_exec);
    list_add(cola_exec,proceso_f);
    pthread_mutex_unlock(&mutex_cola_exec);
   }
   
    
     
    return proceso_f;
}

t_pcb* buscar_segunCMN_ready(){
    t_pcb* process=NULL;
  

    for(int i=0; i<niveles_cola;i++){
        t_cmn_k* cola_actual=colas_cmn[i];
        pthread_mutex_lock(&cola_actual->mutex_cola);

        if(list_size(cola_actual->cola_procesos)>0){
           
            if(strcmp(cola_actual->algorit,"FIFO")==0){
                process=list_remove(cola_actual->cola_procesos,0);
                pthread_mutex_unlock(&cola_actual->mutex_cola);


                pthread_mutex_lock(&mutex_cola_exec);
                list_add(cola_exec, process);
                pthread_mutex_unlock(&mutex_cola_exec);
           

                return process;
            }
            else if(strcmp(cola_actual->algorit,"RR")==0){
                process=list_remove(cola_actual->cola_procesos,0);
                pthread_mutex_unlock(&cola_actual->mutex_cola);

                pthread_mutex_lock(&mutex_cola_exec);
                list_add(cola_exec, process);
                pthread_mutex_unlock(&mutex_cola_exec);

                return process; 
            }
           
        }
        pthread_mutex_unlock(&cola_actual->mutex_cola);
      }
    
   
    // else if(se_compacto==false){
    //     int cpu->pid_actual=sacar_pid_cpu();
    //     t_pcb * estaba_ejecutando=obtener_pcb_by_pid(cpu->pid_actual);
               
    //     for(int i=0; i<niveles_cola;i++){
    //     t_cmn_k* cola_actual=colas_cmn[i];
    //     pthread_mutex_lock(&cola_actual->mutex_cola);

    //     if(list_size(cola_actual->cola_procesos)>0){
    //         if(strcmp(cola_actual->algorit,"FIFO")==0){
    //             process=list_remove(cola_actual->cola_procesos,0);
    //             pthread_mutex_unlock(&cola_actual->mutex_cola);
    //             return process;
    //         }
    //         else if(strcmp(cola_actual->cola_procesos,"RR")==0){
    //             process=list_remove(cola_actual->cola_procesos,0);
    //             pthread_mutex_unlock(&cola_actual->mutex_cola);
    //             return process; 
    //         }
           
    //     }
    //     pthread_mutex_unlock(&cola_actual->mutex_cola);
    //   }
    // }
    return NULL;
}

t_cpu_k* buscar_cpu_por_pid(int pid){
    bool es_pid_proceso(t_cpu_k* c){return c->pid_actual==pid;}
    
    pthread_mutex_lock(&mutex_cpu);
    t_cpu_k*cpu= list_find(lista_de_cpu,es_pid_proceso);
    pthread_mutex_unlock(&mutex_cpu);
    
    return cpu;
}


t_cpu_k* obtener_cpu_libre(){
    t_cpu_k* cpu;

    bool cpu_l(t_cpu_k* c){
        return c->ocupada==false;
    }
 
    pthread_mutex_lock(&mutex_cpu);
    cpu = list_find(lista_de_cpu,cpu_l);
    if(cpu) cpu->ocupada=true;
    pthread_mutex_unlock(&mutex_cpu);
    return cpu;
}

void ejecutar_proceso(t_pcb* proceso){
    
        t_cpu_k* cpu_libre=obtener_cpu_libre();
        if(cpu_libre!=NULL){
        cpu_libre->pid_actual=proceso->pid;
        
        t_paquete* paquete=crear_paquete_op(EXEC);
        agregar_entero_a_paquete(paquete,proceso->pid);
        enviar_paquete(paquete,cpu_libre->conexion_ks);
        eliminar_paquete(paquete);
    
        if(strcmp(kernel_scheduler.algoritmo_planificador,"RR")==0){
            iniciar_q_x_cpu(cpu_libre,proceso->pid);
        }
        else if(strcmp(kernel_scheduler.algoritmo_planificador,"CMN")==0 && strcmp(colas_cmn[proceso->prioridad_actual]->algorit,"RR")==0){
            
             iniciar_q_x_cpu(cpu_libre,(int*)proceso->pid);
            }
        }else{
            log_error(logger, "No hay CPU libre para ejecutar proceso %d", proceso->pid);
        }
        
        //   }else{
    //     agregar_proceso_a_ready(proceso);
    //    }
}

void iniciar_q_x_cpu(t_cpu_k *cpu, int pid){
    //Reservar memoria para pasarle argumentos al hilo
    t_q_args* arg=malloc(sizeof(t_q_args));
    arg->cpu=cpu;
    arg->pid=pid;

    pthread_t timer_quantumx;

    //Crear hilo y pasar parametros
    pthread_create(&timer_quantumx,NULL,timer_quantum,arg);

    //Hacemos que corra libremente
    pthread_detach(timer_quantumx);

    ////printf("Pude iniciar Q x CPU \n");

}

void* timer_quantum(void* arg){
    //Recuperar los datos
    t_q_args* cpu_pid=(t_q_args*)arg;
    
    t_cpu_k* cpu=cpu_pid->cpu;

    int pid = cpu_pid->pid;

    //Liberar el "arg" dado que copiamos los valores que nos servian
    free(cpu_pid);

    usleep((useconds_t)kernel_scheduler.quantum * 1000);

    // Si la CPU sigue ocupada y el PID actual es el mismo que empezó el quantum,
    // significa que no hizo I/O ni terminó. Hay que interrumpirlo.
    pthread_mutex_lock(&mutex_cpu);
    if(cpu->ocupada&& cpu->pid_actual==pid) {
         pthread_mutex_unlock(&mutex_cpu);
        enviar_interrupcion_rr(cpu,pid);
    }else{ pthread_mutex_unlock(&mutex_cpu);}


    return NULL;

}

void enviar_interrupcion_rr(t_cpu_k * cpu, int pid){

    t_paquete * paquete_inter=crear_paquete_op(FIN_QUANTUM);
    
    agregar_entero_a_paquete(paquete_inter,pid);

    enviar_paquete(paquete_inter,cpu->conexion_interrupt);

    eliminar_paquete(paquete_inter);

}

bool ordenar_suspendidos(t_pcb* p1,t_pcb* p2){

    if(p1->prioridad_actual != p2->prioridad_actual){
        return p1->prioridad_actual < p2->prioridad_actual;
    }

    return p1->timestamp_susp < p2->timestamp_susp;
}

void *block_process(){
   
    while(1){
        pthread_mutex_lock(&mutex_cola_block);
        if(list_is_empty(cola_block)){
            pthread_cond_wait(&cond_block,&mutex_cola_block);
            pthread_mutex_unlock(&mutex_cola_block);
            continue;
        }
        t_list_iterator* cola_block_iterador=list_iterator_create(cola_block);
        uint64_t min_remaining_us=UINT64_MAX;
        while(list_iterator_has_next(cola_block_iterador))
        {

            t_pcb* proceso =list_iterator_next(cola_block_iterador);

            temporal_stop(proceso->tiempo_block);

            int64_t tiempo_parado=temporal_gettime(proceso->tiempo_block);

            if( tiempo_parado>=(int64_t)kernel_scheduler.suspension_timeout)
            {
              list_iterator_remove(cola_block_iterador);

              proceso->timestamp_susp = obtener_timestamp_actual();
              
              temporal_destroy(proceso->tiempo_block);

              pthread_mutex_lock(&mutex_cola_susp_block);
              list_add(cola_susp_block,proceso);
              pthread_mutex_unlock(&mutex_cola_susp_block);

              log_info(logger_obligatorio, "## (%d) Pasa del estado BLOCK al estado SUSP_BLOCK \n", proceso->pid);

              t_paquete* pasar_sus = crear_paquete_op(SUSPECION_DE_PROCESO);
              agregar_entero_a_paquete(pasar_sus, proceso->pid);
              pthread_mutex_lock(&mutex_comunicacion_memoria);
              enviar_paquete(pasar_sus, conexion_memoria);
              pthread_mutex_unlock(&mutex_comunicacion_memoria);
              eliminar_paquete(pasar_sus);   
              continue;      
                }
            
            double t_remanente=kernel_scheduler.suspension_timeout - tiempo_parado;
            //uint64_t rem_us=(uint64_t)(t_remanente*1e6);
            uint64_t rem_ms = (uint64_t)t_remanente;
            if(rem_ms<min_remaining_us)min_remaining_us=rem_ms;
            temporal_resume(proceso->tiempo_block);
        }
        list_iterator_destroy(cola_block_iterador);
        if(list_is_empty(cola_block)){
                pthread_cond_wait(&cond_block,&mutex_cola_block);
                pthread_mutex_unlock(&mutex_cola_block);
        }else{
            struct timespec ts;
            clock_gettime(CLOCK_REALTIME,&ts);
            //ts.tv_sec+= min_remaining_us/1000000;
            ts.tv_sec += min_remaining_us / 1000;
            //ts.tv_nsec +=(min_remaining_us%1000000)*1000;
            ts.tv_nsec += (min_remaining_us % 1000) * 1000000;
            if (ts.tv_nsec >= 1000000000) {
                ts.tv_sec += 1;
                ts.tv_nsec -= 1000000000;
            }
            pthread_cond_timedwait(&cond_block,&mutex_cola_block,&ts);
            pthread_mutex_unlock(&mutex_cola_block);
        }
        

    }
    return NULL;
}

void* suspReady(){
    
  
    while(1){
    sem_wait(&sem_hay_block_a_suspReady);

    pthread_mutex_lock(&mutex_cola_susp_ready);
    list_sort(cola_susp_ready, ordenar_suspendidos);
   
    t_list_iterator* l_susp = list_iterator_create(cola_susp_ready);
   
    while (list_iterator_has_next(l_susp))
    {
        t_pcb* proceso = list_iterator_next(l_susp);
      //TCAR UTILS agregar HAY_ESPACIO

        
        t_paquete* pa=crear_paquete_op(HAY_ESPACIO);
        agregar_entero_a_paquete(pa,proceso->pid);
        pthread_mutex_lock(&mutex_comunicacion_memoria);
        enviar_paquete(pa,conexion_memoria);
        eliminar_paquete(pa);

        sem_wait(&sem_respuesta_memoria);

        int r=respuesta_memoria_global;

        pthread_mutex_unlock(&mutex_comunicacion_memoria);

        if(r==OK){
            list_iterator_remove(l_susp);

            
            t_paquete* des_sus=crear_paquete_op(DES_SUSPENCION_DE_PROCESO);
            agregar_entero_a_paquete(des_sus,proceso->pid);
            pthread_mutex_lock(&mutex_comunicacion_memoria);
            enviar_paquete(des_sus,conexion_memoria);
            eliminar_paquete(des_sus);

            sem_wait(&sem_respuesta_memoria);
            int confi=respuesta_memoria_global;
            pthread_mutex_unlock(&mutex_comunicacion_memoria);

            if (confi==OK){
                agregar_proceso_a_ready(proceso);
                log_info(logger_obligatorio,"## (%d) Pasa del estado SUSP_READY al Estado READY \n",proceso->pid);
                //LOGGER
            }
        }
        else if(r == SIN_ESPACIO){
            log_info(logger_obligatorio,"Sin espacio para desuspender un proceso \n");
        }

    }
    list_iterator_destroy(l_susp);
    pthread_mutex_unlock(&mutex_cola_susp_ready);
   /*
    pthread_mutex_lock(&mutex_cola_susp_block);
    list_sort(cola_susp_block, ordenar_suspendidos);
   
    t_list_iterator* l_susp_block = list_iterator_create(cola_susp_block);
    while(list_iterator_has_next(l_susp_block)){
        t_pcb* proceso= list_iterator_next(l_susp_block);

        pthread_mutex_lock(&mutex_comunicacion_memoria);
        t_paquete* paq=crear_paquete_op(HAY_ESPACIO);
        agregar_entero_a_paquete(paq,proceso->pid);
        enviar_paquete(paq,conexion_memoria);
        eliminar_paquete(paq);

        sem_wait(&sem_respuesta_memoria);
        int respuesta= respuesta_memoria_global;

        pthread_mutex_unlock(&mutex_comunicacion_memoria);

        if (respuesta==OK)
        {
            list_iterator_remove(l_susp_block);

            pthread_mutex_lock(&mutex_comunicacion_memoria);
            t_paquete* desuspecion= crear_paquete_op(DES_SUSPENCION_DE_PROCESO);
            agregar_entero_a_paquete(desuspecion,proceso->pid);
            enviar_paquete(desuspecion,conexion_memoria);
            eliminar_paquete(desuspecion);

            sem_wait(&sem_respuesta_memoria);
            int respuesta_para_pasar_blok=respuesta_memoria_global;

            pthread_mutex_unlock(&mutex_comunicacion_memoria);

            if(respuesta_para_pasar_blok==OK){
                proceso->tiempo_block=temporal_create();
                pthread_mutex_lock(&mutex_cola_block);
                list_add(cola_block,proceso);
                pthread_mutex_unlock(&mutex_cola_block);
                pthread_cond_signal(&cond_block);
                log_info(logger_obligatorio,"## %d Finalizo suspension y pasa a Block \n",proceso->pid);
                log_info(logger_obligatorio,"## (%d) Pasa del estado SUSP_BLOCK al Estado BLOCK \n",proceso->pid);
    
            }
        }
        } 
        list_iterator_destroy(l_susp_block);
        pthread_mutex_unlock(&mutex_cola_susp_block);*/
    }
        return NULL;
}
/*
void* exit_process(){
   
    while(1){
       
        sem_wait(&sem_listos_para_exit);
        while (!list_is_empty(cola_exit)) {
             pthread_mutex_lock(&mutex_cola_exit);
            t_pcb* p = list_remove(cola_exit, 0);
             pthread_mutex_unlock(&mutex_cola_exit);
            if (p) {
                log_info(logger_obligatorio, "## (%d) Finalizó su ejecución con motivo de EXIT \n", p->pid);

                t_paquete* paquete_fin_proceso = crear_paquete_op(FINALIZACION_DE_PROCESO);
                ////printf("Paquete fin proceso creado\n");    
                agregar_entero_a_paquete(paquete_fin_proceso,p->pid);
                //printf("Entero agregado al paquete\n");    
                enviar_paquete(paquete_fin_proceso, conexion_memoria);
                //printf("ACABO DE ENVIAR %d \n", conexion_memoria);
                    
                eliminar_paquete(paquete_fin_proceso);
                free(p->archivo);
                //printf("Entre a la funcion exit \n");
                if (p->tiempo_block){
                    temporal_destroy(p->tiempo_block);
                    //printf("Destruí el temporizador asociado al proceso PID: (%d) \n", p->pid);
                }
                pthread_mutex_lock(&mutex_lista_mutex);
                for(int i=0;i<list_size(lista_mutex);i++){
                    t_mutex_k* m=list_get(lista_mutex,i);
                    if(m->proceso_propietario==p){
                        ////printf()
                        m->proceso_propietario=NULL;
                        if(!list_is_empty(m->p_blocked)){
                            t_pcb* despertando = list_remove(m->p_blocked,0);
                            bool es_despertado(t_pcb* x){return x->pid==despertando->pid;}
                            pthread_mutex_lock(&mutex_cola_block);
                            t_pcb* proceso_a_despertar=list_remove_by_condition(cola_block,es_despertado);

                            pthread_mutex_unlock(&mutex_cola_block);
                            if (proceso_a_despertar!=NULL)
                            {
                                uint32_t nueva_prio=recalcular_prioridad_propietario(proceso_a_despertar);
                                if(nueva_prio!=proceso_a_despertar->prioridad_actual){
                                    cambiar_prioridad_proceso(proceso_a_despertar,nueva_prio);
                                    
                                    
                                   
                                    }
                                m->proceso_propietario=proceso_a_despertar;
                                m->estado=0;
                                agregar_proceso_a_ready(proceso_a_despertar);
                                reubicar_proceso_en_ready(proceso_a_despertar);
                                log_info(logger_obligatorio,"## (%d) Finalizo espera de mutex y pasa a READY \n",proceso_a_despertar->pid);
                                log_info(logger_obligatorio,"## (%d) Pasa del estado BLOCK al estado  READY \n",proceso_a_despertar->pid);
                            }
                            else{
                            pthread_mutex_lock(&mutex_cola_susp_block);
                            
                            proceso_a_despertar=list_remove_by_condition(cola_susp_block,es_despertado);

                            pthread_mutex_unlock(&mutex_cola_susp_block);
                            
                            if (proceso_a_despertar!=NULL)
                            {
                                pthread_mutex_lock(&mutex_cola_susp_ready);
                            
                                list_add(cola_susp_ready,proceso_a_despertar);

                                pthread_mutex_unlock(&mutex_cola_susp_ready);
                            
                                log_info(logger_obligatorio,"## (%d) Finalizo espera de mutex y pasa a SUSP READY \n",proceso_a_despertar->pid);

                                log_info(logger_obligatorio,"## (%d) Pasa del estado SUSP BLOCK al estado SUSP READY \n",proceso_a_despertar->pid);

                                m->proceso_propietario=proceso_a_despertar;
                                m->estado=0;
                            }
                            
                            }

                            
                        }
                    }
                }
                free(p);
                
            }
        }
       
    }
    return NULL;
}
*/
void* exit_process(){
    while(1){
        sem_wait(&sem_listos_para_exit);
        
        pthread_mutex_lock(&mutex_cola_exit);
        t_pcb* p = NULL;
        if (!list_is_empty(cola_exit)) {
            p = list_remove(cola_exit, 0);
        }
        pthread_mutex_unlock(&mutex_cola_exit);

        if (p != NULL) {
            log_info(logger_obligatorio, "## (%d) Finalizó su ejecución \n", p->pid);
            printf("MUERO EN ENVIAR PAQUETE DE FIN empaquete el pid %d\n",p->pid);
            // Notificación a Kernel Memory
            t_paquete* paquete_fin_proceso = crear_paquete_op(FINALIZACION_DE_PROCESO);

            agregar_entero_a_paquete(paquete_fin_proceso, p->pid);
            printf("MUERO EN pre mutex_comunicacion\n");
            pthread_mutex_lock(&mutex_comunicacion_memoria);
        
            enviar_paquete(paquete_fin_proceso, conexion_memoria);
           pthread_mutex_unlock(&mutex_comunicacion_memoria);

            eliminar_paquete(paquete_fin_proceso);
              printf("MUERO EN ARCHIVO\n");
            if (p->archivo != NULL) {
                free(p->archivo);
                p->archivo=NULL;
            }
           printf("MUERO EN TEMPORAL\n");
            if (p->tiempo_block){
                temporal_destroy(p->tiempo_block);
                p->tiempo_block=NULL;
            }
             printf("MUERO EN PRE GESTION DE MUTEX\n");
            // Gestión de Mutexes retenidos por el proceso
            pthread_mutex_lock(&mutex_lista_mutex);
            for(int i = 0; i < list_size(lista_mutex); i++){
                t_mutex_k* m = list_get(lista_mutex, i);
                if(m->proceso_propietario == p){
                    m->proceso_propietario = NULL;
                    //m->estado = 1;
                    if(!list_is_empty(m->p_blocked)){
                        t_pcb* despertando = list_remove(m->p_blocked, 0);
                        int pid_despertado=despertando->pid;
                        bool es_despertado(t_pcb* x){ return x->pid == pid_despertado; }
                        
                        pthread_mutex_lock(&mutex_cola_block);
                        t_pcb* proceso_a_despertar = list_remove_by_condition(cola_block, es_despertado);
                        pthread_mutex_unlock(&mutex_cola_block);

                        if (proceso_a_despertar != NULL) {
                            uint32_t nueva_prio = recalcular_prioridad_propietario(proceso_a_despertar);
                            if(nueva_prio != proceso_a_despertar->prioridad_actual){
                                cambiar_prioridad_proceso(proceso_a_despertar, nueva_prio);
                            }
                            m->proceso_propietario = proceso_a_despertar;
                            m->estado = 0;
                            reubicar_proceso_en_ready(proceso_a_despertar);
                            // agregar_proceso_a_ready(proceso_a_despertar);
                            log_info(logger_obligatorio,"## (%d) Finalizó espera de mutex y pasa a READY \n", proceso_a_despertar->pid);
                            log_info(logger_obligatorio,"## (%d) Pasa del estado BLOCK al estado READY \n", proceso_a_despertar->pid);
                        } else {
                            pthread_mutex_lock(&mutex_cola_susp_block);
                            proceso_a_despertar = list_remove_by_condition(cola_susp_block, es_despertado);
                            pthread_mutex_unlock(&mutex_cola_susp_block);

                            if (proceso_a_despertar != NULL) {
                                pthread_mutex_lock(&mutex_cola_susp_ready);
                                list_add(cola_susp_ready, proceso_a_despertar);
                                pthread_mutex_unlock(&mutex_cola_susp_ready);

                                log_info(logger_obligatorio,"## (%d) Finalizó espera de mutex y pasa a SUSP READY \n", proceso_a_despertar->pid);
                                log_info(logger_obligatorio,"## (%d) Pasa del estado SUSP BLOCK al estado SUSP READY \n", proceso_a_despertar->pid);

                                m->proceso_propietario = proceso_a_despertar;
                                m->estado = 0;
                            }else{
                                m->estado=1;
                                m->proceso_propietario=NULL;
                            }
                        }
                    }
                }
            }
            pthread_mutex_unlock(&mutex_lista_mutex);
             printf("MUERO EN DESPUES DE LA GESTION\n");
            sem_post(&sem_hay_block_a_suspReady);
             printf("MUERO EN HACER EL FREE A P\n");
            free(p);
        }
    }
    return NULL;
}

void reubicar_proceso_en_ready(t_pcb* p){
    if(strcmp(kernel_scheduler.algoritmo_planificador,"CMN")!=0) return;
    bool encontrado=false;
    for (int i=0;i<niveles_cola&& !encontrado;i++){
        
        pthread_mutex_lock(&colas_cmn[i]->mutex_cola);
        for (int j = 0 ; j < list_size(colas_cmn[i]->cola_procesos) ;j++){
            
            t_pcb* candidato_a_remover= list_get(colas_cmn[i]->cola_procesos,j);

            if(candidato_a_remover->pid==p->pid){
                list_remove(colas_cmn[i]->cola_procesos,j);
                encontrado=true;
                break;
            }
        }
        pthread_mutex_unlock(&colas_cmn[i]->mutex_cola);

    }
    if(encontrado){
        int nueva_prio=p->prioridad_actual;
        if(nueva_prio<niveles_cola){
            pthread_mutex_lock(&colas_cmn[nueva_prio]->mutex_cola);
            list_add(colas_cmn[nueva_prio]->cola_procesos,p);
            pthread_mutex_unlock(&colas_cmn[nueva_prio]->mutex_cola);
        }else{
            pthread_mutex_lock(&colas_cmn[niveles_cola-1]->mutex_cola);
            list_add(colas_cmn[niveles_cola-1]->cola_procesos,p);
            pthread_mutex_unlock(&colas_cmn[niveles_cola-1]->mutex_cola);
        }
        sem_post(&sem_esperando_en_ready);
        sem_post(&sem_listos_para_exec);
    }
    } 
