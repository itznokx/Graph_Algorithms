/* dijkstra.c */
#include "dijkstra.h"
#include <float.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct d_heap_item {
    size_t idx;
    TYPE_W dist;
} d_heap_item;

typedef struct d_min_heap {
    size_t size;
    size_t capacity;
    int *pos;
    d_heap_item *nodes;
} d_min_heap;

static d_min_heap *d_heap_create(size_t capacity) {
    d_min_heap *h = (d_min_heap *)malloc(sizeof(d_min_heap));
    if (h == nullptr) {
        return nullptr;
    }
    h->nodes = (d_heap_item *)malloc(capacity * sizeof(d_heap_item));
    h->pos = (int *)malloc(capacity * sizeof(int));
    if (h->nodes == nullptr || h->pos == nullptr) {
        free(h->nodes);
        free(h->pos);
        free(h);
        return nullptr;
    }
    h->size = 0;
    h->capacity = capacity;
    for (size_t i = 0; i < capacity; ++i) {
        h->pos[i] = -1;
    }
    return h;
}

static void d_heap_free(d_min_heap *h) {
    if (h == nullptr) {
        return;
    }
    free(h->nodes);
    free(h->pos);
    free(h);
}

static void d_heap_swap(d_min_heap *h, size_t a, size_t b) {
    d_heap_item tmp = h->nodes[a];
    h->nodes[a] = h->nodes[b];
    h->nodes[b] = tmp;
    h->pos[h->nodes[a].idx] = (int)a;
    h->pos[h->nodes[b].idx] = (int)b;
}

static void d_heap_sift_down(d_min_heap *h, size_t i) {
    while (1) {
        size_t smallest = i;
        size_t left = 2 * i + 1;
        size_t right = 2 * i + 2;

        if (left < h->size && h->nodes[left].dist < h->nodes[smallest].dist) {
            smallest = left;
        }
        if (right < h->size && h->nodes[right].dist < h->nodes[smallest].dist) {
            smallest = right;
        }
        if (smallest == i) {
            break;
        }
        d_heap_swap(h, i, smallest);
        i = smallest;
    }
}

static d_heap_item d_heap_pop(d_min_heap *h) {
    d_heap_item top = h->nodes[0];
    size_t last = h->size - 1;
    h->nodes[0] = h->nodes[last];
    h->pos[top.idx] = -1;
    if (last > 0) {
        h->pos[h->nodes[0].idx] = 0;
    }
    h->size = last;
    if (h->size > 0) {
        d_heap_sift_down(h, 0);
    }
    return top;
}

static void d_heap_decrease_or_insert(d_min_heap *h, size_t v_idx, TYPE_W dist) {
    int idx = h->pos[v_idx];
    if (idx < 0) {
        idx = (int)h->size;
        h->size++;
        h->nodes[idx].idx = v_idx;
        h->nodes[idx].dist = dist;
        h->pos[v_idx] = idx;
    } else if (dist < h->nodes[idx].dist) {
        h->nodes[idx].dist = dist;
    } else {
        return;
    }

    while (idx > 0) {
        size_t parent = (size_t)((idx - 1) / 2);
        if (h->nodes[(size_t)idx].dist >= h->nodes[parent].dist) {
            break;
        }
        d_heap_swap(h, (size_t)idx, parent);
        idx = (int)parent;
    }
}

static size_t count_graph_vertices(const graph *g) {
    size_t count = 0;
    const listnode *curr = g->vertex_list;
    while (curr != nullptr) {
        if (curr->actual != nullptr) {
            count++;
        }
        curr = curr->next;
    }
    return count;
}

static node **build_vertex_table(const graph *g, size_t *out_count) {
    size_t n = count_graph_vertices(g);
    *out_count = n;
    if (n == 0) {
        return nullptr;
    }
    node **table = (node **)malloc(n * sizeof(node *));
    if (table == nullptr) {
        *out_count = 0;
        return nullptr;
    }
    size_t i = 0;
    const listnode *curr = g->vertex_list;
    while (curr != nullptr && i < n) {
        if (curr->actual != nullptr) {
            table[i++] = curr->actual;
        }
        curr = curr->next;
    }
    return table;
}

static int find_node_index(node *const *table, size_t n, const node *target) {
    if (table == nullptr || target == nullptr) {
        return -1;
    }
    for (size_t i = 0; i < n; ++i) {
        if (table[i] == target) {
            return (int)i;
        }
    }
    return -1;
}

