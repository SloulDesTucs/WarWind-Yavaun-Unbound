Setup mouse coordinate routing
==============================

The enhanced setup uses the same renderer-adjusted input route as the save/load canvas. Raw mouse messages pass through DispatchMessageA and cnc-ddraw before HookedWndProc forwards them through SaveLoadInput to QInput. QInput updates CanvasSetScreenMouse and the native mouse coordinates, then subtracts the panel origin for hit testing. Keyboard messages are consumed directly, once, preserving WM_CHAR entry without routing text to the hidden native dialog.

After the modal owner is re-enabled and queued input drained, QSyncCursor reads the current desktop cursor, converts it to client coordinates and sends WM_MOUSEMOVE through the same window procedure before the first panel flip. Cursor visibility is raised to a visible native level even if callers nested multiple hides, and the exact number of raises is undone on exit. The system cursor stays suppressed while the native cursor is drawn. No global clipping rectangle is replaced.

Tests simulate 1x/2x/3x display scaling and boxed offsets, check the leftmost player-type selection, four-digit typing, immediate cursor synchronization, and balanced cursor levels including negative counts.
