/**********************************************
*  Filename: TCP Server.c
*  Description: Basic TCP comms
*  Author: Bob Turney
*  Edited by: Dylan Bodoh
*  Date: 3/7/2024
*  Note: gcc -o Server Server.c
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
#include <signal.h>
// define some constants 
#define MAX 256
#define SERVER_HOST "localhost"
#define SERVER_IP "127.0.0.1" //"127.0.0.1" $hostname -I
#define BUFLEN 256
#define SERVER_PORT 1234

char line[BUFLEN];
struct sockaddr_in server_addr, client_addr;
int mysock, csock, r, n;
socklen_t len;
//file pointer for logging
FILE *fp;
int server_init(void);
//bank account structure
struct bank_account {
  int account_number;
  double balance;
};
int stop_server = 0; //flag to stop server
//shut down if signal is sent
void signal_handler(int sig)
{
  (void)sig; // unused parameter
  printf("server: signal received, shutting down ...\n");
  fprintf(fp, "server: signal received, shutting down ...\n");
  stop_server = 1;
}

int main (void)
{
  struct bank_account accounts[10];
  struct bank_account account;
  accounts[0].account_number = 123456;
  accounts[0].balance = 1000.00;
  for (int i = 1; i < 10; i++) { //other accounts are empty
    accounts[i].account_number = 0;
    accounts[i].balance = 0.00;
  }
  fp = fopen("serverlog.log", "w");
  char line[MAX];
  if (server_init() < 0)
    return EXIT_FAILURE;
    // Set up signal handling for shutdown
  struct sigaction sa;
  memset(&sa, 0, sizeof sa);
  sa.sa_handler = signal_handler;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags = 0;  // Don't restart accept() after a signal

if (sigaction(SIGINT, &sa, NULL) == -1 ||
    sigaction(SIGTERM, &sa, NULL) == -1) {
  perror("sigaction");
  return EXIT_FAILURE;
}
  while (!stop_server) //Try to accept a client request
  {
    printf("server: accepting new connection ...\n");
    fprintf(fp, "server: accepting new connection ...\n");
    len = sizeof(client_addr);
    csock = accept(mysock, (struct sockaddr *)&client_addr, &len);
    if (csock < 0)
    {
      if (stop_server) {
        printf("server: shutting down ...\n");
        fprintf(fp, "server: shutting down ...\n");
        break;
      }
    
      perror("accept");
      continue;
    }
    printf("server accepted a client connection from \n");
    fprintf(fp, "server accepted a client connection from \n");
    //printf("Client: IP= %s port=%d", inet_ntoa(client_addr.sin_addr.s_addr), ntohs(client_addr.sin_port));
    printf("Client: IP= %s port=%d \n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
    fprintf(fp, "Client: IP= %s port=%d \n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
  //first bank account number validation
   //n = read(csock, line, MAX);
    n = recvfrom(csock, line, MAX, 0, NULL, NULL);
    fprintf(fp, "server read account number: %s\n", line);
    if (n <= 0)
    {
      printf("server client died, server loops\n");
      fprintf(fp, "server client died, server loops\n");
      close(csock);
      continue;
    } else {
      line[MAX - 1] = '\0';
  
      printf("server read %s\n", line);
      fprintf(fp, "server read %s\n", line);
      int account_valid = 0;
      for (int i = 0; i < 10; i++) {
        if (accounts[i].account_number == atoi(line)) {
          account = accounts[i];
          account_valid = 1;
          char response[MAX] = {0};
          snprintf(response, sizeof(response), "valid");
          fprintf(fp, "server: valid account\n");
          n = send(csock, response, sizeof(response), 0);
          break;
        } else if(i == 9) {
          char response[MAX] = {0};
          snprintf(response, sizeof(response), "invalid");
          fprintf(fp, "server: invalid account\n");
          n = send(csock, response, sizeof(response), 0);
          break;
        }
      }
      if (n < 0) {
        perror("send");
        close(csock);
        fprintf(fp, "server send error, closing client socket\n");
        continue;
      }
      if (!account_valid) {
        close(csock);
        fprintf(fp, "server invalid account, closing client socket\n");
        continue;
      }
    }
    // commands received from client
  while(!stop_server)
  {
    //n = read(csock, line, MAX);
    n = recvfrom(csock, line, MAX, 0, NULL, NULL);
    fprintf(fp, "server read: %s\n", line);
    if (n <= 0)
    {
      printf("server client died, server loops\n");
      fprintf(fp, "server client died, server loops\n");
      close(csock);
      break;
    }
    line[MAX - 1] = '\0';
    if (strcmp(line, "quit") == 0)
      {
        printf("server client quit, server loops\n");
        fprintf(fp, "server client quit, server loops\n");
        close(csock);
        break;
      }
      else {
        char response[MAX] = {0}; //sent back to client
        char *command = strtok(line, " \r\n"); //the command
        char *amount_text = strtok(NULL, " \r\n"); // amount linked to command

        if (command == NULL) {
          snprintf(response, sizeof(response), "Invalid command");
          fprintf(fp, "server: invalid command\n");
        } else if (strcmp(command, "balance") == 0) {
          snprintf(response, sizeof(response), "Balance: %.2f", account.balance);
          fprintf(fp, "server: balance: %.2f\n", account.balance);
        } else if (strcmp(command, "deposit") == 0 || strcmp(command, "withdraw") == 0) {
          char *end;
          double amount;
          if (amount_text == NULL) {
            snprintf(response, sizeof(response), "Invalid input use: %s <amount>", command);
            fprintf(fp, "server: invalid input\n");
          } else {
            amount = strtod(amount_text, &end);
            if (end == amount_text || *end != '\0') {
              snprintf(response, sizeof(response), "Invalid amount");
              fprintf(fp, "server: invalid amount\n");
            } else if (strcmp(command, "deposit") == 0) {
              account.balance += amount;
              snprintf(response, sizeof(response), "Deposit successful: Balance: %.2f", account.balance);
              fprintf(fp, "server: deposit successful: %.2f\n", account.balance);
            } else if (amount > account.balance) {
              snprintf(response, sizeof(response), "Insufficient funds");
              fprintf(fp, "server: insufficient funds response\n");
            } else {
              account.balance -= amount;
              snprintf(response, sizeof(response), "Withdrawal successful: Balance: %.2f", account.balance);
              fprintf(fp, "server: withdrawal balance: %.2f\n", account.balance);
            }
          }
        } else {
          snprintf(response, sizeof(response), "Invalid command");
          fprintf(fp, "server: invalid command\n");
        }

        n = send(csock, response, sizeof(response), 0);
        if (n < 0) {
          perror("send");
          close(csock);
          fprintf(fp, "server send error, closing client socket\n");
          break;
        }
      }
  }
  }
  fclose(fp);
  return 0;
}

int server_init()
{
  printf("create stream socket\n");
  mysock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (mysock < 0)
  {
    perror("socket");
    return -1;
  }
  printf("fill server address with host IP and Port number\n");
  server_addr.sin_family = AF_INET;
  //inet_pton(AF_INET, SERVER_IP, &server_addr.sin_addr);
  server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
  server_addr.sin_port = htons(SERVER_PORT);
  printf("bind the socket");
  r = bind(mysock, (struct sockaddr*)&server_addr, sizeof(server_addr));
  if (r<0)
  {
    perror("bind");
    close(mysock);
    return -1;
  }
  printf("server is listening  ...\n");
  if (listen(mysock, 5) < 0) // queue length of 5
  {
    perror("listen");
    close(mysock);
    return -1;
  }
  printf("server init done\n");
  return 0;
}