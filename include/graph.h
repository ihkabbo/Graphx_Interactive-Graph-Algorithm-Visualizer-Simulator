
#ifndef GRAPH_H
#define GRAPH_H

#define MAX_VERTICES 100
#define MAX_EDGES 4950

typedef struct {
    int source;
    int destination;
    int weight;
} Edge;

typedef struct {
    int vertexCount;
    int edgeCount;

    int adjacencyMatrix[MAX_VERTICES][MAX_VERTICES];
    int hasEdge[MAX_VERTICES][MAX_VERTICES];
    Edge edges[MAX_EDGES];

} Graph;

void initGraph(Graph *graph, int vertices);
int addEdge(Graph *graph, int source, int destination, int weight);
int removeEdge(Graph *graph, int edgeIndex);
int removeVertex(Graph *graph, int vertexIndex);
void printGraph(const Graph *graph);

#endif