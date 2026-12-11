# Amer Karim - column buckling
CC       ?= gcc
CFLAGS   ?= -std=c11 -O2 -Wall -Wextra -Werror -pedantic
BUILD    := build
SRC      := src/buckling.c
HDR      := include/buckling.h
LDLIBS   := -lm

all: $(BUILD)/buckling

$(BUILD)/buckling: $(SRC) src/main.c $(HDR)
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -Iinclude $(SRC) src/main.c -o $@ $(LDLIBS)

$(BUILD)/test_buckling: tests/test_buckling.c $(SRC) $(HDR)
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -Iinclude $(SRC) tests/test_buckling.c -o $@ $(LDLIBS)

test: $(BUILD)/test_buckling
	./$(BUILD)/test_buckling

demo: $(BUILD)/buckling
	python3 tools/gen_demo.py

clean:
	rm -rf $(BUILD)

.PHONY: all test demo clean
