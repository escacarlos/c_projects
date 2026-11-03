SOURCES := src/main.c src/display.c src/vec2.c

.PHONY: build run clean

build:
	gcc -Wall -std=c99 $(SOURCES) -lSDL2 -lm -o parallelraster.out

run:
	./parallelraster.out

clean:
	rm parallelraster.out
