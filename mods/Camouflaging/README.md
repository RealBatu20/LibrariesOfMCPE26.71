# Camouflaging

Sneak on a block and your skin turns into that block, rising like liquid. Stop
sneaking and it melts away.

**Status: not installable yet.** The game hooks and the Android build are not
written, because their signatures must come from a real 1.26.71.1 library.

| Part | State |
|---|---|
| Liquid skin transition (`src/effect`) | Written, host tested |
| Java-style settings screen (`src/ui`) | Written, host tested |
| `client.jar` texture reader (`src/core`) | Written, tested with a stand-in jar |
| Before and after button art (`src/mod/ButtonArt.hpp`) | Created |
| Launcher entry, 56dp button, game hooks, `.levipack` | Not started |

The screen reads Minecraft Java textures from the player's own `client.jar` on
their device. No Minecraft files are included here or in the mod.

Run the tests with `CXX=g++ tests/run.sh`.
