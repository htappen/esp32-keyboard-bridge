CC ?= cc
CFLAGS ?= -std=c99 -Wall -Wextra -Werror -I../components/keyboard_core/include

test: test_keyboard
	./test_keyboard

test_keyboard: test_keyboard.c ../components/keyboard_core/keyboard_core.c
	$(CC) $(CFLAGS) -o $@ $^

clean:
	rm -f test_keyboard

