#ifndef DIJKSTRA_H
#define DIJKSTRA_H

#include "graph.h"
#include "algorithm_events.h"
#include <limits.h>

typedef struct
{
    int distance[MAX_VERTICES];
    int source;
    int vertexCount;
} DijkstraResult;

int dijkstra(const Graph *graph, int source);
int dijkstraResult(const Graph *graph, int source, DijkstraResult *result);
int dijkstraRecord(const Graph *graph, int source, DijkstraResult *result,
                   AlgorithmEventLog *log);

#endif
