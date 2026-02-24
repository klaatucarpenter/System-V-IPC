CC=gcc
CFLAGS=-O2 -Wall -Wextra -std=c11
LDFLAGS=

all: producent konsument

producent: producer.o ipc.o
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

konsument: consumer.o ipc.o
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

producer.o: producer.c ipc.h common.h
consumer.o: consumer.c ipc.h common.h
ipc.o: ipc.c ipc.h common.h

clean:
	rm -f *.o producent konsument cleanup_ipc

# --- TESTS ---
TESTS=tests/test_basic.sh 

cleanup_ipc: cleanup_ipc.c ipc.h common.h
	$(CC) $(CFLAGS) -o $@ cleanup_ipc.c

.PHONY: tests test
tests: producent konsument cleanup_ipc
	@chmod +x $(TESTS)
	@for t in $(TESTS); do \
		echo "[TEST] $$t"; \
		$$t; \
	done

test: tests