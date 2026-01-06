CC = gcc
CFLAGS = -Wall -g

all: test_symtab

test_symtab: test_symtab.o symbol_table.o
	$(CC) $(CFLAGS) -o $@ $^

test_symtab.o: test_symtab.c symbol_table.h
	$(CC) $(CFLAGS) -c $<

symbol_table.o: symbol_table.c symbol_table.h
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f *.o test_symtab

test: test_symtab
	./test_symtab

.PHONY: all clean test
