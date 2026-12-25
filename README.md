# Keep Hat & Glasses (GTA VI)

![Keep Hat & Glasses](assets/cover.jpg)

Simple mod for **GTA VI (build 1.0.2.1 · VODKA / VISE)** that stops your character's hat, cap, or glasses from flying off when you get hit, fall, or get into a fight.

Works only for the player — NPCs still lose their hats normally. Cutscenes aren't affected, so everything looks normal during story scenes.

![In-game melee fight](assets/screenshot.jpg)

## Installation

1. Download the latest archive from [Releases](../../releases).
2. Drop `keep_hat_glasses.asi` and `keep_hat_glasses.toml` into your VODKA / larp `mods\` folder (usually `%LOCALAPPDATA%\VODKA\mods\`).
3. Launch the game.

You can turn hat or glasses protection on/off in `keep_hat_glasses.toml`.

---

## Описание (RU)

Простой мод для **GTA VI (билд 1.0.2.1 · VODKA / VISE)**, с которым кепки, шляпы и очки больше не слетают с персонажа в драках, при падениях и от ударов.

Работает только на игрока — у NPC всё остаётся как в оригинале. В катсценах игра по-прежнему сама управляет аксессуарами, так что ничего не ломается.

**Установка:**
1. Скачайте последний архив из раздела [Releases](../../releases).
2. Закиньте `keep_hat_glasses.asi` и `keep_hat_glasses.toml` в папку `mods\` лаунчера VODKA / larp (обычно `%LOCALAPPDATA%\VODKA\mods\`).
3. Запускайте игру.

В `keep_hat_glasses.toml` можно отдельно включить или выключить защиту для шапок и очков.

## Build from source

Requires Visual Studio 2022 Build Tools (x64):

```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1
```

## License

[MIT](LICENSE)
