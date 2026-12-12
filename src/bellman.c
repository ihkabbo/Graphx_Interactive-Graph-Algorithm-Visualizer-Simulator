
#include <limits.h>
#include <stddef.h>
#include "bellman.h"

int bellmanFordResult(
    const Graph *graph,
    int source,
    BellmanFordResult *result)
{
    if (graph == NULL || result == NULL ||
        graph->vertexCount < 1 ||
        graph->vertexCount > MAX_VERTICES ||
        graph->edgeCount < 0 ||
        graph->edgeCount > MAX_EDGES ||
        source < 0 || source >= graph->vertexCount)
    {
        return 0;
    }

    result->source = source;
    result->vertexCount = graph->vertexCount;
    result->iterations = 0;
    result->hasNegativeCycle = 0;

    for (int i = 0; i < graph->vertexCount; i++)
    {
        result->distance[i] = INT_MAX;
        result->predecessor[i] = -1;
    }

    result->distance[source] = 0;

    /* Relax every undirected edge in both directions. */
    for (int pass = 1; pass < graph->vertexCount; pass++)
    {
        int updated = 0;

        for (int i = 0; i < graph->edgeCount; i++)
        {
            int u = graph->edges[i].source;
            int v = graph->edges[i].destination;
            int weight = graph->edges[i].weight;

            if (u < 0 || u >= graph->vertexCount ||
                v < 0 || v >= graph->vertexCount)
            {
                return 0;
            }

            if (result->distance[u] != INT_MAX)
            {
                long long candidate =
                    (long long)result->distance[u] + weight;

                if (candidate < result->distance[v])
                {
                    if (candidate < INT_MIN || candidate > INT_MAX)
                    {
                        return 0;
                    }

                    result->distance[v] = (int)candidate;
                    result->predecessor[v] = u;
                    updated = 1;
                }
            }

            if (result->distance[v] != INT_MAX)
            {
                long long candidate =
                    (long long)result->distance[v] + weight;

                if (candidate < result->distance[u])
                {
                    if (candidate < INT_MIN || candidate > INT_MAX)
                    {
                        return 0;
                    }

                    result->distance[u] = (int)candidate;
                    result->predecessor[u] = v;
                    updated = 1;
                }
            }
        }

        result->iterations = pass;

        if (!updated)
        {
            break;
        }
    }

    /* Check for a source-reachable negative cycle. */
    for (int i = 0; i < graph->edgeCount; i++)
    {
        int u = graph->edges[i].source;
        int v = graph->edges[i].destination;
        int weight = graph->edges[i].weight;

        if (u < 0 || u >= graph->vertexCount ||
            v < 0 || v >= graph->vertexCount)
        {
            return 0;
        }

        if (result->distance[u] != INT_MAX &&
            (long long)result->distance[u] + weight <
            result->distance[v])
        {
            result->hasNegativeCycle = 1;
            return 1;
        }

        if (result->distance[v] != INT_MAX &&
            (long long)result->distance[v] + weight <
            result->distance[u])
        {
            result->hasNegativeCycle = 1;
            return 1;
        }
    }

    return 1;
}
