# Trabalho 2 — van Emde Boas

Implementação em **C++17** das operações `INC`, `REM`, `SUC`, `PRE` e `IMP`,
conforme o enunciado. Aceita chaves de `0` a `4294967295`, inclusive, e valores repetidos. Foi compilada e testada com GCC 14.2.0 no Windows/MinGW.

## Compilar e executar

No Linux, com `g++` e GNU Make instalados:

```sh
make build
make run INPUT=testes/teste01.in
```

O programa lê o arquivo indicado por `INPUT` e escreve a resposta no terminal.
O arquivo padrão é `testes/teste01.in`. Os comandos do Makefile são silenciosos,
para não acrescentar texto à saída exigida pelo enunciado.

Também é possível executar `./programa testes/teste01.in` ou fornecer a entrada
por `./programa < testes/teste01.in`. No Windows/MinGW, use `mingw32-make` no
lugar de `make` e `programa.exe` para executar diretamente.

## Por onde começar a leitura

1. `main.cpp`: lê as operações e chama os métodos da árvore.
2. `linear_veb.hpp`: guarda as chaves, suas quantidades e os blocos ordenados.
3. `veb.hpp`: implementa a recursão van Emde Boas usada para localizar os blocos.
4. `hash_table.hpp`: implementa a tabela de dispersão que armazena os ponteiros.

O código usa nomes em português, laços, vetores e ponteiros com `new`/`delete`.
As consultas retornam `long long`: uma chave válida é não negativa, então `-1`
significa que não existe resposta. Esse tipo também comporta a maior chave de
32 bits, `4294967295`. Somente na impressão `-1` vira `inf` ou `-inf`.

## Ideia da implementação

As chaves ficam em pequenos **blocos ordenados**. Cada chave aparece uma única
vez junto de sua quantidade: inserir `7` três vezes gera o par `(7, 3)`.
Remover uma ocorrência diminui esse contador; a chave só sai quando ele chega
a zero.

Cada bloco guarda entre **5 e 20 chaves distintas**. Quando só existe um bloco,
ele pode ter menos de cinco. Os blocos são ligados em ordem por ponteiros
`anterior` e `proximo`.

Por exemplo, com dois blocos:

```text
bloco A: [1, 2, 3, 4, 5] <--> bloco B: [10, 11, 12, 13, 14]
          ^ minimo 1                    ^ minimo 10

indice van Emde Boas: {1, 10}
tabela de blocos:     1 -> bloco A, 10 -> bloco B
```

A vEB guarda apenas o **mínimo de cada bloco**, chamado de representante.
Para localizar `12`, procuramos o maior representante menor ou igual a `12`:
o resultado é `10`, que aponta para o bloco B. Dentro do bloco, uma busca
linear é suficiente porque há no máximo 20 chaves.

As atualizações seguem estas regras:

- Se o mínimo mudar, atualizamos o representante na vEB e na tabela de blocos.
- Se um bloco passar de 20 chaves, dividimos suas chaves em duas metades.
- Se ficar com menos de cinco chaves, juntamos com um vizinho. Se o resultado
  passar de 20, dividimos novamente. Isso também redistribui as chaves.
- Estruturas vazias são apagadas.

## Como funciona a vEB recursiva

`NoVeb`, em `veb.hpp`, guarda mínimo, máximo, clusters e resumo. O mínimo fica
separado dos clusters; o máximo também é mantido para consulta rápida.

Uma chave é separada em duas partes:

- `alto(chave)` escolhe o cluster.
- `baixo(chave)` escolhe o valor dentro daquele cluster.
- `juntar(grupo, valor)` refaz a chave original.

Na raiz, de 32 bits, cada parte tem 16 bits. Por exemplo, `65538` tem parte
alta `1` e parte baixa `2`: `65538 = 1 * 65536 + 2`. Os clusters repetem essa
divisão até o caso base de um bit.

O **resumo** é outra vEB que guarda os números dos clusters não vazios.
Em uma consulta de sucessor, buscamos dentro do cluster atual; se não houver
resposta ali, o resumo encontra o próximo cluster. O predecessor faz o caminho
simétrico. Clusters e resumos só são criados quando necessários.

## Como funciona a tabela hash

`TabelaHash<T>`, em `hash_table.hpp`, usa endereçamento aberto e tentativa
linear. Em uma colisão, tenta a próxima posição do vetor, voltando ao início
quando chega ao fim.

Cada entrada tem um dos três estados:

| Estado | Significado |
| --- | --- |
| `LIVRE` | Posição sem entrada; uma busca pode parar aqui. |
| `OCUPADA` | Contém chave e ponteiro válidos. |
| `REMOVIDA` | A entrada saiu, mas a busca deve continuar porque pode haver colisões adiante. |

