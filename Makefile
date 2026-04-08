CC := clang
CFLAGS := -O2 -g -Wall -std=gnu2x -target bpf
HOSTCC := clang
HOSTCFLAGS := -O2 -g -Wall -std=gnu2x
BPF_PROG := tcpmon.bpf.o
SKEL := include/tcpmon.bpf.skel.h
PROG := tcpmon
LIBS := -lbpf -lelf -lz
OUT := out
INCLUDES := -Iinclude
TESTS := $(OUT)/test_hash $(OUT)/test_vec
BENCH := $(OUT)/bench_hash

.PHONY: all
all: $(OUT) $(OUT)/$(BPF_PROG) $(SKEL) $(OUT)/$(PROG) $(TESTS) $(BENCH)

$(OUT):
	mkdir -p $(OUT)

$(OUT)/$(BPF_PROG): tcpmon.bpf.c | $(OUT)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(SKEL): $(OUT)/$(BPF_PROG)
	bpftool gen skeleton $< > $@

$(OUT)/$(PROG): main.c hash.c vec.c $(SKEL) | $(OUT)
	$(HOSTCC) $(HOSTCFLAGS) $(INCLUDES) -o $@ main.c hash.c vec.c $(LIBS)

.PHONY: objdump-btf
objdump-btf: $(OUT)/$(BPF_PROG)	
	llvm-objdump -S -d --section=.BTF $(OUT)/$(BPF_PROG)

.PHONY: dump-btf
dump-btf: $(OUT)/$(BPF_PROG)
	bpftool btf dump file $(OUT)/$(BPF_PROG) format raw
	
.PHONY: run
run: $(OUT)/$(BPF_PROG) $(OUT)/$(PROG)
	sudo ./$(OUT)/$(PROG)

$(OUT)/test_hash: tests/test_hash.c hash.c vec.c vendor/Unity/src/unity.c | $(OUT)
	$(HOSTCC) $(HOSTCFLAGS) $(INCLUDES) -Ivendor/Unity/src -o $@ $^

$(OUT)/test_vec: tests/test_vec.c vec.c vendor/Unity/src/unity.c | $(OUT)
	$(HOSTCC) $(HOSTCFLAGS) $(INCLUDES) -Ivendor/Unity/src -o $@ $^

$(OUT)/bench_hash: bench/bench_hash.c hash.c vec.c vendor/Unity/src/unity.c | $(OUT)
	$(HOSTCC) $(HOSTCFLAGS) $(INCLUDES) -Ivendor/Unity/src -o $@ $^

.PHONY: test
test: $(TESTS)
	./$(OUT)/test_hash
	./$(OUT)/test_vec

.PHONY: bench
bench: $(BENCH)
	./$(OUT)/bench_hash

.PHONY: clean
clean:
	rm -rf $(OUT) 
