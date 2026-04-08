#include <linux/bpf.h>
#include <linux/types.h>
#include <bpf/bpf_helpers.h>
#include <bpf/bpf_tracing.h>
#include <tcpmon.h>

char LICENSE[] SEC("license") = "GPL";

struct tcp_sock {
    __u64 bytes_sent;
    __u32 rcv_wnd;
} __attribute__((preserve_access_index));

struct sock;
struct msghdr;

struct {
    __uint(type, BPF_MAP_TYPE_RINGBUF);
    __uint(max_entries, sizeof(struct sock_stats) * 1024);
} rb SEC(".maps");

SEC("fexit/tcp_sendmsg_locked")
int BPF_PROG(tcp_sendmsg_locked, struct sock *sock, struct msghdr *msg, __u64 size, int ret)
{
    struct tcp_sock *tp = bpf_skc_to_tcp_sock(sock);
    if (!tp) return 0;

    struct sock_stats *stats = bpf_ringbuf_reserve(&rb, sizeof(*stats), 0);
    if (!stats) return 0;

    stats->cookie       = bpf_get_socket_cookie(sock);
    stats->timestamp_ns = bpf_ktime_get_ns();
    // note that this is not necessarily the same thing as the pid that created the socket
    stats->pid          = bpf_get_current_pid_tgid() >> 32; 
    stats->bytes_sent   = tp->bytes_sent;
    stats->rcv_wnd      = tp->rcv_wnd;

    bpf_ringbuf_submit(stats, 0);
    return 0;
}