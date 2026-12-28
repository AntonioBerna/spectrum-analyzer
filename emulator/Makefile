FIRMWARE = ../firmware/main
BUILD = build

CFLAGS = -std=gnu17 -O2 -Wall -Wextra
CPPFLAGS = -I$(FIRMWARE) -Isrc -I../firmware/tests/fakes
TEST_CFLAGS = -std=gnu17 -g -O1 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all
TEST_CPPFLAGS = $(CPPFLAGS) -I../firmware/tests
SDL_CFLAGS = $(shell sdl2-config --cflags)
SDL_LIBS = $(shell sdl2-config --libs)

# The whole firmware, unchanged, on the emulated board
BOARD = $(wildcard $(FIRMWARE)/*.c $(FIRMWARE)/*/*.c) src/esp32h2.c src/im69d128s.c src/st7789.c
HOST = src/sound.c src/window.c
HEADERS = $(wildcard src/*.h $(FIRMWARE)/*.h $(FIRMWARE)/*/*.h ../firmware/tests/*.h ../firmware/tests/fakes/*.h)
TESTS = $(BUILD)/test_im69d128s $(BUILD)/test_board $(BUILD)/test_host

# on_transfer_done() ignores the parameters that ESP-IDF gives it
$(BUILD)/emulator $(BUILD)/test_board: CPPFLAGS += -Wno-unused-parameter

.PHONY: all run test clean
all: $(BUILD)/emulator

run: $(BUILD)/emulator
	./$<

test: $(TESTS)
	@set -e; for test in $^; do echo "$$test"; $$test; done

clean:
	rm -rf $(BUILD)

$(BUILD)/emulator: src/main.c $(HOST) $(BOARD) $(HEADERS) | $(BUILD)
	$(CC) $(CFLAGS) $(CPPFLAGS) $(SDL_CFLAGS) $(filter %.c,$^) -o $@ $(SDL_LIBS) -lm

$(BUILD)/test_im69d128s: tests/test_im69d128s.c src/im69d128s.c $(FIRMWARE)/dsp/pdm.c $(HEADERS) | $(BUILD)
	$(CC) $(TEST_CFLAGS) $(TEST_CPPFLAGS) $(filter %.c,$^) -o $@ -lm

$(BUILD)/test_board: tests/test_board.c $(BOARD) $(HEADERS) | $(BUILD)
	$(CC) $(TEST_CFLAGS) $(TEST_CPPFLAGS) $(filter %.c,$^) -o $@ -lm

$(BUILD)/test_host: tests/test_host.c $(HOST) $(HEADERS) | $(BUILD)
	$(CC) $(TEST_CFLAGS) $(TEST_CPPFLAGS) $(SDL_CFLAGS) $(filter %.c,$^) -o $@ $(SDL_LIBS) -lm

$(BUILD):
	mkdir -p $@
