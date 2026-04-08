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
```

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