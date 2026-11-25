#include "hash_table.hpp"
#include "veb.hpp"

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <set>
#include <stdexcept>
#include <vector>

// Os containers de referencia sao usados SOMENTE neste executavel de testes.
void require(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

struct ObjetoTeste {
    int* vivos;
    explicit ObjetoTeste(int* contador) : vivos(contador) { ++*vivos; }
    ~ObjetoTeste() { --*vivos; }
};

void test_memory() {
    int vivos = 0;
    {
        TabelaHash<ObjetoTeste> tabela;
        tabela.inserir(1, new ObjetoTeste(&vivos));
        ObjetoTeste* objeto = tabela.retirar(1);
        require(vivos == 1, "Retirar nao deve apagar o objeto");
        tabela.inserir(2, objeto);
        for (Chave chave = 3; chave < 1000; ++chave) {
            tabela.inserir(chave, new ObjetoTeste(&vivos));
        }
        for (Chave chave = 3; chave < 900; ++chave) {
            delete tabela.retirar(chave);
        }
    }
    require(vivos == 0, "Objetos da tabela nao foram liberados");
}

void test_hash() {
    TabelaHash<std::uint32_t> table;
    require(table.capacidade() == 0, "A tabela vazia nao deve alocar entradas");

    // Forca colisoes no fim do vetor e uma cadeia que cruza a posicao zero.
    std::vector<std::uint32_t> collisions;
    for (std::uint32_t key = 0; collisions.size() < 4; ++key) {
        if ((calcularHash(key) & 7U) == 7U) {
            collisions.push_back(key);
            table.inserir(key, new std::uint32_t(key));
        }
    }
    delete table.retirar(collisions[1]);
    for (std::size_t i : {0U, 2U, 3U}) {
        require(table.buscar(collisions[i]) && *table.buscar(collisions[i]) == collisions[i],
                "Remocao quebrou uma cadeia circular de tentativa linear");
    }
    for (auto key : collisions) {
        delete table.retirar(key);
    }
    require(table.capacidade() == 0, "Entradas vazias nao foram liberadas");

    constexpr std::uint32_t count = 10000;
    for (std::uint32_t key = 0; key < count; ++key) {
        const auto old_capacity = table.capacidade();
        table.inserir(key, new std::uint32_t(key ^ 12345U));
        require(table.capacidade() == old_capacity || table.capacidade() == 8 ||
                table.capacidade() == 2 * old_capacity, "Crescimento nao dobrou a tabela");
        require(table.tamanho() <= table.capacidade() / 2, "Carga excedeu 1/2");
    }
    auto* stable = table.buscar(count - 1);
    std::vector<std::uint32_t> order(count - 1);
    std::iota(order.begin(), order.end(), 0U);
    std::mt19937 generator(2026);
    std::shuffle(order.begin(), order.end(), generator);
    for (auto key : order) {
        const auto old_capacity = table.capacidade();
        auto removed = table.retirar(key);
        require(removed && *removed == (key ^ 12345U), "Valor incorreto na extracao");
        delete removed;
        require(!table.buscar(key), "Chave removida ainda foi encontrada");
        require(table.buscar(count - 1) == stable, "Rehash alterou endereco do objeto");
        require(table.capacidade() == old_capacity || table.capacidade() * 2 == old_capacity,
                "Reducao nao dividiu a capacidade por dois");
        require(table.capacidade() <= 8 * table.tamanho(), "Capacidade deixou de ser linear");
    }
    // Uma chave retirada pode voltar, inclusive reutilizando uma marca REMOVIDA.
    for (std::uint32_t key = 0; key < 100; ++key) {
        table.inserir(key, new std::uint32_t(key));
        require(table.buscar(key) && *table.buscar(key) == key, "Reinsercao falhou");
        delete table.retirar(key);
    }
    delete table.retirar(count - 1);
    require(table.tamanho() == 0 && table.capacidade() == 0, "Tabela nao foi esvaziada");
    require(!table.retirar(0), "Extracao de chave ausente retornou um objeto");
}

void compare_query(const NoVeb& tree, const std::set<std::uint32_t>& reference,
                   std::uint32_t key) {
    const auto upper = reference.upper_bound(key);
    long long expected_successor = -1;
    if (upper != reference.end()) {
        expected_successor = *upper;
    }
    auto lower = reference.lower_bound(key);
    long long expected_predecessor = -1;
    if (lower != reference.begin()) {
        expected_predecessor = *--lower;
    }
    require(tree.sucessor(key) == expected_successor, "Sucessor da vEB incorreto");
    require(tree.predecessor(key) == expected_predecessor, "Predecessor da vEB incorreto");
    require(tree.vazio == reference.empty(), "Estado vazio da vEB incorreto");
    if (!reference.empty()) {
        require(tree.minimo == *reference.begin(), "Minimo da vEB incorreto");
        require(tree.maximo == *reference.rbegin(), "Maximo da vEB incorreto");
    }
}

void test_veb() {
    std::mt19937 generator(81723);
    // Inclui numeros impares de bits para testar high/low assimetricos.
    for (unsigned bits : {1U, 2U, 3U, 4U, 5U, 8U, 16U, 32U}) {
        NoVeb tree(bits);
        std::set<std::uint32_t> reference;
        const auto mask = bits == 32 ? std::numeric_limits<std::uint32_t>::max()
                                    : (std::uint32_t{1} << bits) - 1;
        for (unsigned step = 0; step < 15000; ++step) {
            const auto key = static_cast<std::uint32_t>(generator()) & mask;
            switch (generator() % 4) {
            case 0:
            case 1:
                tree.inserir(key);
                reference.insert(key);
                break;
            case 2:
                tree.remover(key);
                reference.erase(key);
                break;
            default:
                break;
            }
            compare_query(tree, reference, key);
            compare_query(tree, reference, 0);
            compare_query(tree, reference, mask);
        }
        std::vector<std::uint32_t> remaining(reference.begin(), reference.end());
        std::shuffle(remaining.begin(), remaining.end(), generator);
        for (auto key : remaining) {
            tree.remover(key);
            reference.erase(key);
            compare_query(tree, reference, key);
        }
        require(tree.vazio, "vEB nao foi esvaziada");
        tree.inserir(mask);
        tree.inserir(0);
        tree.remover(mask);
        tree.remover(0);
        require(tree.vazio, "Reutilizacao apos esvaziamento falhou");
    }
}

int main() {
    try {
        test_hash();
        test_memory();
        test_veb();
        std::cout << "OK: hash, colisoes, doubling/halving e vEB recursiva\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
