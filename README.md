# Project Forerunner

Forerunner is a community-developed PC runtime for Halo: Combat Evolved. It preserves classic gameplay and adds optional graphics, VR and modding tools.

## Key features

- Campaign co-op, multiplayer, Firefight and Zombie Apocalypse
- Multiplayer Forge editing and [Guilty Spark](https://github.com/LeftoverProductionsTeam/Project-Guilty-Spark) playtesting
- Classic rendering, experimental Vulkan ray and path tracing, and OpenXR support

## Installation

1. Use the Windows playtest or [build from source](UPSTREAM_README.md#building-from-source).
2. Supply your own Halo maps and matching resource files. In the playtest, use `Latest/maps` for Halo PC, `Latest/maps_ce` for Custom Edition or `Latest/mcc_maps` for MCC Halo 1.
3. Run `Latest/forerunner.exe`. Existing shortcuts can use `Latest/halo.exe`.

## Compatibility

Windows supports Direct3D 11, Vulkan and OpenGL. VR requires Vulkan. Public matchmaking and cross-fork multiplayer remain experimental. Halo 2, Halo 3 and ODST require a separate experimental runtime unavailable in the current playtest. See [known limitations](KNOWN_LIMITATIONS.md).

## Credits and licensing

Built on FractumSeraph’s fork, OpenCE and ChupathingyCE, with contributions from OpenH1/GoatH1, OpenRemix and the [Halo modding community](UPSTREAM_README.md#the-community-this-builds-on).

[AGPL-3.0](LICENSE). See [contributors](CONTRIBUTORS.md), [upstream credits](UPSTREAM_README.md#credits) and [third-party licenses](THIRD_PARTY_NOTICES.md).
