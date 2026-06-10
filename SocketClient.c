#include "SocketUtil.h"

int main() {

    // Create a socket
    int socketfd = createTCPIPv4Socket();
    // Define server address
    struct sockaddr_in *address = createIPv4Address("142.250.188.46", 80);
    // Connecting to the server with retry mechanism
    connectSocketWithRetry(socketfd, address);

    //Wrapping up
    closeSocket(socketfd);
    freeAddress(address);
    
    return 0;
}