#ifndef PRIM_H
#define PRIM_H

#include "graph.h"

typedef struct
{
    int edgeCount;
    Edge edges[MAX_VERTICES - 1];
    int totalWeight;
} PrimResult;

int primMST(const Graph *graph);
int primMSTResult(const Graph *graph, PrimResult *result);

#endif