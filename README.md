# Grafo_RotaDeEmergencia

**Disciplina:** Estruturas de Dados 2 (EDA2) — 2026.2<br>
**Professor:** Maurício Serrano<br>
**Trabalho:** T4 — Grafos<br>
**Repositório:** [eda2-2026/G22_Grafos_EDA2-2026.2](https://github.com/eda2-2026/G22_Grafos_EDA2-2026.2)

## Alunos

| Matrícula | Nome |
| -- | -- |
| 222006354 | Anna Clara Cardoso Evangelista Brandão |
| 222006230 | Esdras de Sousa Nogueira |

## Vídeo de apresentação

[![Assista ao vídeo de apresentação](https://img.youtube.com/vi/ZLDJuaj0k9U/hqdefault.jpg)](https://www.youtube.com/watch?v=ZLDJuaj0k9U)

▶️ **[Assista no YouTube](https://www.youtube.com/watch?v=ZLDJuaj0k9U)**

## Descrição do projeto

Em dia de chuva forte, ruas alagam e uma ambulância precisa achar, em segundos, um caminho da base até o paciente que desvie dos pontos bloqueados. Se um novo alagamento aparece durante o trajeto, a rota precisa ser recalculada na hora.

O projeto modela uma cidade em grade como um **grafo**: cada esquina é um vértice, cada quarteirão transitável é uma aresta e cada alagamento bloqueia uma esquina (e todas as suas arestas). Sobre esse grafo, implementamos e comparamos três algoritmos de busca:

| Algoritmo | Papel no projeto | Garante a menor rota? |
| -- | -- | -- |
| **DFS** (pilha explícita) | Baseline: acha *uma* rota qualquer | Não |
| **BFS** | Menor rota em número de quarteirões, explorando a cidade em camadas | Sim |
| **BFS bidirecional** | Melhoria: busca a partir da base e do paciente ao mesmo tempo, expandindo sempre a fronteira menor, e para quando as duas se encontram | Sim |

O que foi feito neste repositório:

- **Grafo implícito em grade** (`src/mapa.c`): os vizinhos de cada esquina são calculados na hora, sem lista de adjacência. Usa memória O(V) (1 byte por esquina) e comporta cidades com milhões de esquinas.
- **Fila FIFO em vetor** (`src/fila.c`), com operações O(1), usada pelas duas BFS.
- **As três buscas** (`src/busca.c` e `src/dfs.c`), com a mesma interface (`busca.h`) e a mesma forma de contar esquinas visitadas, para a comparação ser justa.
- **CLI** (`src/rota.c`) que calcula a rota, desenha o mapa em ASCII e **replaneja** quando um novo alagamento é informado durante o trajeto.
- **Gerador de mapas fictícios** (`tools/gerador.c`) com semente fixa: a mesma semente gera sempre o mesmo mapa.
- **Testes de corretude** (`test/`): 16 testes do módulo de mapa e 20 das buscas. Entre outras coisas, conferem que BFS e BFS bidirecional devolvem rotas do mesmo tamanho mínimo e que toda rota passa só por esquinas livres e vizinhas.
- **Benchmark** (`src/benchmark.c` e `resultados/graficos/plot.py`): compara as três buscas em cidades de 10 mil a 1 milhão de esquinas, com 0%, 10%, 20% e 30% de alagamento.

Os dados são **fictícios**, gerados pelo próprio projeto.

## Guia de instalação

### Dependências do projeto

- **GCC** com suporte a C11 (testado com GCC 13)
- **GNU Make**
- **Python** 3.10 ou superior com **matplotlib** (só para gerar os gráficos do benchmark)
- **Valgrind** (opcional, para checar vazamentos de memória)

No Windows com MinGW, use **`mingw32-make`** no lugar de `make` e rode os programas com `.\rota` em vez de `./rota` (o mesmo vale para `gerador`, `benchmark` e os testes). Os comandos abaixo também funcionam no WSL (Ubuntu) sem nenhuma mudança.

```bash
sudo apt install build-essential valgrind python3-pip
pip install matplotlib
```

### Como executar o projeto

**1. Compilar**

```bash
make            # gera ./rota, ./gerador e ./benchmark
```

**2. Gerar um mapa fictício**

```bash
# 50 x 50 esquinas, 20% alagadas, semente 42 (mesma semente = mesmo mapa)
./gerador 50 50 20 42 > dados/mapa_50x50.txt
```

No arquivo do mapa, a primeira linha é `LINHAS COLUNAS`; depois vem a grade, com `.` para rua livre e `#` para esquina alagada.

**3. Calcular uma rota**

```bash
# coordenadas no formato LINHA,COLUNA, começando em 0
./rota dados/mapa_20x20.txt --base 0,0 --paciente 19,19 --algo bibfs
```

| Opção | O que faz |
| -- | -- |
| `--base L,C` | Esquina da base da ambulância (obrigatória) |
| `--paciente L,C` | Esquina do paciente (obrigatória) |
| `--algo` | `bfs` (padrão), `bibfs` (BFS bidirecional) ou `dfs` |
| `--alagar L,C` | Novo alagamento durante o trajeto; pode repetir |
| `--sem-mapa` | Não desenha o mapa (mapas com mais de 120 colunas nunca são desenhados) |

A saída mostra o tamanho da rota em quarteirões, quantas esquinas a busca visitou e o tempo. No desenho, `B` é a base, `P` o paciente, `*` a rota e `#` os alagamentos. O programa termina com código 0 se achou rota e 2 se o paciente está isolado.

**4. Simular um novo alagamento durante o trajeto**

```bash
./rota dados/mapa_20x20.txt --base 0,0 --paciente 19,19 --algo bibfs --alagar 0,19 --alagar 18,10
```

Os alagamentos são aplicados um por vez. Se a esquina alagada não está na rota atual, a rota continua válida e nada é recalculado; se está, a busca roda de novo.

**5. Rodar os testes**

```bash
make test
valgrind --leak-check=full ./test_busca
```

**6. Rodar o benchmark e gerar os gráficos**

```bash
./benchmark                         # cidades de 100x100 a 1000x1000 (cerca de 1 min e meio)
./benchmark grande                  # inclui 2000x2000 = 4 milhões de esquinas (bem mais demorado)
python3 resultados/graficos/plot.py
```

Rode os dois comandos a partir da raiz do projeto. Os resultados vão para `resultados/benchmark.csv` e os gráficos para `resultados/graficos/`. Para medir tempo com menos ruído, feche outros programas antes de rodar.

## Capturas de tela

**Rota encontrada pela BFS bidirecional**

![Rota encontrada pela BFS bidirecional](docs/imagens/rota_bibfs.png)

**Replanejamento: um alagamento fora da rota (mantida) e outro que a bloqueia (recalculada)**

![Replanejamento da rota](docs/imagens/replanejamento.png)

**Paciente isolado: a BFS bidirecional descobre que não há rota visitando só 4 esquinas (a BFS comum visita 91)**

![Paciente isolado](docs/imagens/paciente_isolado.png)

## Conclusões

**A BFS bidirecional é a busca que o roteador de emergência deveria usar.** Ela devolve sempre a menor rota, igual à BFS, visita cerca de um terço a menos de esquinas e, quando o paciente está isolado, descobre isso quase na hora. A análise completa está em [`docs/analise_benchmark.md`](docs/analise_benchmark.md).

**Esquinas visitadas.** Nos pares com rota, a bidirecional visitou de 26% a 37% menos esquinas que a BFS em todos os tamanhos e taxas de alagamento. Com 1 milhão de esquinas sem alagamento, foram cerca de 327 mil contra 478 mil. A teoria, numa grade aberta, previa metade. O ganho medido é menor porque os pares são sorteados: perto da borda do mapa ou de alagamentos, a área que cada busca consegue explorar fica cortada.

![Esquinas visitadas](resultados/graficos/visitados.png)

**Qualidade da rota.** BFS e bidirecional devolveram rotas do mesmo tamanho mínimo em todos os pares. A DFS acha uma rota, mas muito longa: com 1 milhão de esquinas, cerca de 155 mil esquinas contra 636 da BFS, ou seja, quase 245 vezes maior. Para uma ambulância, isso a descarta.

**Paciente isolado (o pior caso).** Para provar que não há rota, a BFS e a DFS precisam varrer toda a região alcançável a partir da base: cerca de 532 mil esquinas com 1 milhão de esquinas e 20% de alagamento. A bidirecional para assim que *uma* das duas fronteiras se esgota. Como a região em volta do paciente isolado costuma ser pequena, ela visitou só 4 esquinas no mesmo caso.

![Rota da DFS e paciente isolado](resultados/graficos/destaques.png)

**Tempo.** O tempo por consulta cresce linearmente com V, como esperado para O(V). A DFS é a mais rápida por consulta, mas a rota que ela devolve é inútil para uma ambulância. Entre as buscas que garantem a menor rota, a bidirecional foi mais rápida que a BFS em 11 dos 12 cenários com alagamento. Sem alagamento, ficou um pouco mais lenta em todos os tamanhos, provavelmente porque, com duas buscas, usa o dobro de memória e aproveita menos o cache do processador. A vantagem clara dela está nas esquinas visitadas e no caso do paciente isolado, não no tempo bruto.

![Tempo por consulta](resultados/graficos/tempo.png)

**Limitações:**

- Todo quarteirão custa 1. Ruas com tempos de trajeto diferentes (avenida × rua estreita, trânsito) pedem algoritmos com pesos, como **Dijkstra** ou **A\***.
- A cidade é uma grade regular. Ruas de mão única e cruzamentos irregulares não estão modelados.
- Os mapas são fictícios, com alagamentos espalhados ao acaso. Numa cidade real, os alagamentos se concentram em regiões baixas, o que muda o formato das áreas isoladas.
- Os tempos dependem da máquina e variam entre execuções. Por isso a métrica principal é o número de esquinas visitadas, que é sempre o mesmo para a mesma semente.

## Referências

- CORMEN, T. H. et al. *Introduction to Algorithms*. 3. ed. MIT Press, 2009. Cap. 22 — Elementary Graph Algorithms (BFS e DFS).
- KLEINBERG, J.; TARDOS, É. *Algorithm Design*. Pearson, 2005. Cap. 3 — Graphs.
- RUSSELL, S.; NORVIG, P. *Artificial Intelligence: A Modern Approach*. 3. ed. Prentice Hall, 2010. Seção 3.4.6 — Bidirectional search.
- WEISS, M. A. *Data Structures and Algorithm Analysis in C++*. 3. ed. Addison Wesley, 2006. Cap. 9 — Graph Algorithms.
- MARSAGLIA, G. Xorshift RNGs. *Journal of Statistical Software*, v. 8, n. 14, 2003 (gerador de números aleatórios usado nos mapas).
- Material da disciplina Estruturas de Dados 2 — UnB, 2026.2.