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
#include <hash.h>
#include <vec.h>
#include <unistd.h>
#include <time.h>

static int libbpf_print_fn(enum libbpf_print_level level, const char *format, va_list args)
{
	return vfprintf(stderr, format, args);
}

static volatile sig_atomic_t stop;

static void sig_int(int signo)
{
	stop = 1;
}

static struct hash_table socket_stats_table;

static void vec_free_no_args(struct hash_key key, void *value, void *arg) {
	vec_free((struct vec *)value, NULL, NULL);
}

static int handle_event(void *ctx, void *data, size_t data_sz)
{
	const struct socket_event *e = data;
	struct vec *v = hash_get(&socket_stats_table, e->cookie);

	if (!v) {
		struct vec new_vec;
		vec_init(sizeof(struct socket_event), &new_vec);
		hash_put(&socket_stats_table, e->cookie, &new_vec);
		v = hash_get(&socket_stats_table, e->cookie);
	}

	vec_push(e, v);

	return 0;
}

static void print_socket_event(void *elem, void *arg)
{
	struct socket_event *e = elem;
	switch (e->type) {
	case MESSAGE_SENT:
		printf("  %-10s %-20llu %-20llu %-10u bytes_sent=%-10llu rcv_wnd=%-10u delivered=%-10u\n",
		       "MSG_SENT", e->timestamp_ns, e->cookie, e->pid,
		       e->message_sent.bytes_sent, e->message_sent.rcv_wnd, e->message_sent.delivered);
		break;
	case SOCKET_CREATED:
		printf("  %-10s %-20llu %-20llu %-10u fd=%d family=%u type=%u protocol=%u\n",
		       "CREATED", e->timestamp_ns, e->cookie, e->pid,
		       e->created.fd, e->created.family, e->created.type, e->created.protocol);
		break;
	case SOCKET_CLOSED:
		printf("  %-10s %-20llu %-20llu %-10u\n", "CLOSED", e->timestamp_ns, e->cookie, e->pid);
		break;
	case SOCKET_BOUND:
		printf("  %-10s %-20llu %-20llu %-10u\n", "BOUND", e->timestamp_ns, e->cookie, e->pid);
		break;
	case SOCKET_LISTENING:
		printf("  %-10s %-20llu %-20llu %-10u\n", "LISTENING", e->timestamp_ns, e->cookie, e->pid);
		break;
	case SOCKET_CONNECTED:
		printf("  %-10s %-20llu %-20llu %-10u\n", "CONNECTED", e->timestamp_ns, e->cookie, e->pid);
		break;
	default:
		printf("  %-10s %-20llu %-20llu %-10u UNKNOWN EVENT\n", "UNKNOWN", e->timestamp_ns, e->cookie, e->pid);
		break;
	}
}

static void print_socket_time_series(struct hash_key key, void *value, void *arg)
{
	struct vec *v = value;
	printf("\nSocket Cookie: %ld\n", key.val.l);
	printf("  %-10s %-20s %-20s %-10s %s\n",
	       "EVENT", "TIMESTAMP (ns)", "COOKIE", "PID", "DETAILS");
	vec_each(print_socket_event, NULL, v);
}

int main(void)
{
	struct tcpmon_bpf *skel;
	struct ring_buffer *rb = NULL;
	int err;

	hash_init(sizeof(struct vec), &socket_stats_table);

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

	printf("Running! Press Ctrl+C to stop.\n");

	time_t last_print = time(NULL);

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

		time_t now = time(NULL);
		if (now - last_print >= 1) {
			// Clear terminal screen and move cursor to top-left
			// printf("\033[H\033[J");
			// hash_each(print_socket_time_series, NULL, &socket_stats_table);
			// fflush(stdout);
			last_print = now;
		}
	}

	printf("\033[H\033[J");
	hash_each(print_socket_time_series, NULL, &socket_stats_table);

cleanup:
	ring_buffer__free(rb);
	tcpmon_bpf__destroy(skel);

	hash_free(&socket_stats_table, (hash_iter_fn)vec_free_no_args, NULL);

	return -err;
}
