#ifndef HASH_TABLE_HPP
#define HASH_TABLE_HPP

#include <cstdint>
#include <random>
#include <vector>

using Chave = std::uint32_t;

// As quatro tabelas sao criadas uma vez e compartilhadas por todas as hashes.
inline std::uint64_t calcularHash(Chave chave) {
    static std::uint64_t tabelas[4][256];
    static bool inicializadas = false;
    if (!inicializadas) {
        std::mt19937_64 gerador(std::random_device{}());
        for (int i = 0; i < 4; ++i) {
            for (int j = 0; j < 256; ++j) {
                tabelas[i][j] = gerador();
            }
        }
        inicializadas = true;
    }
    // Cada consulta usa um byte da chave; ^ e o operador XOR.
    return tabelas[0][chave & 255]
         ^ tabelas[1][(chave >> 8) & 255]
         ^ tabelas[2][(chave >> 16) & 255]
         ^ tabelas[3][chave >> 24];
}

// T permite usar a mesma tabela tanto para nos da vEB quanto para blocos.
template <typename T>
class TabelaHash {
    enum Estado { LIVRE, OCUPADA, REMOVIDA };
    struct Entrada {
        Chave chave = 0;
        T* valor = nullptr;
        Estado estado = LIVRE;
    };

    std::vector<Entrada> entradas;
    std::size_t quantidade = 0;
    std::size_t removidas = 0;

    // Uso interno: insere sem redimensionar. A chave deve ser nova.
    void colocar(Chave chave, T* valor) {
        std::size_t posicao = calcularHash(chave) % entradas.size();
        while (entradas[posicao].estado == OCUPADA) {
            posicao = (posicao + 1) % entradas.size();
        }
        if (entradas[posicao].estado == REMOVIDA) {
            --removidas;
        }
        entradas[posicao] = {chave, valor, OCUPADA};
    }

    void redimensionar(std::size_t capacidade) {
        std::vector<Entrada> antigas;
        antigas.swap(entradas);
        entradas.resize(capacidade);
        removidas = 0;
        for (const Entrada& entrada : antigas) {
            if (entrada.estado == OCUPADA) {
                colocar(entrada.chave, entrada.valor);
            }
        }
    }

public:
    TabelaHash() = default;
    // Copiar os ponteiros faria dois objetos tentarem liberar a mesma memoria.
    TabelaHash(const TabelaHash&) = delete;
    TabelaHash& operator=(const TabelaHash&) = delete;

    ~TabelaHash() {
        for (const Entrada& entrada : entradas) {
            delete entrada.valor;
        }
    }

    std::size_t tamanho() const { return quantidade; }
    std::size_t capacidade() const { return entradas.size(); }

    T* buscar(Chave chave) const {
        if (entradas.empty()) {
            return nullptr;
        }
        std::size_t posicao = calcularHash(chave) % entradas.size();
        while (entradas[posicao].estado != LIVRE) {
            if (entradas[posicao].estado == OCUPADA && entradas[posicao].chave == chave) {
                return entradas[posicao].valor;
            }
            posicao = (posicao + 1) % entradas.size();
        }
        return nullptr;
    }

    // A tabela passa a ser responsavel por liberar o objeto recebido.
    void inserir(Chave chave, T* valor) {
        if (entradas.empty()) {
            redimensionar(8);
        } else if (quantidade + 1 > entradas.size() / 2) {
            redimensionar(2 * entradas.size());
        }
        colocar(chave, valor);
        ++quantidade;
    }

    // Devolve o objeto sem apaga-lo: quem chama deve reutiliza-lo ou dar delete.
    T* retirar(Chave chave) {
        if (entradas.empty()) {
            return nullptr;
        }
        std::size_t posicao = calcularHash(chave) % entradas.size();
        while (entradas[posicao].estado != LIVRE) {
            Entrada& entrada = entradas[posicao];
            if (entrada.estado == OCUPADA && entrada.chave == chave) {
                T* valor = entrada.valor;
                entrada.valor = nullptr;
                // A busca precisa continuar por posicoes removidas.
                entrada.estado = REMOVIDA;
                --quantidade;
                ++removidas;
                if (quantidade == 0) {
                    redimensionar(0);
                } else if (entradas.size() > 8 && quantidade <= entradas.size() / 8) {
                    redimensionar(entradas.size() / 2);
                } else if (removidas >= entradas.size() / 4) {
                    // Limpa as marcas para elas nao acumularem indefinidamente.
                    redimensionar(entradas.size());
                }
                return valor;
            }
            posicao = (posicao + 1) % entradas.size();
        }
        return nullptr;
    }
};

#endif
