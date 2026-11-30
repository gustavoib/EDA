#ifndef TABELA_HASH_HPP
#define TABELA_HASH_HPP

#include <cstdint>
#include <vector>

// simple tabulation hashing (TabelaHash.cpp)
void inicializarTabelasHash();
uint32_t calcularHash(uint32_t chave);

const int LIVRE = 0;
const int OCUPADA = 1;
const int REMOVIDA = 2;

const int CAPACIDADE_INICIAL = 8;

// Enderecamento aberto com tentativa linear.
// Template pq usamos tanto pros clusters (NoVeb) quanto pros blocos (Bloco).
// A tabela da delete nos valores no destrutor.
template <typename T>
class TabelaHash {
public:
    TabelaHash();
    ~TabelaHash();

    T* buscar(uint32_t chave) const;
    void inserir(uint32_t chave, T* valor);  // chave nao pode existir ainda
    T* retirar(uint32_t chave);              // nao da delete no valor
    int tamanho() const;

private:
    struct Entrada {
        uint32_t chave;
        T* valor;
        int estado;
    };

    std::vector<Entrada> entradas;
    int quantidade;
    int removidas;

    int capacidade() const;
    int posicaoDaChave(uint32_t chave) const;
    void colocar(uint32_t chave, T* valor);
    void redimensionar(int novaCapacidade);
};

template <typename T>
TabelaHash<T>::TabelaHash() {
    quantidade = 0;
    removidas = 0;
}

template <typename T>
TabelaHash<T>::~TabelaHash() {
    for (int i = 0; i < capacidade(); i++) {
        if (entradas[i].estado == OCUPADA) {
            delete entradas[i].valor;
        }
    }
}

template <typename T>
int TabelaHash<T>::capacidade() const {
    return (int)entradas.size();
}

template <typename T>
int TabelaHash<T>::tamanho() const {
    return quantidade;
}

// retorna -1 se nao achar
template <typename T>
int TabelaHash<T>::posicaoDaChave(uint32_t chave) const {
    if (capacidade() == 0) {
        return -1;
    }
    int pos = calcularHash(chave) % capacidade();
    while (entradas[pos].estado != LIVRE) {
        if (entradas[pos].estado == OCUPADA && entradas[pos].chave == chave) {
            return pos;
        }
        pos = (pos + 1) % capacidade();
    }
    return -1;
}

template <typename T>
T* TabelaHash<T>::buscar(uint32_t chave) const {
    int pos = posicaoDaChave(chave);
    if (pos == -1) {
        return nullptr;
    }
    return entradas[pos].valor;
}

template <typename T>
void TabelaHash<T>::colocar(uint32_t chave, T* valor) {
    int pos = calcularHash(chave) % capacidade();
    while (entradas[pos].estado == OCUPADA) {
        pos = (pos + 1) % capacidade();
    }
    if (entradas[pos].estado == REMOVIDA) {
        removidas--;
    }
    entradas[pos].chave = chave;
    entradas[pos].valor = valor;
    entradas[pos].estado = OCUPADA;
    quantidade++;
}

template <typename T>
void TabelaHash<T>::redimensionar(int novaCapacidade) {
    std::vector<Entrada> antigas = entradas;

    Entrada vazia;
    vazia.chave = 0;
    vazia.valor = nullptr;
    vazia.estado = LIVRE;

    entradas.assign(novaCapacidade, vazia);
    if (novaCapacidade == 0) {
        entradas.shrink_to_fit();
    }
    quantidade = 0;
    removidas = 0;

    for (int i = 0; i < (int)antigas.size(); i++) {
        if (antigas[i].estado == OCUPADA) {
            colocar(antigas[i].chave, antigas[i].valor);
        }
    }
}

template <typename T>
void TabelaHash<T>::inserir(uint32_t chave, T* valor) {
    if (capacidade() == 0) {
        redimensionar(CAPACIDADE_INICIAL);
    } else if ((quantidade + removidas + 1) * 2 > capacidade()) {
        // ocupadas + removidas nunca passa da metade
        if ((quantidade + 1) * 3 > capacidade()) {
            redimensionar(capacidade() * 2);
        } else {
            // muita posicao REMOVIDA, so reconstroi
            redimensionar(capacidade());
        }
    }
    colocar(chave, valor);
}

template <typename T>
T* TabelaHash<T>::retirar(uint32_t chave) {
    int pos = posicaoDaChave(chave);
    if (pos == -1) {
        return nullptr;
    }

    T* valor = entradas[pos].valor;
    entradas[pos].valor = nullptr;
    entradas[pos].estado = REMOVIDA;
    quantidade--;
    removidas++;

    if (quantidade == 0) {
        redimensionar(0);
    } else if (capacidade() > CAPACIDADE_INICIAL && quantidade * 8 < capacidade()) {
        redimensionar(capacidade() / 2);
    }
    return valor;
}

#endif
