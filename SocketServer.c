#include "SocketUtil.h"

int main() {

    // Create a socket
    int serversocketfd = createTCPIPv4Socket();
    // Define server address
    struct sockaddr_in *address = createIPv4Address("", 2000);
    // Bind the socket
    bindSocketWithRetry(serversocketfd, address);

    // Listen for incoming connections
    listenWithRetry(serversocketfd, 10);

    struct sockaddr_in clientAddress;
    socklen_t clientAddressLen = sizeof(clientAddress);
    int clientSocketfd = acceptWithRetry(serversocketfd, &clientAddress, &clientAddressLen);

    char *buffer;
    buffer = receiveMessage(clientSocketfd, 1024);
    if (buffer) {
        printf("Received message from client: %s\n", buffer);
        free(buffer);
    }

    // Wrapping up
    closeSocket(serversocketfd);
    freeAddress(address);

    return 0;
}