Ao inserir, uma posição removida pode ser reaproveitada. Quando as marcas de
remoção chegam a um quarto da capacidade, reconstruímos a tabela para limpar
essas marcas. A ocupação efetiva fica limitada: as posições vivas ocupam no
máximo metade do vetor, e as removidas menos de um quarto após cada operação.

A capacidade começa em oito posições, alocadas na primeira inserção. Ela dobra
antes de a quantidade de entradas ultrapassar metade da capacidade e cai pela
metade quando a quantidade chega a um oitavo, respeitando o mínimo de oito.
Esses limites separados evitam alternar entre dobrar e reduzir a cada operação.
Uma tabela sem entradas libera todo o vetor.

`calcularHash` implementa **simple tabulation hashing**: divide a chave em
quatro bytes e combina com XOR quatro valores de tabelas de 256 posições.
As quatro tabelas são preenchidas com valores pseudoaleatórios de 64 bits,
semeados por `random_device`, e compartilhadas por todas as tabelas hash.

O parâmetro `T` indica o tipo de objeto apontado: a mesma implementação é usada
para `NoVeb` e para `Bloco`. Não usamos uma tabela hash pronta da biblioteca.

## Espaço e tempo

Os blocos são necessários para garantir o **espaço linear**. Apenas criar
clusters sob demanda em uma vEB comum dá um limite de `O(n log w)` espaço.

Usamos blocos de tamanho proporcional a `log w`, com `w = 32` e `log2(w) = 5`.
Para `n` chaves distintas e mais de um bloco, há `O(n / log w)` representantes.
Assim, o índice esparso ocupa `O((n / log w) * log w) = O(n)` espaço. Os blocos
e suas tabelas também ocupam `O(n)`. Com um único bloco, o índice só tem um nó.
As tabelas de tabulação ocupam espaço fixo compartilhado.

| Operação | Tempo |
| --- | --- |
| Inclusão e remoção | Esperado amortizado `O(log w)`. |
| Sucessor e predecessor | Esperado amortizado `O(log w)`. |
| Impressão | `O(k + 1)`, sendo `k` o número de ocorrências impressas. |
| Espaço | `O(n + 1)`, contando também a estrutura vazia. |

A recursão divide o número de bits pela metade a cada nível. Cada operação faz
um número constante de consultas ou alterações nesse índice. Percorrer ou
reorganizar um bloco custa `O(log w)` porque seu tamanho é limitado. Os
redimensionamentos e as limpezas da hash têm custo esperado amortizado constante.

## Estruturas e funções por arquivo

Todos os métodos das estruturas são definidos nos próprios arquivos `.hpp`.

| Arquivo | Estrutura ou função | Responsabilidade |
| --- | --- | --- |
| `main.cpp` | `lerChave` | Converte o texto em inteiro não negativo de 32 bits, verificando os limites. |
| `main.cpp` | `executar` | Lê as linhas, valida os argumentos e executa `INC`, `REM`, `SUC`, `PRE` e `IMP`. |
| `main.cpp` | `main` | Abre o arquivo recebido ou usa a entrada padrão. |
| `linear_veb.hpp` | `Item` | Guarda uma chave e sua quantidade de ocorrências, em 64 bits. |
| `linear_veb.hpp` | `Bloco` | Guarda o vetor ordenado e os ponteiros dos vizinhos. |
| `linear_veb.hpp` | `Bloco::posicao` | Encontra a primeira posição cuja chave é maior ou igual à consulta. |
| `linear_veb.hpp` | `VanEmdeBoas` | Reúne o índice vEB, a tabela de blocos e o primeiro bloco. |
| `linear_veb.hpp` | `localizar` | Encontra o bloco adequado usando os representantes. |
| `linear_veb.hpp` | `atualizarMinimo` | Troca o representante de um bloco quando seu mínimo muda. |
| `linear_veb.hpp` | `dividir` | Separa um bloco em duas metades e registra o novo representante. |
| `linear_veb.hpp` | `apagarBloco` | Retira o bloco da lista e do índice, e libera sua memória. |
| `linear_veb.hpp` | `equilibrar` | Junta dois blocos vizinhos e divide o resultado se necessário. |
| `linear_veb.hpp` | `inserir` / `remover` | Alteram as ocorrências e mantêm os limites dos blocos. |
| `linear_veb.hpp` | `sucessor` / `predecessor` | Consultam uma chave estritamente maior ou menor. |
| `linear_veb.hpp` | `imprimir` | Percorre os blocos e imprime as ocorrências em ordem, separadas por vírgula e espaço. |
| `veb.hpp` | `NoVeb` / construtor | Guardam e inicializam os dados de um nó recursivo. |
| `veb.hpp` | `~NoVeb` | Libera o resumo; a tabela hash libera os clusters automaticamente. |
| `veb.hpp` | `alto` / `baixo` / `juntar` | Separam e recompõem as partes de uma chave. |
| `veb.hpp` | `inserir` / `remover` | Atualizam os clusters, os extremos e o resumo recursivamente. |
| `veb.hpp` | `sucessor` / `predecessor` | Fazem as consultas recursivas, retornando `-1` quando não existe resposta. |
| `hash_table.hpp` | `Chave` | Nome usado para o tipo `std::uint32_t`. |
| `hash_table.hpp` | `calcularHash` | Inicializa a tabulação compartilhada e calcula o hash de uma chave. |
| `hash_table.hpp` | `TabelaHash<T>` / construtor | Guardam as entradas de uma tabela inicialmente vazia. Cópias são desabilitadas. |
| `hash_table.hpp` | `Estado` / `Entrada` | Representam a situação da posição e seus dados. |
| `hash_table.hpp` | `~TabelaHash` | Libera os objetos que ainda pertencem à tabela. |
| `hash_table.hpp` | `colocar` | Insere por tentativa linear, sem redimensionar. |
| `hash_table.hpp` | `redimensionar` | Reconstrói o vetor, reinserindo as entradas vivas. |
| `hash_table.hpp` | `tamanho` / `capacidade` | Informam a quantidade de entradas vivas e o tamanho do vetor. |
| `hash_table.hpp` | `buscar` | Devolve o ponteiro da chave ou `nullptr`. |
| `hash_table.hpp` | `inserir` | Recebe uma chave nova e seu ponteiro, aumentando a capacidade se necessário. |
| `hash_table.hpp` | `retirar` | Retira a entrada, devolve o ponteiro e ajusta ou limpa o vetor. |

