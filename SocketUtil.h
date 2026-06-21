#ifndef SOCKETUTIL_SOCKETUTIL_H
#define SOCKETUTIL_SOCKETUTIL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stddef.h>      // FIX 1: Explicitly imports size_t
#include <sys/types.h>   // FIX 2: Explicitly imports POSIX types like ssize_t for GCC

// Windows headers
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <process.h>

// Link Winsock
#pragma comment(lib, "ws2_32.lib")

// FIX 3: Fallback for MSVC (Visual Studio) compilers, just in case. 
// MSYS2 GCC uses <sys/types.h>, but MSVC needs BaseTsd.h

// General socket utility functions
int createTCPIPv4Socket();
void closeSocket(int socketfd);
void freeAddress(struct sockaddr_in *address);
struct sockaddr_in *createIPv4Address(const char *ip_address, int port);

// Client side function to connect to server with retry mechanism
void connectSocketWithRetry(int socketfd, struct sockaddr_in *address);

// Winsock startup / shutdown
void platform_init(void);
void platform_cleanup(void);

// Threading (wraps _beginthreadex)
typedef HANDLE platform_thread_t;
int platform_thread_create(platform_thread_t *thread, void *(*thread_func)(void *), void *arg);
void platform_thread_detach(platform_thread_t thread);

// Portable getline (not available on Windows)
ssize_t portable_getline(char **lineptr, size_t *n, FILE *stream);

#endif // SOCKETUTIL_SOCKETUTIL_H