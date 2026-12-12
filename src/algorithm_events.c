#include <stdlib.h>
#include <string.h>
#include "algorithm_events.h"

void initAlgorithmEventLog(AlgorithmEventLog *log)
{
    if (log == NULL) return;
    log->events = malloc(sizeof(AlgorithmEvent) * ALGORITHM_EVENT_CAPACITY);
    log->count = 0;
    log->capacity = log->events == NULL ? 0 : ALGORITHM_EVENT_CAPACITY;
    log->overflow = log->events == NULL;
}

void freeAlgorithmEventLog(AlgorithmEventLog *log)
{
    if (log == NULL) return;
    free(log->events);
    log->events = NULL;
    log->count = 0;
    log->capacity = 0;
    log->overflow = 0;
}

void recordAlgorithmEvent(AlgorithmEventLog *log, AlgorithmEventType type,
                          int vertex, int edgeSource, int edgeDestination,
                          int oldDistance, int newDistance, int iteration,
                          const char *explanation)
{
    if (log == NULL || log->events == NULL || log->count >= log->capacity)
    {
        if (log != NULL) log->overflow = 1;
        return;
    }

    AlgorithmEvent *event = &log->events[log->count++];
    event->type = type;
    event->currentVertex = vertex;
    event->edgeSource = edgeSource;
    event->edgeDestination = edgeDestination;
    event->previousDistance = oldDistance;
    event->newDistance = newDistance;
    event->iteration = iteration;
    if (explanation == NULL) explanation = "";
    strncpy(event->explanation, explanation, ALGORITHM_EVENT_TEXT - 1);
    event->explanation[ALGORITHM_EVENT_TEXT - 1] = '\0';
}
