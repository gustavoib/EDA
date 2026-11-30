#ifndef NO_VEB_HPP
#define NO_VEB_HPP

#include <cstdint>
#include "TabelaHash.hpp"

// vEB recursiva (sem repeticao). O minimo nao e guardado nos clusters.
struct NoVeb {
    int bits;
    bool vazio;
    uint32_t minimo;
    uint32_t maximo;
    NoVeb* resumo;
    TabelaHash<NoVeb> clusters;

    NoVeb(int bits);
    ~NoVeb();

    uint32_t alto(uint32_t chave) const;
    uint32_t baixo(uint32_t chave) const;
    uint32_t juntar(uint32_t alto, uint32_t baixo) const;

    void inserir(uint32_t chave);
    void remover(uint32_t chave);
    bool sucessor(uint32_t chave, uint32_t& resposta) const;
    bool predecessor(uint32_t chave, uint32_t& resposta) const;
};

#endif
