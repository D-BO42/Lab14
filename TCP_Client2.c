/**********************************************
*  Filename: TCP Client.c
*  Description: TCP Banking Client
*  Author: Dylan Bodoh
*  Date: 12/8/2026
*  Class: CPE 2600 sec 111
*  Note: gcc -o Client Client.c
*        ./Client
*        ./Server
***********************************************/  
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/ip.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
// define some constants 
#define MAX 256
#define SERVER_HOST "localhost"
#define SERVER_IP "127.0.0.1"//"192.168.24.27" //"127.0.0.1" $hostname -I
#define BUFLEN 256
#define SERVER_PORT 1234

char line[BUFLEN];
struct sockaddr_in server_addr;
int sock, r;

int client_init();

int main (void)
{
  char line[MAX], ans[MAX];
  if (client_init() < 0)
    return EXIT_FAILURE;
   printf("Enter Account Number\n");
    bzero(line, MAX);
    fgets(line, MAX, stdin);
    line[strlen(line)-1] = 0; //remove the \n
    if (write(sock, line, MAX) < 0 || read(sock, ans, MAX) <= 0) {
      perror("account number exchange");
      close(sock);
      return EXIT_FAILURE;
    }
  if (strcmp(ans, "valid") == 0) {
  while (strcmp(line,"quit")) // processing loop
  {
    printf("Enter Command\n");
    bzero(line, MAX);
    fgets(line, MAX, stdin);
    line[strlen(line)-1] = 0; //remove the \n
    if (write(sock, line, MAX) < 0) {
      perror("write");
      close(sock);
      return EXIT_FAILURE;
    }
    if (strcmp(line, "quit") == 0)
      break;
    //printf("client wrote %s\n", line);
    if (read(sock, ans, MAX) <= 0) {
      perror("read");
      close(sock);
      return EXIT_FAILURE;
    }
    printf("Server: %s\n", ans);
    
    //printf("client read %s\n", ans);
  }
} else {
  printf("Account Number is not valid\n");
}
  return 0;
}

int client_init()
{
  printf("create stream socket\n");
  sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (sock < 0)
  {
    perror("socket");
    return -1;
  }
  printf("fill server address with host IP and Port number\n");
  server_addr.sin_family = AF_INET;
  inet_pton(AF_INET, SERVER_IP, &server_addr.sin_addr);
  //server_addr.sin_addr.s_addr = htonl(INADDR_ANY);//**********
  server_addr.sin_port = htons(SERVER_PORT);
  printf("connect to server");
  r = connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr));
  if (r<0)
  {
    perror("connect");
    close(sock);
    return -1;
  }
  printf("connected ok  ...\n");
  
  printf("client init done\n");
  return 0;
}