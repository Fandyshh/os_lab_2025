#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

static void usage(const char *prog) {
  printf("Usage: %s --port=<port> --bufsize=<size>\n", prog);
  printf("  --port     UDP port to listen on (e.g. 20001)\n");
  printf("  --bufsize  buffer size in bytes (e.g. 1024)\n");
}

/* Разбирает аргумент вида --key=value.
 * Возвращает указатель на value, если key совпал, иначе NULL. */
static char *match_arg(const char *arg, const char *key) {
  size_t klen = strlen(key);
  if (strncmp(arg, key, klen) == 0 && arg[klen] == '=')
    return (char *)(arg + klen + 1);
  return NULL;
}

int main(int argc, char **argv) {
  int sockfd, n;
  int bufsize = 0;
  char *port_str = NULL;
  char *mesg = NULL;
  char ipadr[INET_ADDRSTRLEN];
  struct sockaddr_in servaddr;
  struct sockaddr_in cliaddr;

  for (int i = 1; i < argc; i++) {
    char *v;
    if ((v = match_arg(argv[i], "--port")) != NULL) {
      port_str = v;
    } else if ((v = match_arg(argv[i], "--bufsize")) != NULL) {
      bufsize = atoi(v);
    } else {
      printf("Unknown argument: %s\n", argv[i]);
      usage(argv[0]);
      exit(1);
    }
  }

  if (port_str == NULL || bufsize <= 0) {
    printf("Missing or invalid arguments\n");
    usage(argv[0]);
    exit(1);
  }

  mesg = (char *)malloc(bufsize + 1);  /* +1 под завершающий '\0' */
  if (mesg == NULL) {
    perror("malloc");
    exit(1);
  }

  if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
    perror("socket problem");
    free(mesg);
    exit(1);
  }

  memset(&servaddr, 0, sizeof(struct sockaddr_in));
  servaddr.sin_family = AF_INET;
  servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
  servaddr.sin_port = htons(atoi(port_str));

  if (bind(sockfd, (struct sockaddr *)&servaddr, sizeof(struct sockaddr_in)) < 0) {
    perror("bind problem");
    free(mesg);
    close(sockfd);
    exit(1);
  }
  printf("SERVER starts...\n");

  while (1) {
    socklen_t len = sizeof(struct sockaddr_in);

    n = recvfrom(sockfd, mesg, bufsize, 0, (struct sockaddr *)&cliaddr, &len);
    if (n < 0) {
      perror("recvfrom");
      free(mesg);
      close(sockfd);
      exit(1);
    }
    mesg[n] = '\0';

    printf("REQUEST %s      FROM %s : %d\n", mesg,
           inet_ntop(AF_INET, &cliaddr.sin_addr, ipadr, sizeof(ipadr)),
           ntohs(cliaddr.sin_port));

    if (sendto(sockfd, mesg, n, 0, (struct sockaddr *)&cliaddr, len) < 0) {
      perror("sendto");
      free(mesg);
      close(sockfd);
      exit(1);
    }
  }
}