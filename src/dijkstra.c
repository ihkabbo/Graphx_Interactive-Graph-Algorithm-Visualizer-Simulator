#include <stdio.h>
#include <limits.h>

#include "dijkstra.h"


int dijkstraResult(const Graph *graph, int source,
                   DijkstraResult *result)
{
    if (graph == NULL || result == NULL ||
        graph->vertexCount < 1 ||
        graph->vertexCount > MAX_VERTICES ||
        source < 0 ||
        source >= graph->vertexCount)
    {
        return 0;
    }

    int vertices = graph->vertexCount;

    /* Dijkstra is not valid when the graph contains negative edges. */
    for (int i = 0; i < graph->edgeCount; i++)
    {
        if (graph->edges[i].weight < 0)
        {
            return 0;
        }
    }

    int visited[MAX_VERTICES] = {0};

    result->source = source;
    result->vertexCount = vertices;

    for (int i = 0; i < vertices; i++)
    {
        result->distance[i] = INT_MAX;
    }

    result->distance[source] = 0;

    for (int count = 0; count < vertices; count++)
    {
        int minDistance = INT_MAX;
        int u = -1;

        for (int v = 0; v < vertices; v++)
        {
            if (!visited[v] &&
                result->distance[v] < minDistance)
            {
                minDistance = result->distance[v];
                u = v;
            }
        }

        if (u == -1)
        {
            break;
        }

        visited[u] = 1;

        for (int v = 0; v < vertices; v++)
        {
            int weight = graph->adjacencyMatrix[u][v];

            if (!visited[v] &&
                graph->hasEdge[u][v] &&
                result->distance[u] != INT_MAX &&
                result->distance[u] <= INT_MAX - weight &&
                result->distance[u] + weight < result->distance[v])
            {
                result->distance[v] =
                    result->distance[u] + weight;
            }
        }
    }

    return 1;
}


int dijkstra(const Graph *graph, int source)
{
    DijkstraResult result = {0};

    if (!dijkstraResult(graph, source, &result))
    {
        printf("Invalid graph or source vertex!\n");
        return 0;
    }

    printf("\n===== DIJKSTRA'S SHORTEST PATH =====\n");
    printf("Source Vertex: %d\n", result.source);
    printf("Vertex\tDistance\n");

    for (int i = 0; i < result.vertexCount; i++)
    {
        if (result.distance[i] == INT_MAX)
        {
            printf("%d\tUnreachable\n", i);
        }
        else
        {
            printf("%d\t%d\n", i, result.distance[i]);
        }
    }

    printf("====================================\n");

    return 1;
}