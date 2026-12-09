//
// Created by Rudi Muliawan on 06/12/26.
//
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define K_MAX_MSG 4096

static void err_message(const char *msg) {
    fprintf(stderr, "%s\n", msg);
}

int32_t read_full(int fd, char *buffer, size_t len) {
    while (len > 0) {
        const ssize_t rv = read(fd, buffer, len);
        if (rv <= 0) {
            err_message("read");
            return -1;
        }

        assert((size_t) rv <= len);
        len -= (size_t) rv;
        buffer += rv;
    }

    return 0;
}

int32_t write_full(const int fd, const char *buffer, size_t len) {
    while (len > 0) {
        const ssize_t rv = write(fd, buffer, len);
        if (rv <= 0) {
            err_message("write");
            return -1;
        }

        assert((size_t) rv <= len);
        len -= (size_t) rv;
        buffer += rv;
    }

    return 0;
}

int32_t query(const int fd, const char *message) {
    uint32_t message_len = (uint32_t) strlen(message);
    if (message_len > K_MAX_MSG) {
        return -1;
    }

    // Send Request
    char write_buffer[4 + K_MAX_MSG];
    memcpy(write_buffer, &message_len, 4);
    memcpy(&write_buffer[4], message, message_len);
    int32_t err = write_full(fd, write_buffer, 4+message_len);
    if (err) {
        return -1;
    }

    // Read Reply
    char read_buffer[4+K_MAX_MSG];
    errno = 0;
    err = read_full(fd, read_buffer, 4);
    if (err) {
        err_message(errno == 0 ? "EOF" : "read() error");
        return -1;
    }

    memcpy(&message_len, read_buffer, 4);
    err = read_full(fd, &read_buffer[4], message_len);
    if (err) {
        err_message("read");
        return -1;
    }

    printf("from server : %s\n", &read_buffer[4]);
    return 0;
}

int main(void) {
    const int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        err_message("socket");
        return EXIT_FAILURE;
    }

    struct sockaddr_in server;
    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_port = htons(4000);
    server.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    const int rv = connect(fd, (struct sockaddr*) &server, sizeof(server));
    if (rv < 0) {
        err_message("connect");
        return EXIT_FAILURE;
    }

    if (query(fd, "Hello, from UNIX server! 1...")) {
        err_message("query");
        return EXIT_FAILURE;
    }

    if (query(fd, "Hello, from UNIX server! 2...")) {
        err_message("query");
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
