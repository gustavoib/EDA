CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -Wpedantic
INPUT ?= testes/teste01.in
ifeq ($(OS),Windows_NT)
PYTHON ?= python
else
PYTHON ?= python3
endif

.PHONY: build run test test-extra clean

build: programa

programa: main.cpp hash_table.hpp veb.hpp linear_veb.hpp
	@$(CXX) $(CXXFLAGS) main.cpp -o programa

run: build
	@./programa "$(INPUT)"

test: build
	@$(PYTHON) testes/validar.py --program ./programa --only-official

test-extra: build
	@$(CXX) $(CXXFLAGS) -I. testes/estruturas.cpp -o teste_estruturas
	@./teste_estruturas
	@$(PYTHON) testes/validar.py --program ./programa

clean:
	@rm -f programa programa.exe teste_estruturas teste_estruturas.exe
