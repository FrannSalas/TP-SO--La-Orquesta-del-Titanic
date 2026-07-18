#include <utils/hello.h>
#include <kernel_memory.h>

// To do:
// URGENTE: BORRAR LA TABLA DE SEGMENTOS DE LOS REGISTROS EN UTILS DEL MAIN

// Parte relacionado con Stick:
// - hacer desconexión de memory stick (HECHO, toca testear)
// - cuando se conecta un stick, avisar a scheduler (HECHO, toca testear)
// - armar bien la espera de las instrucciones de parte de stick(stick no manda ninguna instruccion, menos falopa y más codigo) (HECHO)
// - mandarle un identificador de cada stick a cpu (Pendiente)

// Funciones Faltantes a desarrollar por completo:
// - Desuspención de procesos (HECHO)
// - Finalización de Procesos (HECHO)
// - Lectura de Datos STDIN/STDOUT (HECHO, falta ponerlo en las instruccioens de scheduler)
// - Escritura de Datos STDIN/STDOUT (HECHO, falta ponerlo en las instruccioens de scheduler)

// Parte de KM MAIN:
// - rehacer las conexión con swap, scheduler y cpu (EN PROCESO)


// Parte del Branch Main:
// borrar parametro4 en el t_instuccion del utils.h en la rama del main (HECHO)

// Correcciones a realizar con la presencia del Peperonni (URGENTE A HACER)
// corregir el tema del path (en el archivo de pseudocodigo), ta'mal y hay que ver como corregir con el nombre del archivo (verlo con Pizza)
// chequear swap que onda con los segmentos que se mandan a escribir (ya chequeado, se escriben a bloque.size completo) (HECHO)

// To do de Zhang y Gret:
// Finalización

// Dudas:
// - hacer el chequeo de espacio disponible en la interaccion con scheduler cuando nos pide crear segmento
// - Tener en cuenta la posibilidad de que nos pidan finaizar un proceso que estaba en swap
// - limitar el tamaño de los segmentos (Pendiente)
// - ver que se hace en caso de que quiere suspender pero no hay huecos (Caso Ignorar por no aparecer por ningun lado)
// - que hacer en lectura de datos si retorna NULL, tiramos segmentation fault? avisamos en algun lado y rompemos todo? que se hace?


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
int cliente_swap;
int contador_sticks;
t_list* lista_instrucciones_pid;

int main(int argc, char* argv[]) {
    saludar("kernel_memory");
    logger=iniciar_logger(KERNEL_MEMORY);
    config=iniciar_config(argv[1]);
    printf("rompe aca 1\n");
    kernel_memory = iniciar_kernel_memory();
    printf("rompe aca 2\n");
    lista_instruciones_pid=NULL;
    printf("rompe aca 3\n");
    sticks = list_create();
    printf("rompe aca 4\n");
    estructura_de_tamanios = list_create();
    lista_de_procesos = list_create();
    conexiones_cpu=list_create();
    contador_sticks = 0;
    printf("rompe aca 5\n");
    pthread_mutex_init(&mutex_estructuras_memoria, NULL);
    

    // int conexion_swap=realizar_handshake(kernel_memory.ip_swap,kernel_memory.puerto_swap,"Kernel_MEMORIA","SWAP");

    // int conexion_cpu = realizar_handshake(kernel_memory.ip_cpu,kernel_memory.puerto_cpu,"Kernel_MEMORIA","CPU");

    // int conexion_memory_sticky = realizar_handshake(kernel_memory.ip_memory_stick,kernel_memory.puerto_swap,"KERNEL_MEMORY","MEMORY_STICK");

    // int conexion_scheduler = realizar_handshake(kernel_memory.ip_scheduler, kernel_memory.puerto_scheduler, "Kernel_MEMORIA", "KERNEL_SCHEDULER");
    printf("rompe aca 6\n");
    pthread_t atiende_cpu, atiende_memory_stk, atiende_scheduler, atiende_swap;

    // pthread_create(&atiende_cpu, NULL, (void*) recibir_instrucciones_del_cpu, (void*) conexion_cpu);

    pthread_create(&atiende_memory_stk, NULL, (void*) manejo_de_stick, NULL);
    //int  socket_servidor_mem = iniciar_servidor(kernel_memory.puerto_escucha); //TO DO
    //int cliente_stick = esperar_cliente(socket_servidor_mem);
    pthread_create(&atiende_swap, NULL, (void*) recibir_swap, NULL);
    
    pthread_create(&atiende_scheduler, NULL, (void*) recibir_KS, NULL);

    pthread_create(&atiende_cpu, NULL, (void*) manejo_de_cpu, NULL);

    pthread_join(atiende_memory_stk, NULL);
    pthread_join(atiende_swap, NULL);
    pthread_join(atiende_scheduler, NULL);
    pthread_join(atiende_cpu, NULL);
    //TO DO: HAY QUE HACER EL PTHREAD_JOIN


    // pthread_create(&atiende_scheduler, NULL, (void*) recibir_instrucciones_del_planificador, (void*) conexion_scheduler);

    // pthread_detach(atiende_cpu);
    // pthread_detach(atiende_memory_stk);
    // pthread_detach(atiende_scheduler);
    pthread_mutex_destroy(&mutex_estructuras_memoria);
    pthread_mutex_destroy(&mutex_conexiones_cpu);
    return 0;
}
//Plantear posible tabla/lista auxiliar para poner ahi los procesos que vuelvan del swap en caso de que no haya espacio en los memory sticks

/*-----------------Funciones-------------------*/
//hay que chequear como hacer que detecte que se desconectó cualquier memory stick
void manejo_de_stick(){

    int socket_servidor_mem = iniciar_servidor(kernel_memory.puerto_memoria_sticky);
    int socket_de_control = iniciar_servidor(kernel_memory.puerto_memoria_sticky_control);

    while(1){
        int socket_datos = esperar_cliente(socket_servidor_mem);
        printf("\n Puerto escucha <%s>\n", kernel_memory.puerto_memoria_sticky);
        int cliente_vivo = esperar_cliente(socket_de_control);
        printf("conexion de control hecha");
        //esto es de prueba, se tiene que borrar luego
        /*t_cpu_km* cpu_de_prueba = malloc(sizeof(t_cpu_km));
        cpu_de_prueba->conexion_cpu = 1;
        cpu_de_prueba->identificador_cpu = 500;
        list_add(conexiones_cpu, cpu_de_prueba);*/
        //hasta acá es la prueba
        int tamanio_memory_stick;
        tamanio_memory_stick = recibir_tamanio_stk(socket_datos);
        printf("\n El tamanio del memory stick es: <%d>\n",tamanio_memory_stick);
        int puerto_escucha_cpu = recibir_entero_crudo(socket_datos);
        printf("puerto eschucha: %d", puerto_escucha_cpu);

        
        pthread_mutex_lock(&mutex_conexiones_cpu);
        if(list_size(conexiones_cpu) != 0){
            
            t_list_iterator* iterador_de_cpus = list_iterator_create(conexiones_cpu);
            
            while(list_iterator_has_next(iterador_de_cpus)){
                t_cpu_km* la_cpu = list_iterator_next(iterador_de_cpus);
                t_paquete* informar_nuevo_stick = crear_paquete_op(NUEVO_STICK);
                agregar_entero_a_paquete(informar_nuevo_stick, puerto_escucha_cpu);
                enviar_paquete(informar_nuevo_stick, la_cpu->conexion_cpu);
                eliminar_paquete(informar_nuevo_stick);
            }
            list_iterator_destroy(iterador_de_cpus);
            pthread_mutex_unlock(&mutex_conexiones_cpu);
        }
        pthread_mutex_lock(&mutex_estructuras_memoria);
        memoria_Total += tamanio_memory_stick;
        printf("tamanio total antes de agregar el stick: %d\n", memoria_Total);
        stk_estructura* sticky = malloc(sizeof(stk_estructura));
        sticky->id = puerto_escucha_cpu;
        sticky->socket_vivo = cliente_vivo;
        sticky->socket = socket_datos;
        sticky->tama_stk = tamanio_memory_stick;
        list_add(sticks, sticky);
        contador_sticks++;
        printf("en la parte donde se agrega el tamanio del stick a espacios libre\n");
        
        agregar_espacio_libre(tamanio_memory_stick);
        // estructura_de_tamanios a agregar los tamaños disponibles y mantener ese espacio de los que ya existen (ya hecho, queda verificar)
        send(socket_datos, &sticky->id, sizeof(int), 0);
        pthread_mutex_unlock(&mutex_estructuras_memoria);
        //enviar_entero(sticky->socket, cliente_stk); //envio el socket para identificar cada stick
        

        log_info(logger, "El stick <%d> está conectado y tiene tamaño <%d>\n", sticky->id, tamanio_memory_stick);
        
        
        pthread_t hilo_vigilante;
        pthread_create(&hilo_vigilante, NULL, monitorear_stick_conectado, (void*) sticky);
        pthread_detach(hilo_vigilante);

        // pthread_mutex_lock(&mutex_estructuras_memoria);
        // agregar_espacio_libre(tamanio_memory_stick);
        // pthread_mutex_unlock(&mutex_estructuras_memoria);
        // estructura_de_tamanios a agregar los tamaños disponibles y mantener ese espacio de los que ya existen (ya hecho, queda verificar)
 
        //enviar_entero(sticky->socket, socket_datos); //envio el socket para identificar cada stick

        log_info(logger, "El stick <%d> está conectado y tiene tamaño <%d>\n", sticky->id, tamanio_memory_stick);
        
        /* printf("creando proceso\n");
        sleep(3);
        crear_proceso(13);
        printf("proceso supuestamente creado\n");

        int a = 10;
        crear_segmento(13, 1, 25, &a);
        printf("creando segmento\n");
        estructura_del_proceso* procesoPatata = list_get(lista_de_procesos, 0);
        printf("del proceso:\n");
        sleep(2);
        printf("el PID del proceso encolado:%d\n",procesoPatata -> pid_proceso);
        estructura_del_segmento* segmentitos = list_get(procesoPatata -> segmentosss, 0);
        printf("del segmento\n");
        printf("el ID del segmento:%d\n", segmentitos -> id_segmento);
        printf("la direccion del segmento:%d\n", segmentitos -> base_direccion);
        printf("el tamanio del segmento:%d\n", segmentitos -> tamanio_segmento);

        printf("tamanio total al final de todo: %d\n", memoria_Total); */

    }
}

