CC := clang
CFLAGS := -O2 -g -Wall -target bpf
HOSTCC := clang
HOSTCFLAGS := -O2 -g -Wall
BPF_PROG := tcpmon.bpf.o
SKEL := tcpmon.bpf.skel.h
PROG := tcpmon
LIBS := -lbpf -lelf -lz
OUT := out

.PHONY: all
all: $(OUT) $(OUT)/$(BPF_PROG) $(OUT)/$(SKEL) $(OUT)/$(PROG)

$(OUT):
	mkdir -p $(OUT)

$(OUT)/$(BPF_PROG): tcpmon.bpf.c | $(OUT)
	$(CC) $(CFLAGS) -c $< -o $@

$(OUT)/$(SKEL): $(OUT)/$(BPF_PROG) | $(OUT)
	bpftool gen skeleton $< > $@

$(OUT)/$(PROG): main.c $(OUT)/$(SKEL) | $(OUT)
	$(HOSTCC) $(HOSTCFLAGS) -I$(OUT) -o $@ main.c $(LIBS)

.PHONY: objdump-btf
objdump-btf: $(OUT)/$(BPF_PROG)	
	llvm-objdump -S -d --section=.BTF $(OUT)/$(BPF_PROG)

.PHONY: dump-btf
dump-btf: $(OUT)/$(BPF_PROG)
	bpftool btf dump file $(OUT)/$(BPF_PROG) format raw
	
.PHONY: run
run: $(OUT)/$(BPF_PROG) $(OUT)/$(PROG)
	sudo ./$(OUT)/$(PROG)

.PHONY: clean
clean:
	rm -rf $(OUT) 
