#include "graph.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int graph_has_vertex(const graph *g, const node *n) {
    if (g == nullptr || n == nullptr) {
        return 0;
    }
    const listnode *curr = g->vertex_list;
    while (curr != nullptr) {
        if (curr->actual == n) {
            return 1;
        }
        curr = curr->next;
    }
    return 0;
}

static void graph_detach_vertex(graph *g, const node *target) {
    if (g == nullptr || target == nullptr) {
        return;
    }
    listnode *curr = g->vertex_list;
    listnode *prev = nullptr;
    while (curr != nullptr) {
        if (curr->actual == target) {
            if (prev == nullptr) {
                g->vertex_list = curr->next;
            } else {
                prev->next = curr->next;
            }
            free(curr);
            return;
        }
        prev = curr;
        curr = curr->next;
    }
}

static void graph_remove_edges_with_node(graph *g, const node *target) {
    if (g == nullptr || target == nullptr) {
        return;
    }
    listedge *curr = g->edge_list;
    listedge *prev = nullptr;
    while (curr != nullptr) {
        int hit = (curr->edge != nullptr) &&
                  (curr->edge->from == target || curr->edge->to == target);
        if (hit) {
            listedge *del = curr;
            if (prev == nullptr) {
                g->edge_list = curr->next;
            } else {
                prev->next = curr->next;
            }
            curr = curr->next;
            free(del->edge);
            free(del);
        } else {
            prev = curr;
            curr = curr->next;
        }
    }
}

static int graph_add_one_way(graph *g, node *a, node *b, TYPE_W weight) {
    if (g == nullptr || a == nullptr || b == nullptr || weight < 0.0f) {
        return -1;
    }
    if (!graph_has_vertex(g, a) && insert_vertex(g, a) != 0) {
        return -1;
    }
    if (!graph_has_vertex(g, b) && insert_vertex(g, b) != 0) {
        return -1;
    }

    listedge *ecurr = g->edge_list;
    while (ecurr != nullptr) {
        if (ecurr->edge != nullptr && ecurr->edge->from == a && ecurr->edge->to == b) {
            ecurr->edge->weight = weight;
            return 0;
        }
        ecurr = ecurr->next;
    }

    edge *e = malloc(sizeof(edge));
    if (e == nullptr) {
        return -1;
    }
    e->from = a;
    e->to = b;
    e->weight = weight;

    listedge *le = malloc(sizeof(listedge));
    if (le == nullptr) {
        free(e);
        return -1;
    }
    le->edge = e;
    le->next = g->edge_list;
    g->edge_list = le;

    if (get_neighbour_by_value(a, b->val) == nullptr) {
        insert_neighbour(a, b);
    }
    return 0;
}

static int graph_remove_one_way(graph *g, node *a, node *b) {
    if (g == nullptr || a == nullptr || b == nullptr) {
        return -1;
    }
    int removed = 0;

    listedge *curr = g->edge_list;
    listedge *prev = nullptr;
    while (curr != nullptr) {
        if (curr->edge != nullptr && curr->edge->from == a && curr->edge->to == b) {
            if (prev == nullptr) {
                g->edge_list = curr->next;
            } else {
                prev->next = curr->next;
            }
            free(curr->edge);
            free(curr);
            removed = 1;
            break;
        }
        prev = curr;
        curr = curr->next;
    }

    if (remove_neighbour_by_value(a, b->val) == 0) {
        removed = 1;
    }
    return removed ? 0 : -1;
}

graph *create_graph(char type) {
    if (type != 'd' && type != 'u') {
        return nullptr;
    }
    graph *g = malloc(sizeof(graph));
    if (g == nullptr) {
        return nullptr;
    }
    g->type = type;
    g->vertex_list = nullptr;
    g->edge_list = nullptr;
    return g;
}

int insert_vertex(graph *g, node *n) {
    if (g == nullptr || n == nullptr) {
        return -1;
    }
    if (graph_has_vertex(g, n)) {
        return 0;
    }
    listnode *item = malloc(sizeof(listnode));
    if (item == nullptr) {
        return -1;
    }
    item->actual = n;
    item->next = g->vertex_list;
    g->vertex_list = item;
    return 0;
}

int remove_vertex_by_value(graph *g, TYPE_VAL v) {
    if (g == nullptr) {
        return -1;
    }
    listnode *curr = g->vertex_list;
    while (curr != nullptr) {
        if (curr->actual != nullptr && curr->actual->val == v) {
            node *target = curr->actual;
            graph_remove_edges_with_node(g, target);
            graph_detach_vertex(g, target);
            return 0;
        }
        curr = curr->next;
    }
    return -1;
}

int remove_vertex_by_label(graph *g, char *l) {
    if (g == nullptr || l == nullptr) {
        return -1;
    }
    listnode *curr = g->vertex_list;
    while (curr != nullptr) {
        if (curr->actual != nullptr && curr->actual->label != nullptr &&
            strcmp(curr->actual->label, l) == 0) {
            node *target = curr->actual;
            graph_remove_edges_with_node(g, target);
            graph_detach_vertex(g, target);
            return 0;
        }
        curr = curr->next;
    }
    return -1;
}

