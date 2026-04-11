// SPDX-License-Identifier: (LGPL-2.1 OR BSD-2-Clause)
/* Copyright (c) 2021 Sartura
 * Based on minimal.c by Facebook */

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <bpf/libbpf.h>
#include <tcpmon.h>
#include <tcpmon.bpf.skel.h>
#include <time.h>
#include <arpa/inet.h>
#include <netinet/in.h>

static int libbpf_print_fn(enum libbpf_print_level level, const char *format, va_list args)
{
	return vfprintf(stderr, format, args);
}

static volatile sig_atomic_t stop;

static void sig_int(int signo)
{
	stop = 1;
}

static int handle_event(void *ctx, void *data, size_t data_sz)
{
	const struct socket_event *e = data;

	switch (e->type) {
	case MESSAGE_SENT:
		printf("%-10s %-20llu %-20llu %-10u bytes_sent=%-10llu rcv_wnd=%-10u delivered=%-10u\n",
		       "MSG_SENT", e->timestamp_ns, e->cookie, e->pid,
		       e->message_sent.bytes_sent, e->message_sent.rcv_wnd, e->message_sent.delivered);
		break;
	case SOCKET_CREATED:
		printf("%-10s %-20llu %-20llu %-10u fd=%-10d family=%-5u type=%-5u protocol=%-5u\n",
		       "CREATED", e->timestamp_ns, e->cookie, e->pid,
		       e->created.fd, e->created.family, e->created.type, e->created.protocol);
		break;
	case SOCKET_CLOSED:
		printf("%-10s %-20llu %-20llu %-10u\n", "CLOSED", e->timestamp_ns, e->cookie, e->pid);
		break;
	case SOCKET_BOUND: {
		char addr_str[INET6_ADDRSTRLEN] = "unknown";
		uint16_t port = 0;
		if (e->bound.ss_family == AF_INET) {
			struct sockaddr_in *sin = (struct sockaddr_in *)&e->bound;
			inet_ntop(AF_INET, &sin->sin_addr, addr_str, sizeof(addr_str));
			port = ntohs(sin->sin_port);
		} else if (e->bound.ss_family == AF_INET6) {
			struct sockaddr_in6 *sin6 = (struct sockaddr_in6 *)&e->bound;
			inet_ntop(AF_INET6, &sin6->sin6_addr, addr_str, sizeof(addr_str));
			port = ntohs(sin6->sin6_port);
		}
		printf("%-10s %-20llu %-20llu %-10u family=%u addr=%s port=%u\n",
		       "BOUND", e->timestamp_ns, e->cookie, e->pid, e->bound.ss_family, addr_str, port);
		break;
	}
	case SOCKET_LISTENING:
		printf("%-10s %-20llu %-20llu %-10u\n", "LISTENING", e->timestamp_ns, e->cookie, e->pid);
		break;
	case SOCKET_CONNECTED:
		printf("%-10s %-20llu %-20llu %-10u\n", "CONNECTED", e->timestamp_ns, e->cookie, e->pid);
		break;
	case SOCKET_CONNECTING: {
		char addr_str[INET6_ADDRSTRLEN] = "unknown";
		uint16_t port = 0;
		if (e->bound.ss_family == AF_INET) {
			struct sockaddr_in *sin = (struct sockaddr_in *)&e->bound;
			inet_ntop(AF_INET, &sin->sin_addr, addr_str, sizeof(addr_str));
			port = ntohs(sin->sin_port);
		} else if (e->bound.ss_family == AF_INET6) {
			struct sockaddr_in6 *sin6 = (struct sockaddr_in6 *)&e->bound;
			inet_ntop(AF_INET6, &sin6->sin6_addr, addr_str, sizeof(addr_str));
			port = ntohs(sin6->sin6_port);
		}
		printf("%-10s %-20llu %-20llu %-10u family=%u addr=%s port=%u\n",
		       "CONNECTING", e->timestamp_ns, e->cookie, e->pid, e->bound.ss_family, addr_str, port);
		break;
	}
	default:
		printf("%-10s %-20llu %-20llu %-10u UNKNOWN EVENT\n", "UNKNOWN", e->timestamp_ns, e->cookie, e->pid);
		break;
	}

	return 0;
}

int main(void)
{
	struct tcpmon_bpf *skel;
	struct ring_buffer *rb = NULL;
	int err;

	/* Set up libbpf errors and debug info callback */
	libbpf_set_print(libbpf_print_fn);

	/* Open, load, and verify BPF application */
	skel = tcpmon_bpf__open_and_load();
	if (!skel) {
		fprintf(stderr, "Failed to open and load BPF skeleton\n");
		return 1;
	}

	/* Attach all programs declared in the BPF object */
	err = tcpmon_bpf__attach(skel);
	if (err) {
		fprintf(stderr, "Failed to attach BPF skeleton: %s\n", strerror(-err));
		goto cleanup;
	}

	if (signal(SIGINT, sig_int) == SIG_ERR) {
		fprintf(stderr, "Can't set signal handler: %s\n", strerror(errno));
		err = errno;
		goto cleanup;
	}

	/* Create ring buffer manager, wired to the BPF map */
	rb = ring_buffer__new(bpf_map__fd(skel->maps.rb), handle_event, NULL, NULL);
	if (!rb) {
		err = -errno;
		fprintf(stderr, "Failed to create ring buffer\n");
		goto cleanup;
	}

	printf("%-10s %-20s %-20s %-10s %s\n",
	       "EVENT", "TIMESTAMP (ns)", "COOKIE", "PID", "DETAILS");

	while (!stop) {
		err = ring_buffer__poll(rb, 100 /* timeout_ms */);
		if (err == -EINTR) {
			err = 0;
			break;
		}
		if (err < 0) {
			fprintf(stderr, "Error polling ring buffer: %d\n", err);
			break;
		}
	}

cleanup:
	ring_buffer__free(rb);
	tcpmon_bpf__destroy(skel);

	return -err;
}
