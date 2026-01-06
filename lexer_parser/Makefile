CC = gcc
CFLAGS = -Wall -g -I../symbol_table
LDFLAGS = -lfl

all: goianinha goianinha_verbose

goianinha: main.o lex.yy.o goianinha.tab.o ast.o semantico.o codegen.o ../symbol_table/symbol_table.o
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

goianinha_verbose: main_verbose.o lex.yy.o goianinha.tab.o ast.o semantico.o codegen.o ../symbol_table/symbol_table.o
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

goianinha.tab.c goianinha.tab.h: goianinha.y
	bison -d -o goianinha.tab.c $<

lex.yy.c: goianinha.l goianinha.tab.h
	flex -o $@ $<

main.o: main.c
	$(CC) $(CFLAGS) -c $< -o $@

main_verbose.o: main_verbose.c
	$(CC) $(CFLAGS) -c $< -o $@

lex.yy.o: lex.yy.c
	$(CC) $(CFLAGS) -c $< -o $@

goianinha.tab.o: goianinha.tab.c
	$(CC) $(CFLAGS) -c $< -o $@

ast.o: ast.c ast.h
	$(CC) $(CFLAGS) -c ast.c -o $@

semantico.o: semantico.c semantico.h
	$(CC) $(CFLAGS) -c semantico.c -o $@

codegen.o: codegen.c codegen.h
	$(CC) $(CFLAGS) -c codegen.c -o $@

../symbol_table/symbol_table.o:
	$(MAKE) -C ../symbol_table

clean:
	rm -f *.o goianinha goianinha_verbose lex.yy.c goianinha.tab.c goianinha.tab.h

.PHONY: all clean
