#include "SocketUtil.h"
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <pthread.h>
#include <mysql/mysql.h>

void bindSocketWithRetry(int serversocketfd, struct sockaddr_in *address);

void printingUserList();

void listenWithRetry(int serversocketfd, int backlog);

int acceptWithRetry(int serversocketfd, struct sockaddr_in *clientAddress, socklen_t *clientAddressLen);

char* receiveMessage(int socketfd, size_t bufferSize);

struct AcceptedSocket {
    int clientSocketfd;
    char* clientUsername;
    char* clientDestionation;
    struct sockaddr_in clientAddress;
    int errorCode;
    bool acceptedSuccessfully;
    socklen_t clientAddressLen;
};

struct AcceptedSocket* acceptIncomingConnection(int serversocketfd);

void *receiveAndPrintIncomingData(void *arg);

void receiveDestinationMessage(struct AcceptedSocket *clientSocket, char *buffer);

void receiveNormalMessage(struct AcceptedSocket *clientSocket, char *buffer);

void receivingLoginMessage(struct AcceptedSocket *clientSocket, char *buffer);

void acceptIncomingConnectionsThreading(int serversocketfd);

void receiveAndPrintIncomingDataThreading(struct AcceptedSocket* acceptedSocket);

// Database Functions
MYSQL* connectToDatabase();
char** getUsersList(MYSQL* conn);

char **userList;
int userCount= 0;

bool checkUserExists(char* userBuffer);

void sendUsernameResponse(struct AcceptedSocket* clientSocket);

void sendDestinationResponse(struct AcceptedSocket* clientSocket);

int main() {

    // Create a socket
    int serversocketfd = createTCPIPv4Socket();
    // Define server address
    struct sockaddr_in *address = createIPv4Address("", 2000);
    // Bind the socket
    bindSocketWithRetry(serversocketfd, address);

    // Connect to Database
    MYSQL* dbConnection = connectToDatabase();

    userList = malloc(50* sizeof(char*));
    // Printing users list from the database
    userList = getUsersList(dbConnection);

    printingUserList();

    //    printf("Strating to listen main!\n");
    // Listen for incoming connections
    listenWithRetry(serversocketfd, 10);

//    printf("Starting Accepting connections!\n");
    // Accept incoming connection and Receive messages from the client
    acceptIncomingConnectionsThreading(serversocketfd);

//    printf("Ending Accepting connection!\n");
    // Wrapping up
    closeSocket(serversocketfd);
    freeAddress(address);

    return 0;
}

void printingUserList() {
    userList[userCount] = NULL;
    if (userList)
    {
        printf("Users list:\n");
        for (int i = 0; userList[i] != NULL; i++)
        {
            printf(" - %s\n", userList[i]);
        }
    }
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
    struct AcceptedSocket* clientSocket = (struct AcceptedSocket*)arg;
    if (clientSocket->clientSocketfd < 0) {
//        printf("Checking error!\n");
        fprintf(stderr, "Invalid client socket\n");
        return NULL;
    }

    char *buffer = NULL;
    while (1) {
        buffer = receiveMessage(clientSocket->clientSocketfd, 1024);
        if (buffer && strlen(buffer) > 0) {
            if(buffer[strlen(buffer)-1] == '\n') {
                buffer[strlen(buffer)-1] = '\0';
            } 
            printf("Received message from %s: %s\n", clientSocket->clientUsername, buffer);
            if(*buffer == '@') {
                receivingLoginMessage(clientSocket, buffer);
            } else if (*buffer == '#') {
                receiveNormalMessage(clientSocket, buffer);
            } else if (*buffer == '>') {
                receiveDestinationMessage(clientSocket, buffer);
            } else {
                printf("Message is not recognized : %s\n", buffer);   
            }
            free(buffer);
            buffer = NULL;
        } else {
            printf("Client disconnected or error occurred while receiving message\n");
            free(buffer);
            break;
        }
    }
    closeSocket(clientSocket->clientSocketfd);
    shutdown(clientSocket->clientSocketfd, SHUT_RDWR);
}

void receiveDestinationMessage(struct AcceptedSocket *clientSocket, char *buffer){
    if (clientSocket->clientUsername)
    {
//        printf("Username is specified!\n");
//        printf("Setting destination.\n");
        bool userExists = checkUserExists(buffer + 1);
        if (userExists)
        {
//            printf("User Exists : %i\n", userExists);
            clientSocket->clientDestionation = malloc(strlen(buffer + 1));
            strcpy(clientSocket->clientDestionation, buffer + 1);
            printf("Destination Assigned for %s: %s\n", clientSocket->clientUsername, clientSocket->clientDestionation);
        }
        else
        {
            clientSocket->clientDestionation = NULL;
            printf("Username didn't exist!");
        }
        sendDestinationResponse(clientSocket);
    }
    else
    {
        printf("Username is not specified!");
    }
}

