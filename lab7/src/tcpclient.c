// ./tcpclient --server_ip=127.0.0.1 --port=5267 --bufsize=256

#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

static void usage(const char *prog) {
  printf("Usage: %s --server_ip=<ip> --port=<port> --bufsize=<size>\n", prog);
  printf("  --server_ip  IP address of the server (e.g. 127.0.0.1)\n");
  printf("  --port       TCP port (e.g. 5267)\n");
  printf("  --bufsize    buffer size in bytes (e.g. 256)\n");
}

/* Разбирает аргумент вида --key=value.
 * Возвращает указатель на value, если key совпал, иначе NULL. */
static char *match_arg(const char *arg, const char *key) {
  size_t klen = strlen(key);
  if (strncmp(arg, key, klen) == 0 && arg[klen] == '=')
    return (char *)(arg + klen + 1);
  return NULL;
}

int main(int argc, char *argv[]) {
  int fd;
  int nread;
  int bufsize = 0;
  char *server_ip = NULL;
  char *port_str = NULL;
  char *buf = NULL;
  struct sockaddr_in servaddr;

  for (int i = 1; i < argc; i++) {
    char *v;
    if ((v = match_arg(argv[i], "--server_ip")) != NULL) {
      server_ip = v;
    } else if ((v = match_arg(argv[i], "--port")) != NULL) {
      port_str = v;
    } else if ((v = match_arg(argv[i], "--bufsize")) != NULL) {
      bufsize = atoi(v);
    } else {
      printf("Unknown argument: %s\n", argv[i]);
      usage(argv[0]);
      exit(1);
    }
  }

  if (server_ip == NULL || port_str == NULL || bufsize <= 0) {
    printf("Missing or invalid arguments\n");
    usage(argv[0]);
    exit(1);
  }

  buf = (char *)malloc(bufsize);
  if (buf == NULL) {
    perror("malloc");
    exit(1);
  }

  if ((fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
    perror("socket creating");
    free(buf);
    exit(1);
  }

  memset(&servaddr, 0, sizeof(struct sockaddr_in));
  servaddr.sin_family = AF_INET;

  if (inet_pton(AF_INET, server_ip, &servaddr.sin_addr) <= 0) {
    perror("bad address");
    free(buf);
    close(fd);
    exit(1);
  }

  servaddr.sin_port = htons(atoi(port_str));

  if (connect(fd, (struct sockaddr *)&servaddr, sizeof(struct sockaddr_in)) < 0) {
    perror("connect");
    free(buf);
    close(fd);
    exit(1);
  }

  write(1, "Input message to send\n", 22);
  while ((nread = read(0, buf, bufsize)) > 0) {
    if (write(fd, buf, nread) < 0) {
      perror("write");
      free(buf);
      close(fd);
      exit(1);
    }
  }

  free(buf);
  close(fd);
  exit(0);
}