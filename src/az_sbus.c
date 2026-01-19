#include "../includes/az_sbus.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
// #include "../includes/config.h"
#include "../includes/az_utils.h"
#include <cjson/cJSON.h>

// Load file config (connection.json)
int az_sbus_load_config(const char *filename, AzServicebusConfig *config) {
  if (!filename || !config)
    return -1;

  // inicializamos por mayor seguridad
  memset(config, 0, sizeof(*config));

  // obtenemos un buffer con connection.json
  char *bufferstr = az_sbus_read_file(filename);

  if (!bufferstr)
    goto fail;

  // parseamos el json con CJSON
  cJSON *json = cJSON_Parse(bufferstr);

  if (!json) {
    fprintf(stderr, "Error al parsear JSON. \n");
    goto fail;
  }

  char *namespacebus = cJSON_GetObjectItem(json, "namespacebus")->valuestring;
  char *sas_policy_name =
      cJSON_GetObjectItem(json, "sas_policy_name")->valuestring;
  char *sas_key = cJSON_GetObjectItem(json, "sas_key")->valuestring;

  if (!namespacebus || !sas_policy_name || !sas_key) {
    fprintf(stderr, "Faltan datos de configuracion. %s\n", filename);
    cJSON_Delete(json);
    free(bufferstr);
    goto fail;
  }

  config->namespacebus = ct_strdup(namespacebus);
  config->sas_policy_name = ct_strdup(sas_policy_name);
  config->sas_key = ct_strdup(sas_key);

  // liberamos recursos
  cJSON_Delete(json);
  free(bufferstr);

  return 0;

fail:
  az_sbus_free_config(config);
  return -1;
}

char *az_sbus_read_file(const char *filename) {
  if (!filename)
    return NULL;

  char *fullpath = build_path("", filename);

  if (!fullpath) {
    fprintf(stderr, "Error al generar path filename \n");
    return NULL;
  }

  FILE *fp = fopen(fullpath, "r");

  if (!fp) {
    perror("Fopen fallo.\n");
    fprintf(stderr, "No se pudo abrir %s\n", fullpath);
    return NULL;
  }

  fseek(fp, 0, SEEK_END);
  long size = ftell(fp);
  rewind(fp);

  char *buffer = malloc(size + 1);

  if (!buffer) {
    fprintf(stderr, "Error al solicitar memoria.\n");
    fclose(fp);
    return NULL;
  };

  fread(buffer, 1, size, fp);
  buffer[size] = '\0';

  fclose(fp);
  return buffer;
}

// Free memory config
void az_sbus_free_config(AzServicebusConfig *config) {
  if (!config)
    return;

  free(config->namespacebus);
  free(config->sas_policy_name);
  free(config->sas_key);
}

// Valid complete config
int az_sbus_is_valid_config(AzServicebusConfig *config) {
  if (!config)
    return 0;
  return config->namespacebus && strlen(config->namespacebus) > 0 &&
         config->sas_policy_name && strlen(config->sas_policy_name) > 0 &&
         config->sas_key && strlen(config->sas_key) > 0;
}
