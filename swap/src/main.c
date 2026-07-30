#include <utils/hello.h>
#include <swap.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <libgen.h>
#include <string.h>
#include <fcntl.h>   // Para open() y O_CREAT
#include <unistd.h>  // Para ftruncate(), pread(), pwrite()

t_log* logger;
t_config* config;
t_swap swapy;
int tamanio_bloque__;
int tamanio_archivo__ ;

int main(int argc, char* argv[]) {
    saludar("swap");
    logger=iniciar_logger(SWAP);
    config=iniciar_config(argv[1]);
    swapy=iniciar_swap();

    int conexion_kernel_memory = iniciar_servidor(swapy.puerto_kernel_memory);
    int cliente_KM = esperar_cliente(conexion_kernel_memory);
//    int conexion_kernel_memory=realizar_handshake(swapy.ip_kernel_memory,swapy.puerto_kernel_memory,"SWAP","KERNEL_MEMORY");
    log_info(logger,"## Conectado a Kernel Memory \n");

    printf("a ver el block size: %d\n", swapy.block_size);

    tamanio_bloque__ = swapy.block_size;
    printf("asignando tamanio bloque\n");
    tamanio_archivo__ = swapy.swap_file_size;
    printf("asigando tamanio archivo\n");
    t_paquete* paquete=crear_paquete_op(SWAP);

    agregar_entero_a_paquete(paquete,tamanio_bloque__);

    agregar_entero_a_paquete(paquete,tamanio_archivo__);
    printf("antes de enviar el paquete\n");
    enviar_paquete(paquete,cliente_KM);
    
    printf("antes de eliminar el paquete\n");

    eliminar_paquete(paquete);

    printf("antes de abrir el archivo con el directorio %s \n",swapy.swap_file_path);

    int file = open_file(swapy.swap_file_path,tamanio_archivo__);
    printf("antes del while\n");
    while(1){
        int op = recibir_operacion(cliente_KM);
        switch (op)
        {
        case READ_BLOCK:{
            /* uint32_t bloque_r = recibir_entero(conexion_kernel_memory);

            log_info(logger,"## Lectura del Bloque: < %d >",bloque_r);

            void* buffer = malloc(tamanio_bloque__); */
            log_info(logger,"dentro de read_block man \n");
            t_list* paquetito_de_KM = recibir_paquete(cliente_KM);
            int numero_del_bloque = *(int*)list_get(paquetito_de_KM, 0);

            log_info(logger,"## Lectura del Bloque: %d \n",numero_del_bloque);

            list_destroy_and_destroy_elements(paquetito_de_KM, free);
            
            void* buffer = malloc(tamanio_bloque__);
            printf("despues de crear el buffer de read block\n");
            pread(file, buffer, tamanio_bloque__, numero_del_bloque * tamanio_bloque__);
            printf("ya leido la wea\n");
            t_paquete* p = crear_paquete_op(FIN_READ_BLOCK);

            agregar_a_paquete(p,buffer,tamanio_bloque__); 

            enviar_paquete(p,cliente_KM);

            eliminar_paquete(p);
            
            free(buffer);
            break;}
        case WRITE_BLOCK:{
            //corregir con el recibir_paquete y traer la data
           /*  uint32_t bloque = recibir_entero(conexion_kernel_memory);

            log_info(logger,"## Escritura del Bloque: < %d >",bloque);

            int data_size;
            
            void*data = recibir_buffer(&data_size,conexion_kernel_memory); */
            log_info(logger,"dentro de WRITE_BLOCK man \n");
            t_list* paquetito_de_KM = recibir_paquete(cliente_KM);
            int numero_del_bloque = *(int*)list_get(paquetito_de_KM, 0);

            log_info(logger,"## Escritura del Bloque: %d \n",numero_del_bloque);

            void* data = list_get(paquetito_de_KM, 1);
            printf("despues de crear el data de write block\n");
            pwrite(file, data, tamanio_bloque__, numero_del_bloque * tamanio_bloque__);
            printf("ya escrito la wea\n");
            t_paquete* p_ = crear_paquete_op(OK);
            
            enviar_paquete( p_, cliente_KM);
            
            eliminar_paquete( p_);
            list_destroy_and_destroy_elements(paquetito_de_KM, free);
            break;
        }
        default:
            break;
        }


    }


     close(file);
    return 0;
}


