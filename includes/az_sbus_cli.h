#ifndef AZ_SBUS_CLI_H
#define AZ_SBUS_CLI_H

// init conection service bus
int az_sbus_init(const char *config_file);

// return 0 = success, return -1 = failed
int az_sbus_send_queue(const char *queue_name, const char *message);

// free memory
void az_sbus_cleanup(void);
#endif // !AZ_SBUS_CLI_H
