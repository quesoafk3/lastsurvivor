.PHONY: pc test windows
CXXFLAGS=-std=gnu++17 -O3 -Wall -Werror=narrowing
pc:
	g++ $(CXXFLAGS) src/main_pc.cpp -o last_survivor $$(sdl2-config --cflags --libs)
test:
	g++ $(CXXFLAGS) test/test.cpp -o run_test && ./run_test
windows:
	g++ $(CXXFLAGS) src/main_pc.cpp -o LastSurvivor.exe $$(sdl2-config --static-libs) -static -lws2_32