void recibir_swap(){
    swapito = realizar_handshake_persistente(kernel_memory.ip_swap,kernel_memory.puerto_swap,"KERNEL MEMORY","SWAP");

    t_list* paquete_de_swap = recibir_2enteros(swapito);

    tamanio_bloque = (int)(uintptr_t) list_get(paquete_de_swap, 0);
    tamanio_del_file = (int)(uintptr_t) list_get(paquete_de_swap, 1);

    cantidad_de_bloques = tamanio_del_file / tamanio_bloque;
    pthread_mutex_lock(&mutex_estructuras_memoria);
    array_de_bloques = malloc(cantidad_de_bloques * sizeof(estructura_bloques));
    pthread_mutex_unlock(&mutex_estructuras_memoria);
    inicializar_array_de_bloques();

    list_destroy(paquete_de_swap);

}

void recibir_KS(){
    conexion_KS = iniciar_servidor(kernel_memory.puerto_scheduler);
    int cliente_KS = esperar_cliente(conexion_KS);
    while(1){
        int codigo_operacion = recibir_operacion(cliente_KS);
        switch(codigo_operacion){
            case CREACION_DE_SEGMENTO:
                log_info(logger, "Recibiendo solicitud de creación de segmento desde el scheduler\n");
                t_list* elementos_paquete = recibir_paquete(cliente_KS);
                int pidDelProceso = (int)(uintptr_t) list_get(elementos_paquete, 0);
                int idDelSegmento = (int)(uintptr_t) list_get(elementos_paquete, 1);
                int tamanioDelNuevoSegmento = (int)(uintptr_t) list_get(elementos_paquete, 2);
                void* bytes_a_escribir = list_get(elementos_paquete, 3);
                crear_segmento(pidDelProceso, idDelSegmento, tamanioDelNuevoSegmento, bytes_a_escribir, buscar_espacio(tamanioDelNuevoSegmento));
                t_paquete* p=crear_paquete_op(OK);
                enviar_paquete(p,cliente_KS);
                eliminar_paquete(p);
                list_clean_and_destroy_elements(elementos_paquete, free);
                list_destroy(elementos_paquete);
                break;
            case FINALIZACION_DE_PROCESO:
                //TO DO
                int pid_a_liberar=recibir_entero(cliente_KS);
                //deberia buscara l proceso y liberar todos los segmenteos asociados
                finalizacion_de_proceso(pid_a_liberar);
                //logear_finalizacion de proceso
                t_paquete* a=crear_paquete_op(OK);
                enviar_paquete(a,cliente_KS);
                eliminar_paquete(a);

                    break;
            case OK_DESALOJO:
                // Es cuando KS desaloja todas las Cpus entonces manda OK_SESALOJO para empezar la compactacion

                compactacion();
                usleep((atoi(kernel_memory.compactacion_delay))*1000);
               
                t_paquete* b=crear_paquete_op(FIN_COMPACTACION);
                enviar_paquete(b,cliente_KS);
                eliminar_paquete(b);
             
                    break;
            case CREACION_DE_PROCESO:
                t_list* pid_archivo= recibir_string_entero(cliente_KS);
                char* nombre_archivo= list_get(pid_archivo,0);
                int pid = (int)(uintptr_t)list_get(pid_archivo,1);
                log_info(logger,"## Proceso <Creado/Destruido> -  PID: <%d>",pid);
                
                crear_proceso(pid); 
                pthread_mutex_lock(&mutex_estructuras_memoria);
                lista_instruciones_pid=realloc(lista_instruciones_pid,sizeof(t_list*)*list_size(lista_de_procesos));

                cargar_instrucciones_desde_archi(nombre_archivo,lista_instruciones_pid[list_size(lista_de_procesos)-1]);
                pthread_mutex_unlock(&mutex_estructuras_memoria);
                t_paquete* paquete_res=crear_paquete_op(OK);
                enviar_paquete(paquete_res,cliente_KS);
                eliminar_paquete(paquete_res);
                list_destroy_and_destroy_elements(pid_archivo,free);
                 t_paquete* c=crear_paquete_op(OK);
                enviar_paquete(c,cliente_KS);
                eliminar_paquete(c);
                
                    break;
            case LECTURA_DE_DATOS:
                    t_list*  pid_dr_fis_tam_leer = recibir_3enteros(cliente_KS);
                    int pid_lectura_datos=list_get(pid_dr_fis_tam_leer,0); //no lo usa para que lo tiene?
                    int drFis=list_get(pid_dr_fis_tam_leer,1);
                    int tamanio=list_get(pid_dr_fis_tam_leer,2);
                    
                    
                    void* buf = leer_datos(drFis,tamanio);
                    
                    t_paquete* p_lectura=crear_paquete_op(OK);
                    agregar_void_a_paquete(p_lectura,buf,tamanio);
                    enviar_paquete(p_lectura,cliente_KS);
                    eliminar_paquete(p_lectura);
                    
                        
                    list_destroy_and_destroy_elements(pid_dr_fis_tam_leer,free);
                    t_paquete* d=crear_paquete_op(OK);
                    enviar_paquete(d,cliente_KS);
                    eliminar_paquete(d);
                        break;
            case ESCRITURA_DE_DATOS:
                    t_list* elementos_a_escribir = recibir_string_entero(cliente_KS);
                    int pid_escritura_datos =list_get(elementos_a_escribir,0);
                    int dir_fisic = list_get(elementos_a_escribir,1);
                    int tam = list_get(elementos_a_escribir, 2);
                    void* contenido = list_get(elementos_a_escribir, 3);

                    escritura_datos(dir_fisic, tam, contenido);
                    list_destroy_and_destroy_elements(elementos_a_escribir,free);
                    t_paquete* f = crear_paquete_op(OK);
                    enviar_paquete(f,cliente_KS);
                    eliminar_paquete(f);
                        break;
            case ELIMINACION_DE_SEGMENTO:
                t_list* pid_id_segmento=recibir_2enteros(cliente_KS);
                int pid_eliminacion_segmento=list_get(pid_id_segmento,0),id_seg=list_get(pid_id_segmento,1);
                 eliminar_segmento(pid_eliminacion_segmento,id_seg);
                 list_destroy_and_destroy_elements(pid_id_segmento,free);
                t_paquete* g=crear_paquete_op(OK);
                enviar_paquete(g,cliente_KS);
                eliminar_paquete(g);
                    break;
            case DES_SUSPENCION_DE_PROCESO:
                int pid_desuspencion_proceso =recibir_entero(cliente_KS);
                des_suspencion_de_proceso(swapito,pid_desuspencion_proceso);
                 t_paquete* h=crear_paquete_op(OK);
                enviar_paquete(h,cliente_KS);
                eliminar_paquete(h);
                    break;
            case SUSPECION_DE_PROCESO:
                int pid_suspencion_proceso =recibir_entero(cliente_KS);
                suspencion_de_procesos(swapito,pid_suspencion_proceso);
                 t_paquete* i=crear_paquete_op(OK);
                enviar_paquete(i,cliente_KS);
                eliminar_paquete(i);
                    break;


                
        }
    }

}

