#ifndef VEB_HPP
#define VEB_HPP

#include "hash_table.hpp"
#include <algorithm>

// Esta e a vEB recursiva. Ela guarda os minimos dos blocos, sem repeticoes.
struct NoVeb {
    int bits;
    int metade;
    bool vazio = true;
    Chave minimo = 0;
    Chave maximo = 0;
    NoVeb* resumo = nullptr;
    TabelaHash<NoVeb> clusters;

    explicit NoVeb(int numeroBits = 32) : bits(numeroBits), metade(bits / 2) {}
    ~NoVeb() { delete resumo; } // Os clusters sao liberados pela tabela hash.

    Chave alto(Chave chave) const { return chave >> metade; }
    Chave baixo(Chave chave) const { return chave & ((Chave{1} << metade) - 1); }
    Chave juntar(Chave grupo, Chave valor) const { return (grupo << metade) | valor; }

    void inserir(Chave chave) {
        if (vazio) {
            minimo = maximo = chave;
            vazio = false;
            return;
        }
        if (chave == minimo || chave == maximo) {
            return;
        }
        // O minimo fica separado: ele nao e inserido nos clusters.
        if (chave < minimo) {
            std::swap(chave, minimo);
        }
        if (bits > 1) {
            Chave grupo = alto(chave);
            NoVeb* filho = clusters.buscar(grupo);
            if (filho == nullptr) {
                filho = new NoVeb(metade);
                clusters.inserir(grupo, filho);
                if (resumo == nullptr) {
                    resumo = new NoVeb(bits - metade);
                }
                resumo->inserir(grupo);
            }
            filho->inserir(baixo(chave));
        }
        maximo = std::max(maximo, chave);
    }

    void remover(Chave chave) {
        if (vazio || chave < minimo || chave > maximo) {
            return;
        }
        if (minimo == maximo) {
            vazio = true;
            return;
        }
        if (bits == 1) {
            minimo = maximo = (chave == 0 ? 1 : 0);
            return;
        }
        if (chave == minimo) {
            // Promove o menor elemento dos clusters para a posicao de minimo.
            Chave primeiro = resumo->minimo;
            chave = juntar(primeiro, clusters.buscar(primeiro)->minimo);
            minimo = chave;
        }
        Chave grupo = alto(chave);
        NoVeb* filho = clusters.buscar(grupo);
        if (filho == nullptr) {
            return;
        }
        filho->remover(baixo(chave));
        if (filho->vazio) {
            delete clusters.retirar(grupo);
            resumo->remover(grupo);
            if (resumo->vazio) {
                delete resumo;
                resumo = nullptr;
                maximo = minimo;
            } else if (chave == maximo) {
                Chave ultimo = resumo->maximo;
                maximo = juntar(ultimo, clusters.buscar(ultimo)->maximo);
            }
        } else if (chave == maximo) {
            maximo = juntar(grupo, filho->maximo);
        }
    }

    // long long comporta todas as chaves de 32 bits e tambem o sentinela -1.
    long long sucessor(Chave chave) const {
        if (vazio || chave >= maximo) {
            return -1;
        }
        if (chave < minimo) {
            return minimo;
        }
        if (bits == 1) {
            return maximo;
        }
        Chave grupo = alto(chave);
        NoVeb* filho = clusters.buscar(grupo);
        if (filho != nullptr && baixo(chave) < filho->maximo) {
            return juntar(grupo, static_cast<Chave>(filho->sucessor(baixo(chave))));
        }
        long long proximo = resumo->sucessor(grupo);
        if (proximo == -1) {
            return -1;
        }
        Chave proximoGrupo = static_cast<Chave>(proximo);
        return juntar(proximoGrupo, clusters.buscar(proximoGrupo)->minimo);
    }

    long long predecessor(Chave chave) const {
        if (vazio || chave <= minimo) {
            return -1;
        }
        if (chave > maximo) {
            return maximo;
        }
        if (bits == 1) {
            return minimo;
        }
        Chave grupo = alto(chave);
        NoVeb* filho = clusters.buscar(grupo);
        if (filho != nullptr && baixo(chave) > filho->minimo) {
            return juntar(grupo, static_cast<Chave>(filho->predecessor(baixo(chave))));
        }
        long long anterior = resumo->predecessor(grupo);
        if (anterior == -1) {
            return minimo;
        }
        Chave grupoAnterior = static_cast<Chave>(anterior);
        return juntar(grupoAnterior, clusters.buscar(grupoAnterior)->maximo);
    }
};

#endif
