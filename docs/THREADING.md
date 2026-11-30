# LumaUI Threading Model - v1.1.0

LumaUI uses UI-thread affinity instead of making each visual object independently lockable.

## Rules

1. A `LUI::Window` and every `UIElement` attached to it belong to the Window UI thread.
2. Layout, hit testing, rendering, focus, input dispatch and visual-tree mutation run only on that UI thread.
3. After a `UIElement` is attached to a Window, direct mutation from another thread is rejected by `CheckAccess()` guards.
4. Background threads must marshal UI work through `Application::GetDispatcher().Post()` or `Invoke()`.
5. `Dispatcher::Post()` is asynchronous. `Dispatcher::Invoke()` blocks the caller until the UI-thread callback completes or the timeout expires.
6. LumaKit synchronization primitives are available for non-UI shared data: `Mutex`, `ReadWriteLock`, `Event` and `AtomicInt32`.
7. LumaKit containers such as `String` and `Vector` are not internally synchronized. Protect shared instances with LumaKit synchronization primitives when multiple worker threads access the same instance.
8. Direct2D rendering resources stay on the UI thread. LumaUI currently creates a single-threaded Direct2D factory intentionally.

## Example

```cpp
void ApplyResult(void* context)
{
    LUI::TextBlock* status = static_cast<LUI::TextBlock*>(context);
    status->SetText(L"Finished on the UI thread");
}

DWORD WINAPI Worker(void* context)
{
    // Perform background work here.
    LUI::Application::Current()->GetDispatcher().Post(&ApplyResult, context);
    return 0;
}
```

This model prevents render/layout races while keeping worker-thread code lightweight and explicit.
