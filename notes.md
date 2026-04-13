#  tcp_sendmsg

```
int tcp_sendmsg(struct sock *sk, struct msghdr *msg, size_t size)
{
	int ret;

	lock_sock(sk);
	ret = tcp_sendmsg_locked(sk, msg, size);
	release_sock(sk);

	return ret;
}
EXPORT_SYMBOL(tcp_sendmsg);
```

# List kfuncs in the kernel
```
# List kfuncs in the main vmlinux image
bpftool btf dump file /sys/kernel/btf/vmlinux | grep kfunc

# List kfuncs in a specific kernel module (e.g., nf_conntrack)
bpftool btf dump file /sys/kernel/btf/nf_conntrack | grep kfunc

# List functions we can attach fentry/fexit to
sudo cat /sys/kernel/tracing/available_filter_functions | less
```

# Socket statistics for slow TSV uploads

ESTAB            0                  3648576                             [::1]:46534                                      [::1]:postgres       users:(("tallow_cli",pid=54345,fd=10))

     cubic wscale:10,10 rto:226 backoff:8 rtt:25.611/15.829 ato:40 mss:65464 pmtu:65536 rcvmss:536 advmss:65464 cwnd:16 ssthresh:12 bytes_sent:90328433 bytes_retrans:2670942 bytes_acked:87657492 bytes_received:2904 segs_out:4020 segs_in:1732 data_segs_out:3826 data_segs_in:78 send 327Mbps lastsnd:68349 lastrcv:1259534 lastack:9836 pacing_rate 393Mbps delivery_rate 4.51Gbps delivered:3815 busy:1261923ms rwnd_limited:1205093ms(95.5%) retrans:0/57 dsack_dups:45 reordering:11 rcv_space:65476 rcv_ssthresh:65476 notsent:3648576 minrtt:0.092 rcv_wnd:65536 rehash:1


# Inspecting Compile Once - Run Everywhere (CO-RE) relocation entries

```
bpftool btf dump file your_bpf_object.o format raw
```

# libbpf items
/usr/lib/libbpf.so
/usr/lib/pkgconfig/libbpf.pc
/usr/lib64/libbpf.so
/usr/lib64/pkgconfig/libbpf.pc
/usr/include/bpf/bpf.h
/usr/include/bpf/bpf_core_read.h
/usr/include/bpf/bpf_endian.h
/usr/include/bpf/bpf_helper_defs.h
/usr/include/bpf/bpf_helpers.h
/usr/include/bpf/bpf_tracing.h
/usr/include/bpf/btf.h
/usr/include/bpf/libbpf.h
/usr/include/bpf/libbpf_common.h
/usr/include/bpf/libbpf_legacy.h
/usr/include/bpf/libbpf_version.h
/usr/include/bpf/skel_internal.h
/usr/include/bpf/usdt.bpf.h

# BPF_MAP_TYPE_RINGBUF

This does not guarantee lossless data delivery, and so we need to ensure that the consumer keeps up with the producer.

# The pros and cons of filtering

If a single scalar struct of filters, e.g.

```
struct stat_filter {
	int pid;
	// int fd;
}
```

Is used as a scalar mapped value in the EBPF program:

Pros: We can reduce the volume of events in the ring buffer substantially and potentially help the consumer keep up
Cons: Those events are lost. If for some reason we want to allow for dynamic filtering on the client we'd need to have every event's data available and apply the filtering in userland

# Should a map be the source of truth?

Pros: The data in the map becomes a contract to build userland applications on top of 
Cons: Map size limitations? Efficiency? Dynamic resizing? 

Is a fixed amount of data enough?

# Dynamically change event sampling rate 

# Argument annotations

https://docs.ebpf.io/linux/concepts/functions/#argument-annotations

# Default macros by target

clang -target bpf -dM -E - < /dev/null

# BPF helpers man page

man bpf-helpers 

# Terminal rendering

Frameworks:
* Custom TUI
* Notcurses

Goals:
24-bit truecolor support
High definition
Minimal dependencies/performant