#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

int main() {

    // Create a socket
    int socketfd = socket(AF_INET, SOCK_STREAM, 0);
    
    // Define server address
    char* ip_address = "142.250.188.46";
    struct sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_port = htons(80);
    inet_pton(AF_INET, ip_address, &address.sin_addr);

    // Connect to the server
    int result = connect(socketfd, (struct sockaddr *)&address, sizeof(address));
    if (result < 0) {
        printf("connect failed\n");
        return 1;
    }
    printf("Connected to server successfully\n");
    return 0;
}