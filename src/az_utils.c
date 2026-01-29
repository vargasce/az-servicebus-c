#include "../includes/az_utils.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *ct_strdup(const char *str) {
  if (!str)
    return NULL;
  size_t size = strlen(str);
  char *response_str = malloc(size + 1);

  if (response_str)
    memcpy(response_str, str, size + 1);

  return response_str;
}

char *build_path(char *base, const char *filename) {
  if (!base || !filename)
    return NULL;

  size_t size = strlen(base) + strlen(filename) + 1;

  char *path = malloc(size);

  if (!path)
    return NULL;

  snprintf(path, size, "%s%s", base, filename);

  return path;
}

void str_to_lower(char *s) {
  for (; *s; ++s) {
    *s = (char)tolower((unsigned char)*s);
  }
}
