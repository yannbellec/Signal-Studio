## Universal tool behavior (Signal Studio)

This project treats each "tool" as two things:

- **A `Recording::ToolInstance`** (created when you drag/drop a tool into the strip/canvas)
- **An optional tool window** (opened when you drop the tool, or via the settings/gear button)

### Expected UX (applies to all tools)

- **Drag from Toolbox → drop onto Processing Strip / Home Canvas**
  - Adds a `Recording::ToolInstance` with a default value
  - Opens the corresponding tool window (if the tool has a window)
- **Remove tool (X button on the strip)**
  - Removes the `Recording::ToolInstance`
  - Closes tool window(s) associated with that tool
- **Re-open tool window**
  - Via the gear/settings button on the strip (when supported)

### Where this is implemented

- **Default tool values**:
  - `MainComponent.cpp` in both drag-drop handlers:
    - `ProcessingStrip::itemDropped(...)`
    - `HomeCanvas::CanvasContent::itemDropped(...)`

- **Open tool windows on drop**:
  - `MainComponent.cpp` in both handlers:
    - `ProcessingStrip::itemDropped(...)`
    - `HomeCanvas::CanvasContent::itemDropped(...)` (lambda `openToolWindows`)

- **Open tool windows from the gear button**:
  - `MainComponent::ProcessingStrip::refreshFromCurrentRecording()`
  - Tool-specific `settingsCallback` decides which window to open

- **Close tool windows when removing a tool**:
  - `MainComponent::ProcessingStrip::refreshFromCurrentRecording()` remove callback

### Adding a new tool (checklist)

- Add a `ToolItem` entry in `MainComponent.h` and add it to the toolbox section.
- Add default value handling in both drag-drop places in `MainComponent.cpp`.
- Add window open handling in both window-open places in `MainComponent.cpp`.
- Add a `settingsCallback` in `refreshFromCurrentRecording()` if you want the gear button.
- Add window closing logic in the remove callback (universal behavior).

