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

static int handle_event(void *ctx, void *data, size_t data_sz)
{
	const struct sock_stats *e = data;
	struct vec *v = hash_get(&socket_stats_table, e->cookie);

	if (!v) {
		struct vec new_vec;
		vec_init(sizeof(struct sock_stats), &new_vec);
		hash_put(&socket_stats_table, e->cookie, &new_vec);
		v = hash_get(&socket_stats_table, e->cookie);
	}

	vec_push(e, v);

	printf("cookie=%-20llu ts_ns=%-20llu bytes_sent=%-20llu rcv_wnd=%llu\n",
	       e->cookie, e->timestamp_ns, e->bytes_sent, e->rcv_wnd);
	return 0;
}

int main(void)
{
	struct tcpmon_bpf *skel;
	struct ring_buffer *rb = NULL;
	int err;

	hash_init(1024, sizeof(struct vec), &socket_stats_table);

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

	hash_free(&socket_stats_table, (void (*)(void *))vec_free);

	return -err;
}
