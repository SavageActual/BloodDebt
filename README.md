# BloodDebt.dll v2 — F4SE plugin for Blood Debt (Fallout 4 1.10.163)

> **Version 2** (branch `v2-death-hook`). Death interception happens in the DLL: a hook on the player's kill cancels the death and sends a Papyrus event. Version 1 (branch `main`) uses an essential player alias and bleedout instead.

## Native death interception (v2)

The plugin hooks `PlayerCharacter`'s `Actor::KillImpl` (vtable slot `0x117` in the 1.10.163 layout). When the player would die and interception is on:

1. The game's kill is not run. The player is held at 1 HP and no death event, ragdoll or game-over screen happens.
2. The F4SE external event **`BloodDebt_PlayerDowned`** fires with `(Actor akKiller, Float afDamage)`. The killer comes straight from the game's kill call, so no hit tracking or time window is needed. It is `None` for falls, radiation and the player's own explosives.
3. While the death is pending, further lethal hits are swallowed.
4. Papyrus ends it with `EndDeathSequence()` after respawning, or `KillPlayer(akKiller)` for a true death, which runs the game's real kill.

Fail-safes, all falling back to the vanilla death:

- Interception is **off** until a script calls `SetDeathInterception(true)`.
- If no script is registered for the event, the kill goes through.
- If a pending death lasts longer than the timeout (default 30 real seconds, `SetDeathSequenceTimeout`), the next lethal hit goes through.
- Loading a save or starting a new game clears any pending death.

`Scripts/Source/User/BD_DeathListenerExample.psc` is a minimal quest script for testing the hook before the full death sequence exists: it respawns you where you stand after 3 seconds.

**First thing to test in game:** that every way of dying reaches the hook (gunfire, melee, explosions, falls, radiation, drowning, kill-cams, power armor, the `kill` console command). The log records each interception.


Native half of the Blood Debt death-and-revenge mod. It gives Papyrus the three things Papyrus cannot do on its own:

| Papyrus function (`BD_Native`) | What it does |
| --- | --- |
| `TransferWeaponAndAmmo(from, to, ammoMult, fallbackRounds, equip)` | Moves the **exact** equipped weapon instance to the killer, equips it, and grants the weapon's *NPC Add Ammo List* x `ammoMult` (caliber mods followed) |
| `GetXPIntoCurrentLevel(mode)` | XP earned since the last level-up |
| `ResetXPToLevelFloor(mode)` | Drops XP to the floor of the current level; returns XP removed |
| `SetDeathInterception(on)` / `IsDeathInterceptionOn()` | v2: turn the death hook on or off |
| `IsDeathPending()` | v2: a death is being handled |
| `EndDeathSequence()` / `KillPlayer(killer)` | v2: finish a pending death (respawn / true death) |
| `SetDeathSequenceTimeout(seconds)` | v2: fail-safe timeout, 5-300, default 30 |
| `GetVersion()` | API version (`2`); `0` means the DLL is not loaded |

The plugin writes nothing to the co-save. Its only state is the death hook's on/off switch and whether a death is pending; both live in memory and the pending flag is cleared on every load.

## Target runtime: 1.10.163 only

Built for **Fallout 4 1.10.163** (the last pre-next-gen build) on [alandtse/CommonLibF4](https://github.com/alandtse/CommonLibF4), the CommonLibF4 fork that still supports that runtime.

- The 1.10.163 F4SE loader calls `F4SEPlugin_Query`; the xmake rule generates it.
- On load the plugin checks the game version and **refuses to load on anything other than 1.10.163**, writing the reason to its log instead of crashing.

Requirements at runtime:

- **F4SE 0.6.23** (the build for 1.10.163)
- **Address Library for F4SE Plugins**, the 1.10.163 file (`Data\F4SE\Plugins\version-1-10-163-0.bin`)

## Build

Needs Windows, Visual Studio 2022 (Desktop development with C++) and [xmake](https://xmake.io) 2.8.2 or newer.

```bat
git init
git submodule add https://github.com/alandtse/CommonLibF4 lib/commonlibf4
git submodule update --init --recursive

xmake f -m releasedbg --fallout_f4=y --fallout_f4ng=n --fallout_f4vr=n
xmake build
```

The `--fallout_f4ng=n --fallout_f4vr=n` switches compile out next-gen and VR support. They are not required (the 1.10.163 path works either way), but they make the build smaller and skip the VR-only dependency.

Optional: set `XSE_FO4_GAME_PATH` (for example `K:\SteamLibrary\steamapps\common\Fallout 4`) and run `xmake install` to copy the DLL and PDB to `Data\F4SE\Plugins`. For a Visual Studio solution, run `xmake project -k vsxmake`.

Compile the scripts in `Scripts\Source\User` with the Creation Kit's Papyrus compiler alongside the mod's other scripts.

Log file: `Documents\My Games\Fallout4\F4SE\BloodDebt.log`.

## XP mode

Fallout 4 stores player XP in the `Experience` actor value. `mode` tells the plugin how to read it:

- `0` auto: if the value is at or above the XP needed for the current level it is treated as lifetime XP, otherwise as progress into the level.
- `1` lifetime XP: reset writes `fXPLevelUpBase x n + fXPLevelUpMult x n(n-1)/2`, where n = level - 1.
- `2` progress: reset writes 0.

Auto is the default. After a test death, the log shows the value read, the floor and the mode chosen. If the XP bar looks wrong after a reset, pin the mode with the MCM setting.

## Behaviour notes

- **Primary weapon** = the equipped, non-thrown weapon. Grenades and mines are never taken.
- **Quest items** are left alone (returns `-2`). A weapon counts as a quest item when its inventory stack is filled into a quest alias, which is how the game marks quest objects.
- Removing an equipped stack unequips it, so the player is not left holding a ghost weapon.
- Ammo is rolled **once** at the killer's level, then multiplied, so 10x is exactly ten times one NPC loadout.
- If the list rolls a different ammo than the weapon instance fires (a pipe gun converted to .308), the same count is given in the instance's ammo.
- Ammo given is capped at 65,535 per call.
- The natives are bound as not callable from tasklets, so the VM runs them on the main thread.

## Status

Builds with MSVC on GitHub Actions (`windows-2022`, see `.github/workflows/build.yml`). Every push builds `BloodDebt.dll`; download it from the run's **Artifacts** section. **Not yet tested in game.**

## License

GPL-3.0-or-later with the modding exception, as required by CommonLibF4.
