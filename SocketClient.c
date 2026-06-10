#include "SocketUtil.h"

int main() {

    // Create a socket
    int socketfd = createTCPIPv4Socket();
    // Define server address
    struct sockaddr_in *address = createIPv4Address("127.0.0.1", 2000);
    // Connecting to the server with retry mechanism
    connectSocketWithRetry(socketfd, address);

    char *line = NULL;
    size_t lineSize = 0;

    while (true) {
        printf("Enter a message to send to the server (or 'exit' to quit): ");
        ssize_t charCount = getline(&line, &lineSize, stdin);
        if (charCount < 0) {
            perror("getline failed");
            continue;
        }
        if (strcmp(line, "exit\n") == 0) {
            printf("Exiting...\n");
            break;
        }

        ssize_t bytesSent = send(socketfd, line, charCount, 0);
        if (bytesSent < 0) {
            perror("send failed");
            continue;
        } else {
            printf("Sent message to server: %s\n", line);
        }
    }

    // Wrapping up
    closeSocket(socketfd);
    freeAddress(address);

    return 0;
}