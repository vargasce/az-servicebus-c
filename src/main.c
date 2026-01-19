#include "../includes/az_sbus_cli.h"
#include <stdio.h>

#define QUEUE_TO_SEND "liquidacion"

int main(int argc, char *argv[]) {
  printf("argv %d argv %s \n", argc, argv[0]);

  if (az_sbus_init("connection.json") != 0) {
    fprintf(stderr, "Error init service bus\n");
    return 1;
  }

  az_sbus_send_queue(QUEUE_TO_SEND,
                     "{ 'companyId': '132asd-1#@d43-1dasd231-12'}");

  az_sbus_cleanup();
  return 1;
}
