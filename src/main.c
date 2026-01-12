#include <stdio.h>
#include "../includes/az_sbus.h"
#include "../includes/config.h"

int main(int argc, char *argv[])
{
  AzServicebusConfig *config = {0};

  if(az_sbus_load_config(DEFOULT_CONNECTION_FILE, &config) != 0){
    fprintf(stderr, "Error al cargar la configuracion.\n");
    return 1;
  }

  if(!az_sbus_is_valid_config(&config)){
    fprintf(stderr, "Error de configuracion.\n");
    az_sbus_free_config(&config);
    return 1;
  }

  printf("Configuracion cargada con exito.\n");

  az_sbus_free_config(&config);

  return 1;
}
