.PHONY: build run test clean worker controller
# The farm's gateway, for the worker; the port the controller listens on.
HOST ?= localhost
PORT ?= 7000
build:
	cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
	cmake --build build --parallel
run: build
	./build/raytracer
test: build
	ctest --test-dir build --output-on-failure --no-tests=error
clean:
	cmake -E rm -rf build
# Runs until stopped (Ctrl+C), reconnecting whenever the connection drops.
worker: build
	./build/raytracer_worker $(HOST) $(PORT)
# Renders the demo with the workers that connect; saves image.png and image.jpg.
controller: build
	./build/raytracer_controller --port $(PORT)
