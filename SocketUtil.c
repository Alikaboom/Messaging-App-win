#include "SocketUtil.h"

struct sockaddr_in *createIPv4Address(const char *ip_address, int port) {
    struct sockaddr_in *address = malloc(sizeof(struct sockaddr_in));
    if (!address) {
        perror("malloc failed");
        return NULL;
    }

    address->sin_family = AF_INET;
    address->sin_port = htons(port);

    if (strlen(ip_address) == 0) {
        address->sin_addr.s_addr = INADDR_ANY;
    } else {
        inet_pton(AF_INET, ip_address, &address->sin_addr.s_addr);
    }
    return address;
}

int createTCPIPv4Socket() {
    int socketfd = socket(AF_INET, SOCK_STREAM, 0);
    if (socketfd < 0) {
        perror("socket creation failed");
        return -1;
    }
    return socketfd;
}

void connectSocketWithRetry(int socketfd, struct sockaddr_in *address) {
    int result = connect(socketfd, (struct sockaddr *)address, sizeof(*address));
    while (result < 0) {
        perror("connect failed");
        sleep(5);
        printf("Retrying to connect to server...\n");
        result = connect(socketfd, (struct sockaddr *)address, sizeof(*address));
    }
    printf("Connected to server successfully\n");  
}

void closeSocket(int socketfd) {
    if (close(socketfd) < 0) {
        perror("close failed");
    }
}

void freeAddress(struct sockaddr_in *address) {
    free(address);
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

struct AcceptedSocket* acceptIncomingConnections(int serversocketfd) {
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

void recieveAndPrintIncomingData(struct AcceptedSocket* acceptedSocket) {
    if (!acceptedSocket || !acceptedSocket->acceptedSuccessfully) {
        fprintf(stderr, "Invalid accepted socket\n");
        return;
    }

    char *buffer = NULL;
    while (1) {
        buffer = receiveMessage(acceptedSocket->clientSocketfd, 1024);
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
}