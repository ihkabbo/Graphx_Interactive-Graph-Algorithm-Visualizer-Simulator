# GraphX — Updated Build & Playback Notes

## Build (WSL Ubuntu with Raylib installed)

From the project root:

```bash
gcc -Wall -Wextra -Iinclude \\
src/main.c src/ui.c src/graph.c src/prim.c \\
src/kruskal.c src/dijkstra.c src/dijkstra_record.c \\
src/bellman.c src/bellman_record.c src/algorithm_events.c \\
-o GraphX_GUI -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
```

## Dijkstra vs Bellman-Ford comparison

- Click **Compare Dijkstra vs BF**, then click a graph vertex to choose the shared source.
- Timing is averaged over 1000 calls to the existing result functions, separate from event recording.
- Dijkstra's complexity is shown as `O(V^2)`; Bellman-Ford's as `O(VE)`.
- Unreachable vertices are explicitly displayed.
- Dijkstra is marked not applicable if any graph edge is negative.
- Bellman-Ford flags source-reachable negative cycles; finite shortest distances are then unavailable.

## Playback

- Buttons: Play, Pause, Previous, Next, Restart, Slower, Faster.
- Keyboard: Space play/pause; Left/Right previous/next; R restart; Up/Down speed; ESC closes.
- Both event streams map onto one shared timeline. Each timeline tick maps proportionally to an event in each stream.
- Current vertex/edge and distance change are displayed with the decision explanation and drawn as highlights.
- Event buffers hold up to 20,000 events per algorithm; the UI flags when a buffer reaches capacity.

## Files added/updated

New:
- `include/algorithm_events.h`
- `src/algorithm_events.c`
- `src/dijkstra_record.c`
- `src/bellman_record.c`
- `README_GRAPHX_UPDATED.md`

Updated:
- `include/dijkstra.h`
- `include/bellman.h`
- `src/ui.c`

Existing `dijkstraResult()` and `bellmanFordResult()` functions are retained.


## Comparison interface polish

The Dijkstra vs Bellman-Ford comparison panel has been reorganized into:
- Separate algorithm metric cards for complexity, average execution time, and status.
- Side-by-side distance tables with explicit unreachable states and a note when additional vertices are not shown.
- A result-consistency message when both algorithms are applicable and Bellman-Ford reports no negative cycle.
- A shared playback progress bar and clearer current-event explanations.
- Consistent playback button placement and active-state styling.
- A corrected Escape-key close action for both comparison panels.

Playback controls:
- Mouse: Play, Pause, Previous, Next, Restart, Slower, Faster.
- Keyboard: Space, Left/Right, R, Up/Down.
- Starting playback from the final step restarts from the beginning.

## Verification performed for this polish update

- Algorithm modules compiled with `-Wall -Wextra -Werror`.
- A positive-weight test graph produced matching Dijkstra and Bellman-Ford distances.
- A negative undirected edge was rejected by Dijkstra and detected as a negative cycle by Bellman-Ford.
- `src/ui.c` passed a C syntax check against a temporary Raylib API stub.
- Full Raylib GUI compilation and visual interaction testing were not available in the build environment used for this update. Please compile and run on the WSL Ubuntu machine where Raylib is installed.

## Synchronized explanation and visualization update

The comparison playback area now includes:
- Two compact graph previews, one for Dijkstra and one for Bellman-Ford.
- The active event's edge is highlighted in the algorithm's accent color.
- The active vertex is highlighted in gold.
- Each preview has its own event type and explanation line.
- Successful relaxations show the distance transition (for example, `INF -> 35`).
- Rejected relaxations show that the destination distance remains unchanged.
- The interface explicitly explains that the shared timeline aligns event-stream progress; it does not imply that both algorithms perform identical operations at the same tick.

The existing event log format, algorithm implementations, comparison metrics, and playback controls are retained. The playback buttons were moved slightly lower to make room for the graph previews and explanation lines.

## Verification for this update

- All algorithm source modules compile with `-std=c11 -Wall -Wextra -Werror`.
- `src/ui.c` passes a C syntax check against a temporary Raylib API stub.
- Full compilation and visual/runtime testing against the installed Raylib library still need to be performed on the WSL machine.

## UI layout update (6 Dec 2026)

- Comparison panels are horizontally centered in the available graph workspace on wider windows instead of staying fixed at the left edge of the workspace.
- Sidebar algorithm controls are grouped by purpose: Prim + Kruskal + their comparison, followed by Dijkstra + Bellman-Ford + their comparison.
- Button hitboxes were moved with their labels, so the visible order and click targets remain aligned.


## Resizable window and comparison view controls

- The main window is resizable and has a minimum size of 900x600.
- Press F11 to toggle fullscreen; press F11 again to return to windowed mode.
- The interface scales proportionally to the available window while preserving its layout and click positions.
- While either comparison view is open, use W/A/S/D to move the comparison panel and `+` / `-` to enlarge or shrink it.
- The comparison panel returns to its default position and size when the comparison is closed.

## Deleting graph elements

- To delete a vertex: activate **Select Node**, click the vertex, then press **Delete**.
- To delete an edge: activate **Select Edge**, click the edge, then press **Delete**.
- Deleting a vertex also removes every edge connected to it. Remaining vertices are renumbered and their edge endpoints are updated automatically.
- Any previous algorithm/comparison results are cleared after a graph edit so stale results are not displayed.
