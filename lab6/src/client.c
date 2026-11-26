#include <inttypes.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "common.h"
#include <errno.h>
#include <getopt.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <sys/socket.h>
#include <sys/types.h>

struct Server {
  char ip[255];
  int port;
};

struct ServerTaskArgs {
  struct Server server;
  uint64_t begin;
  uint64_t end;
  uint64_t mod;
  uint64_t result;
  bool success;
};


bool ConvertStringToUI64(const char *str, uint64_t *val) {
  char *end = NULL;
  errno = 0;
  unsigned long long i = strtoull(str, &end, 10);
  if (errno == ERANGE) {
    fprintf(stderr, "Out of uint64_t range: %s\n", str);
    return false;
  }

  if (errno != 0 || end == str || *end != '\0')
    return false;

  *val = i;
  return true;
}

void *ProcessServer(void *arg) {
  struct ServerTaskArgs *task_arg = (struct ServerTaskArgs *)arg;
  task_arg->success = false;
  task_arg->result = 1;

  if (task_arg->begin > task_arg->end) {
    task_arg->success = true;
    return NULL;
  }

  struct hostent *hostname = gethostbyname(task_arg->server.ip);
  if (hostname == NULL) {
    fprintf(stderr, "gethostbyname failed with %s\n", task_arg->server.ip);
    return NULL;
  }

  struct sockaddr_in server;
  server.sin_family = AF_INET;
  server.sin_port = htons(task_arg->server.port);
  server.sin_addr.s_addr = *((unsigned long *)hostname->h_addr);

  int sck = socket(AF_INET, SOCK_STREAM, 0);
  if (sck < 0) {
    fprintf(stderr, "Socket creation failed!\n");
    return NULL;
  }

  if (connect(sck, (struct sockaddr *)&server, sizeof(server)) < 0) {
    fprintf(stderr, "Connection failed to %s:%d\n", task_arg->server.ip,
            task_arg->server.port);
    close(sck);
    return NULL;
  }

  char task[sizeof(uint64_t) * 3];
  memcpy(task, &task_arg->begin, sizeof(uint64_t));
  memcpy(task + sizeof(uint64_t), &task_arg->end, sizeof(uint64_t));
  memcpy(task + 2 * sizeof(uint64_t), &task_arg->mod, sizeof(uint64_t));

  if (send(sck, task, sizeof(task), 0) < 0) {
    fprintf(stderr, "Send failed\n");
    close(sck);
    return NULL;
  }

  char response[sizeof(uint64_t)];
  int bytes_received = recv(sck, response, sizeof(response), 0);
  if (bytes_received < (int)sizeof(uint64_t)) {
    fprintf(stderr, "Receive failed from %s:%d\n", task_arg->server.ip,
            task_arg->server.port);
    close(sck);
    return NULL;
  }

  memcpy(&task_arg->result, response, sizeof(uint64_t));
  task_arg->success = true;

  close(sck);
  return NULL;
}

int main(int argc, char **argv) {
  uint64_t k = 0;
  uint64_t mod = 0;
  bool k_set = false;
  bool mod_set = false;
  char servers[255] = {'\0'}; // 255 байт — максимальная длина имени файла в ОС Linux (NAME_MAX)

  while (true) {
    static struct option options[] = {{"k", required_argument, 0, 0},
                                      {"mod", required_argument, 0, 0},
                                      {"servers", required_argument, 0, 0},
                                      {0, 0, 0, 0}};

    int option_index = 0;
    int c = getopt_long(argc, argv, "", options, &option_index);

    if (c == -1)
      break;

    switch (c) {
    case 0: {
      switch (option_index) {
      case 0:
        if (!ConvertStringToUI64(optarg, &k)) {
          fprintf(stderr, "Invalid k value: %s\n", optarg);
          return 1;
        }
        k_set = true;
        break;
      case 1:
        if (!ConvertStringToUI64(optarg, &mod) || mod == 0) {
          fprintf(stderr, "Invalid mod value: %s\n", optarg);
          return 1;
        }
        mod_set = true;
        break;
      case 2:
        strncpy(servers, optarg, sizeof(servers) - 1);
        servers[sizeof(servers) - 1] = '\0';
        break;
      default:
        printf("Index %d is out of options\n", option_index);
      }
    } break;

    case '?':
      printf("Arguments error\n");
      break;
    default:
      fprintf(stderr, "getopt returned character code 0%o?\n", c);
    }
  }

  if (!k_set || !mod_set || !strlen(servers)) {
    fprintf(stderr, "Using: %s --k 1000 --mod 5 --servers /path/to/file\n",
            argv[0]);
    return 1;
  }

  FILE *fp = fopen(servers, "r");
  if (fp == NULL) {
    perror("Failed to open servers file");
    return 1;
  }

  unsigned int servers_num = 0;
  struct Server *to = NULL;
  char line[512];

  while (fgets(line, sizeof(line), fp) != NULL) {
    char ip[255];
    int port = 0;
    if (sscanf(line, "%254[^:]:%d", ip, &port) == 2 && port > 0) {
      struct Server *tmp =
          realloc(to, sizeof(struct Server) * (servers_num + 1));
      if (tmp == NULL) {
        perror("realloc failed");
        free(to);
        fclose(fp);
        return 1;
      }
      to = tmp;
      strncpy(to[servers_num].ip, ip, sizeof(to[servers_num].ip) - 1);
      to[servers_num].ip[sizeof(to[servers_num].ip) - 1] = '\0';
      to[servers_num].port = port;
      servers_num++;
    }
  }
  fclose(fp);

  if (servers_num == 0) {
    fprintf(stderr, "No valid servers found in %s\n", servers);
    free(to);
    return 1;
  }

  if (k == 0) {
    printf("answer: %" PRIu64 "\n", 1 % mod);
    free(to);
    return 0;
  }

  pthread_t *threads = malloc(sizeof(pthread_t) * servers_num);
  struct ServerTaskArgs *task_args =
      malloc(sizeof(struct ServerTaskArgs) * servers_num);

  uint64_t chunk_size = k / servers_num;
  uint64_t remainder = k % servers_num;
  uint64_t current = 1;

  for (unsigned int i = 0; i < servers_num; i++) {
    uint64_t step = chunk_size + (i < remainder ? 1 : 0);
    task_args[i].server = to[i];
    if (step == 0) {
      task_args[i].begin = 1;
      task_args[i].end = 0;
    } else {
      task_args[i].begin = current;
      task_args[i].end = current + step - 1;
      current += step;
    }
    task_args[i].mod = mod;

    if (pthread_create(&threads[i], NULL, ProcessServer,
                       (void *)&task_args[i]) != 0) {
      perror("pthread_create failed");
      free(threads);
      free(task_args);
      free(to);
      return 1;
    }
  }

  uint64_t total_answer = 1;
  for (unsigned int i = 0; i < servers_num; i++) {
    pthread_join(threads[i], NULL);
    if (!task_args[i].success) {
      fprintf(stderr, "Failed to get result from server %s:%d\n", to[i].ip,
              to[i].port);
      free(threads);
      free(task_args);
      free(to);
      return 1;
    }
    total_answer = MultModulo(total_answer, task_args[i].result, mod);
  }

  printf("answer: %" PRIu64 "\n", total_answer);

  free(threads);
  free(task_args);
  free(to);

  return 0;
}