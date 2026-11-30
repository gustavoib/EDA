#ifndef VEB_LINEAR_HPP
#define VEB_LINEAR_HPP

#include <cstdint>
#include <vector>
#include "NoVeb.hpp"
#include "TabelaHash.hpp"

// tamanho dos blocos (log w = 5)
const int TAM_MIN = 5;
const int TAM_MAX = 20;

struct Item {
    uint32_t chave;
    int quantidade;
};

struct Bloco {
    std::vector<Item> itens;
    Bloco* anterior;
    Bloco* proximo;

    Bloco();

    uint32_t menor() const;
    int posicao(uint32_t chave) const;
};

// vEB com espaco linear: as chaves ficam nos blocos e o indice
// guarda so o menor elemento de cada bloco
class VebLinear {
public:
    VebLinear();
    ~VebLinear();

    void inserir(uint32_t chave);
    void remover(uint32_t chave);
    bool sucessor(uint32_t chave, uint32_t& resposta) const;
    bool predecessor(uint32_t chave, uint32_t& resposta) const;
    void imprimir() const;

private:
    NoVeb indice;
    TabelaHash<Bloco> blocos;  // menor elemento -> bloco
    Bloco* primeiro;

    Bloco* localizar(uint32_t chave) const;
    void adicionarRepresentante(Bloco* bloco);
    void removerRepresentante(Bloco* bloco);
    void dividir(Bloco* bloco);
    void unirComProximo(Bloco* bloco);
    void apagarBloco(Bloco* bloco);
};

#endif