t_instruccion* buscar_instruccion(uint32_t pc_insturccion,int pid_instruccion){
    
    t_instruccion *devolver=NULL;
    pthread_mutex_lock(&mutex_estructuras_memoria);    
 
    for(int i =0; i<list_size(lista_de_procesos);i++){
        estructura_del_proceso* pr = list_get(lista_de_procesos,i);
        if(pr->pid_proceso==pid_instruccion){
            devolver=list_get(lista_instruciones_pid[i],pc_insturccion);
        }
    }
    pthread_mutex_unlock(&mutex_estructuras_memoria);
    return devolver;
}

void cargar_instrucciones_desde_archi(char* nombre_archivo,t_list* lista_instrucciones){
    
    FILE* archivo =fopen(nombre_archivo, "r");

    int indice_instruccion=0;

    char linea [200];

    while(fgets(linea,200,archivo)!=NULL && indice_instruccion<200){
        t_instruccion* instruccion =malloc(sizeof(t_instruccion));
        
        char* tokken =strtok(linea,"\t\n");

        int param_count=0;

        while((tokken!=NULL&&param_count<3)){
            switch (param_count)
            {
            case 0 :
                instruccion->parametros1="";
                instruccion->parametros1=strdup(tokken);

                break;
            case 1 :
                instruccion->parametros2="";
                instruccion->parametros2=strdup(tokken);
                
                break;
            case 2 :
                instruccion->parametros3="";
                instruccion->parametros3=strdup(tokken);
                
                break;
            default:
                break;
            }
            tokken = strtok(NULL,"\t\n");
            param_count++;
        }
        list_add(lista_instrucciones,instruccion);
        indice_instruccion++;
    }
    fclose(archivo);

}

