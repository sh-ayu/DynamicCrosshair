# Dynamic Crosshair

[日本語](README.ja.md)

Dynamic Crosshair replaces the first-person crosshair in Minecraft Bedrock. The default is a fine, slightly translucent white cross with an open center. It switches to an open diagonal cross while aiming at a mob or player the client considers attackable. The two shapes are inspired by [Crendgrim's Dynamic Crosshair for Java Edition](https://github.com/Crendgrim/DynamicCrosshair). Aiming at a block, a dropped item, or an entity beyond attack range uses the normal style.

## Install

Requires Minecraft Bedrock 1.26.60.5 on Windows x64 with LeviLamina Client 26.60.9. Extract the `DynamicCrosshair` folder from `DynamicCrosshair-client-windows-x64.zip` into your instance's `mods/` folder. Install [ModMenuBE](https://github.com/AFAlimru/ModMenuBE) for the in-game settings screen. The mod works with its defaults on the client without a server installation.

## In-game settings

Open **ModMenuBE → Dynamic Crosshair → Config**. Use the **Normal aim** and **Attackable target** sections to set each style independently.

| Setting | Values |
| --- | --- |
| Shape | Open Cross, Open Diagonal, Cross, Dot, Square, Brackets |
| Color | Hex RGB such as `#FFFFFF` |
| Size | 5–31 GUI units |

Save the changes and return to the world to see them. Disabling the feature in the same menu restores the original crosshair. Settings are stored in `mods/DynamicCrosshair/config/config.json`.

The target style reflects what the client can determine. Server-side rules and plugins can still reject an attack.

## Build

Use xmake 3 and the Windows clang-cl toolchain with a Visual Studio C++ installation.

```powershell
xmake f -p windows -a x64 -m release -y
xmake build DynamicCrosshair
pwsh -File scripts/package.ps1
```

The release ZIP is created in `release/`.
