#include <stdio.h>
#include <stdlib.h>

#include "kruskal.h"


static int compareEdges(const void *a, const void *b)
{
    const Edge *edgeA = (const Edge *)a;
    const Edge *edgeB = (const Edge *)b;

    if (edgeA->weight < edgeB->weight)
    {
        return -1;
    }

    if (edgeA->weight > edgeB->weight)
    {
        return 1;
    }

    return 0;
}


static int findParent(int parent[], int vertex)
{
    if (parent[vertex] != vertex)
    {
        parent[vertex] = findParent(parent, parent[vertex]);
    }

    return parent[vertex];
}


static void unionSets(int parent[], int rank[],
                      int source, int destination)
{
    int rootSource = findParent(parent, source);
    int rootDestination = findParent(parent, destination);

    if (rootSource != rootDestination)
    {
        if (rank[rootSource] < rank[rootDestination])
        {
            parent[rootSource] = rootDestination;
        }
        else if (rank[rootSource] > rank[rootDestination])
        {
            parent[rootDestination] = rootSource;
        }
        else
        {
            parent[rootDestination] = rootSource;
            rank[rootSource]++;
        }
    }
}


int kruskalMSTResult(const Graph *graph, KruskalResult *result)
{
    if (graph == NULL || result == NULL ||
        graph->vertexCount < 1 ||
        graph->vertexCount > MAX_VERTICES ||
        graph->edgeCount < 0 ||
        graph->edgeCount > MAX_EDGES)
    {
        return 0;
    }

    int vertices = graph->vertexCount;

    Edge sortedEdges[MAX_EDGES];

    result->edgeCount = 0;
    result->totalWeight = 0;

    for (int i = 0; i < graph->edgeCount; i++)
    {
        sortedEdges[i] = graph->edges[i];
    }

    qsort(sortedEdges, graph->edgeCount,
          sizeof(Edge), compareEdges);

    int parent[MAX_VERTICES];
    int rank[MAX_VERTICES] = {0};

    for (int i = 0; i < vertices; i++)
    {
        parent[i] = i;
    }

    for (int i = 0;
         i < graph->edgeCount && result->edgeCount < vertices - 1;
         i++)
    {
        int source = sortedEdges[i].source;
        int destination = sortedEdges[i].destination;
        int weight = sortedEdges[i].weight;

        if (source < 0 || source >= vertices ||
            destination < 0 || destination >= vertices ||
            source == destination)
        {
            continue;
        }

        int rootSource = findParent(parent, source);
        int rootDestination = findParent(parent, destination);

        if (rootSource != rootDestination)
        {
            int index = result->edgeCount;

            result->edges[index].source = source;
            result->edges[index].destination = destination;
            result->edges[index].weight = weight;

            result->totalWeight += weight;

            unionSets(parent, rank, source, destination);

            result->edgeCount++;
        }
    }

    if (result->edgeCount != vertices - 1)
    {
        result->edgeCount = 0;
        result->totalWeight = 0;

        return 0;
    }

    return 1;
}


int kruskalMST(const Graph *graph)
{
    KruskalResult result = {0};

    if (!kruskalMSTResult(graph, &result))
    {
        printf("Kruskal: Minimum Spanning Tree does not exist.\n");
        return 0;
    }

    printf("\nMinimum Spanning Tree using Kruskal's Algorithm:\n");

    for (int i = 0; i < result.edgeCount; i++)
    {
        printf("%d -- %d  Weight: %d\n",
               result.edges[i].source,
               result.edges[i].destination,
               result.edges[i].weight);
    }

    printf("Total MST Weight: %d\n", result.totalWeight);

    return result.totalWeight;
}