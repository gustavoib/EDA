#include "linear_veb.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

bool lerChave(const std::string& texto, Chave& chave) {
    if (texto.empty()) {
        return false;
    }
    std::uint64_t valor = 0;
    for (char digito : texto) {
        if (digito < '0' || digito > '9') {
            return false;
        }
        valor = valor * 10 + static_cast<unsigned>(digito - '0');
        if (valor > 4294967295ULL) {
            return false;
        }
    }
    chave = static_cast<Chave>(valor);
    return true;
}

int executar(std::istream& entrada) {
    VanEmdeBoas arvore;
    std::string linha;
    int numeroLinha = 0;
    while (std::getline(entrada, linha)) {
        ++numeroLinha;
        std::istringstream dados(linha);
        std::string operacao, numero, extra;
        if (!(dados >> operacao)) {
            continue;
        }
        if (operacao == "IMP" && !(dados >> extra)) {
            std::cout << "IMP\n";
            arvore.imprimir(std::cout);
            continue;
        }
        Chave chave = 0;
        if ((operacao != "INC" && operacao != "REM" && operacao != "SUC" && operacao != "PRE") ||
            !(dados >> numero) || (dados >> extra) || !lerChave(numero, chave)) {
            std::cerr << "Entrada invalida na linha " << numeroLinha << '\n';
            return 1;
        }
        if (operacao == "INC") {
            arvore.inserir(chave);
        } else if (operacao == "REM") {
            arvore.remover(chave);
        } else {
            long long resposta;
            if (operacao == "SUC") {
                resposta = arvore.sucessor(chave);
            } else {
                resposta = arvore.predecessor(chave);
            }
            std::cout << operacao << ' ' << numero << '\n';
            if (resposta != -1) {
                std::cout << resposta << '\n';
            } else if (operacao == "SUC") {
                std::cout << "inf\n";
            } else {
                std::cout << "-inf\n";
            }
        }
    }
    if (entrada.bad()) {
        std::cerr << "Erro ao ler a entrada\n";
        return 1;
    }
    return 0;
}

int main(int argc, char* argv[]) {
    if (argc == 1) {
        return executar(std::cin);
    }
    if (argc != 2) {
        std::cerr << "Uso: " << argv[0] << " [arquivo_de_entrada]\n";
        return 1;
    }
    std::ifstream arquivo(argv[1]);
    if (!arquivo) {
        std::cerr << "Nao foi possivel abrir o arquivo\n";
        return 1;
    }
    return executar(arquivo);
}
