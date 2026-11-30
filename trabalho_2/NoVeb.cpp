#include "NoVeb.hpp"

NoVeb::NoVeb(int bits) {
    this->bits = bits;
    this->vazio = true;
    this->minimo = 0;
    this->maximo = 0;
    this->resumo = nullptr;
}

// clusters sao liberados pela propria tabela
NoVeb::~NoVeb() {
    delete resumo;
}

uint32_t NoVeb::alto(uint32_t chave) const {
    return chave >> (bits / 2);
}

uint32_t NoVeb::baixo(uint32_t chave) const {
    return chave & ((1u << (bits / 2)) - 1);
}

uint32_t NoVeb::juntar(uint32_t alto, uint32_t baixo) const {
    return (alto << (bits / 2)) | baixo;
}

void NoVeb::inserir(uint32_t chave) {
    if (vazio) {
        vazio = false;
        minimo = chave;
        maximo = chave;
        return;
    }

    if (chave == minimo || chave == maximo) {
        return;
    }

    if (chave < minimo) {
        uint32_t aux = minimo;
        minimo = chave;
        chave = aux;
    }

    if (chave > maximo) {
        maximo = chave;
    }

    if (bits == 1) {
        return;
    }

    uint32_t a = alto(chave);
    NoVeb* cluster = clusters.buscar(a);

    if (cluster == nullptr) {
        // cluster vazio: so aqui o resumo muda, e inserir no cluster novo e O(1)
        cluster = new NoVeb(bits / 2);
        clusters.inserir(a, cluster);
        if (resumo == nullptr) {
            resumo = new NoVeb(bits / 2);
        }
        resumo->inserir(a);
    }
    cluster->inserir(baixo(chave));
}

void NoVeb::remover(uint32_t chave) {
    if (vazio || chave < minimo || chave > maximo) {
        return;
    }

    if (minimo == maximo) {
        vazio = true;
        return;
    }

    if (bits == 1) {
        if (chave == 0) {
            minimo = 1;
        } else {
            maximo = 0;
        }
        return;
    }

    // removendo o minimo: o menor dos clusters vira o novo minimo
    // e passa a ser ele que sai do cluster
    if (chave == minimo) {
        uint32_t primeiroCluster = resumo->minimo;
        chave = juntar(primeiroCluster, clusters.buscar(primeiroCluster)->minimo);
        minimo = chave;
    }

    uint32_t a = alto(chave);
    NoVeb* cluster = clusters.buscar(a);
    if (cluster == nullptr) {
        return;
    }

    cluster->remover(baixo(chave));

    if (cluster->vazio) {
        delete clusters.retirar(a);
        resumo->remover(a);
        if (resumo->vazio) {
            delete resumo;
            resumo = nullptr;
        }
    }

    if (chave == maximo) {
        if (resumo == nullptr) {
            maximo = minimo;
        } else {
            uint32_t ultimoCluster = resumo->maximo;
            maximo = juntar(ultimoCluster, clusters.buscar(ultimoCluster)->maximo);
        }
    }
}

bool NoVeb::sucessor(uint32_t chave, uint32_t& resposta) const {
    if (vazio || chave >= maximo) {
        return false;
    }
    if (chave < minimo) {
        resposta = minimo;
        return true;
    }
    if (bits == 1) {
        resposta = maximo;
        return true;
    }

    uint32_t a = alto(chave);
    uint32_t b = baixo(chave);
    NoVeb* cluster = clusters.buscar(a);

    if (cluster != nullptr && b < cluster->maximo) {
        uint32_t r;
        cluster->sucessor(b, r);
        resposta = juntar(a, r);
        return true;
    }

    // proximo cluster nao vazio (existe pq chave < maximo)
    uint32_t proximoCluster;
    resumo->sucessor(a, proximoCluster);
    resposta = juntar(proximoCluster, clusters.buscar(proximoCluster)->minimo);
    return true;
}

bool NoVeb::predecessor(uint32_t chave, uint32_t& resposta) const {
    if (vazio || chave <= minimo) {
        return false;
    }
    if (chave > maximo) {
        resposta = maximo;
        return true;
    }
    if (bits == 1) {
        resposta = minimo;
        return true;
    }

    uint32_t a = alto(chave);
    uint32_t b = baixo(chave);
    NoVeb* cluster = clusters.buscar(a);

    if (cluster != nullptr && b > cluster->minimo) {
        uint32_t r;
        cluster->predecessor(b, r);
        resposta = juntar(a, r);
        return true;
    }

    uint32_t clusterAnterior;
    if (resumo->predecessor(a, clusterAnterior)) {
        resposta = juntar(clusterAnterior, clusters.buscar(clusterAnterior)->maximo);
        return true;
    }

    // nenhum cluster antes, entao e o minimo (que nao fica nos clusters)
    resposta = minimo;
    return true;
}
