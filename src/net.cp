/* Linux/POSIX socket helpers. Descriptors are owned by the caller. */
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <unistd.h>
#include <errno.h>

static inline bool interrupted(void) { return errno == EINTR; }
static inline bool timed_out(void) { return errno == EAGAIN || errno == EWOULDBLOCK; }

/* Bind loopback, listen and return the selected port. Returns -1 on error. */
static int listen_loopback(int port, int backlog, int *selected_port) {
    int fd, yes = 1;
    struct sockaddr_in address = { 0 };
    socklen_t length = sizeof(address);
    if (port < 0 || port > 65535 || backlog < 0) { errno = EINVAL; return -1; }
    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return -1;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = htons((unsigned short)port);
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) ||
        bind(fd, (struct sockaddr *)&address, sizeof(address)) ||
        listen(fd, backlog) || getsockname(fd, (struct sockaddr *)&address, &length)) {
        int error = errno;
        close(fd);
        errno = error;
        return -1;
    }
    if (selected_port) *selected_port = ntohs(address.sin_port);
    return fd;
}

static inline int accept_client(int fd) { return accept(fd, NULL, NULL); }
static inline int close_socket(int fd) { return close(fd); }
static inline int shutdown_write(int fd) { return shutdown(fd, SHUT_WR); }
static inline isize send_bytes(int fd, const char *data, usize length) {
    return send(fd, data, length, MSG_NOSIGNAL);
}
static inline isize receive(int fd, char *data, usize length) {
    return recv(fd, data, length, 0);
}
static inline isize receive_nowait(int fd, char *data, usize length) {
    return recv(fd, data, length, MSG_DONTWAIT);
}
static int set_timeout(int fd, int seconds) {
    struct timeval timeout = { 0, 0 };
    if (seconds < 0) { errno = EINVAL; return -1; }
    timeout.tv_sec = seconds;
    return setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) ||
           setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
}
