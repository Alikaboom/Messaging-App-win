#include "SocketUtil.h"

int main() {

    // Create a socket
    int socketfd = createTCPIPv4Socket();
    // Define server address
    struct sockaddr_in *address = createIPv4Address("127.0.0.1", 2000);
    // Connecting to the server with retry mechanism
    connectSocketWithRetry(socketfd, address);

    char *message = "Hello, Server!";
    ssize_t bytesSent = send(socketfd, message, strlen(message), 0);
    if (bytesSent < 0) {
        perror("send failed");
    } else {
        printf("Sent message to server: %s\n", message);
    }
    // Wrapping up
    closeSocket(socketfd);
    freeAddress(address);

    return 0;
}