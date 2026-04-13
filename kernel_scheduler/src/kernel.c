#include <utils/hello.h>
#include <kernel.h>
t_log* logger;
t_log* logger_obligatorio;
t_config* config;

int main(int argc, char* argv[]) {
    saludar("kernel_scheduler");
    
    logger=iniciar_logger("kernel_scheduler");

    //Aca va la t_kernel


    return 0;
}