static int find_edge_weight(const graph *g, const node *from, const node *to, TYPE_W *out_weight) {
    if (g == nullptr || from == nullptr || to == nullptr || out_weight == nullptr) {
        return 0;
    }
    int found = 0;
    TYPE_W best = FLT_MAX;
    const listedge *curr = g->edge_list;
    while (curr != nullptr) {
        if (curr->edge != nullptr && curr->edge->weight >= 0.0f) {
            int match_direct = (curr->edge->from == from && curr->edge->to == to);
            int match_undir = (g->type == 'u' && curr->edge->from == to && curr->edge->to == from);
            if (match_direct || match_undir) {
                if (!found || curr->edge->weight < best) {
                    best = curr->edge->weight;
                    found = 1;
                }
            }
        }
        curr = curr->next;
    }
    if (found) {
        *out_weight = best;
    }
    return found;
}

dijkstra_result *dijkstra_run(const graph *g, const node *source) {
    if (g == nullptr || source == nullptr) {
        return nullptr;
    }
    size_t n = 0;
    node **vertices = build_vertex_table(g, &n);
    if (vertices == nullptr || n == 0) {
        free(vertices);
        return nullptr;
    }

    int src_idx = find_node_index(vertices, n, source);
    if (src_idx < 0) {
        free(vertices);
        return nullptr;
    }

    dijkstra_result *res = (dijkstra_result *)malloc(sizeof(dijkstra_result));
    if (res == nullptr) {
        free(vertices);
        return nullptr;
    }
    res->num_vertices = n;
    res->source_idx = src_idx;
    res->dist = (TYPE_W *)malloc(n * sizeof(TYPE_W));
    res->prev = (int *)malloc(n * sizeof(int));
    d_min_heap *heap = d_heap_create(n);

    if (res->dist == nullptr || res->prev == nullptr || heap == nullptr) {
        free(res->dist);
        free(res->prev);
        d_heap_free(heap);
        free(res);
        free(vertices);
        return nullptr;
    }

    for (size_t i = 0; i < n; ++i) {
        res->dist[i] = FLT_MAX;
        res->prev[i] = -1;
    }
    res->dist[src_idx] = 0.0f;
    d_heap_decrease_or_insert(heap, (size_t)src_idx, 0.0f);

    while (heap->size > 0) {
        d_heap_item cur = d_heap_pop(heap);
        size_t u = cur.idx;
        if (res->dist[u] == FLT_MAX) {
            break;
        }

        const listnode *adj_curr = vertices[u]->adj;
        while (adj_curr != nullptr) {
            node *v = adj_curr->actual;
            int v_idx = find_node_index(vertices, n, v);
            TYPE_W w = 0.0f;
            if (v_idx >= 0 && find_edge_weight(g, vertices[u], v, &w)) {
                if (w >= 0.0f && res->dist[u] <= FLT_MAX - w) {
                    TYPE_W cand = res->dist[u] + w;
                    if (cand < res->dist[(size_t)v_idx]) {
                        res->dist[(size_t)v_idx] = cand;
                        res->prev[(size_t)v_idx] = (int)u;
                        d_heap_decrease_or_insert(heap, (size_t)v_idx, cand);
                    }
                }
            }
            adj_curr = adj_curr->next;
        }
    }

    d_heap_free(heap);
    free(vertices);
    return res;
}

void dijkstra_free_result(dijkstra_result *res) {
    if (res == nullptr) {
        return;
    }
    free(res->dist);
    free(res->prev);
    free(res);
}

static void print_chain_rec(const dijkstra_result *res, node *const *vertices, int idx) {
    if (idx < 0) {
        return;
    }
    if (res->prev[idx] != -1) {
        print_chain_rec(res, vertices, res->prev[idx]);
        printf(" -> ");
    }
    const node *v = vertices[(size_t)idx];
    printf("%s", v->label != nullptr ? v->label : "(sem label)");
}

void dijkstra_print_path(const dijkstra_result *res, const graph *g, const node *target) {
    if (res == nullptr || g == nullptr || target == nullptr) {
        return;
    }
    size_t n = 0;
    node **vertices = build_vertex_table(g, &n);
    if (vertices == nullptr || n != res->num_vertices) {
        free(vertices);
        return;
    }

    int t_idx = find_node_index(vertices, n, target);
    if (t_idx < 0) {
        free(vertices);
        return;
    }

    if (res->dist[t_idx] == FLT_MAX) {
        printf("Destino %s: sem caminho\n",
               target->label != nullptr ? target->label : "(sem label)");
    } else {
        printf("Custo %.2f | Caminho: ", res->dist[t_idx]);
        print_chain_rec(res, vertices, t_idx);
        printf("\n");
    }

    free(vertices);
}

void dijkstra_print_all(const dijkstra_result *res, const graph *g) {
    if (res == nullptr || g == nullptr) {
        return;
    }
    size_t n = 0;
    node **vertices = build_vertex_table(g, &n);
    if (vertices == nullptr || n != res->num_vertices) {
        free(vertices);
        return;
    }

    for (size_t i = 0; i < n; ++i) {
        dijkstra_print_path(res, g, vertices[i]);
    }

    free(vertices);
}