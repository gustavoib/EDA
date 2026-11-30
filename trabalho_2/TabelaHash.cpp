#include "TabelaHash.hpp"
#include <random>

// compartilhadas por todas as tabelas
uint32_t tabelasHash[4][256];

void inicializarTabelasHash() {
    std::random_device semente;
    std::mt19937 gerador(semente());
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 256; j++) {
            tabelasHash[i][j] = gerador();
        }
    }
}

uint32_t calcularHash(uint32_t chave) {
    uint32_t parte0 = chave & 255;
    uint32_t parte1 = (chave >> 8) & 255;
    uint32_t parte2 = (chave >> 16) & 255;
    uint32_t parte3 = (chave >> 24) & 255;

    return tabelasHash[0][parte0] ^ tabelasHash[1][parte1] ^
           tabelasHash[2][parte2] ^ tabelasHash[3][parte3];
}
