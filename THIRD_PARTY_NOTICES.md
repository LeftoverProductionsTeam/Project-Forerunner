# Third-party notices

Forerunner's combined source and builds use [AGPL-3.0-or-later](LICENSE). The original [GPL-3.0 text](LICENSE.GPL-3.0), source-file notices and upstream licenses accompany inherited code. Keep each contribution's original terms, attribution and corresponding source requirements. The [runtime provenance matrix](UPSTREAM_FEATURE_MATRIX.md) identifies reviewed revisions and what was reused.

## Project Ark and third-party license supplements

Project Ark by Lord BirchWood (BirchWoodGod) is used through the [ChupathingyCE integration](https://github.com/ChupathingyCE/chupathingyce/pull/3017). See the [implementation credits](CONTRIBUTORS.md#upstream-implementation-credits) for the two executable revisions and contributors. Keep Ark's original LICENSE.txt, THIRD-PARTY-NOTICES.txt and the companion's separate notices together. The offline ODST executable also runs the optional Halo 2 and Halo 3 Preview modes. Its source is the pinned base plus Forerunner's four numbered patches in order. Its original notices describe the ODST use.

The tiled texture calculation in both Ark builds credits Xenia's GetTiledOffset2D. The text below comes from [the pinned source](https://github.com/ChupathingyCE/chupathingyce/blob/095e5b9676b95f78f47444cd65c10ddfbf147ea9/LICENSES/BSD-3-Clause-Xenia.txt).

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

The optional Windows OpenRemix provider comes from [TheGreatHMMMM/OpenRemix](https://github.com/TheGreatHMMMM/OpenRemix/commit/13c3a1001be4d5eb40a8037c136ca6efca8461eb). Keep the supplied Apache-2.0 license, original ThirdPartyLicenses.txt, and the build-specific dependency texts together. NVIDIA Real-Time Denoisers have separate terms. This software contains source code provided by NVIDIA Corporation. The [Khronos OpenXR SDK](https://github.com/KhronosGroup/OpenXR-SDK/tree/release-1.1.63) loader ships with OpenXR-LICENSE.txt.

Before distributing any build, match the license materials and corresponding source to its actual components and modifications. Include the build scripts and applicable relinking materials for statically linked libraries such as FFmpeg. Private validation does not establish redistribution permission.

## Code, art and tools

| Component | Terms and provenance |
| --- | --- |
| Fractum, OpenCE and ChupathingyCE | The combined foundation and modern OpenCE are AGPL-3.0-or-later. ChupathingyCE code from 0.8.0, including native HMV Forge and Delta code, retains GPL-3.0-or-later terms. See [the inherited license history](README.md#license) for earlier releases and decompilation provenance. |
| OpenH1 and Faber | Preserve the adapted files' license and contributor notices. OpenH1 audio and VR attribution and Faber references are recorded in [the runtime provenance matrix](UPSTREAM_FEATURE_MATRIX.md). The [inherited credits](README.md#credits) describe Mota's permission for the Faber-derived career record. |
| Packaged libraries, fonts and data | The [component manifest](port/notices/components.json) lists each package's shipped components, source links, copyright notices and license texts. Native packages generate `THIRD-PARTY-NOTICES.txt` from that manifest, and web builds generate `licenses.txt`. |
| Halo PC Restored HUD artwork | Aerocatia and Jessie retain their credits under the applicable permission. See the [artwork-specific notice](port/assets/hud/NOTICE.md). |
| CMT Elite FP Arms | CMT, MMAMONSTERRR-D92209 and Teh lag are credited. The archive readme requests credit. Redistribution permission is unverified. These arms and derived maps are outside public bundles. [Original archive listing](https://www.halomaps.org/hce/detail.cfm?fid=5764) |
| Invader | Optional external tool under its own [GPL-3.0 license](https://github.com/SnowyMouse/invader). Private test use does not incorporate its binary or source into Forerunner. |

Halo game data, music, maps and trademarks retain their owners' rights. The code licenses grant no redistribution rights in those assets. Use locally owned files for private development and playtesting.

For map packages and release notes, carry forward the creator, feature or asset, original source, license or express permission, and any required notice. Preserve unverified permission status in the authoring record. Public exports may include third-party assets only where the applicable terms authorize distribution. The runtime [integration contract](SPARK_INTEGRATION_CONTRACT.md) records the existing Spark handoff.
