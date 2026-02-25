%.o: %.c
	gcc -c -Wall -Wunused $^ -o $@

libalphabetti.a: src/tokenize.o
	ar rcs $@ $^

test: src/tokenize.o src/example.o
	gcc $^ -o $@

clean:
	rm src/*.o test libalphabetti.a
