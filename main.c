#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

int createTCPIPv4Socket();
struct sockaddr_in *createIPv4Address(const char *ip_address, int port);
void connectWithRetry(int socketfd, struct sockaddr_in *address);

int main() {

    // Create a socket
    int socketfd = createTCPIPv4Socket();
    // Define server address
    struct sockaddr_in *address = createIPv4Address("142.250.188.46", 80);
    // Connecting to the server with retry mechanism
    connectSocketWithRetry(socketfd, address);

    return 0;
}

struct sockaddr_in *createIPv4Address(const char *ip_address, int port) {
    struct sockaddr_in *address = malloc(sizeof(struct sockaddr_in));
    if (!address) {
        perror("malloc failed");
        return NULL;
    }
    address->sin_family = AF_INET;
    address->sin_port = htons(port);
    inet_pton(AF_INET, ip_address, &address->sin_addr.s_addr);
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
