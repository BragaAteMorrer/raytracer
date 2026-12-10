.PHONY: build run test clean controller worker
BUILD_TYPE ?= Release
FETCH_CATCH2 ?= OFF
build:
	cmake -S . -B build -DCMAKE_BUILD_TYPE=$(BUILD_TYPE) -DRAYTRACER_FETCH_CATCH2=$(FETCH_CATCH2)
	cmake --build build --parallel
run: build
	./build/raytracer
test: build
	ctest --test-dir build --output-on-failure --no-tests=error
clean:
	cmake -E rm -rf build

# These targets deliberately do not rebuild or access the network.
controller:
	@test -n "$(SCENE)" && test -n "$(PORT)" || (echo "make controller SCENE=file PORT=port"; exit 2)
	./build/controller "$(SCENE)" "$(PORT)"
worker:
	@test -n "$(CONTROLLER)" && test -n "$(GROUP)" && test -n "$(LOGIN)" || (echo "make worker CONTROLLER=host:port GROUP=name LOGIN=login"; exit 2)
	./build/worker "$(CONTROLLER)" "$(GROUP)" "$(LOGIN)"
