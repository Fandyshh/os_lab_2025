#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

static void usage(const char *prog) {
  printf("Usage: %s --port=<port> --bufsize=<size> [--backlog=<n>]\n", prog);
  printf("  --port     TCP port to listen on (e.g. 10050)\n");
  printf("  --bufsize  buffer size in bytes (e.g. 100)\n");
  printf("  --backlog  listen backlog (default 5)\n");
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
  const size_t kSize = sizeof(struct sockaddr_in);

  int lfd, cfd;
  int nread;
  int bufsize = 0;
  int backlog = 5;
  char *port_str = NULL;
  char *buf = NULL;
  struct sockaddr_in servaddr;
  struct sockaddr_in cliaddr;

  for (int i = 1; i < argc; i++) {
    char *v;
    if ((v = match_arg(argv[i], "--port")) != NULL) {
      port_str = v;
    } else if ((v = match_arg(argv[i], "--bufsize")) != NULL) {
      bufsize = atoi(v);
    } else if ((v = match_arg(argv[i], "--backlog")) != NULL) {
      backlog = atoi(v);
    } else {
      printf("Unknown argument: %s\n", argv[i]);
      usage(argv[0]);
      exit(1);
    }
  }

  if (port_str == NULL || bufsize <= 0 || backlog <= 0) {
    printf("Missing or invalid arguments\n");
    usage(argv[0]);
    exit(1);
  }

  buf = (char *)malloc(bufsize);
  if (buf == NULL) {
    perror("malloc");
    exit(1);
  }

  if ((lfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
    perror("socket");
    free(buf);
    exit(1);
  }

  memset(&servaddr, 0, kSize);
  servaddr.sin_family = AF_INET;
  servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
  servaddr.sin_port = htons(atoi(port_str));

  if (bind(lfd, (struct sockaddr *)&servaddr, kSize) < 0) {
    perror("bind");
    free(buf);
    close(lfd);
    exit(1);
  }

  if (listen(lfd, backlog) < 0) {
    perror("listen");
    free(buf);
    close(lfd);
    exit(1);
  }

  while (1) {
    unsigned int clilen = kSize;

    if ((cfd = accept(lfd, (struct sockaddr *)&cliaddr, &clilen)) < 0) {
      perror("accept");
      free(buf);
      close(lfd);
      exit(1);
    }
    printf("connection established\n");

    while ((nread = read(cfd, buf, bufsize)) > 0) {
      write(1, buf, nread);
    }

    if (nread == -1) {
      perror("read");
      free(buf);
      close(cfd);
      close(lfd);
      exit(1);
    }
    close(cfd);
  }
}