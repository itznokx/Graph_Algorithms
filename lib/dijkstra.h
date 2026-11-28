/* dijkstra.h */
#ifndef DIJKSTRA_H
#define DIJKSTRA_H

#include "graph.h"
#include <stddef.h>

typedef struct dijkstra_result {
    size_t num_vertices;
    int source_idx;
    TYPE_W *dist;
    int *prev;
} dijkstra_result;

dijkstra_result *dijkstra_run(const graph *g, const node *source);

void dijkstra_free_result(dijkstra_result *res);

void dijkstra_print_path(const dijkstra_result *res, const graph *g, const node *target);

void dijkstra_print_all(const dijkstra_result *res, const graph *g);

#endif