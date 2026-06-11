#ifndef SOCKETUTIL_SOCKETUTIL_H
#define SOCKETUTIL_SOCKETUTIL_H

#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <string.h>
#include <stdbool.h>

// General socket utility functions
int createTCPIPv4Socket();
void closeSocket(int socketfd);
void freeAddress(struct sockaddr_in *address);
struct sockaddr_in *createIPv4Address(const char *ip_address, int port);



// Client side function to connect to server with retry mechanism
void connectSocketWithRetry(int socketfd, struct sockaddr_in *address);



// Server side function to bind and listen with retry mechanism
void bindSocketWithRetry(int serversocketfd, struct sockaddr_in *address);
void listenWithRetry(int serversocketfd, int backlog);
int acceptWithRetry(int serversocketfd, struct sockaddr_in *clientAddress, socklen_t *clientAddressLen);
char* receiveMessage(int socketfd, size_t bufferSize);
struct AcceptedSocket {
    int clientSocketfd;
    struct sockaddr_in clientAddress;
    int errorCode;
    bool acceptedSuccessfully;
    socklen_t clientAddressLen;
};
struct AcceptedSocket* acceptIncomingConnections(int serversocketfd);
void recieveAndPrintIncomingData(struct AcceptedSocket* acceptedSocket);
#endif // SOCKETUTIL_SOCKETUTIL_H
