
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <errno.h>
#include <string.h>
#include <time.h>

#include "raylib.h"
#include "graph.h"
#include "ui.h"
#include "prim.h"
#include "kruskal.h"
#include "dijkstra.h"
#include "bellman.h"
#include "algorithm_events.h"

#define SCREEN_WIDTH 1200
#define SCREEN_HEIGHT 750
#define WINDOW_MIN_WIDTH 900
#define WINDOW_MIN_HEIGHT 600

#define CANVAS_X 260
#define CANVAS_Y 90
#define CANVAS_WIDTH 920
#define CANVAS_HEIGHT 590

#define NODE_RADIUS 22
#define MAX_WEIGHT_INPUT 11
#define EDGE_SELECT_DISTANCE 10.0f

// ------------------------------------------------
// EDITOR TOOLS
// ------------------------------------------------

typedef enum
{
    TOOL_CREATE_NODE,
    TOOL_SELECT_NODE,
    TOOL_CONNECT_NODES,
    TOOL_SELECT_EDGE

} EditorTool;


// ------------------------------------------------
// CHECK WHETHER A POINT IS NEAR AN EDGE
// ------------------------------------------------

static int isPointNearEdge(Vector2 point, Vector2 start, Vector2 end)
{
    float dx = end.x - start.x;
    float dy = end.y - start.y;

    float lengthSquared = dx * dx + dy * dy;

    if (lengthSquared == 0.0f)
    {
        return 0;
    }

    float t = ((point.x - start.x) * dx +
               (point.y - start.y) * dy) / lengthSquared;

    if (t < 0.0f)
    {
        t = 0.0f;
    }
    else if (t > 1.0f)
    {
        t = 1.0f;
    }

    float closestX = start.x + t * dx;
    float closestY = start.y + t * dy;

    float distanceX = point.x - closestX;
    float distanceY = point.y - closestY;

    float distanceSquared =
        distanceX * distanceX + distanceY * distanceY;

    return distanceSquared <=
           EDGE_SELECT_DISTANCE * EDGE_SELECT_DISTANCE;
}


// ------------------------------------------------
// ALGORITHM EXECUTION TIME MEASUREMENT
// ------------------------------------------------

#define TIME_TEST_RUNS 1000

static double measurePrimExecutionTime(
    const Graph *graph,
    PrimResult *result)
{
    clock_t startTime = clock();

    for (int i = 0; i < TIME_TEST_RUNS; i++)
    {
        if (!primMSTResult(graph, result))
        {
            return -1.0;
        }
    }

    clock_t endTime = clock();

    return ((double)(endTime - startTime) * 1000000.0 /
            CLOCKS_PER_SEC) / TIME_TEST_RUNS;
}


static double measureKruskalExecutionTime(
    const Graph *graph,
    KruskalResult *result)
{
    clock_t startTime = clock();

    for (int i = 0; i < TIME_TEST_RUNS; i++)
    {
        if (!kruskalMSTResult(graph, result))
        {
            return -1.0;
        }
    }

    clock_t endTime = clock();

    return ((double)(endTime - startTime) * 1000000.0 /
            CLOCKS_PER_SEC) / TIME_TEST_RUNS;
}


// ------------------------------------------------
// COMPARISON PLAYBACK UI HELPERS
// ------------------------------------------------

#define PLAYBACK_BUTTON_COUNT 7

static Rectangle getPlaybackButtonRect(int index)
{
    return (Rectangle){310.0f + (float)index * 122.0f, 625.0f, 112.0f, 34.0f};
}

static const char *getAlgorithmEventTypeName(AlgorithmEventType type)
{
    switch (type)
    {
        case EVENT_INIT: return "INITIALIZE";
        case EVENT_SELECT_VERTEX: return "SELECT VERTEX";
        case EVENT_EXAMINE_EDGE: return "EXAMINE EDGE";
        case EVENT_RELAX_SUCCESS: return "RELAX SUCCESS";
        case EVENT_RELAX_REJECT: return "RELAX REJECTED";
        case EVENT_PASS_COMPLETE: return "PASS COMPLETE";
        case EVENT_NEGATIVE_CYCLE: return "NEGATIVE CYCLE";
        case EVENT_FINISHED: return "FINISHED";
        case EVENT_UNREACHABLE: return "UNREACHABLE";
        default: return "PROCESSING";
    }
}

static int getTimelineEventIndex(int timelineStep, int totalSteps, int eventCount)
{
    if (totalSteps <= 0 || eventCount <= 0)
    {
        return -1;
    }

    if (totalSteps <= 1 || eventCount <= 1)
    {
        return 0;
    }

    return (int)((double)timelineStep * (eventCount - 1) / (totalSteps - 1));
}


static void drawComparisonMiniGraph(
    const Graph *graph,
    const Vector2 nodes[MAX_VERTICES],
    Rectangle area,
    const AlgorithmEvent *event,
    Color accent,
    const char *title)
{
    DrawRectangleRec(area, (Color){24, 32, 45, 255});
    DrawRectangleLinesEx(area, 1.0f, accent);
    DrawText(title, (int)area.x + 8, (int)area.y + 4, 9, accent);

    if (graph == NULL || graph->vertexCount <= 0)
    {
        DrawText("No graph", (int)area.x + 10, (int)area.y + 25, 10, LIGHTGRAY);
        return;
    }

    Vector2 miniNodes[MAX_VERTICES];
    float innerX = area.x + 12.0f;
    float innerY = area.y + 19.0f;
    float innerWidth = area.width - 24.0f;
    float innerHeight = area.height - 25.0f;

    for (int i = 0; i < graph->vertexCount; i++)
    {
        float nx = (nodes[i].x - CANVAS_X) / (float)CANVAS_WIDTH;
        float ny = (nodes[i].y - CANVAS_Y) / (float)CANVAS_HEIGHT;
        if (nx < 0.0f) nx = 0.0f;
        if (nx > 1.0f) nx = 1.0f;
        if (ny < 0.0f) ny = 0.0f;
        if (ny > 1.0f) ny = 1.0f;
        miniNodes[i] = (Vector2){innerX + nx * innerWidth,
                                innerY + ny * innerHeight};
    }

    for (int i = 0; i < graph->vertexCount; i++)
    {
        for (int j = i + 1; j < graph->vertexCount; j++)
        {
            if (!graph->hasEdge[i][j]) continue;
            DrawLineEx(miniNodes[i], miniNodes[j], 1.3f,
                       (Color){91, 105, 123, 255});
        }
    }

    if (event != NULL && event->edgeSource >= 0 &&
        event->edgeSource < graph->vertexCount &&
        event->edgeDestination >= 0 &&
        event->edgeDestination < graph->vertexCount)
    {
        DrawLineEx(miniNodes[event->edgeSource],
                   miniNodes[event->edgeDestination], 3.0f, accent);
    }

    for (int i = 0; i < graph->vertexCount; i++)
    {
        Color nodeColor = (Color){54, 111, 166, 255};
        if (event != NULL && event->currentVertex == i)
            nodeColor = GOLD;

        DrawCircleV(miniNodes[i], 5.0f, nodeColor);
        DrawCircleLines((int)miniNodes[i].x, (int)miniNodes[i].y,
                        5.0f, RAYWHITE);
        if (graph->vertexCount <= 18)
        {
            DrawText(TextFormat("%d", i),
                     (int)miniNodes[i].x - 3,
                     (int)miniNodes[i].y - 3, 6, RAYWHITE);
        }
    }
}

static void drawEventDistanceSummary(
    const AlgorithmEvent *event,
    int x,
    int y,
    Color accent)
{
    if (event == NULL)
    {
        DrawText("No event available at this timeline position.",
                 x, y, 9, accent);
        return;
    }

    if (event->type == EVENT_RELAX_SUCCESS)
    {
        const char *oldValue = event->previousDistance == INT_MAX ?
            "INF" : TextFormat("%d", event->previousDistance);
        const char *newValue = event->newDistance == INT_MAX ?
            "INF" : TextFormat("%d", event->newDistance);
        DrawText(TextFormat("V%d distance: %s -> %s  |  %s",
                            event->edgeDestination, oldValue, newValue,
                            TextSubtext(event->explanation, 0, 45)),
                 x, y, 9, accent);
    }
    else if (event->type == EVENT_RELAX_REJECT)
    {
        const char *value = event->previousDistance == INT_MAX ?
            "INF" : TextFormat("%d", event->previousDistance);
        DrawText(TextFormat("No improvement for V%d (distance stays %s)  |  %s",
                            event->edgeDestination, value,
                            TextSubtext(event->explanation, 0, 45)),
                 x, y, 9, accent);
    }
    else if (event->type == EVENT_SELECT_VERTEX)
    {
        const char *value = event->newDistance == INT_MAX ?
            "INF" : TextFormat("%d", event->newDistance);
        DrawText(TextFormat("Selected V%d with distance %s  |  %s",
                            event->currentVertex, value,
                            TextSubtext(event->explanation, 0, 45)),
                 x, y, 9, accent);
    }
    else
    {
        DrawText(TextSubtext(event->explanation, 0, 125), x, y, 9, accent);
    }
}


// ------------------------------------------------
// MAIN GRAPHX FUNCTION
// ------------------------------------------------

