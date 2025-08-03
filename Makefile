CFLAGS = -Iinclude -O2 -mavx2 -mavx512f -mavx512bw
all: vector tester
SRCV := $(addprefix src/, main.c vectorization.c prng.c helpers.c)
SRCT := $(addprefix src/, tester.c vectorization.c prng.c helpers.c CuTest.c)

vector: $(SRCV)
	$(CC) $(CFLAGS) $(SRCV) -o vector -lm

tester: $(SRCT)
	$(CC) $(CFLAGS) $(SRCT) -o tester -lm

debug: $(SRCV)
	$(CC) $(CFLAGS) -g $(SRCV) -o vector -lm

.PHONY: clean
clean:
	rm vector tester