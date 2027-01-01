# Camouflaging

Sneak on a block and your skin turns into that block, rising like liquid. Stop
sneaking and it melts away.

**Status: not installable yet.** The game hooks are not written, because their signatures must come from a real 1.26.71.1 library.

| Part | State |
|---|---|
| Liquid skin transition (`src/effect`) | Written, host tested |
| Java-style settings screen (`src/ui`) | Written, host tested |
| `client.jar` texture reader (`src/core`) | Written, tested with the real Java 26.4.1 jar |
| Before and after button art (`src/mod/ButtonArt.hpp`) | Created |
| 56dp button, screen wiring, saved settings (`src/mod`) | Compiles for arm64 with NDK r28c, not run on a device |
| Game hooks, mod entry point, `.levipack` | Not started |

The screen reads Minecraft Java textures from the player's own `client.jar` on
their device. No Minecraft files are included here or in the mod.

Run the tests with `CXX=g++ tests/run.sh`.
