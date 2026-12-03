.PHONY: all build run clean

all: build

build:
	@export PATH="/opt/homebrew/bin:/opt/homebrew/sbin:$$PATH"; \
	cmake -B build && cmake --build build

run: build
	@./PopolareScena3D

clean:
	@rm -rf build PopolareScena3D
