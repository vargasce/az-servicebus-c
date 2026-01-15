#include "../includes/az_sbus_core.h"
#include <curl/curl.h>
#include <openssl/hmac.h>
#include <openssl/bio.h>
#include <openssl/buffer.h>
#include <time.h>
#include <string.h>

Az_Bus_Context g_sbus = {0};

#include <string.h>
#include <stdlib.h>
#include <ctype.h>

static unsigned char base64_char_to_value(unsigned char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return 0; // nunca debería pasar
}

unsigned char* base64_decode(const char* input, int* out_len) {
    if (!input || !out_len) {
        *out_len = 0;
        return NULL;
    }

    // Eliminar espacios y saltos de línea
    size_t input_len = strlen(input);
    char* clean = malloc(input_len + 1);
    char* p = clean;
    for (size_t i = 0; i < input_len; i++) {
        if (!isspace((unsigned char)input[i])) {
            *p++ = input[i];
        }
    }
    *p = '\0';
    size_t clean_len = p - clean;

    // Calcular longitud de salida
    size_t pad = 0;
    if (clean_len > 0 && clean[clean_len-1] == '=') pad++;
    if (clean_len > 1 && clean[clean_len-2] == '=') pad++;
    size_t output_len = (clean_len * 3) / 4 - pad;

    unsigned char* output = malloc(output_len + 1);
    if (!output) {
        free(clean);
        *out_len = 0;
        return NULL;
    }

    // Decodificar
    for (size_t i = 0; i < clean_len; ) {
        unsigned char a = (i < clean_len) ? base64_char_to_value(clean[i++]) : 0;
        unsigned char b = (i < clean_len) ? base64_char_to_value(clean[i++]) : 0;
        unsigned char c = (i < clean_len) ? base64_char_to_value(clean[i++]) : 0;
        unsigned char d = (i < clean_len) ? base64_char_to_value(clean[i++]) : 0;

        output[(i/4 - 1)*3 + 0] = (a << 2) | (b >> 4);
        if (output_len > (i/4 - 1)*3 + 1)
            output[(i/4 - 1)*3 + 1] = (b << 4) | (c >> 2);
        if (output_len > (i/4 - 1)*3 + 2)
            output[(i/4 - 1)*3 + 2] = (c << 6) | d;
    }

    output[output_len] = '\0';
    free(clean);
    *out_len = output_len;
    return output;
}

// Codifica una URL (simple, solo espacios y caracteres especiales básicos)
char* url_encode(const char* str) {
    CURL *curl = curl_easy_init();
    if (!curl) return NULL;
    char* encoded = curl_easy_escape(curl, str, 0);
    curl_easy_cleanup(curl);
    return encoded;
}

// Decodifica base64 (para la clave SAS)
/* unsigned char* base64_decode(const char* input, int* out_len) {
  BIO *b64, *bmem;
  *out_len = 0;

  if (!input) return NULL;

  b64 = BIO_new(BIO_f_base64());
  bmem = BIO_new_mem_buf(input, -1);
  b64 = BIO_push(b64, bmem);
  BIO_set_flags(b64, BIO_FLAGS_BASE64_NO_NL);

  unsigned char* buffer = malloc(strlen(input));
  int len = BIO_read(b64, buffer, strlen(input));
  BIO_free_all(b64);

  if (len <= 0) {
    free(buffer);
    return NULL;
  }
  *out_len = len;

  return buffer;
} */

char *az_generate_sas_token(char *namespacebus, char *sas_policy_name, char *sas_key){

  if (!namespacebus || !sas_policy_name || !sas_key) return NULL;

  // 1. URL codificada del namespace
  char* encoded_ns = url_encode(namespacebus);
  printf("url : %s\n", encoded_ns);

  if (!encoded_ns) return NULL;

  // 2. Expiración: ahora + 1 hora
  time_t now = time(NULL);
  long expire = now + 3600; // 1 hora

  // 3. String a firmar: "encoded_ns\nexpire"
  size_t sign_str_len = strlen(encoded_ns) + 32;
  char* sign_str = malloc(sign_str_len);
  snprintf(sign_str, sign_str_len, "%s\n%ld", encoded_ns, expire);

  // 4. Decodificar clave base64
  int key_len;
  unsigned char* decoded_key = base64_decode(sas_key, &key_len);

  if (!decoded_key) {
      free(sign_str);
      curl_free(encoded_ns);
      return NULL;
  }

  // 5. HMAC-SHA256
  unsigned char digest[EVP_MAX_MD_SIZE];
  unsigned int digest_len;
  HMAC(EVP_sha256(), decoded_key, key_len, (unsigned char*)sign_str, strlen(sign_str), digest, &digest_len);

  // 6. Codificar firma en base64
  BIO *b64, *bmem;
  BUF_MEM *bptr;
  b64 = BIO_new(BIO_f_base64());
  bmem = BIO_new(BIO_s_mem());
  b64 = BIO_push(b64, bmem);
  BIO_write(b64, digest, digest_len);
  BIO_flush(b64);
  BIO_get_mem_ptr(b64, &bptr);
  char* signature = malloc(bptr->length + 1);
  memcpy(signature, bptr->data, bptr->length);
  signature[bptr->length] = '\0';

  // Reemplazar \n y + por URL-safe
  for (int i = 0; signature[i]; i++) {
      if (signature[i] == '\n') signature[i] = '\0'; // cortar en primer \n
      if (signature[i] == '+') signature[i] = '-';
      if (signature[i] == '/') signature[i] = '_';
  }

  // 7. Armar token final
  size_t token_len = 200 + strlen(encoded_ns) + strlen(signature) + strlen(sas_policy_name);
  char* token = malloc(token_len);
  snprintf(token, token_len,
      "SharedAccessSignature sr=%s&sig=%s&se=%ld&skn=%s",
      encoded_ns, signature, expire, sas_policy_name);

  // Limpiar
  free(sign_str);
  free(decoded_key);
  curl_free(encoded_ns);
  BIO_free_all(b64);
  free(signature);

  printf("token = %s\n", token);
  return token;
}

