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

static const size_t K_MAX_MSG = 4096;

int32_t read_full(int fd, char *buffer, size_t len) {
    while (len > 0) {
        const ssize_t rv = read(fd, buffer, len);
        if (rv <= 0) {
            perror("read");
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
            perror("write");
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
        perror(errno == 0 ? "EOF" : "read() error");
        return -1;
    }

    memcpy(&message_len, read_buffer, 4);
    err = read_full(fd, &read_buffer[4], message_len);
    if (err) {
        perror("read");
        return -1;
    }

    printf("from server : %s\n", &read_buffer[4]);
    return 0;
}

int main(void) {
    const int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("socket");
        return EXIT_FAILURE;
    }

    struct sockaddr_in server;
    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_port = htons(4000);
    server.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    const int rv = connect(fd, (struct sockaddr*) &server, sizeof(server));
    if (rv < 0) {
        perror("connect");
        return EXIT_FAILURE;
    }

    uint32_t err = query(fd, "Hello, from UNIX server! 1...");
    if (err) {
        goto L_DONE;
    }

    err = query(fd, "Hello, from UNIX server! 2...");
    if (err) {
        goto L_DONE;
    }

    L_DONE:
        close(fd);

    return EXIT_SUCCESS;
}
