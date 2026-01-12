#ifndef AZ_SERVICEBUS_H
#define AZ_SERVICEBUS_H

#include <stdio.h>

typedef struct {
  char* namespacebus;
  char* sas_policy_name;
  char* sas_key;
} AzServicebusConfig;


// Load file config (connection.json)
int az_sbus_load_config(const char* filename, AzServicebusConfig *config);

// Free memory config
void az_sbus_free_config(AzServicebusConfig *config);

// Valid complete config
int az_sbus_is_valid_config(AzServicebusConfig *config);

// Read file
char *az_sbus_read_file(const char* filename);

#endif // !AZ_SERVICEBUS_H
