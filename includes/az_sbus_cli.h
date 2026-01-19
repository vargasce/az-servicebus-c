#ifndef AZ_SBUS_CLI_H
#define AZ_SBUS_CLI_H

#include <stdio.h>

// init conection service bus
int az_sbus_init(const char *config_file);

// return 0 = success, return -1 = failed
int az_sbus_send_queue(const char *queue_name, const char *message);

// free memory
void az_sbus_cleanup(void);

// generate resource uri
char *az_sbus_generate_resource_uri(const char *namespacebus,
                                    const char *queue_name, size_t *out_len);

char *az_sbus_generate_messages_url(const char *namespacebus,
                                    const char *queue_name, size_t *out_len);

#endif // !AZ_SBUS_CLI_H
