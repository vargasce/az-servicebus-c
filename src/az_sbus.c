#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "../includes/az_sbus.h"
#include "../includes/config.h"
#include <cjson/cJSON.h>

// Load file config (connection.json)
int az_sbus_load_config(const char* filename, AzServicebusConfig* config){
  if(!filename || !config) return -1;

  // inicializamos por mayor seguridad
  memset(config, 0, sizeof(*config));

  // obtenemos un buffer con connection.json
  char *bufferstr = az_sbus_read_file(filename);

  if(!bufferstr) goto fail;

  // parseamos el json con CJSON
  cJSON *json = cJSON_Parse(bufferstr);
  
  if(!json){
    fprintf(stderr, "Error al parsear JSON. \n");
    goto fail;
  }

  const char *namespacebus = cJSON_GetObjectItem(json, "namespacebus")->valuestring;
  const char *sas_policy_name = cJSON_GetObjectItem(json, "sas_policy_name")->valuestring;
  const char *sas_key = cJSON_GetObjectItem(json, "sas_key")->valuestring;

  if(!namespacebus || !sas_policy_name || !sas_key){
    fprintf(stderr, "Faltan datos de configuracion. %s\n", filename);
    cJSON_Delete(json);
    free(bufferstr);
    goto fail;
  }

  config->namespacebus = namespacebus;
  config->sas_policy_name = sas_policy_name;
  config->sas_key = sas_key;

  // liberamos recursos
  cJSON_Delete(json);
  free(bufferstr);

  return 0;

  fail:
    az_sbus_free_config(config);
    return -1;
}

char *az_sbus_read_file(const char* filename){
  if(!filename) return NULL;

  FILE *fp = fopen(filename, "r");

  if(!fp){
    fprintf(stderr,"No se pudo abrir %s\n", filename);
    return NULL;
  }

  fseek(fp, 0, SEEK_END);
  long size = ftell(fp);
  rewind(fp);

  char* buffer = malloc(size + 1);

  if(!buffer){
    fprintf(stderr, "Error al solicitar memoria.\n");
    fclose(fp);
    return NULL;
  };

  fread(buffer, 1, size, fp );
  buffer[size] = '\0';

  fclose(fp);
  return buffer;
}


// Free memory config
void az_sbus_free_config(AzServicebusConfig *config){

}

// Valid complete config
int az_sbus_is_valid_config(AzServicebusConfig *config){
  return 0;
}


