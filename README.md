# Graph_Algorithms

## Requeriments

- [raylib v6.0](https://github.com/raysan5/raylib/releases/tag/6.0)
- [raygui v5.0](https://github.com/raysan5/raygui)
- gcc/c compiler

## About

This reposity was made to implement the codes from my CC Graph Algorithms College Course.

## Estados Visuais de Vértices e Arestas

Este documento descreve os estados visuais utilizados pelo renderizador do projeto (`src/lib/cpp/viz/theme.hpp` e `src/lib/cpp/viz/renderer.cpp`), incluindo cor (nome e código hexadecimal), estilo de linha/borda e espessura.

### Vértices (`NodeVis`)

Todos os vértices possuem raio base de `20.0 px`, texto centralizado em **Branco (`#FFFFFF`)** e borda circular externa na cor **Grafite (`#262A30`)**.

| Estado (`NodeVis`) | Cor de Preenchimento | Hexcode | Borda | Significado |
| :--- | :--- | :---: | :--- | :--- |
| `Unvisited` | Cinza | `#9AA0A6` | Contínua fina (`1.5 px`, `#262A30`) | Vértice ainda não visitado / não descoberto. |
| `Frontier` | Amarelo / Dourado | `#F2C14E` | Contínua fina (`1.5 px`, `#262A30`) | Vértice descoberto e presente na fronteira (fila, pilha ou heap). |
| `Current` | Laranja | `#F26B38` | Contínua espessa (`3.0 px`, `#262A30`) | Vértice atualmente em processamento / expansão. |
| `Finished` | Azul | `#3B82C4` | Contínua fina (`1.5 px`, `#262A30`) | Vértice completamente processado / finalizado. |
| `Result` | Verde | `#2FA66A` | Contínua espessa (`3.0 px`, `#262A30`) | Vértice pertencente ao resultado final (ex.: caminho mínimo). |

---

### Arestas (`EdgeVis`)

Em grafos direcionados com arestas bidirecionais (`u -> v` e `v -> u`), as linhas são desenhadas como curvas quadráticas de Bézier com seta direcional; nos demais casos, como segmentos retos. O estilo tracejado utiliza segmentos de `8.0 px` com espaçamento de `6.0 px`.

| Estado (`EdgeVis`) | Cor | Hexcode | Tipo de Linha | Espessura | Significado |
| :--- | :--- | :---: | :--- | :---: | :--- |
| `Normal` | Cinza médio | `#888888` | Contínua | `2.0 px` | Aresta ainda não examinada. |
| `Examined` | Amarelo / Dourado | `#F2C14E` | Contínua | `4.0 px` | Aresta sendo inspecionada no passo atual. |
| `Candidate` | Amarelo / Dourado | `#F2C14E` | Tracejada | `3.0 px` | Aresta candidata atual (melhor relaxação/chave até o momento). |
| `Tree` | Verde | `#2FA66A` | Contínua | `4.0 px` | Aresta incorporada à árvore de busca / árvore geradora. |
| `Rejected` | Cinza claro | `#C4C7CC` | Tracejada | `1.5 px` | Aresta descartada (não melhora distância ou viola restrição, como no Desvio de Rota). |
| `Back` | Vermelho | `#D94848` | Tracejada | `3.0 px` | Aresta de retorno (indica ciclo em DFS / Ordenação Topológica). |
| `Forward` | Roxo / Violeta | `#8E54E9` | Contínua | `3.0 px` | Aresta de avanço na DFS. |
| `Cross` | Ciano / Turquesa | `#1CA89E` | Contínua | `3.0 px` | Aresta de cruzamento na DFS. |
| `Result` | Verde escuro | `#1B7A4B` | Contínua | `6.0 px` | Aresta pertencente ao resultado final (ex.: caminho mínimo). |
