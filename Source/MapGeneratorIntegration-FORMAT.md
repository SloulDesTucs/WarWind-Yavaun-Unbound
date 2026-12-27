# Hosted Map Generator

Setup control 532 requests the generator through shared word 0x652028.
The launcher polls that request and loads the bundled generator assembly into
its existing Windows Forms UI thread. The generator is owned by the setup
window; setup input is suspended until it closes. The running game path is
passed directly, and generator storage stays beside the generator assembly.

Shared word 0x65202c holds the address of the native CommunityCatalog pointer.
Successful export raises MapExported after both map files and the preview are
written. The host rebuilds the catalog from the three standard map folders
and additional export folders used in this session. Native message 0x8140
commits the new catalog on the game's UI thread, replaces external records
without duplicating them, retains original records, refreshes the filters and
selects the exported map. The old catalog allocation is released only after
that commit succeeds.

Renderer, smooth camera and mission save/load paths are unchanged. The
standalone generator remains usable. Integration tests cover native controls,
repeat catalog replacement, actual hosted exports and restoration of setup input.

The refresh message is a dialog-procedure protocol. ScenarioDialogEntry must
set DWLP_MSGRESULT for 0x8140 before returning TRUE. Returning the value as
the handled flag alone causes Windows to report a false failure. The host
also reads back CommunityCatalog before releasing memory: a committed catalog
is retained if the reply is missing or inconsistent. A regression test uses
a real Win32 dialog and reproduces the former false-zero acknowledgment.

Cursor handoff uses setup messages 0x8141 (snapshot before opening) and
0x8142 (restore after closing). Both return through DWLP_MSGRESULT. The game
thread restores its software-cursor nesting with the native show/hide routines
after focus settles. Play/Cancel and setup destruction restore pending state
before leaving the dialog, covering a quick return to the main menu. Mouse
position is resynchronized through the ordinary game-window message path.
Tests exercise native cursor counter transitions, actual deferred timer delivery,
quick Cancel, repeat open/close and the catalog acknowledgment regression.

Renderer mouse reacquisition is separate from the software-cursor drawing
counter. cnc-ddraw unlocks mouse control when the external generator takes
application focus. Activation while setup is foreground does not relock the
game canvas, and closing an in-process dialog creates no new WM_ACTIVATEAPP.
After a generator visit, SetupFocusTimer therefore delivers the normal active
application notification to the bundled renderer only when the game canvas
is foreground. A WWFX export identifies that renderer. No mouse-button
message is synthesized, normal setup-only exits are unchanged, and other
foreground applications are respected.
