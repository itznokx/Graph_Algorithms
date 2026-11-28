#include "node.h"
#include "graph.h"
#include "dijkstra.h"
#include <stdio.h>
#include <stdlib.h>

static graph *build_rotas_eusebio_fortaleza(
    node **out_base,
    node **out_rotatoria,
    node **out_av_eusebio,
    node **out_corredor_sul,
    node **out_ponte,
    node **out_posto
) {
    char lbl_0[] = "Base_Centro";
    char lbl_1[] = "Rotatoria_CE040";
    char lbl_2[] = "Avenida_Eusebio";
    char lbl_3[] = "Corredor_Sul";
    char lbl_4[] = "Ponte_Acesso";
    char lbl_5[] = "Posto_Avancado";

    node *v0 = new_node(0, lbl_0);
    node *v1 = new_node(1, lbl_1);
    node *v2 = new_node(2, lbl_2);
    node *v3 = new_node(3, lbl_3);
    node *v4 = new_node(4, lbl_4);
    node *v5 = new_node(5, lbl_5);

    if (!v0 || !v1 || !v2 || !v3 || !v4 || !v5) {
        free(v0);
        free(v1);
        free(v2);
        free(v3);
        free(v4);
        free(v5);
        return nullptr;
    }

    graph *g = create_graph('d');
    if (g == nullptr) {
        return nullptr;
    }

    node *vertices[6] = {v0, v1, v2, v3, v4, v5};
    for (size_t i = 0; i < 6; ++i) {
        if (insert_vertex(g, vertices[i]) != 0) {
            free_graph(g);
            return nullptr;
        }
    }

    if (insert_weighted_edge(g, v0, v1, 4.5f) != 0 ||
        insert_weighted_edge(g, v0, v2, 2.0f) != 0 ||
        insert_weighted_edge(g, v2, v1, 1.5f) != 0 ||
        insert_weighted_edge(g, v2, v3, 6.0f) != 0 ||
        insert_weighted_edge(g, v1, v3, 3.0f) != 0 ||
        insert_weighted_edge(g, v1, v4, 8.5f) != 0 ||
        insert_weighted_edge(g, v3, v4, 2.5f) != 0 ||
        insert_weighted_edge(g, v4, v5, 3.5f) != 0) {
        free_graph(g);
        return nullptr;
    }

    *out_base = v0;
    *out_rotatoria = v1;
    *out_av_eusebio = v2;
    *out_corredor_sul = v3;
    *out_ponte = v4;
    *out_posto = v5;
    return g;
}

static void destroy_all_nodes(node *nodes[], size_t count) {
    for (size_t i = 0; i < count; ++i) {
        if (nodes[i] != nullptr) {
            free_adj(nodes[i]);
            free(nodes[i]->label);
            free(nodes[i]);
            nodes[i] = nullptr;
        }
    }
}

int main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    node *base = nullptr;
    node *rotatoria = nullptr;
    node *av_eusebio = nullptr;
    node *corredor_sul = nullptr;
    node *ponte = nullptr;
    node *posto = nullptr;

    graph *g = build_rotas_eusebio_fortaleza(
        &base, &rotatoria, &av_eusebio, &corredor_sul, &ponte, &posto
    );
    if (g == nullptr) {
        fprintf(stderr, "Falha ao construir o grafo operacional.\n");
        return 1;
    }

    node *all_nodes[6] = {base, rotatoria, av_eusebio, corredor_sul, ponte, posto};

    printf("=== Vertices cadastrados ===\n");
    print_vertexes(g);

    printf("\n=== Arestas e tempos (min) ===\n");
    print_edges(g);

    printf("\n=== Todos os menores caminhos a partir de Base_Centro ===\n");
    dijkstra_result *res = dijkstra_run(g, base);
    if (res != nullptr) {
        dijkstra_print_all(res, g);

        printf("\n=== Destaque: rota ate Posto_Avancado ===\n");
        dijkstra_print_path(res, g, posto);

        dijkstra_free_result(res);
    } else {
        fprintf(stderr, "Falha ao executar Dijkstra.\n");
    }

    free_graph(g);
    destroy_all_nodes(all_nodes, 6);
    return 0;
}