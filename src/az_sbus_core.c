#include "../includes/az_sbus_core.h"
#include "../includes/az_utils.h"
#include <ctype.h>
#include <curl/curl.h>
#include <openssl/bio.h>
#include <openssl/buffer.h>
#include <openssl/evp.h>
#include <openssl/hmac.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

Az_Bus_Context g_sbus = {0};

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int is_unreserved(char c) {
  return (isalnum((unsigned char)c) || c == '-' || c == '_' || c == '.' ||
          c == '~');
}

static char *url_encode(const char *str) {
  if (!str)
    return NULL;

  size_t len = strlen(str);
  char *enc = malloc(len * 3 + 1); // worst case
  char *p = enc;

  if (!enc)
    return NULL;

  for (size_t i = 0; i < len; i++) {
    unsigned char c = (unsigned char)str[i];

    if (is_unreserved(c)) {
      *p++ = c;
    } else {
      sprintf(p, "%%%02X", c);
      p += 3;
    }
  }

  *p = '\0';
  return enc;
}

static char *url_encode_old(const char *s) {
  const char *hex = "0123456789abcdef";
  size_t len = 0;

  for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
    if (isalnum(*p) || *p == '-' || *p == '_' || *p == '.' || *p == '~')
      len += 1;
    else
      len += 3;
  }

  char *out = malloc(len + 1);
  char *o = out;

  for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
    if (isalnum(*p) || *p == '-' || *p == '_' || *p == '.' || *p == '~') {
      *o++ = *p;
    } else {
      *o++ = '%';
      *o++ = hex[*p >> 4];
      *o++ = hex[*p & 15];
    }
  }

  *o = '\0';
  return out;
}

char *az_generate_sas_token(const char *resource_uri,
                            const char *sas_policy_name, const char *sas_key) {

  if (!resource_uri || !sas_policy_name || !sas_key)
    return NULL;

  // 1. URL codificada del namespace
  char *encoded_ns = url_encode(resource_uri);
  printf("URL con url_encode : %s\n", encoded_ns);

  if (!encoded_ns)
    return NULL;

  // 2. Expiración: ahora + 1 hora
  time_t now = time(NULL);
  long expire = now + 3600;

  // 3. String a firmar: "encoded_ns\nexpire"
  size_t sign_str_len = 0;
  char *sign_str =
      az_sas_build_string_to_sign(encoded_ns, expire, &sign_str_len);

  printf("sign_str con expire: %s\n", sign_str);

  // 4. Decodificar clave base64
  unsigned char key_bin[64];
  int key_len = base64_decode_openssl(sas_key, key_bin, sizeof(key_bin));

  if (key_len <= 0) {
    fprintf(stderr, "❌ Error al decodificar clave Base64\n");
    free(sign_str);
    free(encoded_ns);
    return NULL;
  }

  // Buffer para el resultado de HMAC-SHA256 (máximo 32 bytes)
  unsigned char digest[EVP_MAX_MD_SIZE];
  unsigned int digest_len = 0;

  // Usar key_bin y key_len en HMAC
  HMAC(EVP_sha256(), key_bin, key_len, (unsigned char *)sign_str, sign_str_len,
       digest, &digest_len);

  // 6. Codificar firma en base64
  BIO *b64, *bmem;
  BUF_MEM *bptr;
  b64 = BIO_new(BIO_f_base64());
  bmem = BIO_new(BIO_s_mem());
  BIO_set_flags(b64, BIO_FLAGS_BASE64_NO_NL);
  b64 = BIO_push(b64, bmem);
  BIO_write(b64, digest, digest_len);
  BIO_flush(b64);
  BIO_get_mem_ptr(b64, &bptr);

  char *signature_b64 = malloc(bptr->length + 1);
  memcpy(signature_b64, bptr->data, bptr->length);

  signature_b64[bptr->length] = '\0';

  char *encode_sign = url_encode(signature_b64);
  // url_encode_uppercase(encode_sign);
  free(signature_b64);

  if (!encode_sign) {
    free(sign_str);
    free(encoded_ns);
    return NULL;
  }

  // 7. Armar token final
  size_t token_len = strlen("SharedAccessSignature sr=&sig=&se=&skn=") +
                     strlen(encoded_ns) + strlen(encode_sign) +
                     strlen(sas_policy_name) + 32;

  char *token = malloc(token_len);

  if (!token) {
    free(sign_str);
    free(encoded_ns);
    curl_free(encode_sign);
    return NULL;
  }

  snprintf(token, token_len, "SharedAccessSignature sr=%s&sig=%s&se=%ld&skn=%s",
           encoded_ns, encode_sign, expire, sas_policy_name);

  // Limpiar
  free(sign_str);
  free(encoded_ns);
  BIO_free_all(b64);
  free(encode_sign);

  printf("token = %s\n", token);
  return token;
}

int base64_decode_openssl(const char *input, unsigned char *output,
                          size_t output_size) {

  if (!input || !output || output_size == 0) {
    return -1;
  }

  BIO *b64 = BIO_new(BIO_f_base64());
  BIO *mem = BIO_new_mem_buf((void *)input, -1);
  b64 = BIO_push(b64, mem);
  BIO_set_flags(b64, BIO_FLAGS_BASE64_NO_NL);

  int len = BIO_read(b64, output, (int)output_size);
  BIO_free_all(b64);

  return (len > 0) ? len : -1;
}

char *az_sas_build_string_to_sign(const char *encoded_resource, long expiry,
                                  size_t *out_len) {
  if (!encoded_resource || !out_len)
    return NULL;

  char expiry_buf[32];
  int expiry_len = snprintf(expiry_buf, sizeof(expiry_buf), "%ld", expiry);
  if (expiry_len <= 0)
    return NULL;

  size_t real_len = strlen(encoded_resource) + 1 + // '\n'
                    (size_t)expiry_len;

  char *str = malloc(real_len + 1);
  if (!str)
    return NULL;

  snprintf(str, real_len + 1, "%s\n%ld", encoded_resource, expiry);

  *out_len = real_len;
  return str;
}
