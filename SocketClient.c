#include "SocketUtil.h"
#include <pthread.h>

void sendingMessagesToServer(int socketfd);

bool messagingWithUsername(int socketfd);
bool checkingUsername(int socketfd);

char* username = NULL;
char* destination = NULL;

void* startListeningMessagesAndPrintMessages(void* arg);

void startListeningMessagesAndPrintMessagesThread(int socketfd);

char* receiveMessage(int socketfd, size_t bufferSize);

int main() {

    // Create a socket
    int socketfd = createTCPIPv4Socket();
    // Define server address
    struct sockaddr_in *address = createIPv4Address("127.0.0.1", 2000);
    // Connecting to the server with retry mechanism
    connectSocketWithRetry(socketfd, address);

    startListeningMessagesAndPrintMessagesThread(socketfd);

    sendingMessagesToServer(socketfd);

    // Wrapping up
    free(username);
    free(destination);
    closeSocket(socketfd);
    freeAddress(address);

    return 0;
}

void sendingMessagesToServer(int socketfd) {
    char *line = NULL;
    size_t lineSize = 0;

    bool exit = 0;
    while (true) {
        if (username) {
            exit = messagingWithUsername(socketfd);
        }
        else{
            exit = checkingUsername(socketfd);
            sleep(1);
        }

        if (exit) {
            break;
        }
    }
}

bool messagingWithUsername(int socketfd) {
    // The symbol is #
    bool exit = 0;
    char *line = NULL;
    size_t lineSize = 0;
    printf("Enter a message to send to the server (or 'exit' to quit): ");
    ssize_t charCount = getline(&line, &lineSize, stdin);
    if (charCount < 0) {
        perror("getline failed");
        return false;
    }
    if (strcmp(line, "exit\n") == 0) {
        printf("Exiting...\n");
        return true;
    }

    if (destination) {
        char* messageLine = malloc(charCount+ 2);
        strcpy(messageLine, "#");
        strcat(messageLine, line);

        printf("user line is %s.\n", messageLine);

        ssize_t bytesSent = send(socketfd, messageLine, charCount+2, 0);
        if (bytesSent < 0) {
            perror("send failed");
            return false;
        } else {
            printf("Sent message to server: %s\n", line);
        }
        return false;
    } else {
        char* messageLine = malloc(charCount+ 2);
        strcpy(messageLine, ">");
        strcat(messageLine, line);

        printf("destination line is %s.\n", messageLine);

        ssize_t bytesSent = send(socketfd, messageLine, charCount+2, 0);
        if (bytesSent < 0) {
            perror("send failed");
            return false;
        } else {
            printf("Sent message to server: %s\n", line);
        }
        return false;
    }
}

bool checkingUsername(int socketfd) {
    // The symbol is @
    bool exit = 0;
    char *line = NULL;
    size_t lineSize = 0;    
    printf("Input username:");
    ssize_t charCount = getline(&line, &lineSize, stdin);
    if (charCount < 0) {
        perror("getline failed");
        return false;
    }
    if (strcmp(line, "exit\n") == 0) {
        printf("Exiting...\n");
        return true;
    }
    char* userLine = malloc(charCount+ 2);
    strcpy(userLine, "@");
    strcat(userLine, line);

    printf("user line is %s.\n", userLine);

    ssize_t bytesSent = send(socketfd, userLine, charCount+1, 0);
    if (bytesSent < 0) {
        perror("send failed");
        return false;
    } else {
        printf("Sent message to server: %s\n", line);
    }
    return false;
}

void* startListeningMessagesAndPrintMessages(void* arg) {
    int* socketfd = (int*) arg;
    char *buffer = NULL;
    printf("Start Listening Thread!\n");
    while (1) {
        buffer = receiveMessage(*socketfd, 1024);
        if (buffer && strlen(buffer) > 0) {
            if(buffer[strlen(buffer)-1] == '\n') {
                buffer[strlen(buffer)-1] = '\0';
            }
            printf("Received message from server: %s\n", buffer);
            if(*buffer == '@') {
                if (*(buffer+1)){
                    username = malloc(strlen(buffer+1));
                    strcpy(username, buffer+1);
                    printf("Logged in: %s\n",  username);
                } else {
                    username = NULL;
                    printf("Username didn't exist!");
                }
            }
            else if (*buffer == '#') {
                printf("Received message from client: %s\n", buffer);
            } else if(*buffer == '>') {
                if (*(buffer+1)){
                    destination = malloc(strlen(buffer+1));
                    strcpy(destination, buffer+1);
                    printf("Destination: %s\n",  destination);
                } else {
                    destination = NULL;
                    printf("Destination didn't exist!");
                }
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
}

void startListeningMessagesAndPrintMessagesThread(int socketfd) {
    pthread_t id;
    printf("Start Listening!\n");
    pthread_create(&id, NULL, startListeningMessagesAndPrintMessages,&socketfd);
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
