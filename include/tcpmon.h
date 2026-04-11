#ifndef TCPMON_H_
#define TCPMON_H_ 1

#include <linux/types.h>
#include <sys/socket.h>

enum socket_event_type {
    SOCKET_CREATED = 1,
    SOCKET_CLOSED,
    SOCKET_BOUND,
    SOCKET_LISTENING,
    SOCKET_CONNECTING,
    SOCKET_CONNECTED,
    MESSAGE_SENT,
};

struct socket_event {
    enum socket_event_type type;
    __u64 timestamp_ns;
    __u32 pid;
    __u64 cookie;

    union {
        struct {
            __s32 fd;
            __u32 family;
            __u32 type;
            __u32 protocol;
        } created;
        struct {
            __u64 bytes_sent;
            __u32 rcv_wnd;
            __u32 delivered;
        } message_sent;
        struct sockaddr_storage bound;
    };
};

struct sock_stats {
    __u64 cookie;
    __u64 timestamp_ns;
    __u64 bytes_sent;
    __u64 rcv_wnd;
    __u32 pid;
};

#endif // TCPMON_H_