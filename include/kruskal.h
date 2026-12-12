#ifndef KRUSKAL_H
#define KRUSKAL_H

#include "graph.h"

typedef struct
{
    int edgeCount;
    Edge edges[MAX_VERTICES - 1];
    int totalWeight;
} KruskalResult;

int kruskalMST(const Graph *graph);
int kruskalMSTResult(const Graph *graph, KruskalResult *result);

#endif