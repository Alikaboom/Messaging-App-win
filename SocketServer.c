#include "SocketUtil.h"

int main() {

    // Create a socket
    int serversocketfd = createTCPIPv4Socket();
    // Define server address
    struct sockaddr_in *address = createIPv4Address("", 2000);
    // Bind the socket
    int result = bind(serversocketfd, (struct sockaddr *)address, sizeof(*address));
    while (result < 0)
    {
        perror("bind failed");
        sleep(5);
        printf("Retrying to bind the socket...\n");
        result = bind(serversocketfd, (struct sockaddr *)address, sizeof(*address));
    }

    // Listen for incoming connections
    int listenResult = listen(serversocketfd, 10);
    while (listenResult < 0) {
        perror("listen failed");
        sleep(5);
        printf("Retrying to listen on the socket...\n");
        listenResult = listen(serversocketfd, 10);
    }
    printf("Listening for incoming connections...\n");


    struct sockaddr_in clientAddress;
    socklen_t clientAddressLen = sizeof(clientAddress);
    int clientSocketfd = accept(serversocketfd, (struct sockaddr *)&clientAddress, &clientAddressLen);
    while (clientSocketfd < 0) {
        perror("accept failed");
        sleep(5);
        printf("Retrying to accept incoming connection...\n");
        clientSocketfd = accept(serversocketfd, (struct sockaddr *)&clientAddress, &clientAddressLen);
    }
    printf("Accepted a connection from client\n");

    char buffer[1024];
    ssize_t bytesRead = recv(clientSocketfd, buffer, sizeof(buffer) - 1, 0);
    if (bytesRead < 0) {
        perror("recv failed");
    } else {
        buffer[bytesRead] = '\0'; // Null-terminate the received message
        printf("Received message from client: %s\n", buffer);
    }

    // Wrapping up
    closeSocket(serversocketfd);
    freeAddress(address);

    return 0;
}