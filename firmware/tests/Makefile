# Tests of the firmware that run on a computer, without ESP-IDF
MAIN = ../main
BUILD = build
TESTS = pdm fft bars display microphone

CFLAGS = -std=gnu17 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all
CPPFLAGS = -I$(MAIN) -I. -Ifakes
HEADERS = $(wildcard *.h fakes/*.h fakes/*/*.h $(MAIN)/*.h $(MAIN)/*/*.h)

.PHONY: test clean
test: $(TESTS:%=$(BUILD)/test_%)
	@set -e; for test in $^; do echo "$$test"; $$test; done

clean:
	rm -rf $(BUILD)

$(BUILD)/test_pdm: $(MAIN)/dsp/pdm.c
$(BUILD)/test_fft: $(MAIN)/dsp/fft.c
$(BUILD)/test_bars: $(MAIN)/ui/bars.c
$(BUILD)/test_display: $(MAIN)/drivers/display.c
$(BUILD)/test_microphone: $(MAIN)/drivers/microphone.c

# on_transfer_done() ignores the parameters that ESP-IDF gives it
$(BUILD)/test_display: CFLAGS += -Wno-unused-parameter

$(BUILD)/test_%: test_%.c $(HEADERS)
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(CPPFLAGS) $(filter %.c,$^) -o $@ -lm
