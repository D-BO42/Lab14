/**********************************************
*  Filename: TCP Server.c
*  Description: tcp banking server that can have multiple clients
*  Author: Dylan Bodoh
*  Date: 12/8/2026
*  Class: CPE 2600 sec 111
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
#include <pthread.h>
// define some constants 
#define MAX 256
#define SERVER_HOST "localhost"
#define SERVER_IP "127.0.0.1" //"127.0.0.1" $hostname -I
#define BUFLEN 256
#define SERVER_PORT 1234

char line[BUFLEN];
struct sockaddr_in server_addr, client_addr;
int mysock, csock, r;
socklen_t len;
//file pointer for logging
FILE *fp;
int server_init(void);
//bank account structure
struct bank_account {
  int account_number;
  double balance;
};
struct task {
  struct bank_account account;
  char command[20];
};
volatile sig_atomic_t stop_server = 0;
// Function to format the current timestamp into a string
static int format_timestamp(char *buffer, size_t size)
{
  time_t now = time(NULL);
  struct tm local_time;

  if (localtime_r(&now, &local_time) == NULL || strftime(buffer, size, "%Y-%m-%d %H:%M:%S", &local_time) == 0)
    return -1;
  return 0;
}
//puts message sent in to logfile with timestamp
//replaced all printf statements with log_message to log to file to make timestamping easier
static pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;
static void log_message(const char *format, ...)
{
  pthread_mutex_lock(&log_mutex);
  char timestamp[32];
  if (format_timestamp(timestamp, sizeof(timestamp)) == 0) {
    fprintf(fp, "[%s] ", timestamp);
  } else {
    fputs("[time unavailable] ", fp);
    fputs("Unable to format log timestamp\n", stderr);
  }
  // Write the formatted message to the log file
  va_list args;
  va_start(args, format);
  vfprintf(fp, format, args);
  va_end(args);
  pthread_mutex_unlock(&log_mutex);
}

//shut down if signal is sent
void signal_handler(int sig)
{
  (void)sig; // unused parameter
  stop_server = 1;
}
struct bank_account accounts[10];
  
 
//handle commands sent from client called by threads
//everything uses account_index to access now
static pthread_mutex_t account_mutex = PTHREAD_MUTEX_INITIALIZER;
void *client_handler(void *arg) {
  
   int account_index = -1;
   int n;
   char line[MAX];
   int client_fd = *(int *)arg;
    free(arg);
   // Get the peer address from this thread's socket.
   struct sockaddr_in peer_addr;
   socklen_t addr_len = sizeof(peer_addr);
   char client_ip[INET_ADDRSTRLEN];
   if (getpeername(client_fd, (struct sockaddr *)&peer_addr, &addr_len) == -1) {
     perror("getpeername");
   } else if (inet_ntop(AF_INET, &peer_addr.sin_addr, client_ip, sizeof(client_ip)) == NULL) {
     perror("inet_ntop");
   } else {
     log_message("Client: IP=%s port=%u\n", client_ip,
                 (unsigned int)ntohs(peer_addr.sin_port));
   }
     //first bank account number validation
   //n = read(csock, line, MAX);
    n = recvfrom(client_fd, line, MAX, 0, NULL, NULL);
    if (n > 0) {
      line[n < MAX ? n : MAX - 1] = '\0';
      log_message("server read account number: %s\n", line);
    } else {
      log_message("server read account number failed or client closed (recv=%d)\n", n);
    }
    if (n <= 0)
    {
      log_message("Client died, server loops\n");
      close(client_fd);
      return NULL;
    } else {
      printf("server read %s\n", line);
      log_message("server read %s\n", line);
      int account_valid = 0;
      for (int i = 0; i < 10; i++) {
        if (accounts[i].account_number == atoi(line)) {
          account_index = i;
          account_valid = 1;
          char response[MAX] = {0};
          snprintf(response, sizeof(response), "valid");
          log_message("server: valid account\n");
          n = send(client_fd, response, sizeof(response), 0);
          break;
        } else if(i == 9) {
          char response[MAX] = {0};
          snprintf(response, sizeof(response), "invalid");
          log_message("server: invalid account\n");
          n = send(client_fd, response, sizeof(response), 0);
          break;
        }
      }
      if (n < 0) {
        perror("send");
        close(client_fd);
        log_message("server send error, closing client socket\n");
        return NULL;
      }
      if (!account_valid) {
        close(client_fd);
        log_message("server invalid account, closing client socket\n");
        return NULL;
      }
    }
    // commands received from client
  while(!stop_server)
  {
    //n = read(csock, line, MAX);
    n = recvfrom(client_fd, line, MAX, 0, NULL, NULL);
    if (n > 0) {
      
      line[n < MAX ? n : MAX - 1] = '\0';
      log_message("Client %s: %s\n", client_ip, line);
    }
    if (n <= 0)
    {
      printf("server client died, server loops\n");
      log_message("server client died, server loops\n");
      close(client_fd);
      return NULL;
    }
    if (strcmp(line, "quit") == 0)
      {
        printf("server client quit, server loops\n");
        log_message("server client quit, server loops\n");
        close(client_fd);
        return NULL;
      }
      else {
        char response[MAX] = {0}; //sent back to client
        char *command = strtok(line, " \r\n"); //the command
        char *amount_text = strtok(NULL, " \r\n"); // amount linked to command

        if (command == NULL) {
          snprintf(response, sizeof(response), "Invalid command");
          log_message("server: invalid command\n");
        } else if (strcmp(command, "balance") == 0) {
          double balance;
          pthread_mutex_lock(&account_mutex);
          balance = accounts[account_index].balance;
          pthread_mutex_unlock(&account_mutex);


          snprintf(response, sizeof(response), "Balance: %.2f", balance);
          log_message("server: balance: %.2f\n", balance);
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
              double balance;
              pthread_mutex_lock(&account_mutex);
              accounts[account_index].balance += amount;
              balance = accounts[account_index].balance;
              pthread_mutex_unlock(&account_mutex);

              snprintf(response, sizeof(response), "Deposit successful: Balance: %.2f", balance);
              log_message("server: deposit successful: %.2f\n", balance);
            } else {
              double balance;
              int insufficient_funds;
              pthread_mutex_lock(&account_mutex);
              insufficient_funds = amount > accounts[account_index].balance;
              if (!insufficient_funds)
                accounts[account_index].balance -= amount;
              balance = accounts[account_index].balance;
              pthread_mutex_unlock(&account_mutex);

              if (insufficient_funds) {
                snprintf(response, sizeof(response), "Insufficient funds");
                log_message("server: insufficient funds response\n");
              } else {
                snprintf(response, sizeof(response), "Withdrawal successful: Balance: %.2f", balance);
                log_message("server: withdrawal balance: %.2f\n", balance);
              }
            }
          }
        } else {
          snprintf(response, sizeof(response), "Invalid command");
          log_message("server: invalid command\n");
        }

        n = send(client_fd, response, sizeof(response), 0);
        if (n < 0) {
          perror("send");
          close(client_fd);
          log_message("server send error, closing client socket\n");
          return NULL;
        }
      }
  }
    // Handle account validation and commands using client_fd.
    // Close client_fd when the client is done.
    close(client_fd);
    return NULL;
}
//edited from lab 14 to add ability to have multiple clients connect to the server
//each client is handled by a thread and the server can handle multiple clients at once
int main (void)
{
  //accounts for testing
  accounts[0].account_number = 123456;
  accounts[0].balance = 1000.00;
  accounts[1].account_number = 2;
  accounts[1].balance = 500.00;
  accounts[2].account_number = 3;
  accounts[2].balance = 250.00;
  accounts[3].account_number = 4;
  accounts[3].balance = 100.00;
  accounts[4].account_number = 5;
  accounts[4].balance = 50.00;
  fp = fopen("serverlog.log", "w");
  if (fp == NULL) {
    perror("serverlog.log");
    return EXIT_FAILURE;
  }
 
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
    int *client_fd = malloc(sizeof(int));
    if (client_fd == NULL) {
      perror("malloc");
      close(csock);
      continue;
    }
    *client_fd = csock;
    pthread_t thread;
    if (pthread_create(&thread, NULL,  client_handler, client_fd) != 0) {
      perror("pthread_create");
      free(client_fd);
      close(csock);
      continue;
    }
    printf("server accepted a client connection from \n");
    log_message("server accepted a client connection from \n");
    //printf("Client: IP= %s port=%d", inet_ntoa(client_addr.sin_addr.s_addr), ntohs(client_addr.sin_port));
    printf("Client: IP= %s port=%d \n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
    log_message("Client: IP= %s port=%d\n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
 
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