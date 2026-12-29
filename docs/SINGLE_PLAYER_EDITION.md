# Limbo: Single Player Edition

## Phase 1 — standalone launch and injection bootstrap

This milestone adds a dedicated launcher without changing the existing co-op/backend launcher.

### What it does

- Finds the expected OT6.5 installation at `../Fortnite (2252016-3240987)`.
- Verifies that `out/injector.exe` and `out/gameserver.dll` exist.
- Refuses to start another client if the OT6.5 process is already running.
- Starts `FortniteLauncher.exe` with the same OT6.5 launch arguments used by `Play Limbo.bat`.
- Runs the existing injector with `--wait 60`, which waits for the 32-bit OT6.5 process and checks its executable path before loading the DLL.
- Does not install Node.js, start NodeServer, discover a remote host, or modify the backend address.

### Run it

Keep the existing folder layout:

```text
workspace/
├── Fortnite (2252016-3240987)/
└── Limbo/
    ├── Limbo Single Player.bat
    └── out/
        ├── injector.exe
        └── gameserver.dll
```

Build the binaries with `build.bat` (Visual Studio C++ x86 tools required), then double-click `Limbo Single Player.bat`.

### Important: this is not yet a fully offline game

The launcher is backend-independent; the current game runtime is not. In the current DLL, `src/gameserver/backend.cpp` sends profile and mission requests over WinHTTP to the endpoint in `backend.txt` (default `127.0.0.1:3551`). The patch-pak builder also points the game's MCP services at that backend. The existing backend supplies HTTP routes, profile persistence, game data, and XMPP chat.

Consequently, Phase 1 proves the separate launch/injection path only. It does **not** claim that missions, profiles, inventory, rewards, or progression work without a backend. Do not remove or repurpose the existing backend code yet.

### Next milestones

1. **Phase 2 — in-process offline service:** introduce an explicit runtime mode and replace backend HTTP dependencies with local service interfaces, preserving the current backend behavior as the compatibility reference.
2. **Phase 3 — local persistence:** store profiles and progression in a versioned local save format.
3. **Phase 4 — gameplay parity:** migrate mission, reward, inventory, hero, and progression services.
4. **Phase 5 — local mod loader:** validate and load local mod manifests and content without downloading packages.

### Safety and compatibility

The existing `Play Limbo.bat`, backend workflow, and injector implementation are intentionally left unchanged. The injector continues to target only the expected 32-bit OT6.5 client path; the new launcher reuses that tested code rather than adding a second injection implementation.
