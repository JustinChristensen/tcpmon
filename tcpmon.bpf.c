#include <linux/bpf.h>
#include <linux/types.h>
#include <bpf/bpf_helpers.h>
#include <bpf/bpf_tracing.h>
#include <bpf/bpf_core_read.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <tcpmon.h>

char LICENSE[] SEC("license") = "GPL";

struct tcp_sock {
    __u64 bytes_sent;
    __u64 delivered;
    __u32 rcv_wnd;
} __attribute__((preserve_access_index));

struct sock {
} __attribute__((preserve_access_index));

struct socket {
    short type;
	struct sock *sk;
} __attribute__((preserve_access_index));

struct msghdr;
struct net;
struct sk_buff;

// TODO: handle non-blocking sockets

// TODO: handle cases where the consumer can't keep up processing events from the kernel by 
//       checking the return value of bpf_ringbuf_reserve and dropping events, then reporting 
//       the sequence number of the dropped event to the consumer so it can log it or alert the 
//       user in some way.

// TODO: handle process closing without explicitly closing its sockets (e.g. via fork without exec, 
//       or just exiting without closing fds).

struct {
    __uint(type, BPF_MAP_TYPE_RINGBUF);
    __uint(max_entries, sizeof(struct socket_event) * 1024);
} rb SEC(".maps");

static __always_inline void fill_event_base(struct socket_event *event, enum socket_event_type type, struct sock *sk)
{
    event->type         = type;
    event->timestamp_ns = bpf_ktime_get_ns();
    // Note that the PID that this reports can differ the PID that created the socket, since sockets can be created in one process and 
    // then shared with another (e.g. via fork or passing an fd over a Unix domain socket). To correlate events related to the same socket 
    // across different processes, use the cookie field.
    event->pid          = bpf_get_current_pid_tgid() >> 32; 
    event->cookie       = bpf_get_socket_cookie(sk);
}

// TODO: inet6_create
SEC("fexit/inet_create")
int BPF_PROG(inet_create, struct net *net, struct socket *sock, int protocol, int kern, int ret)
{
    if (ret != 0) return 0;
    if (sock->type != SOCK_STREAM) return 0; // Only monitor TCP sockets for now

    struct socket_event *event = bpf_ringbuf_reserve(&rb, sizeof(*event), 0);
    if (!event) return 0; // TODO: log dropped event

    fill_event_base(event, SOCKET_CREATED, sock->sk);
    event->created.family   = AF_INET;
    event->created.type     = sock->type;
    event->created.protocol = protocol;

    bpf_ringbuf_submit(event, 0);
    return 0;
}

SEC("fexit/inet6_create")
int BPF_PROG(inet6_create, struct net *net, struct socket *sock, int protocol, int kern, int ret)
{
    if (ret != 0) return 0;
    if (sock->type != SOCK_STREAM) return 0; // Only monitor TCP sockets for now

    struct socket_event *event = bpf_ringbuf_reserve(&rb, sizeof(*event), 0);
    if (!event) return 0; // TODO: log dropped event

    fill_event_base(event, SOCKET_CREATED, sock->sk);
    event->created.family   = AF_INET6;
    event->created.type     = sock->type;
    event->created.protocol = protocol;

    bpf_ringbuf_submit(event, 0);
    return 0;
}

SEC("fentry/inet_release")
int BPF_PROG(inet_release, struct socket *sock)
{
    if (sock->type != SOCK_STREAM) return 0; // Only monitor TCP sockets for now

    struct socket_event *event = bpf_ringbuf_reserve(&rb, sizeof(*event), 0);
    if (!event) return 0; // TODO: log dropped event

    fill_event_base(event, SOCKET_CLOSED, sock->sk);

    bpf_ringbuf_submit(event, 0);
    return 0;
}

SEC("fentry/inet6_release")
int BPF_PROG(inet6_release, struct socket *sock)
{
    if (sock->type != SOCK_STREAM) return 0; // Only monitor TCP sockets for now

    struct socket_event *event = bpf_ringbuf_reserve(&rb, sizeof(*event), 0);
    if (!event) return 0; // TODO: log dropped event

    fill_event_base(event, SOCKET_CLOSED, sock->sk);

    bpf_ringbuf_submit(event, 0);
    return 0;
}

