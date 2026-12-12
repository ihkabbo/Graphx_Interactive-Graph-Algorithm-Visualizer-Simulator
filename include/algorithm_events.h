#ifndef ALGORITHM_EVENTS_H
#define ALGORITHM_EVENTS_H

#include "graph.h"

#define ALGORITHM_EVENT_CAPACITY 20000
#define ALGORITHM_EVENT_TEXT 128

typedef enum
{
    EVENT_INIT,
    EVENT_SELECT_VERTEX,
    EVENT_EXAMINE_EDGE,
    EVENT_RELAX_SUCCESS,
    EVENT_RELAX_REJECT,
    EVENT_PASS_COMPLETE,
    EVENT_NEGATIVE_CYCLE,
    EVENT_FINISHED,
    EVENT_UNREACHABLE
} AlgorithmEventType;

typedef struct
{
    AlgorithmEventType type;
    int currentVertex;
    int edgeSource;
    int edgeDestination;
    int previousDistance;
    int newDistance;
    int iteration;
    char explanation[ALGORITHM_EVENT_TEXT];
} AlgorithmEvent;

typedef struct
{
    AlgorithmEvent *events;
    int count;
    int capacity;
    int overflow;
} AlgorithmEventLog;

void initAlgorithmEventLog(AlgorithmEventLog *log);
void freeAlgorithmEventLog(AlgorithmEventLog *log);
void recordAlgorithmEvent(AlgorithmEventLog *log, AlgorithmEventType type,
                          int vertex, int edgeSource, int edgeDestination,
                          int oldDistance, int newDistance, int iteration,
                          const char *explanation);

#endif