void* monitorear_stick_conectado(void* arg) {
    stk_estructura* el_stick = (stk_estructura*) arg;
    int trash;
    
    int status = recv(el_stick->socket, &trash, sizeof(int), MSG_WAITALL);
    
    if (status <= 0) {
        log_error(logger, "El Memory Stick en socket <%d> se desconectó!", el_stick->socket);
        
        t_paquete* paquete_corrupcion = crear_paquete_op(MEMORIA_CORRUPTA); 
        enviar_paquete(paquete_corrupcion, conexion_KS); 
        eliminar_paquete(paquete_corrupcion);
        
        close(el_stick->socket);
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

void manejo_de_cpu(){
     
     int socket_servidor_mem = iniciar_servidor(kernel_memory.puerto_cpu);
     while(1){
      int conexion_cpu_n= esperar_cliente(socket_servidor_mem);
      int r= recibir_operacion(conexion_cpu_n);
      int id_cpu=recibir_entero(conexion_cpu_n);
      t_cpu_km* cpu_n=malloc(sizeof(t_cpu_km));
      cpu_n->conexion_cpu=conexion_cpu_n;
      cpu_n->identificador_cpu=id_cpu;
      pthread_mutex_lock(&mutex_conexiones_cpu);
      list_add(conexiones_cpu,cpu_n);
      pthread_mutex_unlock(&mutex_conexiones_cpu);
      log_info(logger,"## CPU %d conectada ",id_cpu);
 
      pthread_t atender_peticiones_cpu;

      pthread_create(&atender_peticiones_cpu,NULL,(void*) recibir_peticiones_de_cpu,(void*) cpu_n);
      pthread_detach(&atender_peticiones_cpu);

     }
}

void recibir_peticiones_de_cpu(void* arg){
    t_cpu_km* cpu=(t_cpu_km*) arg;
    int conexion=cpu->conexion_cpu;
    while (1)
    {
        int cod_op=recibir_operacion(conexion);
        
        switch (cod_op)
        {
        case PEDIR_INSTRUCCION:
            t_list* prg_counter_pid=recibir_2enteros(conexion);

            uint32_t pc=list_get(prg_counter_pid,0);
            int pid= list_get(prg_counter_pid,1);

            t_instruccion* instruccion_ = buscar_instruccion(pc,pid);

                if(strcmp(instruccion_->parametros1,"NOOP")==0){
                    log_info(logger,"## Obtener Instruccion - pid - %d  - instruccion %s ",pid,instruccion_->parametros1);
                }

                if (strcmp(instruccion_->parametros1, "SET") == 0)
                {
                    log_info(logger,"## Obtener Instruccion - pid - %d  - instruccion %s ",pid,instruccion_->parametros1);
                }
                if (strcmp(instruccion_->parametros1, "SUM") == 0)
                {
                     log_info(logger,"## Obtener Instruccion - pid - %d  - instruccion %s ",pid,instruccion_->parametros1);
                }
                if (strcmp(instruccion_->parametros1, "SUB") == 0)
                {
                   log_info(logger,"## Obtener Instruccion - pid - %d  - instruccion %s ",pid,instruccion_->parametros1);
                    
                }
                if (strcmp(instruccion_->parametros1, "MOV_IN") == 0)
                {
                    log_info(logger,"## Obtener Instruccion - pid - %d  - instruccion %s ",pid,instruccion_->parametros1);
                }
                if (strcmp(instruccion_->parametros1, "MOV_OUT") == 0)
                {
                    log_info(logger,"## Obtener Instruccion - pid - %d  - instruccion %s ",pid,instruccion_->parametros1);
                }
            
                if (strcmp(instruccion_->parametros1, "JNZ") == 0)
                {
                   log_info(logger,"## Obtener Instruccion - pid - %d  - instruccion %s ",pid,instruccion_->parametros1);
                    
                }
                if (strcmp(instruccion_->parametros1, "STDOUT") == 0)
                {
                    log_info(logger,"## Obtener Instruccion - pid - %d  - instruccion %s ",pid,instruccion_->parametros1);
                }
                if (strcmp(instruccion_->parametros1, "STDIN") == 0)
                {
                    log_info(logger,"## Obtener Instruccion - pid - %d  - instruccion %s ",pid,instruccion_->parametros1);
                }
                if (strcmp(instruccion_->parametros1, "SLEEP") == 0)
                {
                    log_info(logger,"## Obtener Instruccion - pid - %d  - instruccion %s ",pid,instruccion_->parametros1);
                }
                if (strcmp(instruccion_->parametros1, "INIT_PROC") == 0)
                {
                    log_info(logger,"## Obtener Instruccion - pid - %d  - instruccion %s ",pid,instruccion_->parametros1);                                       
                }

                if (strcmp(instruccion_->parametros1, "MUTEX_CREATE") == 0)
                {
                   log_info(logger,"## Obtener Instruccion - pid - %d  - instruccion %s ",pid,instruccion_->parametros1); 
                }
                if (strcmp(instruccion_->parametros1, "MUTEX_LOCK") == 0)
                {
                    log_info(logger,"## Obtener Instruccion - pid - %d  - instruccion %s ",pid,instruccion_->parametros1);
                }
                if (strcmp(instruccion_->parametros1, "MUTEX_UNLOCK") == 0)
                {
                  log_info(logger,"## Obtener Instruccion - pid - %d  - instruccion %s ",pid,instruccion_->parametros1);
                }
                if (strcmp(instruccion_->parametros1, "MEM_ALLOC") == 0)
                {
                     log_info(logger,"## Obtener Instruccion - pid - %d  - instruccion %s ",pid,instruccion_->parametros1);                  
                }
                if (strcmp(instruccion_->parametros1, "MEM_FREE") == 0)
                {
                    log_info(logger,"## Obtener Instruccion - pid - %d  - instruccion %s ",pid,instruccion_->parametros1);
                }
                if (strcmp(instruccion_->parametros1, "COPY_MEM") == 0)
                {
                      log_info(logger,"## Obtener Instruccion - pid - %d  - instruccion %s ",pid,instruccion_->parametros1);
                }
                
            usleep((atoi(kernel_memory.intruccion_delay))*1000);
            t_paquete* paquete_instruccion_cpu= crear_paquete_op(PEDIR_INSTRUCCION);
            agregar_instruccion_a_paquete(paquete_instruccion_cpu,instruccion_);
            enviar_paquete(paquete_instruccion_cpu,conexion);

            eliminar_paquete(paquete_instruccion_cpu);
            
            
            break;
        case ACTUALIZAR_CONTEXTO:
            
            t_list* pid_contexto_actualizada=recibir_entero_contexto(conexion);
            int pid_actualizar_contexo= list_get(pid_contexto_actualizada,0);
            t_contexto_ejecucion* context=list_get(pid_contexto_actualizada,1);
            actualizar_contexto(pid_actualizar_contexo,context);

        break;
        case CONTEXTO_EJECUCION:
            int pid_ejecutando=recibir_entero(conexion);
            estructura_del_proceso* pepe= buscar_proceso(pid_ejecutando);
            t_paquete* p_context=crear_paquete_op(CONTEXTO_EJECUCION);
            agregar_contexto(p_context,pepe->registros);
            enviar_paquete(p_context,conexion);
            eliminar_paquete(p_context);

            break;
        case PEDIR_TAM_MAX_SEGMENTO:
                log_info(logger, "CPU solicitó el tamaño máximo de segmento.");
                int tam_max_segmento = atoi(kernel_memory.segmento_max);
                enviar_entero(tam_max_segmento, conexion);
                log_info(logger, "Se envió el tamaño máximo de segmento: %d", tam_max_segmento);
                break;
        // case DIRECCION_FISICA_TRADUCCIDA:
        //         int cpu_dir_fisica=recibir_entero(conexion);
 
        //     break;*/
        case CONSULTAR_SEGMENTO:
                t_list* paquetito = recibir_paquete(conexion);
                int pid_en_ejecucion = list_get(paquetito,0);
                int numero_de_segmento = list_get(paquetito,1);
                estructura_del_proceso* process = buscar_proceso(pid_en_ejecucion);
                estructura_del_segmento* el_seg = buscar_segmento(numero_de_segmento, process);
                stk_estructura* el_stick = stick_buscado(pid_en_ejecucion);
                int pos_ini_stick = posicion_inicial_del_stick(el_seg);
                int direccion_base = el_seg->base_direccion;
                int tamanio_del_seg = el_seg->tamanio_segmento;
                t_paquete* paquete_con_identificador = crear_paquete_op(RESPUESTA_SEGMENTO);
                agregar_entero_a_paquete(paquete_con_identificador, &el_stick->id);
                agregar_entero_a_paquete(paquete_con_identificador, direccion_base);
                agregar_entero_a_paquete(paquete_con_identificador, tamanio_del_seg);
                agregar_entero_a_paquete(paquete_con_identificador, pos_ini_stick);
                agregar_entero_a_paquete(paquete_con_identificador, &el_stick->tama_stk);
                enviar_paquete(paquete_con_identificador, conexion);
                eliminar_paquete(paquete_con_identificador);
        //     t_list* pid_num_segmento=recibir_2enteros(conexion);
                
             break;

        case PEDIR_TABLA_STICKS:
                log_info(logger, "CPU solicitó el stick.");
                t_list_iterator* iterador_de_sticks = list_iterator_create(sticks);
                t_paquete* paquete_de_sticks = crear_paquete_op(ENVIAR_TABLA_STICKS);
                agregar_entero_a_paquete(paquete_de_sticks, contador_sticks);
                while(list_iterator_has_next(iterador_de_sticks)){
                    stk_estructura* el_sticky = list_iterator_next(iterador_de_sticks);
                    agregar_entero_a_paquete(paquete_de_sticks, el_sticky->id);
                }
                list_iterator_destroy(iterador_de_sticks);
                enviar_paquete(paquete_de_sticks, conexion);
                eliminar_paquete(paquete_de_sticks);
                log_info(logger, "paquete con todos los sticks enviados");
                
                break;
        

        default:
            break;
        }

    }
    
}

stk_estructura* stick_buscado(int id_buscado) {
    
    // Función anidada (closure) para evaluar cada elemento de la t_list
    bool el_stick_buscado(void* elemento_lista) {
        stk_estructura* stick = (stk_estructura*) elemento_lista;
        return stick->id == id_buscado;
    };

    stk_estructura* stick_encontrado = list_find(sticks, el_stick_buscado);
    
    return stick_encontrado;
}

int posicion_inicial_del_stick(estructura_del_segmento* el_segmento){

    int direccion_base = el_segmento->base_direccion;
    int suma_sticks = 0;

    t_list_iterator* iterador = list_iterator_create(sticks);
    stk_estructura* el_stick;
    while(list_iterator_has_next(iterador)){
        el_stick = list_iterator_next(iterador);
        suma_sticks += el_stick->tama_stk;

        if(suma_sticks > direccion_base){
            suma_sticks -= el_stick->tama_stk;
            list_iterator_destroy(iterador);
            return suma_sticks;
        }
    }
    
    list_iterator_destroy(iterador);

}
//Cada memory stick se va apilando 


// esto ya ta solo recibir segmento, falta chequear (todo funciona en nuestra imaginación)
//checkpoints internos
//inicializar la estructura de la lista de los espacios libres
//liberar los espacios
//manejar los sticks

void agregar_espacio_libre(int tamanio_del_stick){
    estructura_tamanios* mas_espacio = malloc(sizeof(estructura_tamanios));
    if(list_is_empty(estructura_de_tamanios)){
        mas_espacio->direccion_memoria_disp = 0;
        mas_espacio->tamanio_espacio_disp = tamanio_del_stick;

        list_add(estructura_de_tamanios, mas_espacio);
    }
    else{
        int indice_del_ultimo_elemento = list_size(estructura_de_tamanios)-1;
        estructura_tamanios* ultimo_elemento_de_la_lista = list_get(estructura_de_tamanios, indice_del_ultimo_elemento);
        mas_espacio->direccion_memoria_disp = ultimo_elemento_de_la_lista -> direccion_memoria_disp + ultimo_elemento_de_la_lista->tamanio_espacio_disp;
        mas_espacio->tamanio_espacio_disp = tamanio_del_stick;
        list_add(estructura_de_tamanios, mas_espacio);
    }
    
}

//Segmentos
void crear_segmento(int pidDelProceso, int idDelSegmento, int tamanioDelNuevoSegmento, void* bytes_a_escribir, estructura_tamanios* espacio_disponible){
    printf("dentro de crear segmento\n");
    /* estructura_tamanios* espacio_disponible = buscar_espacio(tamanioDelNuevoSegmento); 
    if(espacio_disponible == NULL){
        t_paquete* paquete = crear_paquete_op(COMPACTAR);
        enviar_paquete(paquete, conexion_KS);
        eliminar_paquete(paquete);

        int codigo_operacion = recibir_operacion(conexion_KS);
        switch(codigo_operacion){
            case COMPACTAR:

        }
    } */
    printf("espacio encontrado\n");
    agregar_procesos_a_lista(pidDelProceso, idDelSegmento, tamanioDelNuevoSegmento, espacio_disponible -> direccion_memoria_disp);
    printf("proceso agregado a la lista\n");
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
    escribir_segmento_en_memoria(tamanioDelNuevoSegmento, bytes_a_escribir, espacio_disponible->direccion_memoria_disp, espacio_disponible->tamanio_espacio_disp);
    printf("post de escribir segmento en memoria\n");


    espacio_disponible->direccion_memoria_disp += tamanioDelNuevoSegmento;
    
    espacio_disponible->tamanio_espacio_disp -= tamanioDelNuevoSegmento; 

    log_info(logger,"## PID: <%d> - Segmento Creado <%d> - Tamaño: <%d>\n", pidDelProceso, idDelSegmento, tamanioDelNuevoSegmento);//TO DO: mandar este mensaje dentro de las instrucciones cuando se crea el segmento, no acá dentro
    //así se puede reutilizar esta función cuando desuspendemos el proceso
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
    t_list_iterator* iterador = list_iterator_create(sticks);
    stk_estructura* el_estick;
    int suma_sticks = 0; //sumando tamaños para saber en qué sticks estoy
    while(list_iterator_has_next(iterador)){
        el_estick = list_iterator_next(iterador);
        suma_sticks += el_estick->tama_stk;
        if(suma_sticks > direccion_espacio){

            if(suma_sticks >= direccion_espacio + tamanioDelNuevoSegmento){
                escribir_dato(direccion_espacio - (suma_sticks - tamanio_espacio), tamanioDelNuevoSegmento, el_estick->socket, bytes_a_escribir);
                log_info(logger, "enviando data desde primera mano :)\n");
                break;
            }
            else{
                int bytes_enviados = 0;
                while (bytes_enviados < tamanioDelNuevoSegmento){   
                    //tamaño del espacio de LA memoria stick 
                    int tamanio_a_enviar =  fmin(suma_sticks - (direccion_espacio + bytes_enviados), tamanioDelNuevoSegmento - bytes_enviados);
                    escribir_dato(direccion_espacio + bytes_enviados - (suma_sticks - tamanio_espacio), tamanio_a_enviar, el_estick->socket, bytes_a_escribir + bytes_enviados);
                    log_info(logger, "enviando data desde el deep loop :D\n");
                    bytes_enviados += tamanio_a_enviar;
                    if(bytes_enviados < tamanioDelNuevoSegmento && suma_sticks == direccion_espacio + bytes_enviados){
                        if(list_iterator_has_next(iterador)){
                            el_estick = list_iterator_next(iterador);
                            suma_sticks += el_estick->tama_stk;
                            log_info(logger, "se agregó stick :3\n");
                        } else {
                            log_error(logger, "NO TENGO MAS STICKS PARA ESCRIBIR WEY");
                            break; 
                        }
                    }
                }
            }
        }

        break;
    }

    list_iterator_destroy(iterador);
}

void escribir_dato(int direccion, int tamanio_segmento, int conexion, void* faltan_los_bytes){
    t_paquete* un_nombre = crear_paquete_op(ESCRITURA_DE_DATOS);
    agregar_a_paquete(un_nombre, direccion, sizeof(int));
    agregar_a_paquete(un_nombre, tamanio_segmento, sizeof(int));
    agregar_a_paquete(un_nombre, faltan_los_bytes, tamanio_segmento);
    enviar_paquete(un_nombre, conexion);
    log_info(logger, "paquete de segmento a memory stick :b");
    eliminar_paquete(un_nombre);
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
        
        escribir_dato(dir_actual, bytes_a_escribir, el_estick->socket, contenido_parcial);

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
        log_error(logger, "Error: Se intentó escribir más allá de la memoria física disponible.");
    }
}

estructura_tamanios* buscar_espacio(int tamanio){
    printf("dentro de buscar espacio\n");
    if(strcmp(kernel_memory.estrategia_alocacion, "BEST") == 0){
        printf("dentro del Best?\n");
        return buscar_menor_espacio(tamanio, estructura_de_tamanios);
    }
    else{
        return buscar_mayor_espacio(tamanio, estructura_de_tamanios);
    }
}

estructura_tamanios* buscar_menor_espacio(int tamanio, t_list* lista_tamanios){

    t_list_iterator* iterador = list_iterator_create(lista_tamanios);
    printf("declarando el iterador del menor espacio\n");
    estructura_tamanios* menor_tamanio = NULL;//adquiere el proximo elemento de la lista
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
    estructura_tamanios* mayor_tamanio = NULL;//adquiere el proximo elemento de la lista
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

void eliminar_segmento(int pidDelProceso, int id_seg) {

    estructura_del_proceso* proceso = buscar_proceso(pidDelProceso);

    bool id_del_segmento(void* ptr){
        estructura_del_segmento* segmento0 = (estructura_del_segmento*) ptr;
        return segmento0->id_segmento == id_seg;
    };

    estructura_del_segmento* segmento = list_remove_by_condition(proceso->segmentosss, id_del_segmento);

    gestion_eliminar_segmentos(segmento);

    free(segmento);
}

void gestion_eliminar_segmentos(estructura_del_segmento* segmento){

    t_list_iterator* iterador = list_iterator_create(estructura_de_tamanios);
    estructura_tamanios* espacio_actual = list_iterator_next(iterador);
    estructura_tamanios* espacio_anterior = NULL;
    int i = 0;

    while (list_iterator_has_next(iterador)){
        if (segmento->base_direccion < espacio_actual-> direccion_memoria_disp){
            if (espacio_anterior == NULL){ //el segmento esta antes del primer espacio_vacio
                //CASO 2
                if(segmento->base_direccion + segmento->tamanio_segmento == espacio_actual->direccion_memoria_disp){ //esto significa que el segmento esta contiguo a espacio_actual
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

void compactacion(){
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
                //escribir_segmento_en_memoria(segmento_actual->tamanio_segmento, bytes_a_escribir, 0, (segmento_actual->tamanio_segmento + segmento_actual->base_direccion));
                
                segmento_actual->base_direccion = desplazamiento_libre;
                free(bytes_a_escribir); 
            }
                /* oid* bytes_a_escribir = leer_segmento(segmento_actual);
                int posicion_a_escribir = segmento_anterior->tamanio_segmento + segmento_anterior->base_direccion;
                escribir_segmento_en_memoria(segmento_actual->tamanio_segmento, bytes_a_escribir, posicion_a_escribir, (segmento_actual->tamanio_segmento + (segmento_actual->base_direccion - posicion_a_escribir)));
 */        desplazamiento_libre += segmento_actual->tamanio_segmento;
    }
    list_iterator_destroy(iterador2);

    list_destroy(segmentos_totales);
    list_clean_and_destroy_elements(estructura_de_tamanios, free);

    estructura_tamanios* nuevo_espacio_disponible = malloc(sizeof(estructura_tamanios));
    
    nuevo_espacio_disponible->direccion_memoria_disp = desplazamiento_libre; 
    nuevo_espacio_disponible->tamanio_espacio_disp = memoria_Total - desplazamiento_libre;
    
    list_add(estructura_de_tamanios, nuevo_espacio_disponible);
  pthread_mutex_unlock(&mutex_estructuras_memoria);
    /* estructura_tamanios* nuevo_espacio_disponible = malloc(sizeof(estructura_tamanios));
    nuevo_espacio_disponible->direccion_memoria_disp = segmento_actual->base_direccion + segmento_actual->tamanio_segmento;
    nuevo_espacio_disponible->tamanio_espacio_disp = memoria_Total - nuevo_espacio_disponible->direccion_memoria_disp;
    list_add(estructura_de_tamanios, nuevo_espacio_disponible); */

}
 
bool menor_direccion(void* seg1, void* seg2) {
    estructura_del_segmento* segmento1 = (estructura_del_segmento*) seg1;
    estructura_del_segmento* segmento2 = (estructura_del_segmento*) seg2;
    return segmento1->base_direccion <= segmento2->base_direccion;
}
/*
void* leer_segmento(estructura_del_segmento* segmento){
    t_list_iterator* iterador = list_iterator_create(sticks);
    stk_estructura* el_estick; 
    int suma_sticks = 0; //sumando tamaños para saber en qué sticks estoy
    void* en_la_bolsa_de_doraemon;
    while(list_iterator_has_next(iterador)){
        el_estick = list_iterator_next(iterador); 
        suma_sticks += el_estick->tama_stk;
        if(suma_sticks > segmento->base_direccion){

            if(suma_sticks >= segmento->base_direccion + segmento->tamanio_segmento){
                en_la_bolsa_de_doraemon = auxiliar_leer_datos(segmento->base_direccion,segmento->tamanio_segmento, el_estick->socket);
                log_info(logger, "recibiendo data del segmento desde primera mano :)");
            }
            else{
                int bytes_leidos_de_a_poquito = 0;
                en_la_bolsa_de_doraemon = malloc(segmento->tamanio_segmento);
                
                while (bytes_leidos_de_a_poquito < segmento->tamanio_segmento){   
                    int bytes_a_leer =  fmin(suma_sticks - (segmento->base_direccion + bytes_leidos_de_a_poquito), segmento->tamanio_segmento - bytes_leidos_de_a_poquito);
                    void* bytes_lecturizados = auxiliar_leer_datos(segmento->base_direccion + bytes_leidos_de_a_poquito, bytes_a_leer, el_estick->socket);
                    memcpy((char*)en_la_bolsa_de_doraemon + bytes_leidos_de_a_poquito, bytes_lecturizados, bytes_a_leer);// + bytes leidos de a poquito para no pisar los datos
                    free(bytes_lecturizados);
                    log_info(logger, "data leída del segmento hasta el momento antes del loop");
                    bytes_leidos_de_a_poquito += bytes_a_leer;
                    if(suma_sticks == segmento->base_direccion + bytes_leidos_de_a_poquito){
                        el_estick = list_iterator_next(iterador);
                        suma_sticks += el_estick->tama_stk;
                        log_info(logger, "se agregó stick (en la lectura de segmento):3");
                    }
                }
            }
        }
    }

    list_iterator_destroy(iterador);

    return en_la_bolsa_de_doraemon;
}

void* leer_segmento_limitado(estructura_del_segmento* segmento, int limite){ // To do: Modificar la funcion en base al limite
    t_list_iterator* iterador = list_iterator_create(sticks);
    stk_estructura* el_estick; 
    int suma_sticks = 0; //sumando tamaños para saber en qué sticks estoy
    void* en_la_bolsa_de_doraemon;
    while(list_iterator_has_next(iterador)){
        el_estick = list_iterator_next(iterador); 
        suma_sticks += el_estick->tama_stk;
        if(suma_sticks > segmento->base_direccion){
            if(suma_sticks >= segmento->base_direccion + segmento->tamanio_segmento){
                en_la_bolsa_de_doraemon = auxiliar_leer_datos(segmento->base_direccion,segmento->tamanio_segmento, el_estick->socket);
                log_info(logger, "recibiendo data del segmento desde primera mano :)");
            }
            else{
                int bytes_leidos_de_a_poquito = 0;
                en_la_bolsa_de_doraemon = malloc(segmento->tamanio_segmento);
                
                while (bytes_leidos_de_a_poquito < segmento->tamanio_segmento){   
                    int bytes_a_leer =  fmin(suma_sticks - (segmento->base_direccion + bytes_leidos_de_a_poquito), segmento->tamanio_segmento - bytes_leidos_de_a_poquito);
                    void* bytes_lecturizados = auxiliar_leer_datos(segmento->base_direccion + bytes_leidos_de_a_poquito, bytes_a_leer, el_estick->socket);
                    memcpy((char*)en_la_bolsa_de_doraemon + bytes_leidos_de_a_poquito, bytes_lecturizados, bytes_a_leer);// + bytes leidos de a poquito para no pisar los datos
                    free(bytes_lecturizados);
                    log_info(logger, "data leída del segmento hasta el momento antes del loop");
                    bytes_leidos_de_a_poquito += bytes_a_leer;
                    if(suma_sticks == segmento->base_direccion + bytes_leidos_de_a_poquito){
                        el_estick = list_iterator_next(iterador);
                        suma_sticks += el_estick->tama_stk;
                        log_info(logger, "se agregó stick (en la lectura de segmento):3");
                    }
                }
            }
        }
    }

    list_iterator_destroy(iterador);

    return en_la_bolsa_de_doraemon;
}*/

void* leer_segmento(estructura_del_segmento* segmento){
    
    log_info(logger, "Iniciando lectura del segmento completo...");
    
    return leer_datos(segmento->base_direccion, segmento->tamanio_segmento);
}
/*
void* leer_datos(int direccion, int tamanio_a_leer){
    int* conexion_CPU = list_get(conexiones_cpu,0);
    envio_paquete_a_cpu(direccion, tamanio_a_leer, *conexion_CPU); //To do: hacer conexiones a cpu
    t_list* elementos_paquete = recibir_paquete(*conexion_CPU);
    int* direccion_fisica = list_get(elementos_paquete, 0);
    void* en_la_bolsa_de_eze = leer(*direccion_fisica, tamanio_a_leer);

    list_clean_and_destroy_elements(elementos_paquete, free);
    list_destroy(elementos_paquete);

    return en_la_bolsa_de_eze;
}
*/
/*void* leer_datos(int direccion_fisica, int tamanio){
    t_list_iterator* iterador = list_iterator_create(sticks);
    stk_estructura* el_estick;
    int suma_sticks = 0;
    void* en_la_bolsa_de_doraemon = NULL;
    while(list_iterator_has_next(iterador)){
        el_estick = list_iterator_next(iterador); 
        suma_sticks += el_estick->tama_stk;
        if(suma_sticks > direccion_fisica){

            if(suma_sticks >= direccion_fisica + tamanio){
                int offset_local = direccion_fisica - (suma_sticks - el_estick->tama_stk);
                en_la_bolsa_de_doraemon = auxiliar_leer_datos(offset_local, tamanio, el_estick->socket);
                log_info(logger, "recibiendo data del segmento desde primera mano :)");
                break;
            }
            else{
                int bytes_leidos_de_a_poquito = 0;
                en_la_bolsa_de_doraemon = malloc(tamanio);
                while (bytes_leidos_de_a_poquito < tamanio){   
                    int bytes_a_leer =  fmin(suma_sticks - (direccion_fisica + bytes_leidos_de_a_poquito), tamanio - bytes_leidos_de_a_poquito);
                    int offset_local = (direccion_fisica + bytes_leidos_de_a_poquito) - (suma_sticks - el_estick->tama_stk);

                    void* bytes_lecturizados = auxiliar_leer_datos(offset_local, bytes_a_leer, el_estick->socket);
                    memcpy(en_la_bolsa_de_doraemon + bytes_leidos_de_a_poquito, bytes_lecturizados, bytes_a_leer);
                    free(bytes_lecturizados);
                    log_info(logger, "data leída del segmento hasta el momento antes del loop");
                    bytes_leidos_de_a_poquito += bytes_a_leer;
                    if(suma_sticks == direccion_fisica + bytes_leidos_de_a_poquito){
                        if(list_iterator_has_next(iterador)){
                            el_estick = list_iterator_next(iterador);
                            suma_sticks += el_estick->tama_stk;
                            log_info(logger, "se agregó stick (en la lectura de segmento):3");
                        }
                    }
                }
            }
            break;
        }
    }
    list_iterator_destroy(iterador);
    return en_la_bolsa_de_doraemon;
}*/

void* leer_datos(int direccion_fisica, int tamanio) {
    t_list_iterator* iterador = list_iterator_create(sticks);
    void* en_la_bolsa_de_doraemon = malloc(tamanio);
    int suma_sticks = 0;
    int bytes_leidos = 0;
    stk_estructura* el_estick = NULL;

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

        void* datos_stick = auxiliar_leer_datos(dir_actual, bytes_a_leer, el_estick->socket);
        
        memcpy((char*)en_la_bolsa_de_doraemon + bytes_leidos, datos_stick, bytes_a_leer);
        free(datos_stick);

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
        log_error(logger, "Error: Se intentó leer más allá de la memoria física disponible");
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
    t_paquete* datos_a_leer = crear_paquete_op(LECTURA_DE_DATOS);
    agregar_a_paquete(datos_a_leer, direccion, sizeof(int));
    agregar_a_paquete(datos_a_leer, tamanio, sizeof(int));
    enviar_paquete(datos_a_leer, conexion);
    log_info(logger, "paquete de datos que queremos leer a memory stick :b");
    eliminar_paquete(datos_a_leer);

    t_list* elementos_paquete = recibir_paquete(conexion);
    void* bytes_recibidos = list_get(elementos_paquete, 0);
    void* bytes = malloc(tamanio);
    memcpy(bytes, bytes_recibidos, tamanio);
    list_clean_and_destroy_elements(elementos_paquete, free);
    list_destroy(elementos_paquete);

    return bytes;
}

void crear_proceso(int pid){ //TO DO: en la sección de crear proceso al recibir la instrucción, hay que ver el tema del path del archivo de instruccion.
    //t_contexto_ejecucion contexto_ejecucion;
    printf("antes del malloc\n");
    estructura_del_proceso* patata = malloc(sizeof(estructura_del_proceso));
    patata->registros = malloc(sizeof(t_contexto_ejecucion)); // TO DO: hay que cambiar la forma en cómo se elimina esa estructura (va en el finalizar_proceso)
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
    printf("pid y lista de segmentos creados en proceso\n");
    pthread_mutex_lock(&mutex_estructuras_memoria);
    list_add(lista_de_procesos, patata);
    pthread_mutex_unlock(&mutex_estructuras_memoria);
    printf("proceso encolado\n");
}

void actualizar_contexto(int pid, t_contexto_ejecucion* contexto){

    estructura_del_proceso* batata = buscar_proceso(pid); // al ser un listado con los punteros a esos procesos, simplemente modifico el proceso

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

}

estructura_del_proceso* buscar_proceso(int pid){

    bool pid_del_proceso(void* ptr){
        estructura_del_proceso* proceso0 = (estructura_del_proceso*) ptr;
        return proceso0->pid_proceso == pid;
    };
    pthread_mutex_lock(&mutex_estructuras_memoria);
    estructura_del_proceso* proceso = list_find(lista_de_procesos, (void*) pid_del_proceso);
    pthread_mutex_unlock(&mutex_estructuras_memoria);
    return proceso;
}

/*estructura_del_segmento* buscar_segmento(int numero_segmento, estructura_del_proceso* proceso){
    bool n_segmento(void* ptr){
        estructura_del_segmento* segmento0 = (estructura_del_segmento*) ptr;
        return segmento0->id_segmento == numero_segmento;
    };
    pthread_mutex_lock(&mutex_estructuras_memoria);
    estructura_del_segmento* segmento_en_si = list_find(proceso->segmentosss, (void*) n_segmento);
    pthread_mutex_unlock(&mutex_estructuras_memoria);
    return segmento_en_si;
}*/

estructura_del_segmento* buscar_segmento(int numero_segmento, estructura_del_proceso* proceso){
    estructura_del_segmento* segmento_encontrado = NULL;

    pthread_mutex_lock(&mutex_estructuras_memoria);
    // Iteramos de forma segura dentro del mutex
    for (int i = 0; i < list_size(proceso->segmentosss); i++) {
        estructura_del_segmento* seg = list_get(proceso->segmentosss, i);
        if (seg->id_segmento == numero_segmento) {
            segmento_encontrado = seg;
            break; // Lo encontramos, salimos del loop
        }
    }
    pthread_mutex_unlock(&mutex_estructuras_memoria);
    return segmento_encontrado;
}

// void* archivo_de_pseudocodigo(int pid, int pc){

//     FILE* archivo = fopen(kernel_memory.script_base, "r");//TO DO: corregir el tema del path, ta'mal y hay que ver como corregir con el nombre del archivo
//     for(int i = 0; i < pc; i++){
//         char* linea = malloc(25);
//         fgets(linea, 25, archivo);
//         free(linea);
//     }
//     char* linea = malloc(25);
//     fgets(linea, 25, archivo);
//     fclose(archivo);
//     return linea;
// }

t_instruccion instruccion_a_mandar(char* linea){
    char buffer = strdup(linea);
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

void suspencion_de_procesos(int conexion_swap, int pidDelProceso){

    estructura_del_proceso* proceso = buscar_proceso(pidDelProceso);
    t_list_iterator* iterador = list_iterator_create(proceso->segmentosss);
    estructura_del_segmento* segmento = list_iterator_next(iterador);

    while(list_iterator_has_next(iterador)){
        void* bytes = leer_segmento(segmento);
        int indice_donde_guardar_bloque = buscar_hueco_en_array();
        /* if(segmento->tamanio_segmento <= tamanio_bloque){
            if(indice_donde_guardar_bloque == -1){
                printf("NO HAY MÁS HUECOS PARA TERMINAR DE SUSPENDER EL PROCESO, YO TIRO ERROCITO CON AMOR");//to do: ver que se hace en caso de que quiere suspender pero no hay huecos
                break;//en el enunciado no dice nada, fingimos demencia sobre qué hacer al respecto jaja
            }
            array_de_bloques[indice_donde_guardar_bloque].pid_process = pidDelProceso;
            array_de_bloques[indice_donde_guardar_bloque].id_segmento = segmento->id_segmento;
            array_de_bloques[indice_donde_guardar_bloque].parte_segmento = 0;
            array_de_bloques[indice_donde_guardar_bloque].tamanio_del_segmento = segmento->tamanio_segmento;
            array_de_bloques[indice_donde_guardar_bloque].numero_de_bloque = indice_donde_guardar_bloque;
            t_paquete* paquete_a_swap = crear_paquete_op(WRITE_BLOCK);
            agregar_a_paquete(paquete_a_swap, indice_donde_guardar_bloque, sizeof(int));
            agregar_a_paquete(paquete_a_swap, bytes, segmento->tamanio_segmento);//cambiar EN SWAP
            //Hay que chequear cómo enviar la data para que la escriba swap, porque el recibir_entero una vez que agarra el entero, hace free a todo lo que tiene detrás
            enviar_paquete(paquete_a_swap, conexion_swap);

            int codigo_operacion = recibir_operacion(conexion_swap);
            while(codigo_operacion != OK){
                enviar_paquete(paquete_a_swap, conexion_swap);
                codigo_operacion = recibir_operacion(conexion_swap);
            }

            eliminar_paquete(paquete_a_swap);
            eliminar_segmento(pidDelProceso, segmento->id_segmento);
        }else{  */
            int bytes_leidos = 0;
            void* buffer = malloc(tamanio_bloque);
            int contador_parte_segmento = 0;
            for(bytes_leidos; bytes_leidos < segmento->tamanio_segmento; bytes_leidos += tamanio_bloque){
                if(indice_donde_guardar_bloque == -1){
                    printf("NO HAY MÁS HUECOS PARA TERMINAR DE SUSPENDER EL PROCESO, YO TIRO ERROCITO CON AMOR");//to do: ver que se hace en caso de que quiere suspender pero no hay huecos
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
                //Hay que chequear cómo enviar la data para que la escriba swap, porque el recibir_entero una vez que agarra el entero, hace free a todo lo que tiene detrás
                enviar_paquete(paquete_a_swap, conexion_swap);

                int codigo_operacion = recibir_operacion(conexion_swap);
                while(codigo_operacion != OK){
                    enviar_paquete(paquete_a_swap, conexion_swap);
                    codigo_operacion = recibir_operacion(conexion_swap);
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

}
//}
/*
void des_suspencion_de_proceso(int conexion_swap, int pid){

    estructura_del_proceso* proceso = buscar_proceso(pid);
    t_list* lista_de_los_bloques = list_create();
    int i = 0;
    while( i < cantidad_de_bloques){
        if(array_de_bloques[i].pid_process == pid){
            list_add_sorted(lista_de_los_bloques, &array_de_bloques[i], ete_va_ante);
        }
        i++;
    }

    if(list_is_empty(lista_de_los_bloques)){
        list_destroy(lista_de_los_bloques);
        return; 
    }


    void* buffer = malloc(primer_bloque->tamanio_del_segmento);

    t_list_iterator* iterador = list_iterator_create(lista_de_los_bloques);
    estructura_bloques* el_bloque = list_iterator_next(iterador);
    

    while(list_iterator_has_next(iterador)){

        int el_tamanio_del_segmento = el_bloque->tamanio_del_segmento;
        int bytes_leidos = 0;
        void* data_leido;
        while(bytes_leidos < el_tamanio_del_segmento){//cuando un bloque tiene el tamaño del segmento (bloque completo o parte del segmento)
            
            t_paquete* paquete_a_swap = crear_paquete_op(READ_BLOCK);
            agregar_entero_a_paquete(paquete_a_swap, el_bloque->numero_de_bloque);
            enviar_paquete(paquete_a_swap, conexion_swap);
            eliminar_paquete(paquete_a_swap);


            int codigo_operacion = recibir_operacion(conexion_swap);
            if(codigo_operacion == FIN_READ_BLOCK){
                t_paquete* paquete_de_swap = recibir_paquete(conexion_swap);
                data_leido = list_get(paquete_de_swap, 0);
                eliminar_paquete(paquete_de_swap);
            }
            bytes_leidos += tamanio_bloque;
            if(bytes_leidos > el_tamanio_del_segmento){
                //TO DO: traer los bytes necesarios, no todo el bloque
                memcpy(buffer + (bytes_leidos - tamanio_bloque), data_leido, el_bloque->tamanio_del_segmento - (bytes_leidos - tamanio_bloque));
            }
            else{
                memcpy(buffer + (bytes_leidos - tamanio_bloque), data_leido, tamanio_bloque);
            }

            if(list_iterator_has_next(iterador)){
                el_bloque = list_iterator_next(iterador);
            }
            else{
                break;
            }
        }
        //copiar los bytes y mandarlo a escribir a memoria, //usar 
        estructura_tamanios* alojamiento_del_segmento = buscar_espacio(el_tamanio_del_segmento);

        escribir_segmento_en_memoria(el_tamanio_del_segmento, buffer, alojamiento_del_segmento->direccion_memoria_disp, alojamiento_del_segmento->tamanio_espacio_disp);
    }
    list_iterator_destroy(iterador);

}
*/

void des_suspencion_de_proceso(int conexion_swap, int pid){

    estructura_del_proceso* proceso = buscar_proceso(pid);
    t_list* lista_de_los_bloques = list_create(); 
    
    int i = 0;
    pthread_mutex_lock(&mutex_estructuras_memoria);
    while( i < cantidad_de_bloques){ 
        
        if(array_de_bloques[i].pid_process == pid){
            list_add_sorted(lista_de_los_bloques, &(array_de_bloques[i]), ete_va_ante);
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
            enviar_paquete(pa,conexion_swap);
            eliminar_paquete(pa);
            int co=recibir_operacion(conexion_swap);
            if(co==FIN_READ_BLOCK){
                /*void* beaf=recibir_buffer(conexion_swap);
                int bytes_a_copiar = (tam_segm - offset < tamanio_bloque) ? tam_segm - offset : tamanio_bloque;
                memcpy((char*)buffer+offset,beaf,bytes_a_copiar);
                offset+=bytes_a_copiar;
                free(beaf);*/
                int size_payload = 0; 
                // Se pasa la dirección de memoria de size_payload y el socket
                void* beaf = recibir_buffer(&size_payload, conexion_swap); 
                if (beaf != NULL && size_payload > 0) {
                    int bytes_a_copiar = (tam_segm - offset < tamanio_bloque) ? tam_segm - offset : tamanio_bloque;
                    int bytes_reales = (size_payload < bytes_a_copiar) ? size_payload : bytes_a_copiar;
                    memcpy((char*)buffer + offset, beaf, bytes_reales);
                    offset += bytes_reales;
                    free(beaf);
                } else {
                    log_error(logger, "Error al recibir payload del bloque");

                }
            }
            blk->pid_process = -1;
        }
        estructura_tamanios* hueco=buscar_espacio(tam_segm);
        if(hueco==NULL){
            log_info(logger,"No hay espacio para restaurar segmento %d del PID %d",grupo->id_segmento,pid);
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
bool comparar_por_parte(void* a, void* b) {
    estructura_bloques* blk1 = (estructura_bloques*) a;
    estructura_bloques* blk2 = (estructura_bloques*) b;
    return blk1->parte_segmento < blk2->parte_segmento;
}

void finalizacion_de_proceso(int pid){
    
    estructura_del_proceso* el_proceso = buscar_proceso(pid);
    
    estructura_del_segmento* el_segmento; 

    while(!list_is_empty(el_proceso->segmentosss)){
        el_segmento = list_get(el_proceso->segmentosss, 0);
        
        // como eliminar Segmento elimina el elemento/segmento, me mueve el resto de ubicacion, es decir, si borro el que estaba en cero
        // el que estaba en 1 pasa ahora al lugar del 0, y si hago un iterador acá, se pone a mover al siguiente, por eso lo mejor es borrar el primer elemento
        //hasta que quede vacía
        eliminar_segmento(pid, el_segmento->id_segmento);
    }

    int indice_proceso = buscar_indice_del_proceso(pid);
    if(indice_proceso != -1) {
        list_remove_and_destroy_element(lista_de_procesos, indice_proceso, borrar_proceso);
    }
    pthread_mutex_lock(&mutex_estructuras_memoria);
    for (int i=0;i<cantidad_de_bloques;i++){
        if (array_de_bloques[i].pid_process==pid){
            array_de_bloques[i].pid_process=-1;
        }
    }
    pthread_mutex_unlock(&mutex_estructuras_memoria);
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
}

void borrar_proceso(void* elemento) {
    estructura_del_proceso* proceso = (estructura_del_proceso*) elemento;
    
    // Primero destruimos el t_list de segmentos
    if(proceso->segmentosss != NULL) {
        list_destroy(proceso->segmentosss);
    }
    free(proceso->registros);
    //liberamos el proceso
    free(proceso);
}

//void escribir_segmento_en_memoria(int tamanioDelNuevoSegmento, void* bytes_a_escribir, int direccion_espacio, int tamanio_espacio)
//estructura_tamanios* buscar_espacio(int tamanio)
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



// int recibir_instrucciones_del_cpu(int conexion_cpu){ //
// //Esto tiene que recibir instrucciones o lo que llegue del cpu
// // que corno va aca? un struct de algo? o que corno iria?
// //De cpu recibo el codigo de Operacion y contenido ()
// //paquete del socket (pid, contexto de ejecucion)  
// //nos llega el paquete, tenemos el pid, buscar en el pcb 

// //cada cpu esta asociadoa con un pid, esta manda el pid, el tamaño y el/los segmentos
//     while (1) {
//             int codigo_operacion = recibir_operacion(conexion_cpu);
            
//             switch (codigo_operacion) {
//             case MENSAJE:
//                 recibir_mensaje(conexion_cpu); //aca solo muestra el mensaje que recibe
//                 break;

//             // case CONTEXTO_EJECUCION:
//             //     int pid = recibir_entero(conexion_cpu);
//             //     t_list* lista;
                
//             //     log_info(logger, "Me llegaron los siguientes valores:\n");
//             //     list_iterate(lista, (void*) iterator);

//             //     free(lista);
//             //     break;

//             case -1:
//                 log_error(logger, "el cliente se desconecto. Terminando servidor");
//                 return EXIT_FAILURE;

//             default:
//                 log_warning(logger,"Operacion desconocida. No quieras meter la pata");
//                 break;
//             }
//         }

// }

//Kernel nos indica cuando un proceso va a ir a swap
/*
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
			lista = recibir_string_entero(conexion_scheduler); //me llega un char (seria el archivo), PID
            char* archivo = list_get(lista, 0);
            int pid = list_get(lista, 1);
            //To do: verificar si tenemos memoria para poder crear el proceso
            crear_proceso(pid); //suponiendo que tengo el espacio -> cpu manda el pid y el tamaño y con el pid me fijo todos los segmentos que tengo asociados y me fijo si hay espacio para ellos.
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
*/
// ------------------------------ahezthethik---------------

//AGREGAR A UTILS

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
    k.puerto_scheduler=config_get_string_value(config, "PUERTO_SCHEDULER");

    return k;
 }
