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
    recieveAndPrintIncomingData(acceptedSocket->clientSocketfd);

    // Wrapping up
    closeSocket(serversocketfd);
    closeSocket(acceptedSocket->clientSocketfd);
    shutdown(acceptedSocket->clientSocketfd, SHUT_RDWR);
    freeAddress(address);
    free(acceptedSocket);

    return 0;
}