void receiveNormalMessage(struct AcceptedSocket *clientSocket, char *buffer) {
    if (clientSocket->clientUsername)
    {
        printf("User %s said to %s: %s\n", clientSocket->clientUsername, clientSocket->clientDestionation, buffer);
    }
    else
    {
        printf("Request without username!");
    }
}

void receivingLoginMessage(struct AcceptedSocket *clientSocket, char *buffer) {
//    printf("Logging in.\n");
    bool userExists = checkUserExists(buffer + 1);
    if (userExists)
    {
//        printf("User Exists : %i\n", userExists);
        clientSocket->clientUsername = malloc(strlen(buffer + 1));
        strcpy(clientSocket->clientUsername, buffer + 1);
        printf("Username Assigned: %s\n", clientSocket->clientUsername);
    }
    else
    {
        clientSocket->clientUsername = NULL;
        printf("Username didn't exist!");
    }
    sendUsernameResponse(clientSocket);
}

void acceptIncomingConnectionsThreading(int serversocketfd) {
    while (1) {
//        printf("Creating acceptedsocket struct!\n");
        struct AcceptedSocket* acceptedSocket = acceptIncomingConnection(serversocketfd);
//        printf("Acceptedsoclet struct!\n");
        if (acceptedSocket->acceptedSuccessfully) {
            receiveAndPrintIncomingDataThreading(acceptedSocket);
        } else {
            free(acceptedSocket->clientUsername);
            free(acceptedSocket);
        }
    }
}

void receiveAndPrintIncomingDataThreading(struct AcceptedSocket* acceptedSocket) {
    pthread_t threadId;
    pthread_create(&threadId, NULL, receiveAndPrintIncomingData, acceptedSocket);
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

char** getUsersList(MYSQL* conn) {
    if (mysql_query(conn, "SELECT username FROM users")) {
        fprintf(stderr, "%s\n", mysql_error(conn));
        return NULL;
    }
    char users[50][50];
    MYSQL_RES *res = mysql_store_result(conn);
    if (res == NULL) {
        fprintf(stderr, "%s\n", mysql_error(conn));
        return NULL;
    }

    MYSQL_ROW row;
    userCount = 0;
    while ((row = mysql_fetch_row(res)) != NULL) {
        strncpy(users[userCount++], row[0], sizeof(users[userCount]) - 1);
    }
    mysql_free_result(res);

    // Return the list of users
    char **userList = malloc(userCount * sizeof(char *));
    for (int i = 0; i < userCount; i++) {
        userList[i] = strdup(users[i]);
    }
    return userList;
}

bool checkUserExists(char* userid) {  
    if (userList == NULL) {
        printf("[DEBUG] ERROR: userList is NULL!\n");
        return false;
    }

    printf("userCount : %d\n", userCount);
    for(int i=0; userList[i] != NULL && i<userCount;i++) {
        if (strcmp(userList[i], userid) == 0) {
            return true;
        }
    }
    printf("User Does not exist!\n");
    return false;
}

void sendUsernameResponse(struct AcceptedSocket* clientSocket) {
    if (clientSocket->clientUsername) {
        char* message = malloc(strlen(clientSocket->clientUsername)+2);
        strcpy(message, "@");
        strcat(message, clientSocket->clientUsername);
//        printf("The confirmation message is : %s\n", message);
        send(clientSocket->clientSocketfd, message, strlen(message),0);
        free(message);
    } else {
        char* message = malloc(2);
        strcpy(message, "@\0");
        printf("User did not found! Sending NULL\n");
        send(clientSocket->clientSocketfd, message, strlen(message),0);
        free(message);
    }
}

void sendDestinationResponse(struct AcceptedSocket* clientSocket) {
    if (clientSocket->clientDestionation) {
        char* message = malloc(strlen(clientSocket->clientDestionation)+2);
        strcpy(message, ">");
        strcat(message, clientSocket->clientDestionation);
//        printf("The confirmation message is : %s\n", message);
        send(clientSocket->clientSocketfd, message, strlen(message),0);
        free(message);
    } else {
        char* message = malloc(2);
        strcpy(message, ">\0");
        printf("User did not found! Sending NULL\n");
        send(clientSocket->clientSocketfd, message, strlen(message),0);
        free(message);
    }
}