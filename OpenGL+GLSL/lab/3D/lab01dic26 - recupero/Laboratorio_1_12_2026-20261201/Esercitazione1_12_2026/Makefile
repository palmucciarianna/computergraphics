.PHONY: all build run neve clean

all: build

build:
	@export PATH="/opt/homebrew/bin:/opt/homebrew/sbin:$$PATH"; \
	cmake -B build && cmake --build build

run: build
	@./Esercitazione_Geometrie

neve: build
	@./Esercitazione_Neve

clean:
	@rm -rf build Esercitazione_Geometrie Esercitazione_Neve
