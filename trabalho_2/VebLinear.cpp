#include "VebLinear.hpp"
#include <iostream>

Bloco::Bloco() {
    anterior = nullptr;
    proximo = nullptr;
}

uint32_t Bloco::menor() const {
    return itens[0].chave;
}

// primeira posicao com chave >= chave
int Bloco::posicao(uint32_t chave) const {
    int i = 0;
    while (i < (int)itens.size() && itens[i].chave < chave) {
        i++;
    }
    return i;
}

VebLinear::VebLinear() : indice(32) {
    primeiro = nullptr;
}

VebLinear::~VebLinear() {
}

// bloco com o maior representante <= chave
Bloco* VebLinear::localizar(uint32_t chave) const {
    if (primeiro == nullptr) {
        return nullptr;
    }
    if (chave <= indice.minimo) {
        return primeiro;
    }

    Bloco* bloco = blocos.buscar(chave);
    if (bloco != nullptr) {
        return bloco;
    }

    uint32_t representante;
    indice.predecessor(chave, representante);
    return blocos.buscar(representante);
}

void VebLinear::adicionarRepresentante(Bloco* bloco) {
    indice.inserir(bloco->menor());
    blocos.inserir(bloco->menor(), bloco);
}

// chamar antes de mudar o menor elemento do bloco
void VebLinear::removerRepresentante(Bloco* bloco) {
    indice.remover(bloco->menor());
    blocos.retirar(bloco->menor());
}

void VebLinear::dividir(Bloco* bloco) {
    Bloco* novo = new Bloco();
    int meio = bloco->itens.size() / 2;

    for (int i = meio; i < (int)bloco->itens.size(); i++) {
        novo->itens.push_back(bloco->itens[i]);
    }
    bloco->itens.resize(meio);

    novo->anterior = bloco;
    novo->proximo = bloco->proximo;
    if (bloco->proximo != nullptr) {
        bloco->proximo->anterior = novo;
    }
    bloco->proximo = novo;

    adicionarRepresentante(novo);
}

void VebLinear::unirComProximo(Bloco* bloco) {
    Bloco* seguinte = bloco->proximo;

    removerRepresentante(seguinte);
    for (int i = 0; i < (int)seguinte->itens.size(); i++) {
        bloco->itens.push_back(seguinte->itens[i]);
    }
    apagarBloco(seguinte);

    if ((int)bloco->itens.size() > TAM_MAX) {
        dividir(bloco);
    }
}

void VebLinear::apagarBloco(Bloco* bloco) {
    if (bloco->anterior != nullptr) {
        bloco->anterior->proximo = bloco->proximo;
    } else {
        primeiro = bloco->proximo;
    }
    if (bloco->proximo != nullptr) {
        bloco->proximo->anterior = bloco->anterior;
    }
    delete bloco;
}

void VebLinear::inserir(uint32_t chave) {
    if (primeiro == nullptr) {
        primeiro = new Bloco();
        Item item = {chave, 1};
        primeiro->itens.push_back(item);
        adicionarRepresentante(primeiro);
        return;
    }

    Bloco* bloco = localizar(chave);
    int pos = bloco->posicao(chave);

    if (pos < (int)bloco->itens.size() && bloco->itens[pos].chave == chave) {
        bloco->itens[pos].quantidade++;
        return;
    }

    Item item = {chave, 1};
    if (pos == 0) {
        removerRepresentante(bloco);
        bloco->itens.insert(bloco->itens.begin(), item);
        adicionarRepresentante(bloco);
    } else {
        bloco->itens.insert(bloco->itens.begin() + pos, item);
    }

    if ((int)bloco->itens.size() > TAM_MAX) {
        dividir(bloco);
    }
}

void VebLinear::remover(uint32_t chave) {
    Bloco* bloco = localizar(chave);
    if (bloco == nullptr) {
        return;
    }

    int pos = bloco->posicao(chave);
    if (pos == (int)bloco->itens.size() || bloco->itens[pos].chave != chave) {
        return;
    }

    if (bloco->itens[pos].quantidade > 1) {
        bloco->itens[pos].quantidade--;
        return;
    }

    if (pos == 0) {
        removerRepresentante(bloco);
        bloco->itens.erase(bloco->itens.begin());
        if (bloco->itens.empty()) {
            apagarBloco(bloco);
            return;
        }
        adicionarRepresentante(bloco);
    } else {
        bloco->itens.erase(bloco->itens.begin() + pos);
    }

    if ((int)bloco->itens.size() < TAM_MIN) {
        if (bloco->proximo != nullptr) {
            unirComProximo(bloco);
        } else if (bloco->anterior != nullptr) {
            unirComProximo(bloco->anterior);
        }
    }
}

bool VebLinear::sucessor(uint32_t chave, uint32_t& resposta) const {
    Bloco* bloco = localizar(chave);
    if (bloco == nullptr) {
        return false;
    }

    for (int i = 0; i < (int)bloco->itens.size(); i++) {
        if (bloco->itens[i].chave > chave) {
            resposta = bloco->itens[i].chave;
            return true;
        }
    }

    if (bloco->proximo != nullptr) {
        resposta = bloco->proximo->menor();
        return true;
    }
    return false;
}

bool VebLinear::predecessor(uint32_t chave, uint32_t& resposta) const {
    Bloco* bloco = localizar(chave);
    if (bloco == nullptr) {
        return false;
    }

    int pos = bloco->posicao(chave);
    if (pos > 0) {
        resposta = bloco->itens[pos - 1].chave;
        return true;
    }

    if (bloco->anterior != nullptr) {
        resposta = bloco->anterior->itens.back().chave;
        return true;
    }
    return false;
}

void VebLinear::imprimir() const {
    bool primeiroValor = true;
    for (Bloco* bloco = primeiro; bloco != nullptr; bloco = bloco->proximo) {
        for (int i = 0; i < (int)bloco->itens.size(); i++) {
            for (int j = 0; j < bloco->itens[i].quantidade; j++) {
                if (!primeiroValor) {
                    std::cout << ", ";
                }
                std::cout << bloco->itens[i].chave;
                primeiroValor = false;
            }
        }
    }
    std::cout << "\n";
}