void runGraphX(void)
{
    /* Start in a normal window, but allow resizing and maximize/fullscreen. */
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(
        SCREEN_WIDTH,
        SCREEN_HEIGHT,
        "GraphX - Interactive Graph Algorithm Simulator"
    );
    SetWindowMinSize(WINDOW_MIN_WIDTH, WINDOW_MIN_HEIGHT);
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    /* GraphX keeps a 1200x750 design space and scales it to the real window. */
    Camera2D appCamera = {0};
    appCamera.target = (Vector2){0.0f, 0.0f};
    appCamera.rotation = 0.0f;

    // --------------------------------------------
    // GRAPH DATA
    // --------------------------------------------

    Vector2 nodes[MAX_VERTICES] = {0};

    int nodeCount = 0;

    Graph graph;

    initGraph(&graph, MAX_VERTICES);
    graph.vertexCount = 0;

    // Algorithm results

    PrimResult primResult = {0};

    KruskalResult kruskalResult = {0};

    DijkstraResult dijkstraResultData = {0};

    BellmanFordResult bellmanFordResultData = {0};

    int primExecuted = 0;
    int kruskalExecuted = 0;
    int dijkstraExecuted = 0;
    int bellmanFordExecuted = 0;

    int comparisonExecuted = 0;
    int shortestPathComparisonExecuted = 0;
    int selectingComparisonSource = 0;
    int comparisonSource = -1;
    int playbackPlaying = 0;
    int playbackStep = 0;
    int playbackTotalSteps = 0;
    float playbackSpeed = 1.0f;
    float playbackAccumulator = 0.0f;
    AlgorithmEventLog dijkstraEvents = {0};
    AlgorithmEventLog bellmanEvents = {0};
    DijkstraResult comparisonDijkstraResult = {0};
    BellmanFordResult comparisonBellmanResult = {0};
    double comparisonDijkstraTime = 0.0;
    double comparisonBellmanTime = 0.0;
    int comparisonDijkstraValid = 0;
    int comparisonBellmanValid = 0;

    double primExecutionTime = 0.0;
    double kruskalExecutionTime = 0.0;

    int selectingDijkstraSource = 0;
    int selectingBellmanFordSource = 0;

    // --------------------------------------------
    // ALGORITHM BUTTONS
    // --------------------------------------------

    Rectangle primButton = {35, 375, 190, 30};

    Rectangle kruskalButton = {35, 410, 190, 30};

    Rectangle compareButton = {35, 445, 190, 35};

    Rectangle dijkstraButton = {35, 490, 190, 30};

    Rectangle bellmanFordButton = {35, 525, 190, 35};
    Rectangle shortestCompareButton = {35, 565, 190, 35};

    // --------------------------------------------
    // EDITOR TOOL BUTTONS
    // --------------------------------------------

    Rectangle createNodeButton = {35, 155, 190, 35};

    Rectangle selectNodeButton = {35, 195, 190, 35};

    Rectangle connectNodesButton = {35, 235, 190, 35};

    Rectangle selectEdgeButton = {35, 275, 190, 35};

    // Default active tool

    EditorTool activeTool = TOOL_CREATE_NODE;

    // --------------------------------------------
    // SELECTION DATA
    // --------------------------------------------

    int selectedNode = -1;

    int targetNode = -1;

    int selectedEdge = -1;

    // --------------------------------------------
    // WEIGHT INPUT
    // --------------------------------------------

    int enteringWeight = 0;

    int editingEdge = 0;

    char weightInput[MAX_WEIGHT_INPUT + 1] = "";

    int weightLength = 0;

    // --------------------------------------------
    // STATUS MESSAGE
    // --------------------------------------------

    char statusMessage[100] =
        "Create Node mode activated.";

    // --------------------------------------------
    // CANVAS
    // --------------------------------------------

    Rectangle canvas = {
        CANVAS_X,
        CANVAS_Y,
        CANVAS_WIDTH,
        CANVAS_HEIGHT
    };


    // ============================================
    // MAIN LOOP
    // ============================================

    /* Comparison view controls: arrows move the panel; +/- changes its size. */
    float comparisonZoom = 1.0f;
    float comparisonOffsetX = 0.0f;
    float comparisonOffsetY = 0.0f;
    int comparisonDragging = 0;
    Vector2 comparisonLastMouse = {0.0f, 0.0f};

    while (!WindowShouldClose())
    {
        if (IsKeyPressed(KEY_F11))
            ToggleFullscreen();

        float sx = (float)GetScreenWidth() / (float)SCREEN_WIDTH;
        float sy = (float)GetScreenHeight() / (float)SCREEN_HEIGHT;
        float appScale = sx < sy ? sx : sy;
        if (appScale <= 0.0f) appScale = 1.0f;
        float appOffsetX = ((float)GetScreenWidth() - SCREEN_WIDTH * appScale) * 0.5f;
        float appOffsetY = ((float)GetScreenHeight() - SCREEN_HEIGHT * appScale) * 0.5f;
        appCamera.offset = (Vector2){appOffsetX, appOffsetY};
        appCamera.zoom = appScale;

        Vector2 rawMouse = GetMousePosition();
        Vector2 mousePosition = {
            (rawMouse.x - appOffsetX) / appScale,
            (rawMouse.y - appOffsetY) / appScale
        };

        if (comparisonExecuted || shortestPathComparisonExecuted)
        {
            if (IsKeyPressed(KEY_A)) comparisonOffsetX -= 24.0f;
            if (IsKeyPressed(KEY_D)) comparisonOffsetX += 24.0f;
            if (IsKeyPressed(KEY_W)) comparisonOffsetY -= 24.0f;
            if (IsKeyPressed(KEY_S)) comparisonOffsetY += 24.0f;
            if ((IsKeyPressed(KEY_EQUAL) || IsKeyPressed(KEY_KP_ADD)) && comparisonZoom < 1.45f)
                comparisonZoom += 0.05f;
            if ((IsKeyPressed(KEY_MINUS) || IsKeyPressed(KEY_KP_SUBTRACT)) && comparisonZoom > 0.70f)
                comparisonZoom -= 0.05f;
        }
        else
        {
            comparisonZoom = 1.0f;
            comparisonOffsetX = 0.0f;
            comparisonOffsetY = 0.0f;
        }

        if ((comparisonExecuted || shortestPathComparisonExecuted) &&
            IsKeyPressed(KEY_ESCAPE))
        {
            comparisonExecuted = 0;
            shortestPathComparisonExecuted = 0;
            playbackPlaying = 0;
            playbackAccumulator = 0.0f;

            sprintf(statusMessage, "Comparison closed.");
        }

        // ========================================
        // EDITOR TOOL BUTTONS
        // ========================================

        int toolButtonClicked = 0;

        if (!comparisonExecuted && !shortestPathComparisonExecuted && !selectingComparisonSource &&
            IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        {
            EditorTool clickedTool = activeTool;

            if (CheckCollisionPointRec(
                    mousePosition,
                    createNodeButton))
            {
                clickedTool = TOOL_CREATE_NODE;
                toolButtonClicked = 1;
            }
            else if (CheckCollisionPointRec(
                         mousePosition,
                         selectNodeButton))
            {
                clickedTool = TOOL_SELECT_NODE;
                toolButtonClicked = 1;
            }
            else if (CheckCollisionPointRec(
                         mousePosition,
                         connectNodesButton))
            {
                clickedTool = TOOL_CONNECT_NODES;
                toolButtonClicked = 1;
            }
            else if (CheckCollisionPointRec(
                         mousePosition,
                         selectEdgeButton))
            {
                clickedTool = TOOL_SELECT_EDGE;
                toolButtonClicked = 1;
            }

            if (toolButtonClicked)
            {
                activeTool = clickedTool;

                // Cancel unfinished operations

                selectedNode = -1;
                targetNode = -1;
                selectedEdge = -1;

                enteringWeight = 0;
                editingEdge = 0;

                weightInput[0] = '\0';
                weightLength = 0;

                switch (activeTool)
                {
                    case TOOL_CREATE_NODE:

                        sprintf(
                            statusMessage,
                            "Create Node mode activated."
                        );

                        break;

                    case TOOL_SELECT_NODE:

                        sprintf(
                            statusMessage,
                            "Select Node mode activated."
                        );

                        break;

                    case TOOL_CONNECT_NODES:

                        sprintf(
                            statusMessage,
                            "Connect Nodes mode activated."
                        );

                        break;

                    case TOOL_SELECT_EDGE:

                        sprintf(
                            statusMessage,
                            "Select Edge mode activated."
                        );

                        break;
                }
            }
        }


        // ========================================
        // DELETE SELECTED NODE OR EDGE
        // ========================================

        if (!comparisonExecuted && !shortestPathComparisonExecuted &&
            !selectingComparisonSource && !enteringWeight &&
            IsKeyPressed(KEY_DELETE))
        {
            int deleted = 0;

            if (activeTool == TOOL_SELECT_NODE && selectedNode >= 0 &&
                selectedNode < nodeCount)
            {
                int removedNode = selectedNode;
                if (removeVertex(&graph, removedNode))
                {
                    for (int i = removedNode; i < nodeCount - 1; i++)
                        nodes[i] = nodes[i + 1];
                    nodeCount--;
                    graph.vertexCount = nodeCount;
                    sprintf(statusMessage, "Deleted V%d and its connected edges.", removedNode);
                    deleted = 1;
                }
                selectedNode = -1;
                targetNode = -1;
                selectedEdge = -1;
            }
            else if (activeTool == TOOL_SELECT_EDGE && selectedEdge >= 0 &&
                     selectedEdge < graph.edgeCount)
            {
                int source = graph.edges[selectedEdge].source;
                int destination = graph.edges[selectedEdge].destination;
                if (removeEdge(&graph, selectedEdge))
                {
                    sprintf(statusMessage, "Deleted edge V%d -- V%d.", source, destination);
                    deleted = 1;
                }
                selectedEdge = -1;
            }
            else
            {
                sprintf(statusMessage, "Select a node or edge first, then press DELETE.");
            }

            if (deleted)
            {
                primExecuted = 0;
                kruskalExecuted = 0;
                dijkstraExecuted = 0;
                bellmanFordExecuted = 0;
                comparisonExecuted = 0;
                shortestPathComparisonExecuted = 0;
                selectingComparisonSource = 0;
                selectingDijkstraSource = 0;
                selectingBellmanFordSource = 0;
                playbackPlaying = 0;
                playbackStep = 0;
                playbackTotalSteps = 0;
                playbackAccumulator = 0.0f;
                enteringWeight = 0;
                editingEdge = 0;
                weightInput[0] = '\0';
                weightLength = 0;
            }
        }

        // ========================================
        // EDIT SELECTED EDGE USING E
        // ========================================

        if (!comparisonExecuted && !shortestPathComparisonExecuted && !selectingComparisonSource &&
            !enteringWeight &&
            activeTool == TOOL_SELECT_EDGE &&
            selectedEdge != -1 &&
            IsKeyPressed(KEY_E))
        {
            enteringWeight = 1;

            editingEdge = 1;

            int currentWeight =
                graph.edges[selectedEdge].weight;

            sprintf(
                weightInput,
                "%d",
                currentWeight
            );

            weightLength = (int)strlen(weightInput);

            sprintf(
                statusMessage,
                "Editing edge weight. Press ENTER to save."
            );
        }


        // ========================================
        // ALGORITHM BUTTONS
        // ========================================

        if (!comparisonExecuted && !shortestPathComparisonExecuted && !selectingComparisonSource &&
            !toolButtonClicked &&
            !enteringWeight &&
            IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        {
            // ------------------------------------
            // PRIM
            // ------------------------------------

            if (CheckCollisionPointRec(
                    mousePosition,
                    primButton))
            {
                comparisonExecuted = 0;
                kruskalExecuted = 0;
                dijkstraExecuted = 0;
                bellmanFordExecuted = 0;

                selectingDijkstraSource = 0;
                selectingBellmanFordSource = 0;

                if (primMSTResult(
                        &graph,
                        &primResult))
                {
                    primExecuted = 1;

                    sprintf(
                        statusMessage,
                        "Prim MST completed! Total Weight: %d",
                        primResult.totalWeight
                    );
                }
                else
                {
                    primExecuted = 0;

                    sprintf(
                        statusMessage,
                        "Prim failed! Graph must be connected."
                    );
                }

                selectedNode = -1;
                targetNode = -1;
                selectedEdge = -1;
            }

            // ------------------------------------
            // KRUSKAL
            // ------------------------------------

            else if (CheckCollisionPointRec(
                         mousePosition,
                         kruskalButton))
            {
                comparisonExecuted = 0;
                primExecuted = 0;
                dijkstraExecuted = 0;
                bellmanFordExecuted = 0;

                selectingDijkstraSource = 0;
                selectingBellmanFordSource = 0;

                if (kruskalMSTResult(
                        &graph,
                        &kruskalResult))
                {
                    kruskalExecuted = 1;

                    sprintf(
                        statusMessage,
                        "Kruskal MST completed! Total Weight: %d",
                        kruskalResult.totalWeight
                    );
                }
                else
                {
                    kruskalExecuted = 0;

                    sprintf(
                        statusMessage,
                        "Kruskal failed! Graph must be connected."
                    );
                }

                selectedNode = -1;
                targetNode = -1;
                selectedEdge = -1;
            }

            // ------------------------------------
            // DIJKSTRA
            // ------------------------------------

            else if (CheckCollisionPointRec(
                         mousePosition,
                         dijkstraButton))
            {
                comparisonExecuted = 0;
                primExecuted = 0;
                kruskalExecuted = 0;
                dijkstraExecuted = 0;
                bellmanFordExecuted = 0;
                selectingBellmanFordSource = 0;

                selectedNode = -1;
                targetNode = -1;
                selectedEdge = -1;

                if (nodeCount < 1)
                {
                    selectingDijkstraSource = 0;

                    sprintf(
                        statusMessage,
                        "Create at least one node first."
                    );
                }
                else
                {
                    selectingDijkstraSource = 1;

                    sprintf(
                        statusMessage,
                        "Select a source vertex for Dijkstra."
                    );
                }
            }

            // ------------------------------------
            // PRIM VS KRUSKAL COMPARISON
            // ------------------------------------

            else if (CheckCollisionPointRec(
                         mousePosition,
                         compareButton))
            {
                primExecuted = 0;
                kruskalExecuted = 0;
                dijkstraExecuted = 0;
                bellmanFordExecuted = 0;
                selectingDijkstraSource = 0;
                selectingBellmanFordSource = 0;

                selectedNode = -1;
                targetNode = -1;
                selectedEdge = -1;

                if (primMSTResult(&graph, &primResult) &&
                    kruskalMSTResult(&graph, &kruskalResult))
                {
                    primExecutionTime =
                        measurePrimExecutionTime(&graph, &primResult);

                    kruskalExecutionTime =
                        measureKruskalExecutionTime(&graph, &kruskalResult);

                    comparisonExecuted = 1;

                    sprintf(
                        statusMessage,
                        "Prim vs Kruskal comparison completed. Press ESC to close."
                    );
                }
                else
                {
                    comparisonExecuted = 0;

                    sprintf(
                        statusMessage,
                        "Comparison failed. Create a connected graph first."
                    );
                }
            }

            // ------------------------------------
            // DIJKSTRA VS BELLMAN-FORD COMPARISON
            // ------------------------------------

            else if (CheckCollisionPointRec(mousePosition, shortestCompareButton))
            {
                comparisonExecuted = 0;
                shortestPathComparisonExecuted = 0;
                primExecuted = 0;
                kruskalExecuted = 0;
                dijkstraExecuted = 0;
                bellmanFordExecuted = 0;
                selectingDijkstraSource = 0;
                selectingBellmanFordSource = 0;
                selectedNode = -1;
                targetNode = -1;
                selectedEdge = -1;
                if (nodeCount < 1)
                {
                    selectingComparisonSource = 0;
                    sprintf(statusMessage, "Create at least one node first.");
                }
                else
                {
                    selectingComparisonSource = 1;
                    sprintf(statusMessage, "Select one source vertex for both algorithms.");
                }
            }

            // ------------------------------------
            // BELLMAN-FORD
            // ------------------------------------

            else if (CheckCollisionPointRec(
                         mousePosition,
                         bellmanFordButton))
            {
                comparisonExecuted = 0;
                primExecuted = 0;
                kruskalExecuted = 0;
                dijkstraExecuted = 0;
                bellmanFordExecuted = 0;
                selectingDijkstraSource = 0;
                selectingBellmanFordSource = 0;

                selectedNode = -1;
                targetNode = -1;
                selectedEdge = -1;

                if (nodeCount < 1)
                {
                    sprintf(
                        statusMessage,
                        "Create at least one node first."
                    );
                }
                else
                {
                    selectingBellmanFordSource = 1;

                    sprintf(
                        statusMessage,
                        "Select a source vertex for Bellman-Ford."
                    );
                }
            }
        }


        // ========================================
        // CANVAS INTERACTION
        // ========================================

        if (!comparisonExecuted && !shortestPathComparisonExecuted &&
            !toolButtonClicked &&
            !enteringWeight &&
            IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
            CheckCollisionPointRec(mousePosition, canvas))
        {
            int clickedNode = -1;

            int clickedEdge = -1;

            // ------------------------------------
            // FIND CLICKED NODE
            // ------------------------------------

            for (int i = 0; i < nodeCount; i++)
            {
                if (CheckCollisionPointCircle(
                        mousePosition,
                        nodes[i],
                        NODE_RADIUS))
                {
                    clickedNode = i;
                    break;
                }
            }


            // ------------------------------------
            // COMPARISON SOURCE SELECTION
            // ------------------------------------

            if (selectingComparisonSource)
            {
                if (clickedNode != -1)
                {
                    freeAlgorithmEventLog(&dijkstraEvents);
                    freeAlgorithmEventLog(&bellmanEvents);
                    initAlgorithmEventLog(&dijkstraEvents);
                    initAlgorithmEventLog(&bellmanEvents);
                    comparisonSource = clickedNode;
                    comparisonDijkstraValid = 0;
                    comparisonBellmanValid = 0;
                    comparisonDijkstraValid = dijkstraRecord(
                        &graph, clickedNode, &comparisonDijkstraResult, &dijkstraEvents);
                    comparisonBellmanValid = bellmanFordRecord(
                        &graph, clickedNode, &comparisonBellmanResult, &bellmanEvents);

                    /* Time the legacy result functions, excluding event-log overhead. */
                    if (comparisonDijkstraValid)
                    {
                        DijkstraResult timedDijkstra = {0};
                        clock_t dStart = clock();
                        for (int run = 0; run < TIME_TEST_RUNS; run++)
                            dijkstraResult(&graph, clickedNode, &timedDijkstra);
                        clock_t dEnd = clock();
                        comparisonDijkstraTime =
                            (double)(dEnd - dStart) * 1000000.0 /
                            CLOCKS_PER_SEC / TIME_TEST_RUNS;
                    }
                    else comparisonDijkstraTime = -1.0;

                    if (comparisonBellmanValid)
                    {
                        BellmanFordResult timedBellman = {0};
                        clock_t bStart = clock();
                        for (int run = 0; run < TIME_TEST_RUNS; run++)
                            bellmanFordResult(&graph, clickedNode, &timedBellman);
                        clock_t bEnd = clock();
                        comparisonBellmanTime =
                            (double)(bEnd - bStart) * 1000000.0 /
                            CLOCKS_PER_SEC / TIME_TEST_RUNS;
                    }
                    else comparisonBellmanTime = -1.0;
                    playbackTotalSteps = dijkstraEvents.count > bellmanEvents.count ?
                        dijkstraEvents.count : bellmanEvents.count;
                    playbackStep = 0;
                    playbackPlaying = 0;
                    playbackAccumulator = 0.0f;
                    shortestPathComparisonExecuted =
                        comparisonDijkstraValid || comparisonBellmanValid;
                    selectingComparisonSource = 0;
                    sprintf(statusMessage, "Dijkstra vs Bellman-Ford comparison recorded for source V%d.", clickedNode);
                }
            }

            // ------------------------------------
            // DIJKSTRA SOURCE SELECTION
            // ------------------------------------

            else if (selectingDijkstraSource)
            {
                if (clickedNode != -1)
                {
                    if (dijkstraResult(
                            &graph,
                            clickedNode,
                            &dijkstraResultData))
                    {
                        dijkstraExecuted = 1;

                        sprintf(
                            statusMessage,
                            "Dijkstra completed from V%d.",
                            clickedNode
                        );
                    }
                    else
                    {
                        dijkstraExecuted = 0;

                        sprintf(
                            statusMessage,
                            "Dijkstra cannot run with negative edge weights or invalid graph data."
                        );
                    }

                    selectingDijkstraSource = 0;
                }
            }

            // ------------------------------------
            // BELLMAN-FORD SOURCE SELECTION
            // ------------------------------------

            else if (selectingBellmanFordSource)
            {
                if (clickedNode != -1)
                {
                    if (bellmanFordResult(
                            &graph,
                            clickedNode,
                            &bellmanFordResultData))
                    {
                        bellmanFordExecuted = 1;

                        if (bellmanFordResultData.hasNegativeCycle)
                        {
                            sprintf(
                                statusMessage,
                                "Bellman-Ford detected a reachable negative cycle."
                            );
                        }
                        else
                        {
                            sprintf(
                                statusMessage,
                                "Bellman-Ford completed from V%d.",
                                clickedNode
                            );
                        }
                    }
                    else
                    {
                        bellmanFordExecuted = 0;

                        sprintf(
                            statusMessage,
                            "Bellman-Ford failed. Check graph data."
                        );
                    }

                    selectingBellmanFordSource = 0;
                }
            }

            // ------------------------------------
            // NORMAL EDITOR TOOLS
            // ------------------------------------

            else
            {
                switch (activeTool)
                {
                    // ================================
                    // CREATE NODE MODE
                    // ================================

                    case TOOL_CREATE_NODE:

                        if (clickedNode == -1)
                        {
                            if (nodeCount < MAX_VERTICES)
                            {
                                nodes[nodeCount] = mousePosition;

                                nodeCount++;

                                graph.vertexCount = nodeCount;

                                primExecuted = 0;
                                kruskalExecuted = 0;
                                dijkstraExecuted = 0;
                                bellmanFordExecuted = 0;
                                comparisonExecuted = 0;

                                sprintf(
                                    statusMessage,
                                    "Created V%d.",
                                    nodeCount - 1
                                );
                            }
                            else
                            {
                                sprintf(
                                    statusMessage,
                                    "Maximum vertex limit reached."
                                );
                            }
                        }
                        else
                        {
                            sprintf(
                                statusMessage,
                                "Create Node mode: click empty canvas."
                            );
                        }

                        break;


                    // ================================
                    // SELECT NODE MODE
                    // ================================

                    case TOOL_SELECT_NODE:

                        if (clickedNode != -1)
                        {
                            selectedEdge = -1;

                            if (selectedNode == clickedNode)
                            {
                                selectedNode = -1;

                                sprintf(
                                    statusMessage,
                                    "Node selection cancelled."
                                );
                            }
                            else
                            {
                                selectedNode = clickedNode;

                                sprintf(
                                    statusMessage,
                                    "Selected V%d.",
                                    selectedNode
                                );
                            }
                        }
                        else
                        {
                            selectedNode = -1;

                            sprintf(
                                statusMessage,
                                "Click a node to select it."
                            );
                        }

                        break;


                    // ================================
                    // CONNECT NODES MODE
                    // ================================

                    case TOOL_CONNECT_NODES:

                        if (clickedNode != -1)
                        {
                            selectedEdge = -1;

                            if (selectedNode == -1)
                            {
                                selectedNode = clickedNode;

                                sprintf(
                                    statusMessage,
                                    "Selected V%d. Select destination.",
                                    clickedNode
                                );
                            }
                            else if (selectedNode == clickedNode)
                            {
                                selectedNode = -1;
                                targetNode = -1;

                                sprintf(
                                    statusMessage,
                                    "Connection cancelled."
                                );
                            }
                            else
                            {
                                targetNode = clickedNode;

                                enteringWeight = 1;

                                editingEdge = 0;

                                weightLength = 0;

                                weightInput[0] = '\0';

                                sprintf(
                                    statusMessage,
                                    "Enter edge weight and press ENTER."
                                );
                            }
                        }
                        else
                        {
                            sprintf(
                                statusMessage,
                                "Connect Nodes mode: select two nodes."
                            );
                        }

                        break;


                    // ================================
                    // SELECT EDGE MODE
                    // ================================

                    case TOOL_SELECT_EDGE:

                        if (clickedNode == -1)
                        {
                            for (int i = 0;
                                 i < graph.edgeCount;
                                 i++)
                            {
                                int source =
                                    graph.edges[i].source;

                                int destination =
                                    graph.edges[i].destination;

                                if (isPointNearEdge(
                                        mousePosition,
                                        nodes[source],
                                        nodes[destination]))
                                {
                                    clickedEdge = i;
                                    break;
                                }
                            }
                        }

                        if (clickedEdge != -1)
                        {
                            selectedNode = -1;
                            targetNode = -1;

                            if (selectedEdge == clickedEdge)
                            {
                                selectedEdge = -1;

                                sprintf(
                                    statusMessage,
                                    "Edge selection cancelled."
                                );
                            }
                            else
                            {
                                selectedEdge = clickedEdge;

                                sprintf(
                                    statusMessage,
                                    "Selected Edge V%d -- V%d | Weight: %d",
                                    graph.edges[clickedEdge].source,
                                    graph.edges[clickedEdge].destination,
                                    graph.edges[clickedEdge].weight
                                );
                            }
                        }
                        else
                        {
                            selectedEdge = -1;

                            sprintf(
                                statusMessage,
                                "Click an edge to select it."
                            );
                        }

                        break;
                }
            }
        }


        // ========================================
        // WEIGHT INPUT
        // ========================================

        if (enteringWeight)
        {
            int key = GetCharPressed();

            while (key > 0)
            {
                if (((key >= '0' && key <= '9') ||
                     (key == '-' && weightLength == 0)) &&
                    weightLength < MAX_WEIGHT_INPUT)
                {
                    weightInput[weightLength] = (char)key;

                    weightLength++;

                    weightInput[weightLength] = '\0';
                }

                key = GetCharPressed();
            }

            // ------------------------------------
            // BACKSPACE
            // ------------------------------------

            if (IsKeyPressed(KEY_BACKSPACE) &&
                weightLength > 0)
            {
                weightLength--;

                weightInput[weightLength] = '\0';
            }

            // ------------------------------------
            // ENTER
            // ------------------------------------

            if (IsKeyPressed(KEY_ENTER))
            {
                char *endPointer;

                errno = 0;

                long weight = strtol(
                    weightInput,
                    &endPointer,
                    10
                );

                if (weightLength == 0 ||
                    endPointer == weightInput ||
                    *endPointer != '\0' ||
                    errno == ERANGE ||
                    weight < INT_MIN ||
                    weight > INT_MAX)
                {
                    sprintf(
                        statusMessage,
                        "Invalid weight! Enter a valid number."
                    );
                }

                // --------------------------------
                // EDIT EXISTING EDGE
                // --------------------------------

                else if (editingEdge)
                {
                    int source =
                        graph.edges[selectedEdge].source;

                    int destination =
                        graph.edges[selectedEdge].destination;

                    graph.edges[selectedEdge].weight = (int)weight;

                    graph.adjacencyMatrix[source][destination] =
                        (int)weight;

                    graph.adjacencyMatrix[destination][source] =
                        (int)weight;

                    primExecuted = 0;
                    kruskalExecuted = 0;
                    dijkstraExecuted = 0;
                    bellmanFordExecuted = 0;
                    comparisonExecuted = 0;

                    sprintf(
                        statusMessage,
                        "Edge weight updated to %ld.",
                        weight
                    );

                    editingEdge = 0;

                    enteringWeight = 0;
                }

                // --------------------------------
                // CREATE NEW EDGE
                // --------------------------------

                else if (addEdge(
                             &graph,
                             selectedNode,
                             targetNode,
                             (int)weight))
                {
                    primExecuted = 0;
                    kruskalExecuted = 0;
                    dijkstraExecuted = 0;
                    bellmanFordExecuted = 0;
                    comparisonExecuted = 0;

                    sprintf(
                        statusMessage,
                        "Edge V%d -- V%d created. Weight: %ld",
                        selectedNode,
                        targetNode,
                        weight
                    );

                    selectedNode = -1;

                    targetNode = -1;

                    enteringWeight = 0;
                }

                else
                {
                    sprintf(
                        statusMessage,
                        "Edge already exists or is invalid!"
                    );

                    selectedNode = -1;

                    targetNode = -1;

                    enteringWeight = 0;
                }

                weightInput[0] = '\0';

                weightLength = 0;
            }

            // ------------------------------------
            // ESCAPE
            // ------------------------------------

            if (IsKeyPressed(KEY_ESCAPE))
            {
                enteringWeight = 0;

                if (editingEdge)
                {
                    editingEdge = 0;

                    sprintf(
                        statusMessage,
                        "Edge editing cancelled."
                    );
                }
                else
                {
                    selectedNode = -1;

                    targetNode = -1;

                    sprintf(
                        statusMessage,
                        "Edge creation cancelled."
                    );
                }

                weightInput[0] = '\0';

                weightLength = 0;
            }
        }


        // ========================================
        // CANCEL DIJKSTRA SOURCE SELECTION
        // ========================================

        if (selectingComparisonSource && IsKeyPressed(KEY_ESCAPE))
        {
            selectingComparisonSource = 0;
            sprintf(statusMessage, "Comparison source selection cancelled.");
        }

        if (selectingDijkstraSource &&
            IsKeyPressed(KEY_ESCAPE))
        {
            selectingDijkstraSource = 0;

            sprintf(
                statusMessage,
                "Dijkstra source selection cancelled."
            );
        }


        if (selectingBellmanFordSource &&
            IsKeyPressed(KEY_ESCAPE))
        {
            selectingBellmanFordSource = 0;

            sprintf(
                statusMessage,
                "Bellman-Ford source selection cancelled."
            );
        }


        // ========================================
        // COMPARISON PANEL MOUSE DRAGGING
        // ========================================

        if (comparisonExecuted || shortestPathComparisonExecuted)
        {
            /* Convert the pointer from screen space into comparison-camera space. */
            float comparisonBaseX =
                ((float)SCREEN_WIDTH + CANVAS_X) / 2.0f - 730.0f;
            Vector2 comparisonWorldMouse = {
                (mousePosition.x - comparisonBaseX - comparisonOffsetX) / comparisonZoom,
                (mousePosition.y - comparisonOffsetY) / comparisonZoom
            };

            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            {
                /* Grab only the panel's title strip, not its content/buttons. */
                Rectangle dragBar = shortestPathComparisonExecuted ?
                    (Rectangle){280.0f, 100.0f, 900.0f, 42.0f} :
                    (Rectangle){300.0f, 135.0f, 850.0f, 42.0f};

                if (CheckCollisionPointRec(comparisonWorldMouse, dragBar))
                {
                    comparisonDragging = 1;
                    comparisonLastMouse = mousePosition;
                }
            }

            if (comparisonDragging && IsMouseButtonDown(MOUSE_BUTTON_LEFT))
            {
                comparisonOffsetX += mousePosition.x - comparisonLastMouse.x;
                comparisonOffsetY += mousePosition.y - comparisonLastMouse.y;
                comparisonLastMouse = mousePosition;
            }

            if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
                comparisonDragging = 0;
        }
        else
        {
            comparisonDragging = 0;
        }

        // ========================================
        // SYNCHRONIZED COMPARISON PLAYBACK
        // ========================================

        if (shortestPathComparisonExecuted && playbackTotalSteps > 0)
        {
            if (IsKeyPressed(KEY_SPACE))
            {
                if (!playbackPlaying &&
                    playbackStep >= playbackTotalSteps - 1)
                {
                    playbackStep = 0;
                }
                playbackPlaying = !playbackPlaying;
            }
            if (IsKeyPressed(KEY_LEFT))
            {
                playbackPlaying = 0;
                if (playbackStep > 0) playbackStep--;
            }
            if (IsKeyPressed(KEY_RIGHT))
            {
                playbackPlaying = 0;
                if (playbackStep < playbackTotalSteps - 1) playbackStep++;
            }
            if (IsKeyPressed(KEY_R))
            {
                playbackPlaying = 0;
                playbackStep = 0;
            }
            if (IsKeyPressed(KEY_UP) && playbackSpeed < 4.0f) playbackSpeed *= 2.0f;
            if (IsKeyPressed(KEY_DOWN) && playbackSpeed > 0.25f) playbackSpeed *= 0.5f;

            if (playbackPlaying)
            {
                playbackAccumulator += GetFrameTime() * playbackSpeed;
                if (playbackAccumulator >= 0.35f)
                {
                    playbackAccumulator = 0.0f;
                    if (playbackStep < playbackTotalSteps - 1) playbackStep++;
                    else playbackPlaying = 0;
                }
            }

            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            {
                /* Playback buttons are drawn inside comparisonCamera, so undo
                   both the main-window scale and the comparison-panel transform. */
                Vector2 click = {
                    (mousePosition.x - comparisonOffsetX) / comparisonZoom,
                    (mousePosition.y - comparisonOffsetY) / comparisonZoom
                };

                if (!comparisonDragging)
                for (int buttonIndex = 0;
                     buttonIndex < PLAYBACK_BUTTON_COUNT;
                     buttonIndex++)
                {
                    if (!CheckCollisionPointRec(
                            click, getPlaybackButtonRect(buttonIndex)))
                    {
                        continue;
                    }

                    if (buttonIndex == 0)
                    {
                        if (playbackStep >= playbackTotalSteps - 1)
                        {
                            playbackStep = 0;
                        }
                        playbackPlaying = 1;
                    }
                    else if (buttonIndex == 1)
                    {
                        playbackPlaying = 0;
                    }
                    else if (buttonIndex == 2)
                    {
                        playbackPlaying = 0;
                        if (playbackStep > 0) playbackStep--;
                    }
                    else if (buttonIndex == 3)
                    {
                        playbackPlaying = 0;
                        if (playbackStep < playbackTotalSteps - 1) playbackStep++;
                    }
                    else if (buttonIndex == 4)
                    {
                        playbackPlaying = 0;
                        playbackStep = 0;
                        playbackAccumulator = 0.0f;
                    }
                    else if (buttonIndex == 5 && playbackSpeed > 0.25f)
                    {
                        playbackSpeed *= 0.5f;
                    }
                    else if (buttonIndex == 6 && playbackSpeed < 4.0f)
                    {
                        playbackSpeed *= 2.0f;
                    }

                    break;
                }
            }
        }

        // ========================================
        // DRAWING
        // ========================================

        BeginDrawing();

        ClearBackground((Color){12, 16, 24, 255});
        BeginMode2D(appCamera);


        // ========================================
        // HEADER
        // ========================================

        DrawRectangle(
            0,
            0,
            SCREEN_WIDTH,
            70,
            (Color){28, 35, 49, 255}
        );

        DrawText(
            "GraphX",
            25,
            17,
            32,
            SKYBLUE
        );

        DrawText(
            "Interactive Graph Algorithm Simulator",
            160,
            27,
            18,
            LIGHTGRAY
        );


        // ========================================
        // SIDEBAR
        // ========================================

        DrawRectangle(
            20,
            90,
            220,
            590,
            (Color){28, 35, 49, 255}
        );

        DrawText(
            "GRAPH CONTROLS",
            40,
            115,
            20,
            SKYBLUE
        );


        // ========================================
        // CREATE NODE BUTTON
        // ========================================

        DrawRectangleRec(
            createNodeButton,
            activeTool == TOOL_CREATE_NODE ?
            (Color){65, 75, 90, 255} :
            (Color){40, 50, 65, 255}
        );

        DrawRectangleLinesEx(
            createNodeButton,
            activeTool == TOOL_CREATE_NODE ? 2 : 1,
            activeTool == TOOL_CREATE_NODE ? RAYWHITE : GRAY
        );

        DrawText(
            "Create Node",
            48,
            164,
            18,
            RAYWHITE
        );


        // ========================================
        // SELECT NODE BUTTON
        // ========================================

        DrawRectangleRec(
            selectNodeButton,
            activeTool == TOOL_SELECT_NODE ?
            (Color){75, 70, 35, 255} :
            (Color){40, 50, 65, 255}
        );

        DrawRectangleLinesEx(
            selectNodeButton,
            activeTool == TOOL_SELECT_NODE ? 2 : 1,
            activeTool == TOOL_SELECT_NODE ? GOLD : GRAY
        );

        DrawText(
            "Select Node",
            48,
            204,
            18,
            GOLD
        );


        // ========================================
        // CONNECT NODES BUTTON
        // ========================================

        DrawRectangleRec(
            connectNodesButton,
            activeTool == TOOL_CONNECT_NODES ?
            (Color){35, 85, 60, 255} :
            (Color){40, 50, 65, 255}
        );

        DrawRectangleLinesEx(
            connectNodesButton,
            activeTool == TOOL_CONNECT_NODES ? 2 : 1,
            activeTool == TOOL_CONNECT_NODES ? GREEN : GRAY
        );

        DrawText(
            "Connect Nodes",
            48,
            244,
            18,
            GREEN
        );


        // ========================================
        // SELECT EDGE BUTTON
        // ========================================

        DrawRectangleRec(
            selectEdgeButton,
            activeTool == TOOL_SELECT_EDGE ?
            (Color){90, 60, 35, 255} :
            (Color){40, 50, 65, 255}
        );

        DrawRectangleLinesEx(
            selectEdgeButton,
            activeTool == TOOL_SELECT_EDGE ? 2 : 1,
            activeTool == TOOL_SELECT_EDGE ? ORANGE : GRAY
        );

        DrawText(
            "Select Edge",
            48,
            284,
            18,
            ORANGE
        );


        // ========================================
        // EDIT WEIGHT SHORTCUT
        // ========================================

        DrawText(
            "Press E: Edit Weight",
            40,
            325,
            15,
            YELLOW
        );


        // ========================================
        // ALGORITHM SECTION
        // ========================================

        DrawText(
            "Select Algorithm",
            40,
            345,
            18,
            RAYWHITE
        );


        // ========================================
        // PRIM BUTTON
        // ========================================

        DrawRectangleRec(
            primButton,
            primExecuted ?
            (Color){45, 100, 75, 255} :
            (Color){40, 50, 65, 255}
        );

        DrawRectangleLinesEx(
            primButton,
            1,
            primExecuted ? GREEN : GRAY
        );

        DrawText(
            "Prim's Algorithm",
            48,
            383,
            16,
            RAYWHITE
        );


        // ========================================
        // KRUSKAL BUTTON
        // ========================================

        DrawRectangleRec(
            kruskalButton,
            kruskalExecuted ?
            (Color){45, 100, 75, 255} :
            (Color){40, 50, 65, 255}
        );

        DrawRectangleLinesEx(
            kruskalButton,
            1,
            kruskalExecuted ? GREEN : GRAY
        );

        DrawText(
            "Kruskal's Algorithm",
            48,
            418,
            16,
            RAYWHITE
        );


        // ========================================
        // DIJKSTRA BUTTON
        // ========================================

        DrawRectangleRec(
            dijkstraButton,
            dijkstraExecuted ?
            (Color){45, 100, 75, 255} :
            (Color){40, 50, 65, 255}
        );

        DrawRectangleLinesEx(
            dijkstraButton,
            1,
            dijkstraExecuted ? GREEN : GRAY
        );

        DrawText(
            "Dijkstra's Algorithm",
            48,
            498,
            16,
            RAYWHITE
        );


        // ========================================
        // COMPARE BUTTON
        // ========================================

        DrawRectangleRec(
            compareButton,
            comparisonExecuted ?
            (Color){45, 75, 105, 255} :
            (Color){40, 65, 85, 255}
        );

        DrawRectangleLinesEx(
            compareButton,
            comparisonExecuted ? 2 : 1,
            comparisonExecuted ? SKYBLUE : GRAY
        );

        DrawText(
            "Compare Prim vs Kruskal",
            43,
            456,
            14,
            RAYWHITE
        );


        // ========================================
        // BELLMAN-FORD BUTTON
        // ========================================

        DrawRectangleRec(
            bellmanFordButton,
            bellmanFordExecuted ?
            (Color){45, 100, 75, 255} :
            (Color){40, 50, 65, 255}
        );

        DrawRectangleLinesEx(
            bellmanFordButton,
            1,
            bellmanFordExecuted ? GREEN : GRAY
        );

        DrawText(
            "Bellman-Ford Algorithm",
            43,
            535,
            14,
            RAYWHITE
        );


        DrawRectangleRec(
            shortestCompareButton,
            shortestPathComparisonExecuted ?
            (Color){45, 75, 105, 255} : (Color){40, 65, 85, 255}
        );
        DrawRectangleLinesEx(shortestCompareButton, 1,
                             shortestPathComparisonExecuted ? SKYBLUE : GRAY);
        DrawText("Compare Dijkstra vs BF", 42, 574, 14, RAYWHITE);

        // ========================================
        // CANVAS
        // ========================================

        DrawRectangle(
            CANVAS_X,
            CANVAS_Y,
            CANVAS_WIDTH,
            CANVAS_HEIGHT,
            (Color){24, 30, 42, 255}
        );

        DrawText(
            "GRAPH VISUALIZATION AREA",
            285,
            110,
            20,
            SKYBLUE
        );


        // ========================================
        // DRAW EDGES
        // ========================================

        for (int i = 0; i < graph.edgeCount; i++)
        {
            int source = graph.edges[i].source;

            int destination = graph.edges[i].destination;

            int weight = graph.edges[i].weight;

            Color edgeColor = LIGHTGRAY;

            float edgeThickness = 3.0f;


            // ------------------------------------
            // PRIM RESULT
            // ------------------------------------

            if (primExecuted)
            {
                for (int j = 0;
                     j < primResult.edgeCount;
                     j++)
                {
                    int a = primResult.edges[j].source;

                    int b = primResult.edges[j].destination;

                    if ((source == a && destination == b) ||
                        (source == b && destination == a))
                    {
                        edgeColor = GREEN;

                        edgeThickness = 6.0f;

                        break;
                    }
                }
            }


            // ------------------------------------
            // KRUSKAL RESULT
            // ------------------------------------

            if (kruskalExecuted)
            {
                for (int j = 0;
                     j < kruskalResult.edgeCount;
                     j++)
                {
                    int a = kruskalResult.edges[j].source;

                    int b = kruskalResult.edges[j].destination;

                    if ((source == a && destination == b) ||
                        (source == b && destination == a))
                    {
                        edgeColor = GREEN;

                        edgeThickness = 6.0f;

                        break;
                    }
                }
            }


            // ------------------------------------
            // SELECTED EDGE
            // ------------------------------------

            if (i == selectedEdge)
            {
                edgeColor = ORANGE;

                edgeThickness = 6.0f;
            }


            DrawLineEx(
                nodes[source],
                nodes[destination],
                edgeThickness,
                edgeColor
            );


            // Edge weight position

            Vector2 midpoint = {
                (nodes[source].x + nodes[destination].x) / 2,
                (nodes[source].y + nodes[destination].y) / 2
            };


            DrawCircleV(
                midpoint,
                13,
                DARKGRAY
            );


            DrawText(
                TextFormat("%d", weight),
                (int)midpoint.x - 10,
                (int)midpoint.y - 8,
                16,
                YELLOW
            );
        }


        // ========================================
        // DRAW NODES
        // ========================================

        for (int i = 0; i < nodeCount; i++)
        {
            Color nodeColor = SKYBLUE;

            if (i == selectedNode)
            {
                nodeColor = GOLD;
            }

            if (i == targetNode)
            {
                nodeColor = GREEN;
            }


            DrawCircleV(
                nodes[i],
                NODE_RADIUS,
                nodeColor
            );


            DrawCircleLinesV(
                nodes[i],
                NODE_RADIUS,
                RAYWHITE
            );


            DrawText(
                TextFormat("V%d", i),
                (int)nodes[i].x - 12,
                (int)nodes[i].y - 8,
                16,
                DARKBLUE
            );
        }


        // ========================================
        // CURRENT RECORDED EVENT HIGHLIGHT
        // ========================================

        if (shortestPathComparisonExecuted && playbackTotalSteps > 0)
        {
            int dIndex = getTimelineEventIndex(
                playbackStep, playbackTotalSteps, dijkstraEvents.count);
            int bIndex = getTimelineEventIndex(
                playbackStep, playbackTotalSteps, bellmanEvents.count);
            if (dIndex >= 0 && dIndex < dijkstraEvents.count)
            {
                AlgorithmEvent *event = &dijkstraEvents.events[dIndex];
                if (event->edgeSource >= 0 && event->edgeSource < nodeCount &&
                    event->edgeDestination >= 0 && event->edgeDestination < nodeCount)
                {
                    DrawLineEx(nodes[event->edgeSource], nodes[event->edgeDestination],
                               5.0f, SKYBLUE);
                }
                if (event->currentVertex >= 0 && event->currentVertex < nodeCount)
                    DrawCircleLinesV(nodes[event->currentVertex], NODE_RADIUS + 5, SKYBLUE);
            }
            if (bIndex >= 0 && bIndex < bellmanEvents.count)
            {
                AlgorithmEvent *event = &bellmanEvents.events[bIndex];
                if (event->edgeSource >= 0 && event->edgeSource < nodeCount &&
                    event->edgeDestination >= 0 && event->edgeDestination < nodeCount)
                {
                    DrawLineEx(nodes[event->edgeSource], nodes[event->edgeDestination],
                               3.0f, ORANGE);
                }
                if (event->currentVertex >= 0 && event->currentVertex < nodeCount)
                    DrawCircleLinesV(nodes[event->currentVertex], NODE_RADIUS + 8, ORANGE);
            }
        }

        // ========================================
        // DIJKSTRA RESULTS PANEL
        // ========================================

        if (dijkstraExecuted)
        {
            DrawRectangle(
                900,
                125,
                260,
                240,
                (Color){35, 43, 58, 240}
            );

            DrawRectangleLines(
                900,
                125,
                260,
                240,
                SKYBLUE
            );


            DrawText(
                "SHORTEST DISTANCES",
                915,
                140,
                18,
                SKYBLUE
            );


            DrawText(
                TextFormat(
                    "Source: V%d",
                    dijkstraResultData.source
                ),
                915,
                170,
                16,
                YELLOW
            );


            for (int i = 0;
                 i < dijkstraResultData.vertexCount && i < 8;
                 i++)
            {
                if (dijkstraResultData.distance[i] == INT_MAX)
                {
                    DrawText(
                        TextFormat("V%d : Unreachable", i),
                        915,
                        200 + (i * 19),
                        15,
                        LIGHTGRAY
                    );
                }
                else
                {
                    DrawText(
                        TextFormat(
                            "V%d : %d",
                            i,
                            dijkstraResultData.distance[i]
                        ),
                        915,
                        200 + (i * 19),
                        15,
                        GREEN
                    );
                }
            }


            if (dijkstraResultData.vertexCount > 8)
            {
                DrawText(
                    "Only first 8 results shown.",
                    915,
                    350,
                    12,
                    LIGHTGRAY
                );
            }
        }


        // ========================================
        // BELLMAN-FORD RESULTS PANEL
        // ========================================

        if (bellmanFordExecuted)
        {
            DrawRectangle(
                900,
                385,
                260,
                250,
                (Color){35, 43, 58, 240}
            );

            DrawRectangleLines(
                900,
                385,
                260,
                250,
                SKYBLUE
            );

            DrawText(
                "BELLMAN-FORD RESULTS",
                912,
                398,
                16,
                SKYBLUE
            );

            DrawText(
                TextFormat("Source: V%d", bellmanFordResultData.source),
                912,
                423,
                15,
                YELLOW
            );

            if (bellmanFordResultData.hasNegativeCycle)
            {
                DrawText(
                    "NEGATIVE CYCLE DETECTED",
                    912,
                    450,
                    13,
                    RED
                );
            }
            else
            {
                for (int i = 0;
                     i < bellmanFordResultData.vertexCount && i < 7;
                     i++)
                {
                    if (bellmanFordResultData.distance[i] == INT_MAX)
                    {
                        DrawText(
                            TextFormat("V%d : Unreachable", i),
                            912,
                            450 + (i * 20),
                            14,
                            LIGHTGRAY
                        );
                    }
                    else
                    {
                        DrawText(
                            TextFormat(
                                "V%d : %d",
                                i,
                                bellmanFordResultData.distance[i]
                            ),
                            912,
                            450 + (i * 20),
                            14,
                            GREEN
                        );
                    }
                }
            }

            DrawText(
                TextFormat("Iterations: %d", bellmanFordResultData.iterations),
                912,
                610,
                13,
                LIGHTGRAY
            );
        }


        // ========================================
        // PRIM VS KRUSKAL COMPARISON PANEL
        // ========================================

        if (comparisonExecuted)
        {
            Camera2D comparisonCamera = {0};
            comparisonCamera.offset = (Vector2){
                ((float)SCREEN_WIDTH + CANVAS_X) / 2.0f - 730.0f + comparisonOffsetX, comparisonOffsetY
            };
            comparisonCamera.target = (Vector2){0.0f, 0.0f};
            comparisonCamera.zoom = comparisonZoom;
            BeginMode2D(comparisonCamera);

            DrawRectangle(
                300,
                135,
                850,
                500,
                (Color){17, 23, 34, 248}
            );

            DrawRectangleLines(
                300,
                135,
                850,
                500,
                SKYBLUE
            );

            DrawText(
                "PRIM VS KRUSKAL COMPARISON",
                325,
                155,
                23,
                SKYBLUE
            );

            DrawText(
                TextFormat(
                    "Same input graph | Vertices: %d | Edges: %d",
                    graph.vertexCount,
                    graph.edgeCount
                ),
                325,
                185,
                15,
                LIGHTGRAY
            );

            DrawLine(720, 220, 720, 590, GRAY);

            // Prim column

            DrawText(
                "PRIM'S ALGORITHM",
                330,
                220,
                19,
                GREEN
            );

            DrawText(
                TextFormat(
                    "MST Total Weight: %d",
                    primResult.totalWeight
                ),
                330,
                255,
                16,
                RAYWHITE
            );

            DrawText(
                TextFormat(
                    "Average Time: %.2f microseconds",
                    primExecutionTime
                ),
                330,
                282,
                15,
                YELLOW
            );

            DrawText(
                "Time Complexity: O(V^2)",
                330,
                309,
                15,
                LIGHTGRAY
            );

            DrawText(
                "Selected MST Edges:",
                330,
                345,
                16,
                SKYBLUE
            );

            for (int i = 0; i < primResult.edgeCount && i < 9; i++)
            {
                DrawText(
                    TextFormat(
                        "V%d -- V%d  (Weight: %d)",
                        primResult.edges[i].source,
                        primResult.edges[i].destination,
                        primResult.edges[i].weight
                    ),
                    340,
                    375 + (i * 21),
                    14,
                    LIGHTGRAY
                );
            }

            if (primResult.edgeCount > 9)
            {
                DrawText(
                    TextFormat(
                        "... and %d more edges",
                        primResult.edgeCount - 9
                    ),
                    340,
                    570,
                    13,
                    LIGHTGRAY
                );
            }

            // Kruskal column

            DrawText(
                "KRUSKAL'S ALGORITHM",
                745,
                220,
                19,
                GREEN
            );

            DrawText(
                TextFormat(
                    "MST Total Weight: %d",
                    kruskalResult.totalWeight
                ),
                745,
                255,
                16,
                RAYWHITE
            );

            DrawText(
                TextFormat(
                    "Average Time: %.2f microseconds",
                    kruskalExecutionTime
                ),
                745,
                282,
                15,
                YELLOW
            );

            DrawText(
                "Time Complexity: O(E log E)",
                745,
                309,
                15,
                LIGHTGRAY
            );

            DrawText(
                "Selected MST Edges:",
                745,
                345,
                16,
                SKYBLUE
            );

            for (int i = 0; i < kruskalResult.edgeCount && i < 9; i++)
            {
                DrawText(
                    TextFormat(
                        "V%d -- V%d  (Weight: %d)",
                        kruskalResult.edges[i].source,
                        kruskalResult.edges[i].destination,
                        kruskalResult.edges[i].weight
                    ),
                    755,
                    375 + (i * 21),
                    14,
                    LIGHTGRAY
                );
            }

            if (kruskalResult.edgeCount > 9)
            {
                DrawText(
                    TextFormat(
                        "... and %d more edges",
                        kruskalResult.edgeCount - 9
                    ),
                    755,
                    570,
                    13,
                    LIGHTGRAY
                );
            }

            DrawText(
                primResult.totalWeight == kruskalResult.totalWeight ?
                "Both algorithms produced the same MST weight." :
                "Warning: The algorithms produced different MST weights.",
                325,
                600,
                14,
                primResult.totalWeight == kruskalResult.totalWeight ?
                GREEN : RED
            );

            DrawText(
                "Press ESC to close comparison.",
                900,
                605,
                12,
                LIGHTGRAY
            );

            EndMode2D();
        }


        // ========================================
        // DIJKSTRA VS BELLMAN-FORD COMPARISON PANEL
        // ========================================

        if (shortestPathComparisonExecuted)
        {
            Camera2D comparisonCamera = {0};
            comparisonCamera.offset = (Vector2){
                ((float)SCREEN_WIDTH + CANVAS_X) / 2.0f - 730.0f + comparisonOffsetX, comparisonOffsetY
            };
            comparisonCamera.target = (Vector2){0.0f, 0.0f};
            comparisonCamera.zoom = comparisonZoom;
            BeginMode2D(comparisonCamera);

            const Color panelBackground = (Color){15, 21, 32, 250};
            const Color cardBackground = (Color){29, 38, 53, 255};
            const Color subtleText = (Color){174, 187, 203, 255};
            const Color dijkstraColor = (Color){82, 190, 245, 255};
            const Color bellmanColor = (Color){255, 166, 91, 255};

            DrawRectangle(280, 100, 900, 625, panelBackground);
            DrawRectangleLinesEx(
                (Rectangle){280, 100, 900, 625}, 2.0f, (Color){70, 105, 145, 255});
            DrawRectangle(280, 100, 900, 5, SKYBLUE);

            DrawText("SHORTEST-PATH ALGORITHM COMPARISON",
                     305, 116, 21, RAYWHITE);
            DrawText(TextFormat("Same graph  |  Source: V%d  |  Vertices: %d  |  Edges: %d",
                                comparisonSource, graph.vertexCount, graph.edgeCount),
                     306, 145, 13, subtleText);
            DrawText("ESC  Close", 1080, 117, 11, subtleText);

            /* Algorithm metric cards */
            int dijkstraSelections = 0;
            for (int eventIndex = 0; eventIndex < dijkstraEvents.count; eventIndex++)
            {
                if (dijkstraEvents.events[eventIndex].type == EVENT_SELECT_VERTEX)
                    dijkstraSelections++;
            }

            DrawRectangleRec((Rectangle){305, 170, 410, 91}, cardBackground);
            DrawRectangleLinesEx((Rectangle){305, 170, 410, 91}, 1.0f, dijkstraColor);
            DrawRectangle(305, 170, 5, 91, dijkstraColor);
            DrawText("DIJKSTRA", 322, 181, 18, dijkstraColor);
            DrawText("TIME COMPLEXITY", 322, 207, 10, subtleText);
            DrawText("O(V^2)", 322, 222, 17, RAYWHITE);
            DrawText("AVERAGE EXECUTION", 455, 207, 10, subtleText);
            if (comparisonDijkstraTime >= 0.0)
                DrawText(TextFormat("%.3f us", comparisonDijkstraTime),
                         455, 222, 17, YELLOW);
            else
                DrawText("Not measured", 455, 222, 15, subtleText);
            DrawText(comparisonDijkstraValid ? "AVAILABLE" : "NOT APPLICABLE",
                     585, 184, 12,
                     comparisonDijkstraValid ? GREEN : RED);
            DrawText(TextFormat("Selects: %d  |  Events: %d",
                                dijkstraSelections, dijkstraEvents.count),
                     585, 226, 10, subtleText);

            DrawRectangleRec((Rectangle){735, 170, 420, 91}, cardBackground);
            DrawRectangleLinesEx((Rectangle){735, 170, 420, 91}, 1.0f, bellmanColor);
            DrawRectangle(735, 170, 5, 91, bellmanColor);
            DrawText("BELLMAN-FORD", 752, 181, 18, bellmanColor);
            DrawText("TIME COMPLEXITY", 752, 207, 10, subtleText);
            DrawText("O(VE)", 752, 222, 17, RAYWHITE);
            DrawText("AVERAGE EXECUTION", 885, 207, 10, subtleText);
            if (comparisonBellmanTime >= 0.0)
                DrawText(TextFormat("%.3f us", comparisonBellmanTime),
                         885, 222, 17, YELLOW);
            else
                DrawText("Not measured", 885, 222, 15, subtleText);

            if (comparisonBellmanValid && comparisonBellmanResult.hasNegativeCycle)
                DrawText("NEGATIVE CYCLE", 1030, 184, 11, RED);
            else if (comparisonBellmanValid)
                DrawText("AVAILABLE", 1030, 184, 11, GREEN);
            else
                DrawText("INVALID", 1030, 184, 11, RED);

            DrawText(TextFormat("Passes: %d  |  Events: %d",
                                comparisonBellmanResult.iterations,
                                bellmanEvents.count),
                     1030, 226, 10, subtleText);

            /* Distance result tables */
            DrawRectangleRec((Rectangle){305, 275, 410, 145}, cardBackground);
            DrawRectangleLinesEx((Rectangle){305, 275, 410, 145}, 1.0f,
                                 (Color){55, 82, 110, 255});
            DrawText("DIJKSTRA DISTANCES", 322, 286, 14, dijkstraColor);
            DrawText("VERTEX", 325, 310, 10, subtleText);
            DrawText("DISTANCE FROM SOURCE", 450, 310, 10, subtleText);
            DrawLine(320, 326, 700, 326, (Color){65, 78, 96, 255});

            if (!comparisonDijkstraValid)
            {
                DrawText("Unavailable: Dijkstra cannot process",
                         322, 344, 12, RED);
                DrawText("a graph containing negative edge weights.",
                         322, 362, 12, RED);
            }
            else
            {
                int displayedDijkstra = comparisonDijkstraResult.vertexCount < 4 ?
                    comparisonDijkstraResult.vertexCount : 4;

                for (int i = 0; i < displayedDijkstra; i++)
                {
                    int y = 333 + i * 19;
                    DrawRectangle(320, y, 380, 18,
                                  (i % 2 == 0) ?
                                  (Color){36, 47, 64, 255} :
                                  (Color){29, 38, 53, 255});
                    DrawText(TextFormat("V%d", i), 330, y + 3, 11, RAYWHITE);

                    if (comparisonDijkstraResult.distance[i] == INT_MAX)
                        DrawText("Unreachable", 450, y + 3, 11, subtleText);
                    else
                        DrawText(TextFormat("%d",
                                            comparisonDijkstraResult.distance[i]),
                                 450, y + 3, 11, GREEN);
                }

                if (comparisonDijkstraResult.vertexCount > displayedDijkstra)
                    DrawText(TextFormat("+ %d more vertices",
                                        comparisonDijkstraResult.vertexCount -
                                        displayedDijkstra),
                             570, 407, 10, subtleText);
            }

            DrawRectangleRec((Rectangle){735, 275, 420, 145}, cardBackground);
            DrawRectangleLinesEx((Rectangle){735, 275, 420, 145}, 1.0f,
                                 (Color){110, 78, 55, 255});
            DrawText("BELLMAN-FORD DISTANCES", 752, 286, 14, bellmanColor);
            DrawText("VERTEX", 755, 310, 10, subtleText);
            DrawText("DISTANCE FROM SOURCE", 880, 310, 10, subtleText);
            DrawLine(750, 326, 1140, 326, (Color){82, 72, 65, 255});

            if (comparisonBellmanValid && comparisonBellmanResult.hasNegativeCycle)
            {
                DrawText("Negative cycle detected.", 752, 345, 13, RED);
                DrawText("Finite shortest distances are unavailable.",
                         752, 365, 12, RED);
            }
            else if (!comparisonBellmanValid)
            {
                DrawText("Bellman-Ford could not produce a valid result.",
                         752, 345, 12, RED);
            }
            else
            {
                int displayedBellman = comparisonBellmanResult.vertexCount < 4 ?
                    comparisonBellmanResult.vertexCount : 4;

                for (int i = 0; i < displayedBellman; i++)
                {
                    int y = 333 + i * 19;
                    DrawRectangle(750, y, 390, 18,
                                  (i % 2 == 0) ?
                                  (Color){45, 43, 42, 255} :
                                  (Color){29, 38, 53, 255});
                    DrawText(TextFormat("V%d", i), 760, y + 3, 11, RAYWHITE);

                    if (comparisonBellmanResult.distance[i] == INT_MAX)
                        DrawText("Unreachable", 880, y + 3, 11, subtleText);
                    else
                        DrawText(TextFormat("%d",
                                            comparisonBellmanResult.distance[i]),
                                 880, y + 3, 11, GREEN);
                }

                if (comparisonBellmanResult.vertexCount > displayedBellman)
                    DrawText(TextFormat("+ %d more vertices",
                                        comparisonBellmanResult.vertexCount -
                                        displayedBellman),
                             1010, 407, 10, subtleText);
            }

            /* Result interpretation */
            int distancesMatch = 1;
            if (!comparisonDijkstraValid || !comparisonBellmanValid ||
                comparisonBellmanResult.hasNegativeCycle)
            {
                distancesMatch = 0;
            }
            else
            {
                for (int i = 0; i < graph.vertexCount; i++)
                {
                    if (comparisonDijkstraResult.distance[i] !=
                        comparisonBellmanResult.distance[i])
                    {
                        distancesMatch = 0;
                        break;
                    }
                }
            }

            if (comparisonDijkstraValid && comparisonBellmanValid &&
                !comparisonBellmanResult.hasNegativeCycle)
            {
                DrawText(distancesMatch ?
                         "RESULT CHECK: Both algorithms produced matching shortest distances." :
                         "RESULT CHECK: Distance results differ; investigate the algorithms.",
                         306, 430, 12, distancesMatch ? GREEN : RED);
            }
            else if (!comparisonDijkstraValid)
            {
                DrawText("RESULT CHECK: Dijkstra is not applicable to this negative-weight graph.",
                         306, 430, 12, RED);
            }
            else
            {
                DrawText("RESULT CHECK: Bellman-Ford detected a negative cycle.",
                         306, 430, 12, RED);
            }

            /* Shared playback timeline */
            DrawLine(305, 452, 1155, 452, (Color){65, 78, 96, 255});
            DrawText("SYNCHRONIZED EXECUTION PLAYBACK", 306, 463, 14, RAYWHITE);
            DrawText(TextFormat("Step %d / %d",
                                playbackTotalSteps > 0 ? playbackStep + 1 : 0,
                                playbackTotalSteps),
                     1000, 463, 12, YELLOW);

            double progress = playbackTotalSteps > 1 ?
                (double)playbackStep / (playbackTotalSteps - 1) : 0.0;
            DrawRectangle(310, 485, 840, 9, (Color){48, 58, 73, 255});
            DrawRectangle(310, 485, (int)(840.0 * progress), 9, SKYBLUE);
            DrawCircle(310 + (int)(840.0 * progress), 489, 6, RAYWHITE);

            int dIndex = getTimelineEventIndex(
                playbackStep, playbackTotalSteps, dijkstraEvents.count);
            int bIndex = getTimelineEventIndex(
                playbackStep, playbackTotalSteps, bellmanEvents.count);

            AlgorithmEvent *dEvent = dIndex >= 0 ?
                &dijkstraEvents.events[dIndex] : NULL;
            AlgorithmEvent *bEvent = bIndex >= 0 ?
                &bellmanEvents.events[bIndex] : NULL;

            drawComparisonMiniGraph(
                &graph, nodes, (Rectangle){310, 500, 410, 76},
                dEvent, dijkstraColor, "DIJKSTRA - CURRENT OPERATION");
            drawComparisonMiniGraph(
                &graph, nodes, (Rectangle){735, 500, 420, 76},
                bEvent, bellmanColor, "BELLMAN-FORD - CURRENT OPERATION");

            if (dEvent != NULL)
            {
                DrawText(TextFormat("%s  |  %s",
                                    getAlgorithmEventTypeName(dEvent->type),
                                    TextSubtext(dEvent->explanation, 0, 68)),
                         310, 580, 9, dijkstraColor);
            }
            else
            {
                DrawText("Dijkstra has no event at this point.",
                         310, 580, 9, dijkstraColor);
            }

            if (bEvent != NULL)
            {
                DrawText(TextFormat("%s  |  %s",
                                    getAlgorithmEventTypeName(bEvent->type),
                                    TextSubtext(bEvent->explanation, 0, 68)),
                         735, 580, 9, bellmanColor);
            }
            else
            {
                DrawText("Bellman-Ford has no event at this point.",
                         735, 580, 9, bellmanColor);
            }

            drawEventDistanceSummary(dEvent, 310, 596, dijkstraColor);
            drawEventDistanceSummary(bEvent, 735, 596, bellmanColor);

            DrawText(TextFormat("Events: Dijkstra %d  |  Bellman-Ford %d  |  Speed: %.2fx",
                                dijkstraEvents.count, bellmanEvents.count,
                                playbackSpeed),
                     310, 613, 9, subtleText);

            const char *playbackLabels[PLAYBACK_BUTTON_COUNT] = {
                "Play", "Pause", "Previous", "Next", "Restart", "Slower", "Faster"
            };

            for (int i = 0; i < PLAYBACK_BUTTON_COUNT; i++)
            {
                Rectangle button = getPlaybackButtonRect(i);
                Color buttonColor = (Color){40, 54, 73, 255};

                if ((i == 0 && playbackPlaying) ||
                    (i == 1 && !playbackPlaying))
                {
                    buttonColor = (Color){49, 91, 119, 255};
                }

                DrawRectangleRec(button, buttonColor);
                DrawRectangleLinesEx(button, 1.0f, (Color){95, 119, 145, 255});

                int labelWidth = MeasureText(playbackLabels[i], 13);
                DrawText(playbackLabels[i],
                         (int)(button.x + (button.width - labelWidth) / 2.0f),
                         (int)button.y + 10, 13, RAYWHITE);
            }

            DrawText("Keyboard: Space Play/Pause  |  Left/Right Step  |  R Restart  |  Up/Down Speed",
                     310, 668, 10, subtleText);
            DrawText("Each graph highlights its own current operation; event steps are aligned by progress, not identical actions.",
                     310, 686, 9, subtleText);

            EndMode2D();
        }

        // ========================================
        // WEIGHT INPUT PANEL
        // ========================================

        if (enteringWeight)
        {
            DrawRectangle(
                480,
                610,
                430,
                45,
                (Color){40, 50, 65, 255}
            );


            DrawText(
                TextFormat(
                    "%s: %s",
                    editingEdge ? "Edit Weight" : "New Weight",
                    weightInput
                ),
                495,
                623,
                20,
                YELLOW
            );


            DrawText(
                "ENTER: Confirm | ESC: Cancel",
                700,
                625,
                14,
                LIGHTGRAY
            );
        }


        // ========================================
        // FOOTER
        // ========================================

        DrawText(
            TextFormat(
                "Nodes: %d | Edges: %d",
                nodeCount,
                graph.edgeCount
            ),
            20,
            710,
            16,
            LIGHTGRAY
        );


        DrawText(
            statusMessage,
            330,
            710,
            16,
            SKYBLUE
        );


        EndMode2D();
        EndDrawing();
    }


    // ============================================
    // CLOSE GRAPHX
    // ============================================

    freeAlgorithmEventLog(&dijkstraEvents);
    freeAlgorithmEventLog(&bellmanEvents);
    CloseWindow();
}