void crear_directorios_para_archivo(const char* ruta_completa) {
    // 1. Aislamos solo la ruta de directorios
    char* ruta_copia = strdup(ruta_completa);
    char* directorio_padre = dirname(ruta_copia); // Ej: extrae "/tmp/tp_swap"
    
    char tmp[256];
    char* p = NULL;
    snprintf(tmp, sizeof(tmp), "%s", directorio_padre);
    
    // 2. Iteramos sobre cada delimitador '/' creando el árbol
    for (p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = 0; // Truncamos temporalmente el string
            mkdir(tmp, 0777); // Syscall para crear el directorio base
            *p = '/'; // Restauramos el delimitador
        }
    }
    // 3. Creamos el último nivel del directorio
    mkdir(tmp, 0777);
    
    free(ruta_copia);
}

int open_file(char* rt_completa, int tamanio) {
    printf("antes de abrir el archivo con el directorio %s\n", rt_completa);
    
    // 1. Creamos la estructura de directorios de forma segura
    crear_directorios_para_archivo(rt_completa);
    
    // 2. Usamos open() para obtener un File Descriptor (int)
    printf("abriendo el file...\n");
    int file = open(rt_completa, O_RDWR | O_CREAT, 0666);
    
    if (file != -1) {
        printf("Archivo abierto/creado. Truncando a %d bytes\n", tamanio);
        ftruncate(file, tamanio);
    } else {
        log_error(logger, "Fallo critico al abrir o crear el archivo en: %s", rt_completa);
    }
    
    return file;
}

/*
int crear_dirs_recursivo(char* path){
    printf("dentro de crear dirs recursivo \n");
    char* path_copia = strdup(path);
    char*dir_solo=dirname(path_copia);

    struct stat st;
    printf("antes del if de dirs recursivo \n");
    if (stat(dir_solo, &st) == -1) {
        // Caso base: si es "." o "/", paramos la recursión
        if (strcmp(dir_solo, ".") != 0 && strcmp(dir_solo, "/") != 0) {
            printf("antes de lo recursivinio \n");
            crear_dirs_recursivo(dir_solo); 
        }
        
        // Intentamos crear este nivel
        if (mkdir(dir_solo, 0755) == -1 && errno != EEXIST) {
            printf("NO SE QUE PASA ACAAAAAA \n");
            free(path_copia);
            return -1;
        }
    }
    /*
    if (stat(dir_solo,&st)==-1)
    {
        if(crear_dirs_recursivo(dir_solo)==-1){
            //free(dir_solo);
            return -1;
        }
        if(mkdir(dir_solo,0755)==-1 &&errno!=EEXIST){
            //free(dir_solo);
            return -1;
        }
    }
    //free(dir_solo);
    printf("just a freee \n");
    free(path_copia);
    return 0;
}
/*
int open_file(char* rt_completa,int tamanio){

    char*dir_solo=dirname(rt_completa);

    if(crear_dirs_recursivo(dir_solo)==-1){
        return -1;
    }
    //free(dir_solo);

    int file=open(rt_completa,O_RDWR | O_CREAT, 0666);

    ftruncate(file,tamanio);

    return file;

}
int open_file(char* rt_completa, int tamanio) {
    // Creamos la estructura de directorios usando la función corregida
    printf("dentro del open file \n");
    if (crear_dirs_recursivo(rt_completa) == -1) {
        printf("Fallo al crear directorios para SWAP\n");
        return -1;
    }

    // rt_completa está intacto porque la función recursiva usó copias.
    // open() recibirá una ruta válida, no basura de memoria.
    printf("abriendo el file(? \n");
    int file = open(rt_completa, O_RDWR | O_CREAT, 0666);
    
    if (file != -1) {
        printf("algo paso gente, a revisar \n");
        ftruncate(file, tamanio);
    }
    
    return file;
}*/



 t_swap iniciar_swap(){
    t_swap s;

    s.ip_kernel_memory=config_get_string_value(config,"IP_KERNEL_MEMORY");
    s.puerto_kernel_memory=config_get_string_value(config,"PUERTO_MEMORIA");
    s.swap_file_path=config_get_string_value(config,"SWAP_FILE_PATH");

    //INTS
    s.block_size=config_get_int_value(config,"BLOCK_SIZE");
    s.swap_file_size=config_get_int_value(config,"SWAP_FILE_SIZE");





    return s;
}