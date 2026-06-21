#include "SocketUtil.h"


void sendingMessagesToServer(int socketfd);

bool messagingWithUsername(int socketfd);
bool preparingAndSendingMessage(int socketfd, char* prefix);
bool checkingUsername(int socketfd);

char* username = NULL;
char* destination = NULL;

void *startListeningMessagesAndPrintMessages(void *arg);

void receivingNormalMessage(char *buffer);

void receivingDestinationMessage(char *buffer);

void receivingUsernameMessage(char *buffer);

void startListeningMessagesAndPrintMessagesThread(int socketfd);

char* receiveMessage(int socketfd, size_t bufferSize);

int main() {

    // Initialize Winsock
    platform_init();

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
    platform_cleanup();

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
    bool exit = 0;
    char *line = NULL;
    size_t lineSize = 0;

    if (destination) {
        printf("Enter a message to send to the server (or 'exit' to quit): ");
        exit = preparingAndSendingMessage(socketfd, "#");
        return exit;
    } else {
        printf("Enter the destination username (or 'exit' to quit): ");
        exit = preparingAndSendingMessage(socketfd, ">");
        Sleep(1000);
        return exit;
    }
}

bool preparingAndSendingMessage(int socketfd, char* prefix)
{
    bool exit = 0;
    char *line = NULL;
    size_t lineSize = 0;
    ssize_t charCount = portable_getline(&line, &lineSize, stdin);
    if (charCount < 0)
    {
        perror("getline failed");
        exit = false;
        return exit;
    }
    if (strcmp(line, "exit\n") == 0)
    {
        printf("Exiting...\n");
        exit = true;
        return exit;
    }
    char *messageLine = malloc(charCount + strlen(prefix) + 1);
    strcpy(messageLine, prefix);
    strcat(messageLine, line);

    printf("user line is %s.\n", messageLine);

    ssize_t bytesSent = send(socketfd, messageLine, (int)(charCount + strlen(prefix) + 1), 0);
    if (bytesSent < 0)
    {
        perror("send failed");
        exit = false;
        return exit;
    }
    else
    {
        printf("Sent message to server: %s\n", line);
    }
    exit = false;
    return exit;
}

bool checkingUsername(int socketfd) {
    // The symbol is @
    printf("Input username:");
    bool exit = preparingAndSendingMessage(socketfd, "@");
    Sleep(1000);    
    return exit;
}

void* startListeningMessagesAndPrintMessages(void* arg) {
    int* socketfd = (int*) arg;
    char *buffer = NULL;
    while (1) {
        buffer = receiveMessage(*socketfd, 1024);
        if (buffer && strlen(buffer) > 0) {
            if(buffer[strlen(buffer)-1] == '\n') {
                buffer[strlen(buffer)-1] = '\0';
            }
            printf("Received message from server: %s\n", buffer);
            if(*buffer == '@') {
                receivingUsernameMessage(buffer);
            } else if (*buffer == '#') {
                receivingNormalMessage(buffer);
            } else if(*buffer == '>') {
                receivingDestinationMessage(buffer);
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

void receivingNormalMessage(char *buffer)
{
    printf("Received message from client: %s\n", buffer);
}

void receivingDestinationMessage(char *buffer) {
    if (*(buffer + 1)) {
        destination = malloc(strlen(buffer + 1));
        strcpy(destination, buffer + 1);
        printf("Destination: %s\n", destination);
    } else {
        destination = NULL;
        printf("Destination didn't exist!");
    }
}

void receivingUsernameMessage(char *buffer) {
    if (*(buffer + 1)) {
        username = malloc(strlen(buffer + 1));
        strcpy(username, buffer + 1);
        printf("Logged in: %s\n", username);
    } else {
        username = NULL;
        printf("Username didn't exist!");
    }
}

void startListeningMessagesAndPrintMessagesThread(int socketfd) {
    platform_thread_t id;
//    printf("Start Listening!\n");
    platform_thread_create(&id, startListeningMessagesAndPrintMessages,&socketfd);
}

char* receiveMessage(int socketfd, size_t bufferSize) {
    char* buffer = malloc(bufferSize);
    if (!buffer) {
        perror("malloc failed");
        return NULL;
    }

    int bytesRead = recv(socketfd, buffer, (int)(bufferSize - 1), 0);
    if (bytesRead < 0) {
        perror("recv failed");
        free(buffer);
        return NULL;
    }

    buffer[bytesRead] = '\0';
    return buffer;
}
