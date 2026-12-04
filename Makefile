.PHONY: build run test clean
build:
	cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
	cmake --build build --parallel
run: build
	./build/raytracer
test: build
	ctest --test-dir build --output-on-failure --no-tests=error
clean:
	cmake -E rm -rf build
