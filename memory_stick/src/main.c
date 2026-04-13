#include <utils/hello.h>
#include <memory_sticky.h>


t_memory_stc m_stc;
t_log* logger;
t_config* config;
int main(int argc, char* argv[]) {
    saludar("memory_stick");
    logger=iniciar_logger(MEMORY_STK);
    config=iniciar_config(argv[1]);
    m_stc=iniciar_memory_stc();
    int socket_cpu=iniciar_servidor(m_stc.puerto_cpu);
    int esperar_cpu=esperar_cliente(socket_cpu);
    int conexion_cpu=  realizar_handshake(m_stc.ip_cpu,m_stc.puerto_cpu,"MEME_STICKY","CPU");
    


    return 0;
}

t_memory_stc iniciar_memory_stc(){
   t_memory_stc mt;
    
    mt.memory_delay=config_get_string_value(config,"MEMORY_DELAY");
    mt.puerto_cpu=config_get_string_value(config,"PUERTO_CPU");
    mt.ip_cpu=config_get_string_value(config,"IP_CPU");



    return mt;
}