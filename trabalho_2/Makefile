INPUT ?= entrada.in
TESTES = testes

CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra

FONTES = main.cpp TabelaHash.cpp NoVeb.cpp VebLinear.cpp
CABECALHOS = TabelaHash.hpp NoVeb.hpp VebLinear.hpp

.PHONY: build run test clean

build: programa

programa: $(FONTES) $(CABECALHOS)
	@$(CXX) $(CXXFLAGS) -o programa $(FONTES)

# @ pra nao imprimir o comando junto com a saida
run: build
	@./programa $(INPUT)

# roda os testes e compara com o .out
test: build
	@for entrada in $(TESTES)/*.in; do \
		esperada=$${entrada%.in}.out; \
		if ./programa $$entrada | diff -q - $$esperada > /dev/null; then \
			echo "OK     $$entrada"; \
		else \
			echo "FALHOU $$entrada"; \
		fi; \
	done

clean:
	rm -f programa
