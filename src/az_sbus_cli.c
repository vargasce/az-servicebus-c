#include "../includes/az_sbus_cli.h"
#include "../includes/az_sbus.h"
#include "../includes/az_sbus_core.h"
#include "../includes/az_utils.h"
#include <curl/curl.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int az_sbus_init(const char *config_file) {
  AzServicebusConfig config = {0};

  if (g_sbus.initialized)
    return 0;

  if (az_sbus_load_config(config_file, &config) != 0) {
    fprintf(stderr, "Error al cargar la configuracion.\n");
    return 1;
  }

  if (!az_sbus_is_valid_config(&config)) {
    fprintf(stderr, "Error de configuracion.\n");
    az_sbus_free_config(&config);
    return 1;
  }

  g_sbus.namespacebus = ct_strdup(config.namespacebus);
  g_sbus.sas_token = ct_strdup("");
  g_sbus.sas_key = ct_strdup(config.sas_key);
  g_sbus.sas_policy_name = ct_strdup(config.sas_policy_name);
  g_sbus.initialized = 1;

  az_sbus_free_config(&config);

  return 0;
}

// Callback para ignorar la respuesta (solo queremos código de estado)
static size_t write_callback(void *contents, size_t size, size_t nmemb,
                             void *userp) {
  size_t total_size = size * nmemb;
  fwrite(contents, 1, total_size, stdout);
  ((void)contents);
  ((void)userp);
  return size * nmemb;
}

int az_sbus_send_queue(const char *queue_name, const char *message) {
  if (!g_sbus.initialized || !queue_name || !message) {
    fprintf(stderr, "❌ Error: no se comprobaron todos los datos.\n");
    return -1;
  }

  // Rerource URI: sb://<namespace>/<queue>
  size_t resource_len = 0;
  char *resource_uri = az_sbus_generate_resource_uri(g_sbus.namespacebus,
                                                     queue_name, &resource_len);
  if (!resource_uri) {
    fprintf(stderr, "❌ Error de memoria al construir Resource URI.\n");
    return -1;
  }

  printf("Resource URI: %s\n", resource_uri);

  // Construir URL: https://<namespace>/<queue>/messages
  size_t url_len = 0;
  char *url =
      az_sbus_generate_messages_url(g_sbus.namespacebus, queue_name, &url_len);

  if (!url) {
    free(resource_uri);
    fprintf(stderr, "❌ Error de memoria al construir URL.\n");
    return -1;
  }

  printf("URL: %s\n", url);

  // Genero SAS token
  char *token = az_generate_sas_token(resource_uri, g_sbus.sas_policy_name,
                                      g_sbus.sas_key);

  if (!token) {
    fprintf(stderr, "Error generar token.\n");
    return -1;
  }

  free(g_sbus.sas_token);
  g_sbus.sas_token = ct_strdup(token);

  CURL *curl = curl_easy_init();
  if (!curl) {
    fprintf(stderr, "❌ No se pudo iniciar libcurl.\n");
    free(url);
    return -1;
  }

  // Headers
  struct curl_slist *headers = NULL;
  headers =
      curl_slist_append(headers, "Content-Type: text/plain; charset=utf-8");

  char auth_header[1024];
  snprintf(auth_header, sizeof(auth_header), "Authorization: %s",
           g_sbus.sas_token);
  headers = curl_slist_append(headers, auth_header);
  headers = curl_slist_append(headers, "BrokerProperties: {}");

  // Configurar curl
  curl_easy_setopt(curl, CURLOPT_URL, url);
  curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
  curl_easy_setopt(curl, CURLOPT_POSTFIELDS, message);
  curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, (long)strlen(message));
  curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION,
                   write_callback);             // ignorar cuerpo de respuesta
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
  free(resource_uri);
  free(token);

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

void az_sbus_cleanup(void) {
  free(g_sbus.namespacebus);
  free(g_sbus.sas_token);
  memset(&g_sbus, 0, sizeof(g_sbus));
}

// generate resource uri
/*
char *az_sbus_generate_resource_uri(const char *namespacebus,
                                    const char *queue_name, size_t *out_len) {
  if (!namespacebus || !queue_name || !out_len)
    return NULL;

  size_t real_len =
      strlen("https://") + strlen(namespacebus) + 1 + strlen(queue_name);

  char *resource_uri = malloc(real_len + 1);
  if (!resource_uri)
    return NULL;

  snprintf(resource_uri, real_len + 1, "https://%s/%s", namespacebus,
           queue_name);

  *out_len = real_len;
  return resource_uri;
}
*/

char *az_sbus_generate_resource_uri(const char *namespacebus,
                                    const char *topic_name, size_t *out_len) {
  if (!namespacebus || !topic_name || !out_len)
    return NULL;

  size_t real_len = strlen("sb://") + strlen(namespacebus) +
                    strlen("/topics/") + strlen(topic_name);

  char *resource_uri = malloc(real_len + 1);
  if (!resource_uri)
    return NULL;

  snprintf(resource_uri, real_len + 1, "sb://%s/topics/%s", namespacebus,
           topic_name);

  *out_len = real_len;
  return resource_uri;
}

/*
char *az_sbus_generate_messages_url(const char *namespacebus,
                                    const char *queue_name, size_t *out_len) {
  if (!namespacebus || !queue_name || !out_len)
    return NULL;

  const char *suffix = "/messages";

  size_t real_len = strlen("https://") + strlen(namespacebus) + 1 +
                    strlen(queue_name) + strlen(suffix);

  char *url = malloc(real_len + 1);

  if (!url)
    return NULL;

  snprintf(url, real_len + 1, "https://%s/%s%s", namespacebus, queue_name,
           suffix);

  *out_len = real_len;
  return url;
}
*/

char *az_sbus_generate_messages_url(const char *namespacebus,
                                    const char *topic_name, size_t *out_len) {
  if (!namespacebus || !topic_name || !out_len)
    return NULL;

  const char *prefix = "https://";
  const char *topics = "/topics/";
  const char *suffix = "/messages";

  size_t real_len = strlen(prefix) + strlen(namespacebus) + strlen(topics) +
                    strlen(topic_name) + strlen(suffix);

  char *url = malloc(real_len + 1);
  if (!url)
    return NULL;

  snprintf(url, real_len + 1, "https://%s/topics/%s/messages", namespacebus,
           topic_name);

  *out_len = real_len;
  return url;
}
