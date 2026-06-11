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

    // Accept incoming connection
    struct AcceptedSocket* acceptedSocket = acceptIncomingConnections(serversocketfd);

    // Receive messages from the client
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

    // Wrapping up
    closeSocket(serversocketfd);
    closeSocket(acceptedSocket->clientSocketfd);
    shutdown(acceptedSocket->clientSocketfd, SHUT_RDWR);
    freeAddress(address);
    free(acceptedSocket);

    return 0;
}