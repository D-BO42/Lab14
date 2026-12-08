/**********************************************
*  Filename: TCP Server.c
*  Description: tcp banking server
*  Author: Dylan Bodoh
*  Date: 3/7/2024
*  Note: gcc -o tcp_server TCP_Server2.c
*        ./tcp_client
*        ./tcp_server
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
#include <time.h>
#include <stdarg.h>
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
volatile sig_atomic_t stop_server = 0;
// Function to format the current timestamp into a string
static int format_timestamp(char *buffer, size_t size)
{
  time_t now = time(NULL);
  struct tm *local_time = localtime(&now);

  if (local_time == NULL || strftime(buffer, size, "%Y-%m-%d %H:%M:%S", local_time) == 0)
    return -1;
  return 0;
}
//puts message sent in to logfile with timestamp
//replaced all printf statements with log_message to log to file to make timestamping easier
static void log_message(const char *format, ...)
{
  char timestamp[32];
  if (format_timestamp(timestamp, sizeof(timestamp)) == 0) {
    fprintf(fp, "[%s] ", timestamp);
  } else {
    fputs("[time unavailable] ", fp);
    fputs("Unable to format log timestamp\n", stderr);
  }

  va_list args;
  va_start(args, format);
  vfprintf(fp, format, args);
  va_end(args);
}

//shut down if signal is sent
void signal_handler(int sig)
{
  (void)sig; // unused parameter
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
  if (fp == NULL) {
    perror("serverlog.log");
    return EXIT_FAILURE;
  }
  char line[MAX];
  if (server_init() < 0) {
    fclose(fp);
    return EXIT_FAILURE;
  }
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
    log_message("server: accepting new connection ...\n");
    len = sizeof(client_addr);
    csock = accept(mysock, (struct sockaddr *)&client_addr, &len);
    if (csock < 0)
    {
      if (stop_server) {
        printf("server: shutting down ...\n");
        log_message("server: shutting down ...\n");
        break;
      }
    
      perror("accept");
      continue;
    }
    printf("server accepted a client connection from \n");
    log_message("server accepted a client connection from \n");
    //printf("Client: IP= %s port=%d", inet_ntoa(client_addr.sin_addr.s_addr), ntohs(client_addr.sin_port));
    printf("Client: IP= %s port=%d \n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
    log_message("Client: IP= %s port=%d\n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
  //first bank account number validation
   //n = read(csock, line, MAX);
    n = recvfrom(csock, line, MAX, 0, NULL, NULL);
    if (n > 0) {
      line[n < MAX ? n : MAX - 1] = '\0';
      log_message("server read account number: %s\n", line);
    } else {
      log_message("server read account number failed or client closed (recv=%d)\n", n);
    }
    if (n <= 0)
    {
      printf("server client died, server loops\n");
      log_message("server client died, server loops\n");
      close(csock);
      continue;
    } else {
      printf("server read %s\n", line);
      log_message("server read %s\n", line);
      int account_valid = 0;
      for (int i = 0; i < 10; i++) {
        if (accounts[i].account_number == atoi(line)) {
          account = accounts[i];
          account_valid = 1;
          char response[MAX] = {0};
          snprintf(response, sizeof(response), "valid");
          log_message("server: valid account\n");
          n = send(csock, response, sizeof(response), 0);
          break;
        } else if(i == 9) {
          char response[MAX] = {0};
          snprintf(response, sizeof(response), "invalid");
          log_message("server: invalid account\n");
          n = send(csock, response, sizeof(response), 0);
          break;
        }
      }
      if (n < 0) {
        perror("send");
        close(csock);
        log_message("server send error, closing client socket\n");
        continue;
      }
      if (!account_valid) {
        close(csock);
        log_message("server invalid account, closing client socket\n");
        continue;
      }
    }
    // commands received from client
  while(!stop_server)
  {
    //n = read(csock, line, MAX);
    n = recvfrom(csock, line, MAX, 0, NULL, NULL);
    if (n > 0) {
      line[n < MAX ? n : MAX - 1] = '\0';
      log_message("server read: %s\n", line);
    }
    if (n <= 0)
    {
      printf("server client died, server loops\n");
      log_message("server client died, server loops\n");
      close(csock);
      break;
    }
    if (strcmp(line, "quit") == 0)
      {
        printf("server client quit, server loops\n");
        log_message("server client quit, server loops\n");
        close(csock);
        break;
      }
      else {
        char response[MAX] = {0}; //sent back to client
        char *command = strtok(line, " \r\n"); //the command
        char *amount_text = strtok(NULL, " \r\n"); // amount linked to command

        if (command == NULL) {
          snprintf(response, sizeof(response), "Invalid command");
          log_message("server: invalid command\n");
        } else if (strcmp(command, "balance") == 0) {
          char timestamp[32];
          if (format_timestamp(timestamp, sizeof(timestamp)) == 0)
            snprintf(response, sizeof(response), "Time: %s Balance: %.2f", timestamp, account.balance);
          else
            snprintf(response, sizeof(response), "Balance: %.2f", account.balance);
          log_message("server: balance: %.2f\n", account.balance);
        } else if (strcmp(command, "deposit") == 0 || strcmp(command, "withdraw") == 0) {
          char *end;
          double amount;
          if (amount_text == NULL) {
            snprintf(response, sizeof(response), "Invalid input use: %s <amount>", command);
            log_message("server: invalid input\n");
          } else {
            amount = strtod(amount_text, &end);
            if (end == amount_text || *end != '\0') {
              snprintf(response, sizeof(response), "Invalid amount");
              log_message("server: invalid amount\n");
            } else if (strcmp(command, "deposit") == 0) {
              account.balance += amount;
              snprintf(response, sizeof(response), "Deposit successful: Balance: %.2f", account.balance);
              log_message("server: deposit successful: %.2f\n", account.balance);
            } else if (amount > account.balance) {
              snprintf(response, sizeof(response), "Insufficient funds");
              log_message("server: insufficient funds response\n");
            } else {
              account.balance -= amount;
              snprintf(response, sizeof(response), "Withdrawal successful: Balance: %.2f", account.balance);
              log_message("server: withdrawal balance: %.2f\n", account.balance);
            }
          }
        } else {
          snprintf(response, sizeof(response), "Invalid command");
          log_message("server: invalid command\n");
        }

        n = send(csock, response, sizeof(response), 0);
        if (n < 0) {
          perror("send");
          close(csock);
          log_message("server send error, closing client socket\n");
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