int insert_edge(graph *g, node *a, node *b) {
    return insert_weighted_edge(g, a, b, 1.0f);
}

int insert_weighted_edge(graph *g, node *a, node *b, TYPE_W weight) {
    if (g == nullptr || a == nullptr || b == nullptr || weight < 0.0f) {
        return -1;
    }
    if (graph_add_one_way(g, a, b, weight) != 0) {
        return -1;
    }
    if (g->type == 'u' && a != b) {
        if (graph_add_one_way(g, b, a, weight) != 0) {
            return -1;
        }
    }
    return 0;
}

int remove_edge(graph *g, node *a, node *b) {
    if (g == nullptr || a == nullptr || b == nullptr) {
        return -1;
    }
    int r1 = graph_remove_one_way(g, a, b);
    int r2 = 0;
    if (g->type == 'u' && a != b) {
        r2 = graph_remove_one_way(g, b, a);
    }
    return (r1 == 0 || r2 == 0) ? 0 : -1;
}

int remove_edge_by_value(graph *g, node *a, TYPE_VAL v) {
    if (g == nullptr || a == nullptr) {
        return -1;
    }
    listnode *curr = a->adj;
    while (curr != nullptr) {
        if (curr->actual != nullptr && curr->actual->val == v) {
            return remove_edge(g, a, curr->actual);
        }
        curr = curr->next;
    }
    return -1;
}

int remove_edge_by_label(graph *g, node *a, char *l) {
    if (g == nullptr || a == nullptr || l == nullptr) {
        return -1;
    }
    listnode *curr = a->adj;
    while (curr != nullptr) {
        if (curr->actual != nullptr && curr->actual->label != nullptr &&
            strcmp(curr->actual->label, l) == 0) {
            return remove_edge(g, a, curr->actual);
        }
        curr = curr->next;
    }
    return -1;
}

int remove_edge_value_to_value(graph *g, TYPE_VAL a, TYPE_VAL b) {
    if (g == nullptr) {
        return -1;
    }
    node *na = nullptr;
    node *nb = nullptr;
    const listnode *curr = g->vertex_list;
    while (curr != nullptr) {
        if (curr->actual != nullptr) {
            if (curr->actual->val == a) {
                na = curr->actual;
            }
            if (curr->actual->val == b) {
                nb = curr->actual;
            }
        }
        curr = curr->next;
    }
    if (na == nullptr || nb == nullptr) {
        return -1;
    }
    return remove_edge(g, na, nb);
}

void print_vertexes(graph *g) {
    if (g == nullptr) {
        return;
    }
    const listnode *curr = g->vertex_list;
    while (curr != nullptr) {
        if (curr->actual != nullptr) {
            printf("[%d | %s]\n",
                   curr->actual->val,
                   curr->actual->label != nullptr ? curr->actual->label : "(null)");
        }
        curr = curr->next;
    }
}

void print_edges(graph *g) {
    if (g == nullptr) {
        return;
    }
    const listedge *curr = g->edge_list;
    while (curr != nullptr) {
        if (curr->edge != nullptr && curr->edge->from != nullptr && curr->edge->to != nullptr) {
            const char *f_lbl = curr->edge->from->label != nullptr ? curr->edge->from->label : "?";
            const char *t_lbl = curr->edge->to->label != nullptr ? curr->edge->to->label : "?";
            const char *sep = (g->type == 'u') ? "<->" : "->";
            printf("%s(%d) %s %s(%d) [peso: %.2f]\n",
                   f_lbl, curr->edge->from->val, sep,
                   t_lbl, curr->edge->to->val, curr->edge->weight);
        }
        curr = curr->next;
    }
}

void print_vertex_adj(graph *g, TYPE_VAL v) {
    if (g == nullptr) {
        return;
    }
    const listnode *curr = g->vertex_list;
    while (curr != nullptr) {
        if (curr->actual != nullptr && curr->actual->val == v) {
            print_node_adj(curr->actual);
            return;
        }
        curr = curr->next;
    }
}

void free_vertex_list(graph *g) {
    if (g == nullptr) {
        return;
    }
    listnode *curr = g->vertex_list;
    while (curr != nullptr) {
        listnode *next = curr->next;
        free(curr);
        curr = next;
    }
    g->vertex_list = nullptr;
}

void free_edge_list(graph *g) {
    if (g == nullptr) {
        return;
    }
    listedge *curr = g->edge_list;
    while (curr != nullptr) {
        listedge *next = curr->next;
        free(curr->edge);
        free(curr);
        curr = next;
    }
    g->edge_list = nullptr;
}

void free_graph(graph *g) {
    if (g == nullptr) {
        return;
    }
    free_edge_list(g);
    free_vertex_list(g);
    free(g);
}