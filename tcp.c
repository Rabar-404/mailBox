#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>

#include <sys/socket.h>
#include <netdb.h>
#include <openssl/ssl.h>
#include <openssl/err.h>


#define ERROR -1
#define RECEIVE_MODE 0

struct thread_args {
    char *buffer;
    ssize_t size;
    uint16_t *port;
};

static void *listen_port(void *args);

/**
 * Do a TCP handshake
 * @return socket file descriptor if successful, -1 on error
 */
int tcp_handshake(char *hostName, char *portNumber) {
    struct addrinfo hint = {
        .ai_family = AF_UNSPEC,
        .ai_socktype = SOCK_STREAM,
        .ai_protocol = IPPROTO_TCP};

    struct addrinfo *respond = NULL;

    int returnNum = getaddrinfo(hostName, portNumber, &hint, &respond);
    if (returnNum)
    {
        fprintf(stderr, "Error: %s\n", gai_strerror(returnNum));
        return ERROR;
    }

    int sock_fd = socket(respond->ai_family, respond->ai_socktype, respond->ai_protocol);
    if (sock_fd == -1)
    {
        fprintf(stderr, "Error: socket create failed\n");
        return ERROR;
    }

    freeaddrinfo(respond);

    returnNum = connect(sock_fd, respond->ai_addr, respond->ai_addrlen);
    if (returnNum != 0)
    {

        perror("connect");
        return ERROR;
    }

    return sock_fd;
}


/**
 * Listen to a port asynchously
 * @return pthread_t thread id on successful, -1 on failure
 */
pthread_t tcp_async_listen(char *buffer, ssize_t size, uint16_t *port) {




    struct thread_args *args = malloc(sizeof(struct thread_args));

    args->buffer = buffer;
    args->size = size;
    args->port = port;


    pthread_t thread_num;
    int result =  pthread_create(&thread_num, NULL, listen_port, args);
    if (result == -1) {
        perror("Launch listen thread failed\n");
        return result;
    }

    

    return thread_num;



}

static void *listen_port(void *args) {

    struct thread_args arg = *(struct thread_args *)args;
    free(args);


    int serverfd = socket(AF_INET, SOCK_STREAM, 0);
    if (serverfd < 0) {
        perror("Socket initialization failed\n");
        return NULL;
    }

    struct sockaddr_in address = {
        .sin_family = AF_INET,
        .sin_port = htons(0),
        .sin_addr.s_addr = htonl(INADDR_ANY)
    };

    if (bind(serverfd, (const struct sockaddr*)&address, sizeof(address)) < 0) {
        perror("Bind failed");
        close(serverfd);
        return NULL;
    }

    socklen_t len = sizeof(address);
    if (getsockname(serverfd, (struct sockaddr *)&address, &len) < 0) {
        perror("getsockname");
        close(serverfd);
        return NULL;
    }
    uint16_t port = ntohs(address.sin_port);

    if (listen(serverfd, 5) < 0) {
        perror("Listen failed");
        close(serverfd);
        return NULL;
    }

    *(arg.port) = port;
    printf("Listening on http://localhost:%d\n", port);

    int client_fd = accept(serverfd, NULL, NULL);
    if (client_fd < 0) {
        perror("Connection accept failed");
        close(serverfd);
        return NULL;
    }

    char buf[4096] = {0};
    ssize_t bytes = recv(client_fd, buf, sizeof(buf) - 1, 0);
    buf[bytes] = '\0';
    strncpy(arg.buffer, buf, arg.size);
 

    close(client_fd);
    close(serverfd);
    return NULL;

}