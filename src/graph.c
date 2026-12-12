
#include <stdio.h>
#include "graph.h"

void initGraph(Graph *graph, int vertices)
{
    if (graph == NULL)
        return;

    if (vertices < 1 || vertices > MAX_VERTICES)
    {
        graph->vertexCount = 0;
        graph->edgeCount = 0;
        return;
    }

    graph->vertexCount = vertices;
    graph->edgeCount = 0;

    for (int i = 0; i < vertices; i++)
    {
        for (int j = 0; j < vertices; j++)
        {
            graph->adjacencyMatrix[i][j] = 0;
            graph->hasEdge[i][j] = 0;
        }
    }
}

int addEdge(Graph *graph, int source, int destination, int weight)
{
    if (graph == NULL)
        return 0;

    if (source < 0 || destination < 0 ||
        source >= graph->vertexCount ||
        destination >= graph->vertexCount)
        return 0;

    if (source == destination)
        return 0;

    if (graph->edgeCount >= MAX_EDGES)
        return 0;

    if (graph->hasEdge[source][destination])
        return 0;

    graph->adjacencyMatrix[source][destination] = weight;
    graph->adjacencyMatrix[destination][source] = weight;

    graph->hasEdge[source][destination] = 1;
    graph->hasEdge[destination][source] = 1;

    graph->edges[graph->edgeCount].source = source;
    graph->edges[graph->edgeCount].destination = destination;
    graph->edges[graph->edgeCount].weight = weight;

    graph->edgeCount++;

    return 1;
}

int removeEdge(Graph *graph, int edgeIndex)
{
    if (graph == NULL || edgeIndex < 0 || edgeIndex >= graph->edgeCount)
        return 0;

    int source = graph->edges[edgeIndex].source;
    int destination = graph->edges[edgeIndex].destination;

    graph->hasEdge[source][destination] = 0;
    graph->hasEdge[destination][source] = 0;
    graph->adjacencyMatrix[source][destination] = 0;
    graph->adjacencyMatrix[destination][source] = 0;

    for (int i = edgeIndex; i < graph->edgeCount - 1; i++)
        graph->edges[i] = graph->edges[i + 1];

    graph->edgeCount--;
    return 1;
}

int removeVertex(Graph *graph, int vertexIndex)
{
    if (graph == NULL || vertexIndex < 0 || vertexIndex >= graph->vertexCount)
        return 0;

    int writeIndex = 0;
    for (int i = 0; i < graph->edgeCount; i++)
    {
        Edge edge = graph->edges[i];
        if (edge.source == vertexIndex || edge.destination == vertexIndex)
            continue;

        if (edge.source > vertexIndex) edge.source--;
        if (edge.destination > vertexIndex) edge.destination--;
        graph->edges[writeIndex++] = edge;
    }
    graph->edgeCount = writeIndex;

    for (int i = 0; i < MAX_VERTICES; i++)
    {
        for (int j = 0; j < MAX_VERTICES; j++)
        {
            graph->adjacencyMatrix[i][j] = 0;
            graph->hasEdge[i][j] = 0;
        }
    }

    graph->vertexCount--;
    for (int i = 0; i < graph->edgeCount; i++)
    {
        int source = graph->edges[i].source;
        int destination = graph->edges[i].destination;
        int weight = graph->edges[i].weight;
        graph->adjacencyMatrix[source][destination] = weight;
        graph->adjacencyMatrix[destination][source] = weight;
        graph->hasEdge[source][destination] = 1;
        graph->hasEdge[destination][source] = 1;
    }

    return 1;
}

void printGraph(const Graph *graph)
{
    if (graph == NULL || graph->vertexCount == 0)
    {
        printf("Graph is empty!\n");
        return;
    }

    printf("\n===== GRAPH INFORMATION =====\n");

    printf("Vertices: %d\n", graph->vertexCount);
    printf("Edges: %d\n", graph->edgeCount);

    printf("\nAdjacency Matrix:\n");

    for (int i = 0; i < graph->vertexCount; i++)
    {
        for (int j = 0; j < graph->vertexCount; j++)
        {
            if (i == j)
            {
                printf("%4d", 0);
            }
            else if (graph->hasEdge[i][j])
            {
                printf("%4d", graph->adjacencyMatrix[i][j]);
            }
            else
            {
                printf("%4s", ".");
            }
        }

        printf("\n");
    }

    printf("\nEdge List:\n");

    for (int i = 0; i < graph->edgeCount; i++)
    {
        printf("%d -- %d (Weight: %d)\n",
               graph->edges[i].source,
               graph->edges[i].destination,
               graph->edges[i].weight);
    }

    printf("=============================\n");
}
