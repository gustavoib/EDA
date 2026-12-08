# Estruturas de Dados Avançadas - Trabalho 02 - van Emde Boas

## Equipe

Bruna Gomes Carneiro (537993) 
Diego Caracas Mendes (542564) 
João Gustavo Irineu Braga (538609)

## Descrição

- **Linguagem de programação utilizada:** C++17 (g++ 13.3)
- Para compilar: `make build`. Para rodar: `make run INPUT=arquivo.in`. O `make test` roda os testes da pasta `testes`.

Para ter espaço linear usamos indireção, como visto em aula. As chaves ficam em blocos de 5 a 20 chaves distintas (5 = log w) ligados numa lista em ordem, e a vEB guarda só o menor elemento de cada bloco. Cada chave é guardada uma vez com a sua quantidade de ocorrências.

Para achar o bloco de uma chave usamos o predecessor na vEB e depois a tabela `blocos`. Quando um bloco passa de 20 chaves ele é dividido em dois, e quando fica com menos de 5 é unido com o vizinho (e dividido de novo se ficar grande demais).

Como são O(n / log w) blocos e a vEB com hash usa O(log w) por elemento, o espaço total fica O(n). As operações fazem um número constante de operações na vEB, que custam O(log w), mais uma busca linear dentro de um bloco, que também é O(log w).

- **Estruturas:**
  - **TabelaHash:**
    - Definida e implementada em `TabelaHash.hpp` (é template, por isso fica tudo no .hpp)
    - Tabela de dispersão com endereçamento aberto e tentativa linear. Usada para os clusters da vEB e para os blocos
    - A struct `Entrada` guarda `chave`, `valor` e `estado` (`LIVRE`, `OCUPADA` ou `REMOVIDA`). A posição removida é marcada em vez de liberada para não quebrar a busca das chaves que vêm depois dela
    - O campo `entradas` é o vetor da tabela
    - Os campos `quantidade` e `removidas` contam as posições ocupadas e removidas
    - A função `buscar()` retorna o valor de uma chave ou `nullptr`
    - A função `inserir()` insere uma chave nova. Quando ocupadas + removidas passaria da metade da capacidade, a tabela dobra (table doubling) se mais de 1/3 estiver ocupado, ou só é reconstruída no mesmo tamanho para limpar as removidas
    - A função `retirar()` tira a chave da tabela e devolve o valor sem dar delete. Se ficar menos de 1/8 ocupado, a capacidade cai pela metade (table halving). Se ficar vazia, o vetor é liberado
    - A função `tamanho()` retorna a quantidade de elementos e `capacidade()` o tamanho do vetor
    - A função `posicaoDaChave()` faz a tentativa linear e retorna a posição da chave ou -1
    - A função `colocar()` põe o par na primeira posição livre ou removida
    - A função `redimensionar()` cria o vetor com a nova capacidade e reinsere os elementos
    - O destrutor dá delete nos valores que estão na tabela

  - **Hash:**
    - Declarada em `TabelaHash.hpp` e implementada em `TabelaHash.cpp`
    - `tabelasHash[4][256]` são as tabelas de valores aleatórios, as mesmas para todas as tabelas hash
    - A função `inicializarTabelasHash()` sorteia os valores
    - A função `calcularHash()` faz o simple tabulation hashing: separa a chave em 4 partes de 8 bits e faz o XOR dos valores das 4 tabelas

  - **NoVeb:**
    - Definida em `NoVeb.hpp` e implementada em `NoVeb.cpp`
    - Estrutura van Emde Boas recursiva. O mínimo não é inserido nos clusters
    - O campo `bits` é o tamanho do universo em bits (32, 16, 8, 4, 2, 1)
    - O campo `vazio` indica se a estrutura está vazia
    - Os campos `minimo` e `maximo` são o menor e o maior elemento
    - O campo `resumo` é a vEB com os números dos clusters não vazios (`nullptr` se não tem cluster)
    - O campo `clusters` é a tabela hash que leva o número do cluster até a vEB dele. Só existem clusters não vazios
    - As funções `alto()`, `baixo()` e `juntar()` separam a chave em número do cluster e posição dentro dele, e juntam de volta
    - A função `inserir()` insere uma chave. Se o cluster dela não existe, ele é criado e o número dele vai para o resumo
    - A função `remover()` remove uma chave. Se for o mínimo, o menor elemento dos clusters passa a ser o mínimo. Clusters e resumo vazios são apagados
    - As funções `sucessor()` e `predecessor()` retornam `false` quando não existe resposta. Primeiro olham o cluster da chave e, se a resposta não estiver lá, usam o resumo para achar o próximo (ou anterior) cluster não vazio

  - **Item:**
    - Definida em `VebLinear.hpp`
    - Guarda a `chave` e a `quantidade` de ocorrências

  - **Bloco:**
    - Definida em `VebLinear.hpp` e implementada em `VebLinear.cpp`
    - O campo `itens` é o vetor de `Item` em ordem crescente
    - Os campos `anterior` e `proximo` são os blocos vizinhos na lista
    - A função `menor()` retorna a menor chave do bloco
    - A função `posicao()` retorna a primeira posição com chave maior ou igual à chave dada

  - **VebLinear:**
    - Definida em `VebLinear.hpp` e implementada em `VebLinear.cpp`
    - É a estrutura usada no `main`
    - As constantes `TAM_MIN` e `TAM_MAX` são o tamanho mínimo e máximo dos blocos
    - O campo `indice` é a `NoVeb` de 32 bits com o menor elemento de cada bloco
    - O campo `blocos` é a tabela hash que leva esse menor elemento até o bloco
    - O campo `primeiro` é o primeiro bloco da lista
    - A função `localizar()` retorna o bloco onde a chave está ou deveria estar
    - As funções `adicionarRepresentante()` e `removerRepresentante()` colocam e tiram o menor elemento do bloco da vEB e da tabela
    - A função `dividir()` passa a segunda metade de um bloco para um bloco novo
    - A função `unirComProximo()` junta um bloco com o próximo
    - A função `apagarBloco()` tira um bloco da lista e libera a memória
    - A função `inserir()` adiciona uma ocorrência da chave
    - A função `remover()` remove uma ocorrência da chave, se ela existir
    - As funções `sucessor()` e `predecessor()` procuram no bloco da chave e, se não acharem, pegam do bloco seguinte ou anterior
    - A função `imprimir()` percorre os blocos imprimindo cada chave quantas vezes ela aparece

  - **main:**
    - Definida em `main.cpp`
    - Lê o arquivo de entrada e executa as operações `INC`, `REM`, `SUC`, `PRE` e `IMP`
