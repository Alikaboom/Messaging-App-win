#include "SocketUtil.h"

// ============================================================
// Winsock init / cleanup
// ============================================================
void platform_init(void) {
    WSADATA wsaData;
    int result = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (result != 0) {
        fprintf(stderr, "WSAStartup failed: %d\n", result);
        exit(1);
    }
}

void platform_cleanup(void) {
    WSACleanup();
}

// ============================================================
// Threading (_beginthreadex wrapper)
// ============================================================
// _beginthreadex expects unsigned __stdcall func(void*),
// but our thread functions use void* func(void*), so we wrap them.
struct _thread_trampoline_arg {
    void *(*func)(void *);
    void *arg;
};

static unsigned __stdcall _thread_trampoline(void *data) {
    struct _thread_trampoline_arg *targ = (struct _thread_trampoline_arg *)data;
    void *(*func)(void *) = targ->func;
    void *arg = targ->arg;
    free(targ);
    func(arg);
    return 0;
}

int platform_thread_create(platform_thread_t *thread, void *(*thread_func)(void *), void *arg) {
    struct _thread_trampoline_arg *targ = malloc(sizeof(struct _thread_trampoline_arg));
    if (!targ) return -1;
    targ->func = thread_func;
    targ->arg = arg;
    uintptr_t handle = _beginthreadex(NULL, 0, _thread_trampoline, targ, 0, NULL);
    if (handle == 0) {
        free(targ);
        return -1;
    }
    *thread = (HANDLE)handle;
    return 0;
}

void platform_thread_detach(platform_thread_t thread) {
    CloseHandle(thread);
}

// ============================================================
// Portable getline implementation
// ============================================================
ssize_t portable_getline(char **lineptr, size_t *n, FILE *stream) {
    if (lineptr == NULL || n == NULL || stream == NULL) {
        return -1;
    }

    // Allocate initial buffer if needed
    if (*lineptr == NULL || *n == 0) {
        *n = 128;
        *lineptr = malloc(*n);
        if (*lineptr == NULL) {
            return -1;
        }
    }

    size_t pos = 0;
    int c;

    while ((c = fgetc(stream)) != EOF) {
        // Grow buffer if needed (leave room for null terminator)
        if (pos + 1 >= *n) {
            size_t new_size = *n * 2;
            char *new_ptr = realloc(*lineptr, new_size);
            if (new_ptr == NULL) {
                return -1;
            }
            *lineptr = new_ptr;
            *n = new_size;
        }

        (*lineptr)[pos++] = (char)c;

        if (c == '\n') {
            break;
        }
    }

    if (pos == 0 && c == EOF) {
        return -1;
    }

    (*lineptr)[pos] = '\0';
    return (ssize_t)pos;
}

// ============================================================
// Socket utility functions (original logic unchanged)
// ============================================================

struct sockaddr_in *createIPv4Address(const char *ip_address, int port) {
    struct sockaddr_in *address = malloc(sizeof(struct sockaddr_in));
    if (!address) {
        perror("malloc failed");
        return NULL;
    }

    address->sin_family = AF_INET;
    address->sin_port = htons(port);

    if (strlen(ip_address) == 0) {
        address->sin_addr.s_addr = INADDR_ANY;
    } else {
        inet_pton(AF_INET, ip_address, &address->sin_addr.s_addr);
    }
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
        Sleep(5000);
        printf("Retrying to connect to server...\n");
        result = connect(socketfd, (struct sockaddr *)address, sizeof(*address));
    }
    printf("Connected to server successfully\n");  
}

void closeSocket(int socketfd) {
    if (closesocket(socketfd) < 0) {
        perror("close failed");
    }
}

void freeAddress(struct sockaddr_in *address) {
    free(address);
}
