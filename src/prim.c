#include <stdio.h>
#include <limits.h>
#include "prim.h"

int primMSTResult(const Graph *graph, PrimResult *result)
{
    if (graph == NULL || result == NULL ||
        graph->vertexCount <= 0 ||
        graph->vertexCount > MAX_VERTICES)
    {
        return 0;
    }

    int vertices = graph->vertexCount;

    int parent[MAX_VERTICES];
    int key[MAX_VERTICES];
    int visited[MAX_VERTICES] = {0};

    result->edgeCount = 0;
    result->totalWeight = 0;

    for (int i = 0; i < vertices; i++)
    {
        key[i] = INT_MAX;
        parent[i] = -1;
    }

    key[0] = 0;

    for (int count = 0; count < vertices; count++)
    {
        int min = INT_MAX;
        int u = -1;

        for (int v = 0; v < vertices; v++)
        {
            if (!visited[v] && key[v] < min)
            {
                min = key[v];
                u = v;
            }
        }

        if (u == -1)
        {
            result->edgeCount = 0;
            result->totalWeight = 0;
            return 0;
        }

        visited[u] = 1;

        for (int v = 0; v < vertices; v++)
        {
            int weight = graph->adjacencyMatrix[u][v];

            if (!visited[v] &&
                graph->hasEdge[u][v] &&
                weight < key[v])
            {
                parent[v] = u;
                key[v] = weight;
            }
        }
    }

    for (int i = 1; i < vertices; i++)
    {
        if (parent[i] == -1)
        {
            result->edgeCount = 0;
            result->totalWeight = 0;
            return 0;
        }

        int index = result->edgeCount;

        result->edges[index].source = parent[i];
        result->edges[index].destination = i;
        result->edges[index].weight = key[i];

        result->totalWeight += key[i];
        result->edgeCount++;
    }

    return 1;
}

int primMST(const Graph *graph)
{
    PrimResult result;

    if (!primMSTResult(graph, &result))
    {
        printf("Graph is disconnected or invalid! MST not possible.\n");
        return 0;
    }

    printf("\n===== PRIM'S MINIMUM SPANNING TREE =====\n");
    printf("Edge\tWeight\n");

    for (int i = 0; i < result.edgeCount; i++)
    {
        printf("%d -- %d\t%d\n",
               result.edges[i].source,
               result.edges[i].destination,
               result.edges[i].weight);
    }

    printf("Total MST Weight: %d\n", result.totalWeight);
    printf("========================================\n");

    return 1;
}