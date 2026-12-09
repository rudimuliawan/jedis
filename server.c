#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/errno.h>

#define K_MAX_MSG 1024

static void err_message(const char *msg) {
    fprintf(stderr, "%s\n", msg);
}

static int32_t read_full(const int fd, char *buff, size_t len) {
    while (len > 0) {
        const ssize_t rv = read(fd, buff, len);
        if (rv <= 0) {
            return -1;
        }

        assert((size_t)rv <= len);
        len -= (size_t) rv;
        buff += rv;
    }

    return 0;
}

static int32_t write_full(int fd, const char *buff, size_t len) {
    while (len > 0) {
        const ssize_t rv = write(fd, buff, len);
        if (rv <= 0) {
            return -1;
        }

        assert((size_t)rv <= len);
        len -= (size_t) rv;
        buff += rv;
    }

    return 0;
}

int32_t one_request(const int conn_fd) {
    char read_buffer[4 + K_MAX_MSG];
    errno = 0;
    int32_t err = read_full(conn_fd, read_buffer, 4);
    if (err) {
        err_message(errno == 0 ? "EOF" : "read() error");
        return err;
    }

    uint32_t len = 0;
    memcpy(&len, read_buffer, 4);
    if (len > K_MAX_MSG) {
        perror("message too long");
        return -1;
    }

    err = read_full(conn_fd, &read_buffer[4], len);
    if (err) {
        err_message(errno == 0 ? "EOF" : "read() error");
        return err;
    }

    printf("Client says : %s\n", &read_buffer[4]);

    const char reply[] = "Hello World!";
    char write_buffer[4 + sizeof(reply)];
    len = strlen(reply);
    memcpy(write_buffer, &len, 4);
    memcpy(&write_buffer[4], reply, len);

    return write_full(conn_fd, write_buffer, 4+len);
}

int main(void) {
    const int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == -1) {
        err_message("socket");
        return EXIT_FAILURE;
    }

    const int val = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &val, sizeof(val));

    struct sockaddr_in server;
    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_port = htons(4000);
    server.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(fd, (struct sockaddr*) &server, sizeof(server)) == -1) {
        err_message("bind");
        return EXIT_FAILURE;
    }

    if (listen(fd, SOMAXCONN) == -1) {
        err_message("listen");
        return EXIT_FAILURE;
    }

    while (1) {
        struct sockaddr_in client_addr;

        socklen_t addr_len = sizeof(client_addr);
        const int conn_fd = accept(fd, (struct sockaddr*) &client_addr, &addr_len);
        if (conn_fd < 0) {
            continue;
        }

        while (1) {
            const int32_t err = one_request(conn_fd);
            if (err) {
                break;
            }
        }

        close(conn_fd);
    }

    close(fd);
    return EXIT_SUCCESS;
}
