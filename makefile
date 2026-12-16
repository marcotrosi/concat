.SILENT:
.PHONY: all clean dirs test

DIRS=bin

all: clean dirs
	gcc -Wall -std=c11 -o bin/concat src/concat.c

clean:
	rm -rf ${DIRS}

dirs:
	mkdir -p ${DIRS}

test: all
	sh tst/run.sh bin/concat
