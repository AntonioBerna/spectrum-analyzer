FIRMWARE = ../firmware/main
SOURCES = $(FIRMWARE)/main.cpp $(FIRMWARE)/fft.cpp
HEADERS = $(wildcard $(FIRMWARE)/*.h)
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -I$(FIRMWARE)

simulator: main.cpp display.cpp microphone.cpp $(SOURCES) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(shell sdl2-config --cflags) $(filter %.cpp,$^) -o $@ $(shell sdl2-config --libs)

test-simulator: test.cpp $(SOURCES) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(filter %.cpp,$^) -o $@

.PHONY: run test clean
run: simulator
	./simulator

test: test-simulator
	./test-simulator

clean:
	rm -f simulator test-simulator