SEC("fexit/inet_bind")
int BPF_PROG(inet_bind, struct socket *sock, struct sockaddr *uaddr, int addr_len, int ret)
{
    if (ret != 0) return 0;
    if (uaddr == NULL) return 0; // TODO: handle this case
    if (sock->type != SOCK_STREAM) return 0; // Only monitor TCP sockets for now

    struct socket_event *event = bpf_ringbuf_reserve(&rb, sizeof(*event), 0);
    if (!event) return 0; // TODO: log dropped event

    fill_event_base(event, SOCKET_BOUND, sock->sk);

    if (bpf_probe_read_kernel(&event->bound, sizeof(struct sockaddr_in), uaddr) < 0) {
        bpf_ringbuf_discard(event, 0);
        return 0;
    }

    bpf_ringbuf_submit(event, 0);
    return 0;
}

SEC("fexit/inet6_bind")
int BPF_PROG(inet6_bind, struct socket *sock, struct sockaddr *uaddr, int addr_len, int ret)
{
    if (ret != 0) return 0;
    if (uaddr == NULL) return 0; // TODO: handle this case
    if (sock->type != SOCK_STREAM) return 0; // Only monitor TCP sockets for now

    struct socket_event *event = bpf_ringbuf_reserve(&rb, sizeof(*event), 0);
    if (!event) return 0; // TODO: log dropped event

    fill_event_base(event, SOCKET_BOUND, sock->sk);

    if (bpf_probe_read_kernel(&event->bound, sizeof(struct sockaddr_in6), uaddr) < 0) {
        bpf_ringbuf_discard(event, 0);
        return 0;
    }

    bpf_ringbuf_submit(event, 0);
    return 0;
}

// TODO: handle -115
SEC("fentry/inet_stream_connect")
int BPF_PROG(inet_stream_connect, struct socket *sock, struct sockaddr *uaddr, int addr_len, int flags)
{
    if (uaddr == NULL) return 0; // TODO: handle this case
    if (sock->type != SOCK_STREAM) return 0; // Only monitor TCP sockets for now    

    struct socket_event *event = bpf_ringbuf_reserve(&rb, sizeof(*event), 0);
    if (!event) return 0;   

    fill_event_base(event, SOCKET_CONNECTING, sock->sk);

    if (bpf_probe_read_kernel(&event->bound, sizeof(struct sockaddr_storage), uaddr) < 0) {
        bpf_ringbuf_discard(event, 0);
        return 0;
    }

    bpf_ringbuf_submit(event, 0);
    return 0;
}

SEC("fentry/tcp_finish_connect")
int BPF_PROG(tcp_finish_connect, struct sock *sk, struct sk_buff *skb)
{
    struct socket_event *event = bpf_ringbuf_reserve(&rb, sizeof(*event), 0);
    if (!event) return 0;

    fill_event_base(event, SOCKET_CONNECTED, sk);

    bpf_ringbuf_submit(event, 0);
    return 0;
}

SEC("fexit/inet_listen")
int BPF_PROG(inet_listen, struct socket *sock, int backlog, int ret)
{
    if (ret != 0) return 0;
    if (sock->type != SOCK_STREAM) return 0; // Only monitor TCP sockets for now

    struct socket_event *event = bpf_ringbuf_reserve(&rb, sizeof(*event), 0);
    if (!event) return 0;

    fill_event_base(event, SOCKET_LISTENING, sock->sk);

    bpf_ringbuf_submit(event, 0);
    return 0;
}

SEC("fexit/tcp_sendmsg_locked")
int BPF_PROG(tcp_sendmsg_locked, struct sock *sock, struct msghdr *msg, __u64 size, int ret)
{
    struct tcp_sock *tp = bpf_skc_to_tcp_sock(sock);
    if (!tp) return 0;

    struct socket_event *event = bpf_ringbuf_reserve(&rb, sizeof(*event), 0);
    if (!event) return 0;

    event->type         = MESSAGE_SENT;
    event->timestamp_ns = bpf_ktime_get_ns();
    event->pid          = bpf_get_current_pid_tgid() >> 32;
    event->cookie       = bpf_get_socket_cookie(sock);

    event->message_sent.bytes_sent = tp->bytes_sent;
    event->message_sent.rcv_wnd    = tp->rcv_wnd;
    event->message_sent.delivered  = tp->delivered;

    bpf_ringbuf_submit(event, 0);
    return 0;
}