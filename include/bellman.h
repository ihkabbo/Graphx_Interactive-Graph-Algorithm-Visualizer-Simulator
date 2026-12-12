#ifndef BELLMAN_H
#define BELLMAN_H

#include "graph.h"
#include "algorithm_events.h"
#include <limits.h>

typedef struct
{
    int source;
    int vertexCount;
    int distance[MAX_VERTICES];
    int predecessor[MAX_VERTICES];
    int iterations;
    int hasNegativeCycle;
} BellmanFordResult;

int bellmanFordResult(const Graph *graph, int source, BellmanFordResult *result);
int bellmanFordRecord(const Graph *graph, int source,
                      BellmanFordResult *result, AlgorithmEventLog *log);

#endif
