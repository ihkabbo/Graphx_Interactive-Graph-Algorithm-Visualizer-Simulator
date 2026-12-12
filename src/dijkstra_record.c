#include <limits.h>
#include <stdio.h>
#include "dijkstra.h"

int dijkstraRecord(const Graph *graph, int source, DijkstraResult *result,
                   AlgorithmEventLog *log)
{
    if (graph == NULL || result == NULL || graph->vertexCount < 1 ||
        graph->vertexCount > MAX_VERTICES || source < 0 ||
        source >= graph->vertexCount || graph->edgeCount < 0 ||
        graph->edgeCount > MAX_EDGES)
    {
        return 0;
    }
    for (int i = 0; i < graph->edgeCount; i++)
    {
        if (graph->edges[i].weight < 0) return 0;
    }

    int visited[MAX_VERTICES] = {0};
    result->source = source;
    result->vertexCount = graph->vertexCount;
    for (int i = 0; i < graph->vertexCount; i++) result->distance[i] = INT_MAX;
    result->distance[source] = 0;

    recordAlgorithmEvent(log, EVENT_INIT, source, -1, -1, INT_MAX, 0, 0,
                         "Initialize source distance to zero; all others are infinity.");

    int steps = 0;
    for (int count = 0; count < graph->vertexCount; count++)
    {
        int u = -1;
        int minDistance = INT_MAX;
        for (int v = 0; v < graph->vertexCount; v++)
        {
            if (!visited[v] && result->distance[v] < minDistance)
            {
                minDistance = result->distance[v];
                u = v;
            }
        }
        if (u == -1)
        {
            recordAlgorithmEvent(log, EVENT_UNREACHABLE, -1, -1, -1,
                                 INT_MAX, INT_MAX, count,
                                 "No remaining reachable unvisited vertex; stop.");
            break;
        }
        visited[u] = 1;
        steps++;
        recordAlgorithmEvent(log, EVENT_SELECT_VERTEX, u, -1, -1,
                             result->distance[u], result->distance[u], steps,
                             "Select the unvisited vertex with minimum tentative distance.");

        for (int v = 0; v < graph->vertexCount; v++)
        {
            if (!graph->hasEdge[u][v] || visited[v]) continue;
            int weight = graph->adjacencyMatrix[u][v];
            int oldDistance = result->distance[v];
            recordAlgorithmEvent(log, EVENT_EXAMINE_EDGE, u, u, v,
                                 oldDistance, oldDistance, steps,
                                 "Examine edge from selected vertex to an unvisited neighbor.");
            if (result->distance[u] != INT_MAX &&
                result->distance[u] <= INT_MAX - weight &&
                result->distance[u] + weight < result->distance[v])
            {
                result->distance[v] = result->distance[u] + weight;
                recordAlgorithmEvent(log, EVENT_RELAX_SUCCESS, u, u, v,
                                     oldDistance, result->distance[v], steps,
                                     "Relaxation succeeds: this route improves the tentative distance.");
            }
            else
            {
                recordAlgorithmEvent(log, EVENT_RELAX_REJECT, u, u, v,
                                     oldDistance, oldDistance, steps,
                                     "Relaxation rejected: the candidate is not shorter or is out of range.");
            }
        }
    }

    for (int v = 0; v < graph->vertexCount; v++)
    {
        if (result->distance[v] == INT_MAX)
            recordAlgorithmEvent(log, EVENT_UNREACHABLE, v, -1, -1,
                                 INT_MAX, INT_MAX, steps,
                                 "Vertex remains unreachable from the source.");
    }
    recordAlgorithmEvent(log, EVENT_FINISHED, -1, -1, -1, 0, 0, steps,
                         "Dijkstra execution recording completed.");
    return 1;
}
