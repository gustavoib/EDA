#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include "TabelaHash.hpp"
#include "VebLinear.hpp"

using namespace std;

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cerr << "Uso: " << argv[0] << " <arquivo de entrada>" << endl;
        return 1;
    }

    ifstream arquivo(argv[1]);
    if (!arquivo.is_open()) {
        cerr << "Erro ao abrir o arquivo " << argv[1] << endl;
        return 1;
    }

    inicializarTabelasHash();

    VebLinear veb;
    string operacao;

    while (arquivo >> operacao) {
        if (operacao == "IMP") {
            cout << "IMP\n";
            veb.imprimir();
            continue;
        }

        uint32_t n;
        arquivo >> n;

        if (operacao == "INC") {
            veb.inserir(n);
        } else if (operacao == "REM") {
            veb.remover(n);
        } else if (operacao == "SUC") {
            cout << "SUC " << n << "\n";
            uint32_t resposta;
            if (veb.sucessor(n, resposta)) {
                cout << resposta << "\n";
            } else {
                cout << "inf\n";
            }
        } else if (operacao == "PRE") {
            cout << "PRE " << n << "\n";
            uint32_t resposta;
            if (veb.predecessor(n, resposta)) {
                cout << resposta << "\n";
            } else {
                cout << "-inf\n";
            }
        }
    }

    return 0;
}
