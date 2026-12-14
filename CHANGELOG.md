# Changelog

## [1.0.2] - 2026-12-14

### Fixed

- Fix `lip install`: depend on `github.com/LiteLDev/LeviLamina` with a version range instead of the removed `#client` variant / an exact version. No code changes; the DLL is the same as in v1.0.1.

## 1.0.1

- Fixed a possible crash when the HUD data was not available yet; the vanilla crosshair is drawn in that case.
- Fixed the crosshair hook being installed twice or removed when it was not installed if the mod was enabled or disabled more than once.

## 1.0.0

- Added separate crosshair styles for normal aim and attackable mobs and players.
- Added six shapes, custom RGB colors, adjustable sizes, and live settings through ModMenuBE.
- Set the default to thin, open white crosshairs that switch from upright to diagonal when aimed at an attackable target.
