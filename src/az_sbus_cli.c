#include "../includes/az_sbus.h"
#include "../includes/az_sbus_core.h"
#include "../includes/az_utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <curl/curl.h>

int az_sbus_init(const char *config_file){
  AzServicebusConfig config = {0};

  if(g_sbus.initialized) return 0;

  if(az_sbus_load_config(config_file, &config) != 0){
    fprintf(stderr, "Error al cargar la configuracion.\n");
    return 1;
  }

  if(!az_sbus_is_valid_config(&config)){
    fprintf(stderr, "Error de configuracion.\n");
    az_sbus_free_config(&config);
    return 1;
  }

  char *token = az_generate_sas_token(
    config.namespacebus,
    config.sas_policy_name,
    config.sas_key
  );

  if(!token){
    fprintf(stderr, "Error generar token.\n");
    az_sbus_free_config(&config);
    return -1;
  }

  g_sbus.namespacebus = ct_strdup(config.namespacebus);
  g_sbus.sas_token = ct_strdup(token);
  g_sbus.initialized = 1;

  az_sbus_free_config(&config);

  return 0;
}

// Callback para ignorar la respuesta (solo queremos código de estado)
static size_t write_callback(void *contents, size_t size, size_t nmemb, void *userp) {
    ((void)contents);
    ((void)userp);
    return size * nmemb;
}

int az_sbus_send_queue(const char *queue_name, const char *message) {
  if (!g_sbus.initialized || !queue_name || !message) {
      fprintf(stderr, "❌ Error: no se comprobaron todos los datos.\n");
      return -1;
  }

  // Construir URL: https://<namespace>/<queue>/messages
  size_t url_len = strlen(g_sbus.namespacebus) + strlen(queue_name) + 32;
  char *url = malloc(url_len);
  if (!url) {
      fprintf(stderr, "❌ Error de memoria al construir URL.\n");
      return -1;
  }
  snprintf(url, url_len, "https://%s/%s/messages", g_sbus.namespacebus, queue_name);

  CURL *curl = curl_easy_init();
  if (!curl) {
      fprintf(stderr, "❌ No se pudo iniciar libcurl.\n");
      free(url);
      return -1;
  }

  // Headers
  struct curl_slist *headers = NULL;
  headers = curl_slist_append(headers, "Content-Type: text/plain; charset=utf-8");

  char auth_header[1024];
  snprintf(auth_header, sizeof(auth_header), "Authorization: %s", g_sbus.sas_token);
  headers = curl_slist_append(headers, auth_header);

  // Configurar curl
  curl_easy_setopt(curl, CURLOPT_URL, url);
  curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
  curl_easy_setopt(curl, CURLOPT_POSTFIELDS, message);
  curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, (long)strlen(message));
  curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback); // ignorar cuerpo de respuesta
  curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L); // timeout de 30 segundos
  curl_easy_setopt(curl, CURLOPT_VERBOSE, 1L);

  // ¡Importante! Verificar certificados SSL (no deshabilites en producción)
  curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
  curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);

  // Ejecutar
  CURLcode res = curl_easy_perform(curl);
  long response_code = 0;
  if (res == CURLE_OK) {
      curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response_code);
  }

  // Limpieza
  curl_slist_free_all(headers);
  curl_easy_cleanup(curl);
  free(url);

  // Evaluar resultado
  if (res != CURLE_OK) {
      fprintf(stderr, "❌ Error en curl: %s\n", curl_easy_strerror(res));
      return -1;
  }

  if (response_code >= 200 && response_code < 300) {
      printf("✅ Mensaje enviado con éxito (HTTP %ld)\n", response_code);
      return 0;
  } else {
      fprintf(stderr, "❌ Error HTTP al enviar mensaje: %ld\n", response_code);
      return -1;
  }
}

void az_sbus_cleanup(void){
  free(g_sbus.namespacebus);
  free(g_sbus.sas_token);
  memset(&g_sbus, 0, sizeof(g_sbus));
}

