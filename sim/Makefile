CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -I. -I../include $(shell sdl2-config --cflags)
LDLIBS = $(shell sdl2-config --libs)
FIRMWARE = ../src/main.cpp ../src/fft.cpp
HEADERS = $(wildcard *.h ../include/*.h)

simulator: main.cpp display.cpp $(FIRMWARE) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(filter %.cpp,$^) -o $@ $(LDLIBS)

test-simulator: test.cpp display.cpp $(FIRMWARE) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(filter %.cpp,$^) -o $@ $(LDLIBS)

.PHONY: run test clean
run: simulator
	./simulator

test: test-simulator
	SDL_VIDEODRIVER=dummy ./test-simulator

clean:
	rm -f simulator test-simulator
