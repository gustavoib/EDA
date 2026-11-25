#ifndef LINEAR_VEB_HPP
#define LINEAR_VEB_HPP

#include "veb.hpp"
#include <ostream>
#include <vector>

struct Item {
    Chave chave;
    std::uint64_t quantidade;
};

struct Bloco {
    std::vector<Item> itens;
    Bloco* anterior = nullptr;
    Bloco* proximo = nullptr;

    // A busca linear e suficiente: cada bloco tem no maximo 20 chaves.
    std::size_t posicao(Chave chave) const {
        std::size_t i = 0;
        while (i < itens.size() && itens[i].chave < chave) {
            ++i;
        }
        return i;
    }
};

class VanEmdeBoas {
    // log2(32) = 5. Estes limites garantem o espaco linear.
    static constexpr std::size_t MINIMO = 5;
    static constexpr std::size_t MAXIMO = 20;
    NoVeb indice;
    TabelaHash<Bloco> blocos;
    Bloco* primeiro = nullptr;

    Bloco* localizar(Chave chave) const {
        if (primeiro == nullptr || chave <= indice.minimo) {
            return primeiro;
        }
        Bloco* bloco = blocos.buscar(chave);
        if (bloco != nullptr) {
            return bloco;
        }
        Chave representante = static_cast<Chave>(indice.predecessor(chave));
        return blocos.buscar(representante);
    }

    void atualizarMinimo(Bloco* bloco, Chave antigo) {
        Chave novo = bloco->itens.front().chave;
        if (antigo != novo) {
            blocos.retirar(antigo); // O bloco continua vivo e sera reinserido.
            indice.remover(antigo);
            blocos.inserir(novo, bloco);
            indice.inserir(novo);
        }
    }

    void dividir(Bloco* bloco) {
        Bloco* novo = new Bloco;
        std::size_t meio = bloco->itens.size() / 2;
        for (std::size_t i = meio; i < bloco->itens.size(); ++i) {
            novo->itens.push_back(bloco->itens[i]);
        }
        bloco->itens.resize(meio);
        novo->anterior = bloco;
        novo->proximo = bloco->proximo;
        if (novo->proximo != nullptr) {
            novo->proximo->anterior = novo;
        }
        bloco->proximo = novo;
        Chave minimo = novo->itens.front().chave;
        blocos.inserir(minimo, novo);
        indice.inserir(minimo);
    }

    void apagarBloco(Bloco* bloco, Chave minimo) {
        if (bloco->anterior != nullptr) {
            bloco->anterior->proximo = bloco->proximo;
        } else {
            primeiro = bloco->proximo;
        }
        if (bloco->proximo != nullptr) {
            bloco->proximo->anterior = bloco->anterior;
        }
        indice.remover(minimo);
        delete blocos.retirar(minimo);
    }

    // Junta os vizinhos. Se o resultado for grande demais, divide novamente.
    void equilibrar(Bloco* esquerda) {
        Bloco* direita = esquerda->proximo;
        for (const Item& item : direita->itens) {
            esquerda->itens.push_back(item);
        }
        apagarBloco(direita, direita->itens.front().chave);
        if (esquerda->itens.size() > MAXIMO) {
            dividir(esquerda);
        }
    }

public:
    void inserir(Chave chave) {
        if (primeiro == nullptr) {
            primeiro = new Bloco;
            primeiro->itens.push_back({chave, 1});
            blocos.inserir(chave, primeiro);
            indice.inserir(chave);
            return;
        }
        Bloco* bloco = localizar(chave);
        std::size_t pos = bloco->posicao(chave);
        if (pos < bloco->itens.size() && bloco->itens[pos].chave == chave) {
            ++bloco->itens[pos].quantidade;
            return;
        }
        Chave antigo = bloco->itens.front().chave;
        bloco->itens.insert(bloco->itens.begin() + pos, {chave, 1});
        atualizarMinimo(bloco, antigo);
        if (bloco->itens.size() > MAXIMO) {
            dividir(bloco);
        }
    }

    void remover(Chave chave) {
        Bloco* bloco = localizar(chave);
        if (bloco == nullptr) {
            return;
        }
        std::size_t pos = bloco->posicao(chave);
        if (pos == bloco->itens.size() || bloco->itens[pos].chave != chave) {
            return;
        }
        if (bloco->itens[pos].quantidade > 1) {
            --bloco->itens[pos].quantidade;
            return;
        }
        Chave antigo = bloco->itens.front().chave;
        bloco->itens.erase(bloco->itens.begin() + pos);
        if (bloco->itens.empty()) {
            apagarBloco(bloco, antigo);
            return;
        }
        atualizarMinimo(bloco, antigo);
        if (blocos.tamanho() > 1 && bloco->itens.size() < MINIMO) {
            if (bloco->proximo != nullptr) {
                equilibrar(bloco);
            } else {
                equilibrar(bloco->anterior);
            }
        }
    }

    long long sucessor(Chave chave) const {
        Bloco* bloco = localizar(chave);
        if (bloco == nullptr) {
            return -1;
        }
        for (const Item& item : bloco->itens) {
            if (item.chave > chave) {
                return item.chave;
            }
        }
        if (bloco->proximo != nullptr) {
            return bloco->proximo->itens.front().chave;
        }
        return -1;
    }

    long long predecessor(Chave chave) const {
        Bloco* bloco = localizar(chave);
        if (bloco == nullptr) {
            return -1;
        }
        std::size_t pos = bloco->posicao(chave);
        if (pos > 0) {
            return bloco->itens[pos - 1].chave;
        }
        if (bloco->anterior != nullptr) {
            return bloco->anterior->itens.back().chave;
        }
        return -1;
    }

    void imprimir(std::ostream& saida) const {
        bool inicio = true;
        for (Bloco* bloco = primeiro; bloco != nullptr; bloco = bloco->proximo) {
            for (const Item& item : bloco->itens) {
                for (std::uint64_t i = 0; i < item.quantidade; ++i) {
                    if (!inicio) {
                        saida << ", ";
                    }
                    saida << item.chave;
                    inicio = false;
                }
            }
        }
        saida << '\n';
    }
};

#endif
