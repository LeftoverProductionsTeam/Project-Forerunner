# Third-party notices

Forerunner's combined source and builds use [AGPL-3.0-or-later](LICENSE). The original [GPL-3.0 text](LICENSE.GPL-3.0), source-file notices and upstream licenses accompany inherited code. Keep each contribution's original terms, attribution and corresponding source requirements. The [runtime provenance matrix](UPSTREAM_FEATURE_MATRIX.md) identifies reviewed revisions and what was reused.

## Desktop OpenGL streaming

Forerunner adapts the default fenced streaming policy from Milenko, [ChupathingyCE #4736](https://github.com/ChupathingyCE/chupathingyce/pull/4736), [d4f3c283bb2a4abd4143ea7c143e9015e26f8edd](https://github.com/ChupathingyCE/chupathingyce/commit/d4f3c283bb2a4abd4143ea7c143e9015e26f8edd), [GPL-3.0](LICENSE.GPL-3.0). Forerunner connects its existing OpenCE-derived vertex and index pairs to frame pacing and replaces storage on an unconfirmed wait.

## Dedicated server matchmaking protocol

Reservation decoding, CMTK ticket checks, admission rules and native tests adapted from Milenko and the [ChupathingyCE contributors](https://github.com/ChupathingyCE/chupathingyce/tree/a2010d3263cec19f5c69e2a6875fb2f82185fc86), [GPL-3.0](LICENSE.GPL-3.0). Source snapshot a2010d3263cec19f5c69e2a6875fb2f82185fc86, server/platform/control_link_protocol.c and .h, port/linux/host/server_match_rules.h and server/tests/control_test.c. Original server integration [#2491](https://github.com/ChupathingyCE/chupathingyce/pull/2491) [3470e439a1](https://github.com/ChupathingyCE/chupathingyce/commit/3470e439a1113281272dae3bf5835180c17cd6ce) and late-fill rules [#4540](https://github.com/ChupathingyCE/chupathingyce/pull/4540) [41374fd3bf](https://github.com/ChupathingyCE/chupathingyce/commit/41374fd3bf85a8cec0ebc109fb7659d5b47154f9). The server link handoff adapts server/platform/control_link.c and port/linux/host/server_link.h from the same snapshot. Forerunner separates the offered roster from later polls to keep ticket checks tied to the version accepted by the host. See Milenko's [#4877](https://github.com/ChupathingyCE/chupathingyce/pull/4877) ([225740b62a](https://github.com/ChupathingyCE/chupathingyce/commit/225740b62a663bf61040cafc33ada672398ab68e)) for the accepted roster refresh adapted in control_match_use. Forerunner uses its existing control link and server/src layout. The native CE dedicated director adapts [server_matchmaking.c](https://github.com/ChupathingyCE/chupathingyce/blob/a2010d3263cec19f5c69e2a6875fb2f82185fc86/port/common/server/host/server_matchmaking.c), dedicated.c and port/linux/host/server_matchmaking.h from Milenko and the ChupathingyCE contributors at that snapshot under GPL-3.0. Forerunner uses host-bound identity, keeps the original proof deadline on ticket retries and declines unsupported veto, bot and loadout offers. No donated-server deployment code included.

Delta Peer MATCH_TICKET transport, resend timing and host ticket serials adapted from Milenko and the ChupathingyCE contributors, [#2491](https://github.com/ChupathingyCE/chupathingyce/pull/2491), [source snapshot a2010d3263cec19f5c69e2a6875fb2f82185fc86](https://github.com/ChupathingyCE/chupathingyce/tree/a2010d3263cec19f5c69e2a6875fb2f82185fc86/port/linux/src), delta_wire.c/.h, delta_peer.c/.h, delta_peer_game.c, and the Guide matchmaking worker, playlist logic and response parsing in browser.c/.h, social.c/.h, delta_profile.c/.h, port/linux/tests/social_test.c and the map-set checks and join reporting from port/common/ui/game/guide.c, [GPL-3.0](LICENSE.GPL-3.0). Forerunner separates raw ticket negotiation from private Forge flags and binds a grant to the selected IPv4 host until session shutdown.

## CE co-op headings and dedicated tick handling

The co-op script-facing event is original Forerunner code using the
existing numbered events from xshxdex98's [OpenCE co-op work](https://github.com/OpenCommunityEdition/OpenCE/commit/8194c5a00b719eb470787cd00ab2496048a76e4d)
([#89](https://github.com/OpenCommunityEdition/OpenCE/pull/89)) and
Forerunner's private event routing (6c136ccbf51dcb1bfa1b48b8ac63bb76a3da4186).

Visible player scheduling adapts Milenko's [ChupathingyCE #4702](https://github.com/ChupathingyCE/chupathingyce/pull/4702) ([87350e97ed](https://github.com/ChupathingyCE/chupathingyce/commit/87350e97edc9f6b442fbeffeabe38934cf174ac3)). Forerunner retains the close combat floor, aimed-player priority and four-tick visible ceiling.

The update queue adapts Milenko's [ChupathingyCE #4387](https://github.com/ChupathingyCE/chupathingyce/pull/4387) ([5129fae7df95](https://github.com/ChupathingyCE/chupathingyce/commit/5129fae7df95fe601207f907c09ac15da7a928e5) and [6314a4079536](https://github.com/ChupathingyCE/chupathingyce/commit/6314a4079536ad0d1e9663efe48285b108a629f0),
GPL-3.0-or-later). It retains MrBruh's [OpenCE server mode](https://github.com/OpenCommunityEdition/OpenCE/commit/815d3a0ca551aa82c4c17d132866217583b36c05)
([#490](https://github.com/OpenCommunityEdition/OpenCE/pull/490)).
The inherited OpenCE terms and combined project license remain in force.

## Project Ark and third-party license supplements

Project Ark by Lord BirchWood (BirchWoodGod) is used through the [ChupathingyCE integration](https://github.com/ChupathingyCE/chupathingyce/pull/3017). See the [implementation credits](CONTRIBUTORS.md#upstream-implementation-credits) for the two executable revisions and contributors. Keep Ark's original LICENSE.txt, THIRD-PARTY-NOTICES.txt and the companion's separate notices together. The offline ODST executable also runs the optional Halo 2 and Halo 3 Preview modes. Its source is the pinned base plus Forerunner's eight numbered patches in order. See the [Windows companion credits](CONTRIBUTORS.md#windows-ark-companion-changes) for the changes through f901146bd0.

The companion incorporates the following Windows changes by [Milenko](https://github.com/ChupathingyCE/chupathingyce/compare/095e5b9676b95f78f47444cd65c10ddfbf147ea9...6bdc6f6648a45dba820f35b89c82e0ba27f1c098) in ChupathingyCE (GPL-3.0-or-later). Source links pin the implementation commits. These credits describe included code, without asserting live service availability.

| Area | Changes |
| --- | --- |
| Halo 2 online listings, title filtering, join and Quickmatch fallback | [94a991f198](https://github.com/ChupathingyCE/chupathingyce/commit/94a991f198699a3eea91a7e2ff6fdc72989a7cea) [#4107](https://github.com/ChupathingyCE/chupathingyce/pull/4107), [51fc1dedfc](https://github.com/ChupathingyCE/chupathingyce/commit/51fc1dedfc3173a21dab9e2384fc5fe8bc714fb5) [#4108](https://github.com/ChupathingyCE/chupathingyce/pull/4108), [3be630502b](https://github.com/ChupathingyCE/chupathingyce/commit/3be630502bafc5f4a6f2ed72ce48eeaeefa98f96) [#4150](https://github.com/ChupathingyCE/chupathingyce/pull/4150), [3e6ace51e3](https://github.com/ChupathingyCE/chupathingyce/commit/3e6ace51e3c8b1c165b8c1bc91da945d2e941c3e) [#4150](https://github.com/ChupathingyCE/chupathingyce/pull/4150), [fe1e01bc53](https://github.com/ChupathingyCE/chupathingyce/commit/fe1e01bc53fc2930a50f804004109dea8b3cef89) [#4155](https://github.com/ChupathingyCE/chupathingyce/pull/4155), [24ba0e2811](https://github.com/ChupathingyCE/chupathingyce/commit/24ba0e28117b37e591da651ffda9e96ca14ff312) [#4155](https://github.com/ChupathingyCE/chupathingyce/pull/4155) |
| Halo 2 armor colors, Turf doors and trucks, voice menu | [16ca6bb86b](https://github.com/ChupathingyCE/chupathingyce/commit/16ca6bb86b72844b2ec5c9fb3a9481eab70d5fa2) [#4113](https://github.com/ChupathingyCE/chupathingyce/pull/4113), [3b56ca9ff9](https://github.com/ChupathingyCE/chupathingyce/commit/3b56ca9ff99438fc8ee2d137ab39e7ed2e193df7) [#4110](https://github.com/ChupathingyCE/chupathingyce/pull/4110), [6cda5c54ca](https://github.com/ChupathingyCE/chupathingyce/commit/6cda5c54ca73c1ea934cc29ef9a224d5a67332e2) [#4112](https://github.com/ChupathingyCE/chupathingyce/pull/4112), [b61a34b29d](https://github.com/ChupathingyCE/chupathingyce/commit/b61a34b29d2b295e18c8408ec8700fd476c129ab) [#4147](https://github.com/ChupathingyCE/chupathingyce/pull/4147) |
| Halo 2 hit validation and lobby timeouts | [ed1c852962](https://github.com/ChupathingyCE/chupathingyce/commit/ed1c8529625d7e760af78b1692bc08651f9b5fa2) [#4092](https://github.com/ChupathingyCE/chupathingyce/pull/4092), [833494301e](https://github.com/ChupathingyCE/chupathingyce/commit/833494301e37e07a5221cdf35a794cf8bd254f1d) [#4092](https://github.com/ChupathingyCE/chupathingyce/pull/4092), [20bb13ca62](https://github.com/ChupathingyCE/chupathingyce/commit/20bb13ca620f987ec10c2252d3bfa4991815136c) [#4091](https://github.com/ChupathingyCE/chupathingyce/pull/4091), [f947f184b9](https://github.com/ChupathingyCE/chupathingyce/commit/f947f184b9e85591f6cf3a7ebd4dd888ba5b1221) [#4091](https://github.com/ChupathingyCE/chupathingyce/pull/4091) |
| Halo 3 armor grants and unlock checks | [509f33180b](https://github.com/ChupathingyCE/chupathingyce/commit/509f33180b12f95e7221dda7c6f9fa1aae818b1e) [#4153](https://github.com/ChupathingyCE/chupathingyce/pull/4153), [2096925b63](https://github.com/ChupathingyCE/chupathingyce/commit/2096925b63af20ea8a76a9ba71d8640422dd5649) [#4153](https://github.com/ChupathingyCE/chupathingyce/pull/4153) |
| Offline gate, service selection and URLs, nameplate log | [d4f4b98d42](https://github.com/ChupathingyCE/chupathingyce/commit/d4f4b98d426885ba390bdfe1dcb8e0a3664af797) [#4109](https://github.com/ChupathingyCE/chupathingyce/pull/4109), [0a0ce2bade](https://github.com/ChupathingyCE/chupathingyce/commit/0a0ce2bade3fed5cc5e8c4fff09468bc1833dd77) [#4148](https://github.com/ChupathingyCE/chupathingyce/pull/4148), [24783ed21d](https://github.com/ChupathingyCE/chupathingyce/commit/24783ed21db1537a55c057cd3ff4a78a7b67fa96) [#4148](https://github.com/ChupathingyCE/chupathingyce/pull/4148), [5e02e01b24](https://github.com/ChupathingyCE/chupathingyce/commit/5e02e01b249d8a8c4ddd971b6b63de3e3090a0b3) [#4153](https://github.com/ChupathingyCE/chupathingyce/pull/4153) |
| Matchmaking bot fill, HDR and file diagnostics | [46fc1e59a0](https://github.com/ChupathingyCE/chupathingyce/commit/46fc1e59a0d7201206290355703e3bbec1b6a1d3) [#4106](https://github.com/ChupathingyCE/chupathingyce/pull/4106), [1f38be5ac8](https://github.com/ChupathingyCE/chupathingyce/commit/1f38be5ac8e8691ade80e6065dc4272f9a145a2a) [#4111](https://github.com/ChupathingyCE/chupathingyce/pull/4111), [f3d9991086](https://github.com/ChupathingyCE/chupathingyce/commit/f3d9991086c4522515ea744c693bdc163440bad6) [#4090](https://github.com/ChupathingyCE/chupathingyce/pull/4090) |

The [Windows companion update](https://github.com/ChupathingyCE/chupathingyce/compare/6bdc6f6648a45dba820f35b89c82e0ba27f1c098...0077d8bb275c70a923f28a67047b15edc0068d35) includes these additional ChupathingyCE changes by Milenko (GPL-3.0-or-later).

| Area | Changes |
| --- | --- |
| Halo 2 and Halo 3 pause the build stamp timeout during a joiner stall | Milenko [969b2b7c63](https://github.com/ChupathingyCE/chupathingyce/commit/969b2b7c63507fb504d43a04a2d869d1e26882cb) [#4160](https://github.com/ChupathingyCE/chupathingyce/pull/4160) |
| Halo 2 match results, medal logging and upload checks | Milenko [15319df3d0](https://github.com/ChupathingyCE/chupathingyce/commit/15319df3d0afc028465f05eec9010a4742d76933), [5d10a6769b](https://github.com/ChupathingyCE/chupathingyce/commit/5d10a6769b59d197e40c5692acb66f60ce22d659), [8df66b5fd6](https://github.com/ChupathingyCE/chupathingyce/commit/8df66b5fd6a378735a7d8d99b022f7a9936a9c7b), [f1f23c41fd](https://github.com/ChupathingyCE/chupathingyce/commit/f1f23c41fdb61740a5c7b5b9a5a5f63f2fa2fc13) [#4146](https://github.com/ChupathingyCE/chupathingyce/pull/4146) |
| Halo 2 damage attribution, survival time, objective times and timeout results | Milenko [ed92dc207d](https://github.com/ChupathingyCE/chupathingyce/commit/ed92dc207d0cf32c66511a1817676750e2ee2acd), [d09f4b457d](https://github.com/ChupathingyCE/chupathingyce/commit/d09f4b457dd32abfad644ee5db8848902a82ffe3), [bcc7c9c927](https://github.com/ChupathingyCE/chupathingyce/commit/bcc7c9c9273dea1f7f9b655e2254fd092d8f29a9), [3c788fdbf8](https://github.com/ChupathingyCE/chupathingyce/commit/3c788fdbf83a83f614b62886b57fe3d77b95cb78), [e017f9ad64](https://github.com/ChupathingyCE/chupathingyce/commit/e017f9ad643a6a4e83280a523e4046841bda2991) [#4146](https://github.com/ChupathingyCE/chupathingyce/pull/4146) |
| Halo 2 Quick Match distinguishes missing compatible playlists from a busy service | Milenko [df1a49a197](https://github.com/ChupathingyCE/chupathingyce/commit/df1a49a1970dd837c6b5909ad5409f44e9e2e119), [15d50ee574](https://github.com/ChupathingyCE/chupathingyce/commit/15d50ee574131f2c7140ccfd7c9277e7ae5f3aa7), [01a7f20986](https://github.com/ChupathingyCE/chupathingyce/commit/01a7f209869d88ccbd66aba871d7942a85d32d51) [#4162](https://github.com/ChupathingyCE/chupathingyce/pull/4162) |
| Playlist requests identify the installed file sets for each game | Milenko [8e3a29a6f4](https://github.com/ChupathingyCE/chupathingyce/commit/8e3a29a6f4bd85944c2ce73a1e42162d8120eb3e) [#4175](https://github.com/ChupathingyCE/chupathingyce/pull/4175) |

The tiled texture calculation in both Ark builds credits Xenia's GetTiledOffset2D. The text below comes from [the pinned source](https://github.com/ChupathingyCE/chupathingyce/blob/f901146bd0d360575d3b602ae7c751ab5a0723ca/LICENSES/BSD-3-Clause-Xenia.txt).

```text
Copyright (c) 2015, Ben Vanik.
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:
    * Redistributions of source code must retain the above copyright
      notice, this list of conditions and the following disclaimer.
    * Redistributions in binary form must reproduce the above copyright
      notice, this list of conditions and the following disclaimer in the
      documentation and/or other materials provided with the distribution.
    * Neither the name of the project nor the
      names of its contributors may be used to endorse or promote products
      derived from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL BEN VANIK BE LIABLE FOR ANY
DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
(INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```

The optional Windows OpenRemix provider comes from [TheGreatHMMMM/OpenRemix](https://github.com/TheGreatHMMMM/OpenRemix/commit/13c3a1001be4d5eb40a8037c136ca6efca8461eb). The pinned revision is a README change by [sambow23](https://github.com/sambow23). The renderer is the work of the OpenRemix contributors. Keep the supplied Apache-2.0 license, original ThirdPartyLicenses.txt, and the build-specific dependency texts together. NVIDIA Real-Time Denoisers have separate terms. This software contains source code provided by NVIDIA Corporation. The [Khronos OpenXR SDK](https://github.com/KhronosGroup/OpenXR-SDK/tree/release-1.1.63) loader ships with OpenXR-LICENSE.txt.

Forerunner's [patch 0009](tools/openremix-patches/0009-bound-shader-compiler-workers.patch)
limits the OpenRemix shader generator to one or two workers for local builds.
Forerunner's [patch 0012](tools/openremix-patches/0012-sample-halo-specular-masks.patch)
adapts the pinned OpenRemix material and Vulkan shading code for Halo CE
RGB reflection masks and correct material reuse. [Patch 0013](tools/openremix-patches/0013-keep-outdoor-light-on-baked-receivers.patch)
corrects the lighting shortcut added by Forerunner in bc8d77cdc46.
[Patch 0014](tools/openremix-patches/0014-preserve-view-dependent-specular-colors.patch)
adds view-dependent CE specular color. Forerunner implemented the
provider extension, packing and shading independently from the native
CE color stops. The LT2 color response was checked against g0atbutt's
[g0atbutt / OpenH1/goath1 e00ec7c2f0b8c41bbf997615c707fc4fe2b95464](https://github.com/OpenH1/goath1/commit/e00ec7c2f0b8c41bbf997615c707fc4fe2b95464)
([PR 1763](https://github.com/OpenH1/goath1/pull/1763), AGPL-3.0-or-later).
Patch 0014 contains no copied OpenH1 code.

[Patch 0015](tools/openremix-patches/0015-filter-halo-normal-roughness.patch)
implements Toksvig roughness filtering for repeated CE normal maps in
the primary and ray-hit shaders. Credit to Paul Hontz for the variance model and finish limit in [OpenH1/goath1 Wave 46](https://github.com/OpenH1/goath1/commit/46132fec037061a2757b3c58b2182e9dac7a617a)
([AGPL-3.0](https://github.com/OpenH1/goath1/blob/46132fec037061a2757b3c58b2182e9dac7a617a/LICENSE)).
Forerunner computes the correction at sampling time in OpenRemix.
No architecture bake assets or shader files were imported.

These are local modifications. Retain the original notices and modified-file credits.

Before distributing any build, match the license materials and corresponding source to its actual components and modifications. Include the build scripts and applicable relinking materials for statically linked libraries such as FFmpeg. Private validation does not establish redistribution permission.

## Code, art and tools

| Component | Terms and provenance |
| --- | --- |
| Fractum, OpenCE and ChupathingyCE | The combined foundation and modern OpenCE are AGPL-3.0-or-later. ChupathingyCE code from 0.8.0, including native HMV Forge and Delta code, retains GPL-3.0-or-later terms. See [the inherited license history](UPSTREAM_README.md#license) for earlier releases and decompilation provenance. |
| OpenH1 and Faber | Preserve the adapted files' license and contributor notices. OpenH1 audio and VR attribution and Faber references are recorded in [the runtime provenance matrix](UPSTREAM_FEATURE_MATRIX.md). The [inherited credits](UPSTREAM_README.md#credits) describe Mota's permission for the Faber-derived career record. |
| Packaged libraries, fonts and data | The [component manifest](port/notices/components.json) lists each package's shipped components, source links, copyright notices and license texts. Native packages generate `THIRD-PARTY-NOTICES.txt` from that manifest, and web builds generate `licenses.txt`. |
| Halo PC Restored HUD artwork | Aerocatia and Jessie retain their credits under the applicable permission. See the [artwork-specific notice](port/assets/hud/NOTICE.md). |
| CMT Elite FP Arms | CMT, MMAMONSTERRR-D92209 and Teh lag are credited. The archive readme requests credit. Redistribution permission is unverified. These arms and derived maps are outside public bundles. [Original archive listing](https://www.halomaps.org/hce/detail.cfm?fid=5764) |
| Invader | Optional external tool under its own [GPL-3.0 license](https://github.com/SnowyMouse/invader). Private test use does not incorporate its binary or source into Forerunner. |

Halo game data, music, maps and trademarks retain their owners' rights. The code licenses grant no redistribution rights in those assets. Use locally owned files for private development and playtesting.

For map packages and release notes, carry forward the creator, feature or asset, original source, license or express permission, and any required notice. Preserve unverified permission status in the authoring record. Public exports may include third-party assets only where the applicable terms authorize distribution. The runtime [integration contract](SPARK_INTEGRATION_CONTRACT.md) records the existing Spark handoff.

## OpenH1 and GoatH1 source credits

These [OpenH1](https://github.com/OpenH1/goath1) credits supplement [CONTRIBUTORS.md](CONTRIBUTORS.md). The shader preparation revision carried [CC0-1.0](https://github.com/OpenH1/goath1/blob/57834197faaa3b5185d4c8b5bfa8f7cc7c0074cb/LICENSE.md). The other revisions below carried [AGPL-3.0-or-later](https://github.com/OpenH1/goath1/blob/6a9a51f56ea0f787ca42e804a376bac36a9e1e4c/LICENSE). Snapshot links identify the source tree used. Names and pull requests beside snapshots identify their commit or merge authors, with credit for the underlying work retained by the OpenH1 contributors.

| Forerunner use | Upstream source |
| --- | --- |
| Adapted tangent normal decoding for traced environment uploads | Paul Hontz [e2414b3175](https://github.com/OpenH1/goath1/commit/e2414b3175d1860f510b8164d712fb670eec0d70), [AGPL](https://github.com/OpenH1/goath1/blob/e2414b3175d1860f510b8164d712fb670eec0d70/LICENSE) |
| Adapted environment GGX roughness, including extra-shiny surfaces | erin.cena [2178ca66b1](https://github.com/OpenH1/goath1/commit/2178ca66b15f9d2fd899ede43db882d84fb18fa8) [#1545](https://github.com/OpenH1/goath1/pull/1545), Paul Hontz [e2414b3175](https://github.com/OpenH1/goath1/commit/e2414b3175d1860f510b8164d712fb670eec0d70) |
| Adapted highlights without a reflection map for Forerunner's scalar material interface | Paul Hontz [98c0cdaceb](https://github.com/OpenH1/goath1/commit/98c0cdaceb6b1f8df6a15d9408082401fdf09564) |
| Adapted first-frame shader enumeration | Paul Hontz [57834197fa](https://github.com/OpenH1/goath1/commit/57834197faaa3b5185d4c8b5bfa8f7cc7c0074cb) |
| Adapted particle sorting tests and stale unit handling after film seeks | erin.cena [803517613a](https://github.com/OpenH1/goath1/commit/803517613aae03c17071de68252159be76cf4604) [#685](https://github.com/OpenH1/goath1/pull/685), [f74c0587ed](https://github.com/OpenH1/goath1/commit/f74c0587ed51e753a9cfe48955be746e35749426) |
| Adapted short controller taps and co-op placement after BSP changes | g0atbutt [0473c47745](https://github.com/OpenH1/goath1/commit/0473c4774503ed766c30c760d09d0ae56d0282d5) [#803](https://github.com/OpenH1/goath1/pull/803), [b3694d507f](https://github.com/OpenH1/goath1/commit/b3694d507f302f22ac35ccb9e26a41378de5626b) [#969](https://github.com/OpenH1/goath1/pull/969) |
| Adapted Xbox audio mixer, spatial filtering, reverb and regression fixtures. Copyright OpenH1 contributors. | g0atbutt snapshot [6750db5a6c](https://github.com/OpenH1/goath1/commit/6750db5a6c9716857bd1e63d9ec188a20c49f1d3) [#988](https://github.com/OpenH1/goath1/pull/988) |
| Adapted OpenXR view, input, vibration, audio listener and graphics preset handling | erincena snapshot [baed77571d](https://github.com/OpenH1/goath1/commit/baed77571d53abe32b27434b4ba869f11db00fe9) [#1061](https://github.com/OpenH1/goath1/pull/1061) |
| Adapted crouch, holster and manual reload interactions | erincena snapshot [28f7932d41](https://github.com/OpenH1/goath1/commit/28f7932d41f377c666356ee811639ffb9936d114) [#1923](https://github.com/OpenH1/goath1/pull/1923) |
| Adapted hand poses, reach, haptics, melee and vehicle seating. Scope and steering behavior served as references. | Paul Hontz snapshots [dae8c8d6b1](https://github.com/OpenH1/goath1/commit/dae8c8d6b17571f42c53c73ac66fd8df0510542a), [6a9a51f56e](https://github.com/OpenH1/goath1/commit/6a9a51f56ea0f787ca42e804a376bac36a9e1e4c) |
| Adapted MCC bitmap, CAB and XISO reads and Windows event handling during loading | Paul Hontz [e4c22bac88](https://github.com/OpenH1/goath1/commit/e4c22bac886ee7b1d7b9fb0f4c4a4ac4961678f5), [544b49c181](https://github.com/OpenH1/goath1/commit/544b49c1818ede2abf079a847fb469d2af1c9535) |
| Adapted transparent geometry and dynamic triangle buffer capacities for desktop rendering | Paul Hontz [43b7404d66](https://github.com/OpenH1/goath1/commit/43b7404d660968c64d16ea08736bff73c2d62a35), [2ab0d89294](https://github.com/OpenH1/goath1/commit/2ab0d89294154a1dd34068851a7b82f09c65fff3) |
| Ray and Path Tracing flashlight emitter and wall clearance adapted to Forerunner’s OpenRemix light submission in e6a008cd14. | erin.cena [d00bc7b4de](https://github.com/OpenH1/goath1/commit/d00bc7b4de77b172f9688c36350906bdfede52d3) [#1888](https://github.com/OpenH1/goath1/pull/1888), [c59aecdfd2](https://github.com/OpenH1/goath1/commit/c59aecdfd20ba86c9b9840d3ea0522d8fb551a78) [#1896](https://github.com/OpenH1/goath1/pull/1896) |
| Shared structure visibility test adapted in 2ea35f7eee. Forerunner retained its own BSP and portal clipping. | erin.cena [644d727cc8](https://github.com/OpenH1/goath1/commit/644d727cc8472e4ba0cc5ba4ae3cf7e732dbceb2) |
| Texture lifetime reference. Forerunner clears borrowed texture and palette bindings on release. | Paul Hontz [7f91467dc0](https://github.com/OpenH1/goath1/commit/7f91467dc0771446137d652531f8b874c00b4174) [#1933](https://github.com/OpenH1/goath1/pull/1933) |
