#include "SocketUtil.h"

void sendingMessagesToServer(int socketfd);

bool messagingWithUsername(int socketfd);
bool checkingUsername(int socketfd);

char* username = NULL;
int main() {

    // Create a socket
    int socketfd = createTCPIPv4Socket();
    // Define server address
    struct sockaddr_in *address = createIPv4Address("127.0.0.1", 2000);
    // Connecting to the server with retry mechanism
    connectSocketWithRetry(socketfd, address);

    sendingMessagesToServer(socketfd);

    // Wrapping up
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

    char* userline = malloc(charCount+ 2);
    strcpy(userline, "#");
    strcat(userline, line);

    printf("user line is %s.\n", userline);

    ssize_t bytesSent = send(socketfd, line, charCount+1, 0);
    if (bytesSent < 0) {
        perror("send failed");
        return false;
    } else {
        printf("Sent message to server: %s\n", line);
    }
    return false;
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
    char* userline = malloc(charCount+ 2);
    strcpy(userline, "@");
    strcat(userline, line);

    printf("user line is %s.\n", userline);

    ssize_t bytesSent = send(socketfd, userline, charCount+1, 0);
    if (bytesSent < 0) {
        perror("send failed");
        return false;
    } else {
        printf("Sent message to server: %s\n", line);
    }
    return false;
}