#include "SocketUtil.h"
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <pthread.h>
#include <mysql/mysql.h>

void bindSocketWithRetry(int serversocketfd, struct sockaddr_in *address);

void listenWithRetry(int serversocketfd, int backlog);

int acceptWithRetry(int serversocketfd, struct sockaddr_in *clientAddress, socklen_t *clientAddressLen);

char* receiveMessage(int socketfd, size_t bufferSize);

struct AcceptedSocket {
    int clientSocketfd;
    struct sockaddr_in clientAddress;
    int errorCode;
    bool acceptedSuccessfully;
    socklen_t clientAddressLen;
};

struct AcceptedSocket* acceptIncomingConnection(int serversocketfd);

void* receiveAndPrintIncomingData(void* arg);

void acceptIncomingConnectionsThreading(int serversocketfd);

void receiveAndPrintIncomingDataThreading(struct AcceptedSocket* acceptedSocket);

// Database Functions
MYSQL* connectToDatabase();
void getUsersList(MYSQL* conn);

int main() {

    // Create a socket
    int serversocketfd = createTCPIPv4Socket();
    // Define server address
    struct sockaddr_in *address = createIPv4Address("", 2000);
    // Bind the socket
    bindSocketWithRetry(serversocketfd, address);

    // Connect to Database
    MYSQL* dbConnection = connectToDatabase();

    getUsersList(dbConnection);

    // Listen for incoming connections
    listenWithRetry(serversocketfd, 10);

    // Accept incoming connection and Receive messages from the client
    acceptIncomingConnectionsThreading(serversocketfd);

    // Wrapping up
    closeSocket(serversocketfd);
    freeAddress(address);

    return 0;
}

void bindSocketWithRetry(int serversocketfd, struct sockaddr_in *address) {
    int result = bind(serversocketfd, (struct sockaddr *)address, sizeof(*address));
    while (result < 0)
    {
        perror("bind failed");
        sleep(5);
        printf("Retrying to bind the socket...\n");
        result = bind(serversocketfd, (struct sockaddr *)address, sizeof(*address));
    }
}

void listenWithRetry(int serversocketfd, int backlog) {
    int result = listen(serversocketfd, backlog);
    while (result < 0) {
        perror("listen failed");
        sleep(5);
        printf("Retrying to listen on the socket...\n");
        result = listen(serversocketfd, backlog);
    }
    printf("Listening for incoming connections...\n");
}

int acceptWithRetry(int serversocketfd, struct sockaddr_in *clientAddress, socklen_t *clientAddressLen) {
    int clientSocketfd = accept(serversocketfd, (struct sockaddr *)clientAddress, clientAddressLen);
    while (clientSocketfd < 0) {
        perror("accept failed");
        sleep(5);
        printf("Retrying to accept incoming connection...\n");
        clientSocketfd = accept(serversocketfd, (struct sockaddr *)clientAddress, clientAddressLen);
    }
    return clientSocketfd;
}

char* receiveMessage(int socketfd, size_t bufferSize) {
    char* buffer = malloc(bufferSize);
    if (!buffer) {
        perror("malloc failed");
        return NULL;
    }

    ssize_t bytesRead = recv(socketfd, buffer, bufferSize - 1, 0);
    if (bytesRead < 0) {
        perror("recv failed");
        free(buffer);
        return NULL;
    }

    buffer[bytesRead] = '\0'; // Null-terminate the received message
    return buffer;
}

struct AcceptedSocket* acceptIncomingConnection(int serversocketfd) {
    struct AcceptedSocket* acceptedSocket = malloc(sizeof(struct AcceptedSocket));
    if (!acceptedSocket) {
        perror("malloc failed");
        return NULL;
    }

    acceptedSocket->clientAddressLen = sizeof(acceptedSocket->clientAddress);
    acceptedSocket->clientSocketfd = acceptWithRetry(serversocketfd, &acceptedSocket->clientAddress, &acceptedSocket->clientAddressLen);
    acceptedSocket->acceptedSuccessfully = (acceptedSocket->clientSocketfd >= 0);
    if (acceptedSocket->acceptedSuccessfully) {
        printf("Accepted a connection from client\n");
    } else {
        acceptedSocket->errorCode = acceptedSocket->clientSocketfd;
        perror("Failed to accept a connection from client");
    }

    return acceptedSocket;
}

void* receiveAndPrintIncomingData(void* arg) {
    int clientSocketfd = *(int*)arg;
    if (clientSocketfd < 0) {
        fprintf(stderr, "Invalid client socket\n");
        return NULL;
    }

    char *buffer = NULL;
    while (1) {
        buffer = receiveMessage(clientSocketfd, 1024);
        if (buffer && strlen(buffer) > 0) {
            printf("Received message from client: %s", buffer);
            free(buffer);
            buffer = NULL;
        } else {
            printf("Client disconnected or error occurred while receiving message\n");
            free(buffer);
            break;
        }
    }
    closeSocket(clientSocketfd);
    shutdown(clientSocketfd, SHUT_RDWR);
}

void acceptIncomingConnectionsThreading(int serversocketfd) {
    while (1) {
        struct AcceptedSocket* acceptedSocket = acceptIncomingConnection(serversocketfd);
        if (acceptedSocket->acceptedSuccessfully)
            receiveAndPrintIncomingDataThreading(acceptedSocket);
        else
            free(acceptedSocket);
    }
}

void receiveAndPrintIncomingDataThreading(struct AcceptedSocket* acceptedSocket) {
    pthread_t threadId;
    pthread_create(&threadId, NULL, receiveAndPrintIncomingData, &acceptedSocket->clientSocketfd);
    pthread_detach(threadId);
}

MYSQL* connectToDatabase() {
     MYSQL *conn;
     MYSQL_RES *res;
     MYSQL_ROW row;
     char *server = "localhost";
     char *user = "root";
     char *password = "your_new_password";
     char *database = "messaging app";
     conn = mysql_init(NULL);
     /* Connect to database */
     if (!mysql_real_connect(conn, server,
         user, password, database, 3306, NULL, 0)) {
        fprintf(stderr, "%s\n", mysql_error(conn));
        exit(1);
    }
    return conn;
}

void getUsersList(MYSQL* conn) {
    if (mysql_query(conn, "SELECT username FROM users")) {
        fprintf(stderr, "%s\n", mysql_error(conn));
        return;
    }
    MYSQL_RES *res = mysql_store_result(conn);
    if (res == NULL) {
        fprintf(stderr, "%s\n", mysql_error(conn));
        return;
    }
    printf("Users in the database:\n");
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)) != NULL) {
        printf("%s\n", row[0]);
    }
    mysql_free_result(res);
}