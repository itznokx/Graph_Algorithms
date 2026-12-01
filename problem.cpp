// Bibliotecas padrão do C++ necessárias para entrada/saída, vetores, fila de prioridade, limites numéricos e pares de valores
#include <iostream>
#include <vector>
#include <queue>
#include <limits>
#include <utility>

using namespace std; // Evita prefixar tipos e funções da biblioteca padrão com std::

// Define INF como o maior valor inteiro possível para representar distância/custo inicialmente desconhecido
const int INF = numeric_limits<int>::max();

// Estrutura que representa uma estrada (aresta) saindo de uma cidade:
// 'destino' é a cidade vizinha alcançada e 'custo' é o valor do pedágio nessa estrada
struct Aresta {
    int destino;
    int custo;
};

// Calcula o menor custo total de pedágio partindo da cidade K até o destino (C - 1),
// obedecendo a restrição de que, se entrar na rota de serviço (0 até C - 2), só pode ir para u + 1
int menorCustoPedagio(int N, int C, int K, const vector<vector<Aresta>>& grafo) {
    // Vetor de menores custos acumulados até cada cidade; todas começam com INF
    vector<int> dist(N, INF);

    // Min-heap (fila de prioridade mínima) armazenando pares {custoAtual, cidade},
    // mantendo sempre no topo o par com menor custo acumulado
    priority_queue<pair<int, int>, vector<pair<int, int>>, greater<pair<int, int>>> pq;

    // A cidade K (onde o veículo foi consertado) começa com custo acumulado 0
    dist[K] = 0;
    pq.push({0, K});

    // Processa enquanto houver estados pendentes na fila de prioridade
    while (!pq.empty()) {
        // Extrai o menor custo acumulado e a cidade correspondente do topo da fila
        int custoAtual = pq.top().first;
        int u = pq.top().second;
        pq.pop(); // Remove o elemento processado da fila

        // Se já existe um caminho mais barato conhecido para 'u', ignora esta entrada obsoleta
        if (custoAtual > dist[u]) {
            continue;
        }

        // Como a fila sempre extrai o menor custo primeiro, ao alcançar o destino (C - 1)
        // com um custo válido, já temos o menor custo total possível
        if (u == C - 1) {
            return custoAtual;
        }

        // Percorre todas as estradas que saem da cidade 'u'
        for (const auto& aresta : grafo[u]) {
            int v = aresta.destino; // Cidade vizinha
            int peso = aresta.custo;  // Custo do pedágio da estrada u -> v

            // Restrição da rota de serviço: se 'u' está antes do destino na rota (0 a C - 2),
            // o veículo é obrigado a seguir exatamente para a próxima cidade da rota (u + 1)
            if (u < C - 1 && v != u + 1) {
                continue;
            }

            // Relaxação da aresta: verifica se ir de 'u' para 'v' melhora o menor custo de 'v'
            if (dist[u] != INF && dist[u] + peso < dist[v]) {
                dist[v] = dist[u] + peso;
                pq.push({dist[v], v}); // Insere o novo custo atualizado na fila
            }
        }
    }

    // Caso o laço termine sem retorno antecipado, devolve o menor custo registrado para o destino
    return dist[C - 1];
}

int main() {
    // Desativa a sincronização com stdio e desassocia cin de cout para acelerar a leitura/escrita
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    // N: número de cidades (0 a N-1)
    // M: número de estradas
    // C: número de cidades na rota de serviço (0, 1, ..., C-1)
    // K: cidade onde o veículo foi consertado e retoma o trajeto
    int N, M, C, K;

    // Lê múltiplos casos de teste até encontrar o fim ou a linha com quatro zeros
    while (cin >> N >> M >> C >> K) {
        if (N == 0 && M == 0 && C == 0 && K == 0) {
            break; // Condição de parada definida pelo problema
        }

        // Cria a lista de adjacência do grafo com N cidades
        vector<vector<Aresta>> grafo(N);

        // Lê as M estradas do caso de teste
        for (int i = 0; i < M; ++i) {
            int u, v, p;
            cin >> u >> v >> p;

            // Como as estradas são de mão dupla (grafo não direcionado), adiciona nos dois sentidos
            grafo[u].push_back({v, p});
            grafo[v].push_back({u, p});
        }

        // Calcula e imprime o custo mínimo total de pedágio para o caso de teste atual
        cout << menorCustoPedagio(N, C, K, grafo) << "\n";
    }

    return 0;
}
