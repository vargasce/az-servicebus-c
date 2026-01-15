#ifndef AZ_SBUS_CORE_H
#define AZ_SBUS_CORE_H

typedef struct{
  char *namespacebus;
  char *sas_token;
  int initialized;
} Az_Bus_Context;

extern Az_Bus_Context g_sbus;

char *az_generate_sas_token(char *namespacebus, char *sas_policy_name, char *sas_key);
#endif // !AZ_SBUS_CORE_H
