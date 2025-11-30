all: pzip

pzip: pzip.c
	gcc -o pzip pzip.c -Wall -Werror -pthread -O3

clean:
	rm -f pzip test_file.txt output.z
