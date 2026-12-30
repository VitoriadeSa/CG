CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Iinclude
LDLIBS = -lglfw -lGLEW -lGL
SRC = src/main.cpp src/camera/Camera.cpp src/input/Input.cpp src/trail/Trail.cpp src/terrain/Terrain.cpp

bin/biketrail: $(SRC) $(wildcard src/*/*.h) Makefile
	@mkdir -p bin
	$(CXX) $(CXXFLAGS) $(SRC) -o $@.bin $(LDLIBS)
	@printf '#!/bin/sh\nLIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe exec "$$0.bin" "$$@"\n' > $@
	@chmod +x $@

clean:
	rm -rf bin