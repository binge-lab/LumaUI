# LumaUI v1.6.5 Master Timer Architecture

LumaUI uses one real Win32 timer for the UI thread. `Application` creates a single thread timer with a 10 ms interval during initialization and removes it during shutdown.

## Physical timer

- Owner: `LUI::Application`
- Interval: 10 ms
- Count: one per Application/UI thread
- API: one `SetTimer(nullptr, ...)` and one matching `KillTimer(nullptr, ...)`

## Logical timer work

Each tick captures `GetTickCount64()` once and distributes the same timestamp to registered LumaUI windows. A Window then advances only work that is currently active:

- ToolTip hover delay deadlines
- `AnimationManager` property animations
- Window focus-indicator transition
- Future UI timer/deadline services

Controls do not create Win32 timers. They retain logical state such as start time, duration, due time, or active flags.

## Multiple windows

Opening multiple LumaUI windows does not create additional OS timers. Windows register with the Application master clock and unregister when their HWND is destroyed.

## Isolation

Sharing the clock does not mean sharing animation state. Tab/ListBox/TreeView/DataGrid selection animation, ordinary property animation and tooltip delay keep separate state. The master timer only provides scheduling ticks. Window focus transition animation was removed in v1.15.4.
