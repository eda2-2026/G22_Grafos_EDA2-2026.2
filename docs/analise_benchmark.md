## Desempenho — DFS × BFS × BFS bidirecional

Medições feitas com `src/benchmark.c`, sobre mapas gerados com semente fixa.
Para cada tamanho de cidade (de 10 mil a 1 milhão de esquinas) e cada taxa de
alagamento (0, 10, 20 e 30%), sorteamos 50 pares base→paciente **com rota** e
até 10 pares **isolados**, e rodamos as três buscas em cada par. A métrica
principal é **esquinas visitadas**, que é determinística (não depende da
máquina); o tempo e o tamanho da rota completam o quadro.

### Esquinas visitadas

![Esquinas visitadas por taxa de alagamento](resultados/graficos/visitados.png)

Nos pares com rota, a **BFS bidirecional visita menos esquinas** que a BFS e a
DFS em todos os tamanhos e taxas — tipicamente de **30 a 40% menos**. A 1 milhão
de esquinas sem alagamento, a BFS visita ≈ 478 mil esquinas e a bidirecional
≈ 327 mil; a 30% de alagamento, ≈ 288 mil contra ≈ 182 mil. É o ganho previsto:
a BFS comum explora um "losango" em torno da base, enquanto a bidirecional
explora dois losangos de metade do raio, cobrindo menos área. As três curvas
são retas em escala log-log, confirmando o custo **O(V)** no pior caso (na
grade, E ≤ 4V).

### Qualidade da rota: a DFS acha, mas longa

![Tamanho da rota e paciente isolado](resultados/graficos/destaques.png)

A **BFS e a bidirecional sempre devolvem a mesma rota mínima** (mesmo número de
quarteirões). A **DFS acha uma rota, mas muito pior**: a 1 milhão de esquinas
sem alagamento, a rota da DFS tem ≈ 155 mil esquinas contra **635** da BFS — cerca
de **245× mais longa**. Para uma ambulância, isso é a diferença entre atravessar
a cidade e dar voltas por ela. Por isso a DFS é só o *baseline a vencer*.

### Paciente isolado: o pior caso

Quando o paciente está numa região cercada de alagamento, não há rota — e provar
isso é o pior caso das buscas. A DFS e a BFS precisam **varrer todo o componente
alcançável** antes de concluir: a 1 milhão de esquinas e 20% de alagamento, as
duas visitam ≈ 532 mil esquinas. A **bidirecional resolve quase de imediato**:
ela para assim que *uma* das fronteiras se esgota, e a bolha do paciente isolado
costuma ser pequena — ela visitou apenas **≈ 4 esquinas** no mesmo caso. É o
resultado mais forte do experimento (gráfico à direita, em escala log).

### Tempo

![Tempo por consulta](resultados/graficos/tempo.png)

O tempo por consulta acompanha o número de esquinas visitadas e cresce
linearmente com V (O(V)), como esperado. Os valores absolutos dependem da
máquina, mas a ordem entre as buscas segue a de esquinas visitadas: a
bidirecional é a mais rápida nos pares com rota, e dispara na frente no caso do
paciente isolado.

### Conclusão: qual busca o SAMU deveria usar

A **BFS bidirecional** é a melhor escolha para o roteador de emergência: devolve
sempre a rota mais curta (igual à BFS), visita menos esquinas no caminho e, no
pior caso — o paciente isolado —, descobre que não há rota quase na hora, em vez
de varrer a cidade inteira. A BFS comum é uma segunda opção correta mas mais
cara; a DFS serve só como baseline, porque a rota que ela encontra é longa
demais para uma ambulância. As três garantem O(V) no pior caso; a diferença está
em **quanto da cidade cada uma explora**.
