# Keep Hat & Glasses — GTA VI

![Keep Hat & Glasses](assets/cover.jpg)

A lightweight, zero-dependency C++20 ASI plugin for **GTA VI (PC / Build 1.0.2.1 · VODKA / Larp / VISE)** that prevents your character's hats, caps, and glasses from being knocked off on damage, falls, or melee hits.

---

## Features / Возможности

**English:**
- Prevents **hats & caps** from being knocked off during melee fights, falls, and damage
- Prevents **glasses & shades** from being knocked off on impact or ragdoll
- **Player-only** — NPCs still lose hats/glasses normally
- Story **cutscenes** are allowed to manage accessories cleanly (configurable)
- Zero external runtime dependencies (`/MT` static CRT)

**Русский:**
- **Кепки и шляпы** больше не слетают от ударов, падений и драки
- **Очки** больше не сбиваются при уроне и рэгдолле
- Работает **только на игрока** (у NPC всё остаётся по-ванильному)
- В сюжетных **катсценах** игра может управлять аксессуарами как обычно (настраивается)
- Без внешних зависимостей (статическая сборка `/MT`)

## Screenshot

![In-game melee fight](assets/screenshot.jpg)

## Installation / Установка

1. Download the latest archive from [Releases](../../releases) (`KeepHatAndGlasses_GTA6_v1.0.0.zip`).
2. Extract `keep_hat_glasses.asi` and `keep_hat_glasses.toml` into your VODKA / larp `mods\` folder (usually `%LOCALAPPDATA%\VODKA\mods\`).
3. Edit `keep_hat_glasses.toml` if you want to customize options, then launch GTA VI.

## Configuration (`keep_hat_glasses.toml`)

```toml
enabled = true
keep_hat = true
keep_glasses = true
allow_removal_in_cutscenes = true
debug_log = false
```

## Building from Source

Requires Visual Studio 2022 Build Tools (x64 MSVC):

```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1
```

## License

MIT License — see [LICENSE](LICENSE).
