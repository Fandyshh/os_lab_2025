#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>

#include <arpa/inet.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

static void usage(const char *prog) {
  printf("Usage: %s --server_ip=<ip> --port=<port> --bufsize=<size>\n", prog);
  printf("  --server_ip  IP address of the server (e.g. 127.0.0.1)\n");
  printf("  --port       UDP port (e.g. 20001)\n");
  printf("  --bufsize    buffer size in bytes (e.g. 1024)\n");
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
  char *server_ip = NULL;
  char *port_str = NULL;
  char *sendline = NULL;
  char *recvline = NULL;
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

  sendline = (char *)malloc(bufsize);
  recvline = (char *)malloc(bufsize + 1);
  if (sendline == NULL || recvline == NULL) {
    perror("malloc");
    free(sendline);
    free(recvline);
    exit(1);
  }

  memset(&servaddr, 0, sizeof(servaddr));
  servaddr.sin_family = AF_INET;
  servaddr.sin_port = htons(atoi(port_str));

  if (inet_pton(AF_INET, server_ip, &servaddr.sin_addr) <= 0) {
    perror("inet_pton problem");
    free(sendline);
    free(recvline);
    exit(1);
  }
  if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
    perror("socket problem");
    free(sendline);
    free(recvline);
    exit(1);
  }

  write(1, "Enter string\n", 13);

  while ((n = read(0, sendline, bufsize)) > 0) {
    if (sendto(sockfd, sendline, n, 0,
               (struct sockaddr *)&servaddr,
               sizeof(struct sockaddr_in)) == -1) {
      perror("sendto problem");
      free(sendline);
      free(recvline);
      close(sockfd);
      exit(1);
    }

    if (recvfrom(sockfd, recvline, bufsize, 0, NULL, NULL) == -1) {
      perror("recvfrom problem");
      free(sendline);
      free(recvline);
      close(sockfd);
      exit(1);
    }

    recvline[bufsize] = '\0';  /* гарантируем завершающий нуль */
    printf("REPLY FROM SERVER= %s\n", recvline);
  }
  free(sendline);
  free(recvline);
  close(sockfd);
}