CC := clang
CFLAGS := -O2 -g -Wall -std=gnu2x -target bpf -D__x86_64__=1
HOSTCC := clang
HOSTCFLAGS := -O2 -g -Wall -std=gnu2x

ifeq ($(RELEASE),1)
	HOSTCFLAGS += -DNDEBUG
endif

BPF_PROG := tcpmon.bpf.o
SKEL := include/tcpmon.bpf.skel.h
PROG := tcpmon
LIBS := -lbpf -lelf -lz
OUT := out
INCLUDES := -Iinclude
CORE_OBJ := $(OUT)/core.o
TESTS := $(OUT)/test_hash $(OUT)/test_vec
BENCH := $(OUT)/bench_hash
EXAMPLES := $(OUT)/barchart $(OUT)/basicplot $(OUT)/notcurses $(OUT)/ncvisual_barchart $(OUT)/ncvisual_progressive

NOTCURSES_CFLAGS := $(shell pkg-config --cflags notcurses)
NOTCURSES_LIBS := $(shell pkg-config --libs notcurses)

.PHONY: all
all: $(OUT) $(OUT)/$(BPF_PROG) $(SKEL) $(OUT)/$(PROG) $(TESTS) $(BENCH) $(EXAMPLES)

$(OUT):
	mkdir -p $(OUT)

$(OUT)/$(BPF_PROG): tcpmon.bpf.c | $(OUT)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(OUT)/core.o: hash.c vec.c | $(OUT)
	$(HOSTCC) $(HOSTCFLAGS) -flto $(INCLUDES) -r $^ -o $@

$(SKEL): $(OUT)/$(BPF_PROG)
	bpftool gen skeleton $< > $@

$(OUT)/$(PROG): main.c $(CORE_OBJ) $(SKEL) | $(OUT)
	$(HOSTCC) $(HOSTCFLAGS) $(INCLUDES) -o $@ main.c $(CORE_OBJ) $(LIBS)

.PHONY: objdump-btf
objdump-btf: $(OUT)/$(BPF_PROG)	
	llvm-objdump -S -d --section=.BTF $(OUT)/$(BPF_PROG)

.PHONY: dump-btf
dump-btf: $(OUT)/$(BPF_PROG)
	bpftool btf dump file $(OUT)/$(BPF_PROG) format raw
	
.PHONY: run
run: $(OUT)/$(BPF_PROG) $(OUT)/$(PROG)
	sudo ./$(OUT)/$(PROG)

$(OUT)/test_hash: tests/test_hash.c $(CORE_OBJ) vendor/Unity/src/unity.c | $(OUT)
	$(HOSTCC) $(HOSTCFLAGS) $(INCLUDES) -Ivendor/Unity/src -o $@ $^

$(OUT)/test_vec: tests/test_vec.c $(CORE_OBJ) vendor/Unity/src/unity.c | $(OUT)
	$(HOSTCC) $(HOSTCFLAGS) $(INCLUDES) -Ivendor/Unity/src -o $@ $^

$(OUT)/bench_hash: bench/bench_hash.c $(CORE_OBJ) vendor/Unity/src/unity.c | $(OUT)
	$(HOSTCC) $(HOSTCFLAGS) $(INCLUDES) -Ivendor/Unity/src -o $@ $^

$(OUT)/barchart: examples/barchart.c $(CORE_OBJ) | $(OUT)
	$(HOSTCC) $(HOSTCFLAGS) $(INCLUDES) $(NOTCURSES_CFLAGS) -o $@ $^ $(NOTCURSES_LIBS)

$(OUT)/basicplot: examples/basicplot.c $(CORE_OBJ) | $(OUT)
	$(HOSTCC) $(HOSTCFLAGS) $(INCLUDES) -o $@ $^ -lm

$(OUT)/notcurses: examples/notcurses.c $(CORE_OBJ) | $(OUT)
	$(HOSTCC) $(HOSTCFLAGS) $(INCLUDES) $(NOTCURSES_CFLAGS) -o $@ $^ $(NOTCURSES_LIBS)

$(OUT)/ncvisual_barchart: examples/ncvisual_barchart.c $(CORE_OBJ) | $(OUT)
	$(HOSTCC) $(HOSTCFLAGS) $(INCLUDES) $(NOTCURSES_CFLAGS) -o $@ $^ $(NOTCURSES_LIBS)

$(OUT)/ncvisual_progressive: examples/ncvisual_progressive.c $(CORE_OBJ) | $(OUT)
	$(HOSTCC) $(HOSTCFLAGS) $(INCLUDES) $(NOTCURSES_CFLAGS) -o $@ $^ $(NOTCURSES_LIBS)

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
