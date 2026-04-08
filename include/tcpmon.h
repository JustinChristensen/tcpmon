#ifndef TCPMON_H_
#define TCPMON_H_ 1

#include <linux/types.h>

struct sock_stats {
    __u64 cookie;
    __u64 timestamp_ns;
    __u64 bytes_sent;
    __u64 rcv_wnd;
    __u32 pid;
};

#endif // TCPMON_H_