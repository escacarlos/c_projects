SOURCES := src/main.c src/display.c src/vec2.c

.PHONY: build run clean test

build:
	gcc -Wall -std=c99 $(SOURCES) -lSDL2 -lm -o parallelraster

run-c:
	./parallelraster

clean:
	del parallelraster.exe
	