**Memória:** `inserir` transfere a responsabilidade de apagar o objeto para a
tabela. `retirar` devolve essa responsabilidade para quem chamou: o ponteiro
deve ser reinserido ou apagado com `delete`. Os ponteiros da lista só conectam
os blocos; quem apaga esses blocos é sua tabela hash. Os vetores liberam seu
próprio armazenamento ao serem destruídos.

## Testes

Como no primeiro trabalho, `make test` executa todos os arquivos `.in` da pasta
`testes/`, compara cada saída com o arquivo `.out` de mesmo nome e mostra um
resultado por arquivo:

```sh
make test
```

```text
OK     testes/teste01.in
OK     testes/teste02.in
OK     testes/teste03.in
OK     testes/teste04.in
OK     testes/teste05.in
OK     testes/teste06.in
OK     testes/teste07.in
OK     testes/teste08.in
```

Se uma saída for diferente, o resultado daquela entrada será `FALHOU`. Os
outros arquivos continuam sendo executados. Ao final, se algum teste falhar,
o comando termina com código de erro. Uma nova entrada pode ser adicionada
criando um par de arquivos, por exemplo `testes/teste09.in` e `testes/teste09.out`.

Para executar somente um arquivo e ver a saída completa do programa:

```sh
make run INPUT=testes/teste03.in
```

Os testes internos e aleatórios ficam em um comando separado:

```sh
make test-extra
```

No Windows, use `mingw32-make test` e `mingw32-make test-extra`. A variável
`PYTHON` usa `python` no Windows e `python3` no Linux; pode ser redefinida,
por exemplo com `make test PYTHON=python3.12`. É necessário Python 3.9 ou
superior para os testes. O programa principal precisa apenas do compilador C++.

O primeiro trabalho faz a comparação com `diff` em um laço do shell. Aqui, a
comparação usa Python para manter o mesmo comando e o mesmo formato de saída
também no Windows, sem depender de Bash ou `diff`. A comparação preserva os
espaços e as linhas em branco, normalizando apenas as terminações LF/CRLF.

`testes/estruturas.cpp` verifica a hash e a recursão vEB. No modo completo,
`testes/validar.py` também compara o programa com um multiconjunto de referência
em 120 mil operações aleatórias, incluindo extremos de 32 bits, duplicatas,
reorganização e esvaziamento dos blocos. As estruturas prontas de referência
são usadas somente nesses arquivos de teste.

| Arquivo | Funções auxiliares de teste |
| --- | --- |
| `testes/estruturas.cpp` | `require` verifica condições; `test_hash` testa colisões e redimensionamentos; `ObjetoTeste` e `test_memory` verificam a liberação dos objetos; `compare_query` compara respostas com `std::set`; `test_veb` testa atualizações recursivas; `main` executa os testes. |
| `testes/validar.py` | `run_program` executa o programa; `reference_output` calcula a resposta esperada; `compare` compara as saídas; `random_operations` gera operações; `test_reorganizations` testa os blocos; `test_invalid_input` verifica erros; `main` organiza os testes. |
