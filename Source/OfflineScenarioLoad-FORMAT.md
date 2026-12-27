Offline scenario acknowledgement after load
==========================================

The native scenario loop resets disc acknowledgement count 0x4b66f0 and broadcasts command 0x8a at simulation tick 1 (0x41bb84). Periodic victory processing calls the native 0x459d00 disc-count predicate after tick 159. The acknowledgement count is process-local and is not restored by the scenario save reader. Loading a save in a fresh process resumes beyond tick 1 with count zero, causing the one-participant/zero-CD terminal error.

The existing successful-load callback ClearLoadedSelection now initializes a zero acknowledgement count to one only when restored mode 0x4b66ec is scenario (1) and provider 0x612550 is Single Player (1). Existing positive counts, campaigns and network providers are preserved. The native predicate and network commands are not patched, and no save or map content is rewritten. This callback covers successful loads through the main-menu and in-game load paths.

Verification reproduces the terminal branch using the original native predicate, then runs it repeatedly after the real load callback. A mode/provider/count matrix verifies the scope.
