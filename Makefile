CC = gcc
CFLAGS = -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude
.PHONY: all clean teste
all: build/trabalho
build/trabalho: src/trabalho.c include/ibge_api.h lib/libibge.so
	mkdir -p build dados resultados
	$(CC) $(CFLAGS) src/trabalho.c -Llib -libge -Wl,-rpath,'$$ORIGIN/../lib' -lm -o $@
teste: all
	./build/trabalho teste
	./build/trabalho 8 --tabela
clean:
	rm -f build/trabalho
