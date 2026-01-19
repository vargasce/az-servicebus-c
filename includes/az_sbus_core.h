#ifndef AZ_SBUS_CORE_H
#define AZ_SBUS_CORE_H

#include <stdio.h>

typedef struct {
  char *namespacebus;
  char *sas_token;
  char *sas_key;
  char *sas_policy_name;
  int initialized;
} Az_Bus_Context;

extern Az_Bus_Context g_sbus;

char *az_generate_sas_token(const char *resource_uri,
                            const char *sas_policy_name, const char *sas_key);

int base64_decode_openssl(const char *input, unsigned char *output,
                          size_t output_size);

char *az_sas_build_string_to_sign(const char *encoded_resource, long expiry,
                                  size_t *out_len);

#endif // !AZ_SBUS_CORE_H
