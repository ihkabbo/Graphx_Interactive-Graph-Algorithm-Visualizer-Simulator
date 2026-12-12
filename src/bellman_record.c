#include <limits.h>
#include <stddef.h>
#include "bellman.h"

int bellmanFordRecord(const Graph *graph, int source,
                      BellmanFordResult *result, AlgorithmEventLog *log)
{
    if (graph == NULL || result == NULL || graph->vertexCount < 1 ||
        graph->vertexCount > MAX_VERTICES || graph->edgeCount < 0 ||
        graph->edgeCount > MAX_EDGES || source < 0 ||
        source >= graph->vertexCount)
        return 0;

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
    recordAlgorithmEvent(log, EVENT_INIT, source, -1, -1, INT_MAX, 0, 0,
                         "Initialize source distance to zero; all others are infinity.");

    for (int pass = 1; pass < graph->vertexCount; pass++)
    {
        int updated = 0;
        for (int i = 0; i < graph->edgeCount; i++)
        {
            int u = graph->edges[i].source;
            int v = graph->edges[i].destination;
            int weight = graph->edges[i].weight;
            if (u < 0 || u >= graph->vertexCount ||
                v < 0 || v >= graph->vertexCount) return 0;

            recordAlgorithmEvent(log, EVENT_EXAMINE_EDGE, u, u, v,
                                 result->distance[v], result->distance[v], pass,
                                 "Examine the stored undirected edge in the u-to-v direction.");
            if (result->distance[u] != INT_MAX)
            {
                long long candidate = (long long)result->distance[u] + weight;
                int oldDistance = result->distance[v];
                if (candidate < oldDistance)
                {
                    if (candidate < INT_MIN || candidate > INT_MAX) return 0;
                    result->distance[v] = (int)candidate;
                    result->predecessor[v] = u;
                    updated = 1;
                    recordAlgorithmEvent(log, EVENT_RELAX_SUCCESS, u, u, v,
                                         oldDistance, result->distance[v], pass,
                                         "Relaxation succeeds in u-to-v direction.");
                }
                else
                {
                    recordAlgorithmEvent(log, EVENT_RELAX_REJECT, u, u, v,
                                         oldDistance, oldDistance, pass,
                                         "u-to-v candidate does not improve the distance.");
                }
            }

            recordAlgorithmEvent(log, EVENT_EXAMINE_EDGE, v, v, u,
                                 result->distance[u], result->distance[u], pass,
                                 "Examine the same undirected edge in the v-to-u direction.");
            if (result->distance[v] != INT_MAX)
            {
                long long candidate = (long long)result->distance[v] + weight;
                int oldDistance = result->distance[u];
                if (candidate < oldDistance)
                {
                    if (candidate < INT_MIN || candidate > INT_MAX) return 0;
                    result->distance[u] = (int)candidate;
                    result->predecessor[u] = v;
                    updated = 1;
                    recordAlgorithmEvent(log, EVENT_RELAX_SUCCESS, v, v, u,
                                         oldDistance, result->distance[u], pass,
                                         "Relaxation succeeds in v-to-u direction.");
                }
                else
                {
                    recordAlgorithmEvent(log, EVENT_RELAX_REJECT, v, v, u,
                                         oldDistance, oldDistance, pass,
                                         "v-to-u candidate does not improve the distance.");
                }
            }
        }
        result->iterations = pass;
        recordAlgorithmEvent(log, EVENT_PASS_COMPLETE, -1, -1, -1, 0, 0, pass,
                             updated ? "Pass completed with updates." :
                                       "Pass completed without updates; early termination.");
        if (!updated) break;
    }

    for (int i = 0; i < graph->edgeCount; i++)
    {
        int u = graph->edges[i].source;
        int v = graph->edges[i].destination;
        int weight = graph->edges[i].weight;
        if (u < 0 || u >= graph->vertexCount ||
            v < 0 || v >= graph->vertexCount) return 0;

        if ((result->distance[u] != INT_MAX &&
             (long long)result->distance[u] + weight < result->distance[v]) ||
            (result->distance[v] != INT_MAX &&
             (long long)result->distance[v] + weight < result->distance[u]))
        {
            result->hasNegativeCycle = 1;
            recordAlgorithmEvent(log, EVENT_NEGATIVE_CYCLE, u, u, v,
                                 result->distance[v], result->distance[v],
                                 result->iterations,
                                 "Further relaxation is possible: source-reachable negative cycle detected.");
            break;
        }
    }
    for (int v = 0; v < graph->vertexCount; v++)
    {
        if (result->distance[v] == INT_MAX)
            recordAlgorithmEvent(log, EVENT_UNREACHABLE, v, -1, -1,
                                 INT_MAX, INT_MAX, result->iterations,
                                 "Vertex is unreachable from the source.");
    }
    recordAlgorithmEvent(log, EVENT_FINISHED, -1, -1, -1, 0, 0,
                         result->iterations,
                         result->hasNegativeCycle ?
                         "Bellman-Ford finished; negative cycle invalidates finite distances." :
                         "Bellman-Ford execution recording completed.");
    return 1;
}
