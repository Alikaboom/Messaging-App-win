#ifndef SOCKETUTIL_SOCKETUTIL_H
#define SOCKETUTIL_SOCKETUTIL_H

#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <string.h>

int createTCPIPv4Socket();
struct sockaddr_in *createIPv4Address(const char *ip_address, int port);
void connectSocketWithRetry(int socketfd, struct sockaddr_in *address);
void closeSocket(int socketfd);
void freeAddress(struct sockaddr_in *address);

#endif // SOCKETUTIL_SOCKETUTIL_H
