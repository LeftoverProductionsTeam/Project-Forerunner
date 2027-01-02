# Forerunner upstream feature matrix

## Ascension source references (review only)

[MrMilenko](https://github.com/MrMilenko) opened the following ChupathingyCE PRs. These are PR head identities, not imports or verified runtime support. Main observed a2010d3263cec19f5c69e2a6875fb2f82185fc86, nightly ref ba05a4accb7671959846c559c9cab58c5b3d4b15.

- [#4877](https://github.com/ChupathingyCE/chupathingyce/pull/4877) 225740b62a663bf61040cafc33ada672398ab68e Refresh link ticket roster after match growth
- [#4880](https://github.com/ChupathingyCE/chupathingyce/pull/4880) b4e14d132999f97f021e831eb381b7aca2bec821 H2/H3 build stamp 7
- [#4702](https://github.com/ChupathingyCE/chupathingyce/pull/4702) 87350e97edc9f6b442fbeffeabe38934cf174ac3 Send scheduling and tolerances
- [#4701](https://github.com/ChupathingyCE/chupathingyce/pull/4701) 28c7c3cdd9344f526b7c2553594f250c71984f16 Flashlight and weapon heat replication
- [#4699](https://github.com/ChupathingyCE/chupathingyce/pull/4699) d1da75fe395fc6f69770c262b3f0dd528ee0ba93 Multiplayer devices and appearance
- [#4691](https://github.com/ChupathingyCE/chupathingyce/pull/4691) 60b29bd7de084378a1219c1fddbd126311ddce91 Synchronized shot spread
- [#4865](https://github.com/ChupathingyCE/chupathingyce/pull/4865) 53d5a357246e05b619361caa1747640607ef321c Mixed bot difficulty
- [#4671](https://github.com/ChupathingyCE/chupathingyce/pull/4671) 7e254080e5350b49a79b31ce7269d77bda06be51 H2 sword lunge
- [#4887](https://github.com/ChupathingyCE/chupathingyce/pull/4887) 30bcad9fb90b8a0f9399d7f805573140b6dabb39 H2 carrier gravity lifts

ChupathingyCE main/nightly 245c9bff3cee5126653f16de5f2b6330d070bbf7. Milenko's #4736 desktop GL policy adapted with existing pacing fences, native lifetime fixture passed, driver comparison pending. #4877 accepted roster refresh integrated in server/src/server_matchmaking.c and server/platform/control_link_protocol.c. Do not change client ticket checks or advertise stamp 7 without matching protocol support. GoatH1 master remains at Paul Hontz's af139068780e66d85a6f53fe79944521b836cf9b, see existing integration entries below.

## ChupathingyCE through 14157dd9bb

Stable v0.9.3 eda0408063 and Nightly 0b53ca8218 unchanged. Compared
[0c94ea36ec to 14157dd9bb](https://github.com/ChupathingyCE/chupathingyce/compare/0c94ea36ec...14157dd9bb).
Milenko's #4460 is adapted in CE Guide source. #4463 (zoom) and #4467
(turret approach recovery) are staged against f901146bd0 in patches
0076 and 0077. [Verification boundaries](TEST_EVIDENCE.md#guide-and-ark-development-delta).
Patch 0079 stages Milenko's #4459 level generation fix (version 28).
Native sort and math checks passed. Matching host/client digests remain open.
Patch 0078 stages Milenko's #4443 fighter physics with #4455
and #4456 weapon and maneuver changes. Integrated flight verification pending.
Patch 0081 adapts Forerunner CE c6f9255c24 to birchwoodgod's
[ChupathingyCE #1432](https://github.com/ChupathingyCE/chupathingyce/pull/1432)
(b5381933fc998dc2429ab5d77112c8df82fd9b8a, GPL-3.0-or-later).
[Ownership recovery](TEST_EVIDENCE.md#ark-pending-weapon-transfers)
is partially integrated, compiled and fixture-tested. Live acceptance pending.

Patch 0080 separates the changed Preview vehicle and level data from stamp 4.
Its [scenario-boundary check](TEST_EVIDENCE.md#preview-bsp-join-continuity) passed compiled timeout tests. Live peer traversal remains open. No change to shipped Ark pins.

## CE enemy vehicle entry on version 45

Protocol reference [Milenko, ChupathingyCE 78422126](https://github.com/ChupathingyCE/chupathingyce/commit/784221266fc344486d0552b025ad3d8951c790dd)
(GPLv3). Forerunner's existing OpenCE adapter now recognizes a distributed
45 host offering features without roster previews. Retain the reserved
tail, MCC, Delta and version checks. No version 46 lobby claim. Mixed
host gameplay pending. This applies after discovery.

## Ark desktop OpenGL exposure — source and queue checks

[Patch 0075](tools/ark-patches/0075-h3-gl-meter.patch) adapts
[Milenko's h3-meter-readback branch](https://github.com/ChupathingyCE/chupathingyce/commit/4b47270069acb90ec0c80dc7c5ad4e36952c82f3)
for the Preview Halo 3 and ODST single-view frame pass. The desktop
OpenGL meter and 18 × 10 grid use four pixel buffers. Forerunner
uses the existing desktop fence table, never waits on a full ring
and invalidates pending data across maps and render target changes.
Direct readback remains available on driver failure. [Compiled queue
test](TEST_EVIDENCE.md#ark-gl-meter-queue) passed without a GPU.
Upstream's separate Metal and Vulkan bgfx patch is excluded.
No measured PC speedup or change to the installed pin.

## CE playlist downloads — source adaptation

[Milenko's ChupathingyCE #2504](CONTRIBUTORS.md#ce-playlist-download-choices)
ties verified playlists to Map Downloads. Explicit changes and resets
use one locked settings write across both keys. Existing profiles use
the stricter of two saved choices. The playlist environment override
retains precedence. Forerunner's peer uploads and Workshop remain
separate. The upstream Maps From Hosts transport is disabled here.
Forerunner additionally requires Always for unattended CE retrieval
and uses one version lookup for approval and transfer. A host can
identify the cache by header checksum, sharing prefix or BLAKE2b
prefix. A miss no longer substitutes the first same-name torrent.
The checked-in menu and generator agree. [Desktop policy and CE
lookup checks passed](TEST_EVIDENCE.md#ce-download-and-tracing-batch).
The paired browser check remains pending.

## CE private game rotation

ChupathingyCE 9859ec2edb3 still copies the complete variant list into
a single 64-byte field. Forerunner keeps the original configuration
strings and validates each name and expanded path separately. Reuses
[Milenko's file selection](https://github.com/ChupathingyCE/chupathingyce/pull/2967)
and the existing server rules parser. [Host and file checks](TEST_EVIDENCE.md#ce-private-rotation-handoff)
passed. Linked multiplayer verification remains open.

## CE tracing — authored levels under the texture budget

Forerunner now considers a smaller native CE mip when a base, detail,
normal or specular image would otherwise be dropped. This extends the
existing MCC selection policy with native CE offsets and block sizing.
No changes to OpenH1's highlight conversion or the provider ABI.
[Compiled checks](TEST_EVIDENCE.md#ce-traced-texture-budget) passed.
Rendered parity is still open.

## ChupathingyCE through 9859ec2edb3

Development delta from aeb8099a8f0. Stable v0.9.3 eda04080632,
nightly 0b53ca82180 and OpenH1 af139068780 were unchanged.
[Credits and original revisions](CONTRIBUTORS.md#ce-server-sampling-object-impacts-and-shared-settings)
and [verification scope](TEST_EVIDENCE.md#ce-match-state-and-ark-handoff).

* CE #4396 and #4398 are integrated in source. Compiled function checks
  passed. Ark 0071 also includes #4397's device flag fix. The flag
  correction does not create sound slots.
* Ark 0072 stages #4411 resource and hosted name checks. 0073 stages
  all three #4447 revisions. Keep local files and let map identity
  decide. The existing twelve Halo 2 exceptions remain the only
  cross-set allowance. Ark 0074 adapts #2598 for partial opt-in audio
  sharing. None of these stages changes the installed Ark pin.
* #4395 adjusts Linux readlink declarations. No Windows change needed.
  #4443 cites summers-aaron/halo-3 f0728e3. Source terms at that revision
  remain unconfirmed, so the Banshee port stays out. #4450 CELT adds
  a decoder dependency, build changes and notices. Not integrated.

## CE SWAT and Hardcore — packet acceptance

[Milenko, ChupathingyCE #1317](https://github.com/ChupathingyCE/chupathingyce/pull/1317)
uses capability 25 plus a 32-bit mask. Compared the host decision at
3983044258bd with the CE variant, damage, motion sensor and aim code.
Win64 offers SWAT and Hardcore, including the combination. No change
to Forerunner host refusal, OpenCE fallback or content formats. Hold
Gun Game and Infection outside the public mask until qualified.
[Both packet directions and upstream refusal logic](TEST_EVIDENCE.md#ce-delta-mode-offers)
passed. Live cross-fork matches and release promotion remain open.
See [credits](CONTRIBUTORS.md#ce-swat-and-hardcore-negotiation).

## CE OpenSauce grenade counts — prerequisites missing

Milenko's [ChupathingyCE #1978](https://github.com/ChupathingyCE/chupathingyce/pull/1978)
([1a7919a07d2f](https://github.com/ChupathingyCE/chupathingyce/commit/1a7919a07d2fdffbaf7776bab323c5f2d47c88f2))
supplies the extended inventory and map support assumed by
[#2220](https://github.com/ChupathingyCE/chupathingyce/pull/2220).
Forerunner's CE biped counts have two slots. The existing extended
storage and replication path requires loaded MCC tags. Enabling
message 42 alone cannot add live CE counts or checkpoint recovery.
Unmarked older Forerunner peers can still interpret public bit 27 as
Forge. Keep this bit off until protocol and inventory support agree.
Existing MCC play and the CE admission checks are unchanged.

## CE late join — adapted and packet tested

[Milenko, ChupathingyCE #2984](https://github.com/ChupathingyCE/chupathingyce/pull/2984)
at [368271421c47](https://github.com/ChupathingyCE/chupathingyce/commit/368271421c47882bec6dc4ae1d9496f337bb0628)
shortens the split-screen wait with a HELLO count. Forerunner uses
pending and present profiles instead of controller availability.
Host fallback, reserved public bits and both packet directions passed
against 3983044258bd before the mode offer above. Private
boarding retains the original wait. Live late joining and mixed-fork
gameplay remain open.

## Ark presentation handoff — compiled, child acceptance open

Forerunner 1d46218999a extends the existing opt-in launcher adapter.
Checked both ChupathingyCE pins,
[0b53ca82180a](https://github.com/ChupathingyCE/chupathingyce/commit/0b53ca82180a897d584881acdf241f2add0f3d03)
and [f901146bd0](https://github.com/ChupathingyCE/chupathingyce/commit/f901146bd0d360575d3b602ae7c751ab5a0723ca).
The existing Ark settings readers, HUD and text paths, and SDL mixer
remain in the child. This is original Forerunner session mapping, no
copied mixer or runtime. Both older HRTF readers treat unrecognized
values as off, so the Xbox HRTF profile stays in CE. Xbox resampling
uses a separate supported control.

## CE Delta negotiation — conflicting registries

Compared the local [ChupathingyCE source](https://github.com/ChupathingyCE/chupathingyce/commit/3983044258bd82eb0b2a847e43c4d2be6160e1ea)
with Forerunner's Delta handshake. Public bits 27–31 are incompatible.
The [private negotiation](docs/delta.md#platform-keys) and roster filtering
are original Forerunner work. They do not implement the five upstream
services or establish live cross-fork interoperability.

Registry references by Milenko, ChupathingyCE, GPL-3.0-or-later.

| Public bit | Upstream meaning | Revision | Pull request |
| --- | --- | --- | --- |
| 27 | Grenade counts | [b4f129b509](https://github.com/ChupathingyCE/chupathingyce/commit/b4f129b509fa3a397a05270af62029cec835d83d) | [2220](https://github.com/ChupathingyCE/chupathingyce/pull/2220) |
| 28 | Biped seats | [e85f08c7a0](https://github.com/ChupathingyCE/chupathingyce/commit/e85f08c7a000039352584858b3f9b575a27da751) | [2266](https://github.com/ChupathingyCE/chupathingyce/pull/2266) |
| 29 | Match tickets | [5278e61539](https://github.com/ChupathingyCE/chupathingyce/commit/5278e6153985082a429d41eba6f7c2c5dc3e0ff6) | [2491](https://github.com/ChupathingyCE/chupathingyce/pull/2491) |
| 30 | Script RCON | [408f163098](https://github.com/ChupathingyCE/chupathingyce/commit/408f16309810326078460d4482b7cc837db56820) | [2708](https://github.com/ChupathingyCE/chupathingyce/pull/2708) |
| 31 | Shadowrun | [15df8941fe](https://github.com/ChupathingyCE/chupathingyce/commit/15df8941feb97fa81896a8deb877da6f0db746d4) | [2828](https://github.com/ChupathingyCE/chupathingyce/pull/2828) |

## Halo CE environment reflections — partially integrated

[Private Vulkan gameplay](TEST_EVIDENCE.md#ce-private-0014-rendering)
verified combined mask and tint composition through patch 0014.
The client and provider are private. Material appearance and full LT2
parity remain unverified.

[OpenRemix contributors, Apache-2.0](https://github.com/TheGreatHMMMM/OpenRemix/commit/13c3a1001be4d5eb40a8037c136ca6efca8461eb)
supply the Vulkan backend. [Patch 0012](tools/openremix-patches/0012-sample-halo-specular-masks.patch)
is Forerunner work in 46ac9db0903. It follows the existing CE
`rasterizer_xbox_environment.c` reflection combiner, which uses a
separate RGB texture and gloss alpha. The preview previously dropped
both for this flag. The patch also invalidates cached materials when
mask role, detail layers, repeats or baked page change. It reuses
the existing texture slot and history surface. Validation covers
individual shaders, CPU material handling and linked Spark discovery.
Forerunner [patch 0013](tools/openremix-patches/0013-keep-outdoor-light-on-baked-receivers.patch)
fixes a local regression from bc8d77cdc46. It preserves unoccluded
sky and bounced sun when the local light hierarchy is empty and clears
temporal inputs when no rays are needed. The matching Win64
package and rendered comparisons remain open. This does not establish
LT2 parity, unrestricted per-channel reflectance or dynamic model parity.

[Patch 0014](tools/openremix-patches/0014-preserve-view-dependent-specular-colors.patch)
implements two specular color stops for traced CE BSP materials.
[LT2 reference and credits](THIRD_PARTY_NOTICES.md)
cover the angular response. The provider uses the incident ray at each
hit and reuses the specular mask path. It does not reproduce LT2's
entire classic direct-light calculation. CPU and shader checks passed.
[Provider linkage and visual comparison remain open](TEST_EVIDENCE.md#ce-traced-specular-colors).

## Development e8c7453806f → aeb8099a8f0

Stable v0.9.3 eda0408063 and Nightly 0b53ca8218 were unchanged at review.
Milenko's [#4394](https://github.com/ChupathingyCE/chupathingyce/pull/4394)
includes two distinct contributions. [0069](tools/ark-patches/0069-h2-jolt-scripted-props.patch)
adapts a3c85936a9 for the Win64 companion. A scripted Halo 2 prop can
now acquire a Jolt body after world construction. Reusing a client slot
releases its old body. The separate musl server linkage in 6252884b08
does not apply to this target. Win64 dedicated mode uses the same
Jolt-enabled companion.

[0070](tools/ark-patches/0070-ark-shader-model-lods.patch) is a Forerunner
optimization of Milenko's shader enumeration, preserving the OpenH1
lineage and BirchWoodGod's point-light pass. It skips a hidden model draw
only when the same earlier detail level matches every selected region.
It leaves visible rendering, CE, Stubbs and the network protocol alone.
[Contributor and source references](CONTRIBUTORS.md).

## Ark HUD page reads — Preview 68

[0067](tools/ark-patches/0067-h3-hud-index.patch) and
[0068](tools/ark-patches/0068-h3-hud-points.patch) are Forerunner
changes to reuse BirchWoodGod's [MCC reader](https://github.com/ChupathingyCE/chupathingyce/pull/4267)
and Milenko's [range skipping](https://github.com/ChupathingyCE/chupathingyce/pull/4388).
Win64 MCC Guardian and Sandbox passed rendered local dedicated matches.
The first approach lost most of the index before HUD creation. Preserving
sparse sprite windows cut the HUD stall without pre-rendering the HUD
or changing assets. [Measurements](TEST_EVIDENCE.md#extended-sandbox-comparison).
Keep shader preparation, other maps, ODST and internet play separate.

## Development 3983044258 → e8c7453806f

Stable v0.9.3 eda0408063 and Nightly 0b53ca8218 unchanged at review.
Milenko's [#4387](https://github.com/ChupathingyCE/chupathingyce/pull/4387)
is adapted in d1909f1910d using Forerunner's existing OpenCE server
predicate. The zero-player window advances only on a dedicated server.
Windows private rotation passed. [Credits](THIRD_PARTY_NOTICES.md).
Script-driven guest facing is Forerunner work on the existing co-op channel.

Milenko's [#4389](https://github.com/ChupathingyCE/chupathingyce/pull/4389)
is carried as [patch 0066](tools/ark-patches/0066-h3-headless-models.patch)
on f901146bd0d3 after 0058. Compiled model reads on actual MCC
Guardian and Sandbox matched full bitmap layouts and requested fewer
bytes. Preview 66 passed private Win64 dedicated Guardian and Sandbox
with a rendered guest. The two local processes matched network tag
tables. See [measurements and limits](TEST_EVIDENCE.md).
[#4379](https://github.com/ChupathingyCE/chupathingyce/pull/4379)
passed a separate native Halo 2 tag reader comparison on twelve MCC
maps. It remains an upstream reader, outside the installed runtime.
Neither establishes native Halo 2 gameplay or new Ark protocol support.

## Halo 2 single weapon collections — Preview 65

Development 3983044258 still keys a single item by collection name.
The Forerunner patch extends BirchWoodGod's
[Ark conversion](https://github.com/ChupathingyCE/chupathingyce/pull/3017)
to resolve a single supported weapon before planning and emitting pickup
slots and starting equipment. Weighted lists keep their normal selection.
Private Windows companion and Spark Lockout pickup passed on two local peers.

## Traced environments and Ark page reads

OpenH1/goath1 master af139068780e. Adapted the environment GGX conversion
from erin.cena and Paul Hontz and the highlight path for materials without
a reflection map. Forerunner retains scalar metalness, dry terrain and
authored mask handling. The local upload fix keeps original layer scale
and admits smaller authored detail and normal mips under the existing
budget. Baked charts keep their native resolution. Dedicated RGB specular
masks, per-channel F0 and dynamic ray-traced models remain separate.
[Original commits and license](THIRD_PARTY_NOTICES.md#openh1-and-goath1-source-credits).

ChupathingyCE stable v0.9.3 eda0408063 and Nightly 0b53ca8218 unchanged.
Development through 3983044258. Patch 0064 adapts Milenko's
[#4388](https://github.com/ChupathingyCE/chupathingyce/pull/4388)
to skip gaps in Halo 3 MCC reads, retaining patch 0033's bounded cache
and stable stream addresses. The new server level serialization in
#4385 and the native tag core in #4380 are outside this transplant.
[Attribution](CONTRIBUTORS.md).

## Halo 2 Preview 61–63 — map reads and physics

ChupathingyCE development 4536851a06 through d64429e555. The two files
at patches 61–62 match upstream. Milenko [#4382](https://github.com/ChupathingyCE/chupathingyce/pull/4382)
batches tag-name offsets and caches bounded Xbox-format string IDs on
PC. [#4384](https://github.com/ChupathingyCE/chupathingyce/pull/4384)
releases a deleted prop's owned particle body. Forerunner patch 63
shares that cleanup with clients before scripted replacements are
assigned and protects a reused object index. A crate resting on a
belt edge is a separate unresolved contact problem. No physics backend
change. [Commits and credits](CONTRIBUTORS.md) and [local measurements](TEST_EVIDENCE.md).

## Ark Preview 58–60 — dedicated server memory and loading

Patch 0059 extends Forerunner's guest timing correction to same-edition
Halo 2, and accounts for elapsed time already covered by a forward
host clock jump in Halo 2 and 3. Patch 0060 accounts for multiple
ordered updates arriving on one frame. Both preserve the packet format,
slow-client guard, host tick decisions and offline ODST behavior.
[Contributor history](CONTRIBUTORS.md) covers the underlying host
clock and client guard.

Milenko [9bddee9338](https://github.com/ChupathingyCE/chupathingyce/commit/9bddee933810dad0275c641da109860908c40b1f)
[#4367](https://github.com/ChupathingyCE/chupathingyce/pull/4367),
GPL-3.0-or-later. Forerunner uses the existing Halo 3 initial-part
prefetch bounds and the inline texture budget. Halo 2 and 3 dedicated
servers omit unneeded bitmap work while keeping the map's tag indices.
Windows uses the upstream no-op pool trim functions. Unavailable
resident memory is no longer printed as zero. See the
[server contract](SPARK_INTEGRATION_CONTRACT.md) and [scope](TEST_EVIDENCE.md).

## Ark Preview 56–57 — Halo 3 dedicated server object identity

ChupathingyCE development 4245fff279 → 4536851a06. Milenko
[377999316a](https://github.com/ChupathingyCE/chupathingyce/commit/377999316ac994e7cc6765b012c48725727109f5)
[#4381](https://github.com/ChupathingyCE/chupathingyce/pull/4381),
GPL-3.0-or-later. Adopted all four source changes. The headless
server generates the same effect sheets and terrain cubes as a
rendered client and both retain the sky tag name. Stamp 4 applies
to Halo 2 and 3 Preview only. Forerunner 0057 extends the existing
clock correction to Halo 3 multiplayer clients. Guardian and Sandbox
passed tag equality and the persistent gameplay comparison on one
PC. A transient pickup mismatch occurred during Guardian startup.
See [credits](CONTRIBUTORS.md) and [scope](TEST_EVIDENCE.md).

## Ark patches 0050–0055 — Halo 2 rendering, damage and multiplayer

Selective backports from ChupathingyCE 00e6aee375 → 4245fff279.
[Authors, commit IDs and pull requests](CONTRIBUTORS.md).
0050–0052 cover indoor Max sun casters, shield-aware hit flashes and
explosive scenery damage. Compiled behavior checks, no visual parity claim.
0053 carries network stamp 3 and the title-specific tag translation
from #4372, with the earlier stamp transition from #4343. 0054 is
Forerunner's clock correction for mixed Halo 2 rooms. 0055 fixes Vulkan
compilation of the Max shadow filter from #3917. Matching builds
required. Xbox host and MCC guest verified locally on Lockout. Halo 3
still requires matching game files. See [session evidence](TEST_EVIDENCE.md).

## Release channels — ChupathingyCE and OpenH1

- [Chupathingy Stable v0.9.3](https://github.com/ChupathingyCE/chupathingyce/releases/tag/v0.9.3),
  [eda0408063](https://github.com/ChupathingyCE/chupathingyce/commit/eda04080632c17419182b03c2bf9c475c4c02fd0),
  Milenko [#3817](https://github.com/ChupathingyCE/chupathingyce/pull/3817).
  Separate release history. Git patch comparison against Nightly left
  27 single-parent subjects on Stable, all recorded merge picks.
  This does not prove identical trees or gameplay. No second installed copy.
- [Chupathingy Nightly](https://github.com/ChupathingyCE/chupathingyce/releases/tag/nightly)
  0.9.3a-nightly.202612250619 remains the installed Ark default,
  Milenko [0b53ca8218](https://github.com/ChupathingyCE/chupathingyce/commit/0b53ca82180a897d584881acdf241f2add0f3d03)
  [#3851](https://github.com/ChupathingyCE/chupathingyce/pull/3851).
  This is an ancestor of Preview's f901146bd0 base. Selected changes
  through [d64429e555](https://github.com/ChupathingyCE/chupathingyce/commit/d64429e555240e58325218538736fcb462c6f858) come from development, outside either release.
- [GoatH1 Build 2574](https://github.com/OpenH1/goath1/releases/tag/build-2574)
  matches master. Paul Hontz [af13906878](https://github.com/OpenH1/goath1/commit/af139068780e66d85a6f53fe79944521b836cf9b)
  bounds Vulkan surface synthesis batches. The tree includes
  g0atbutt [35c361ffe4](https://github.com/OpenH1/goath1/commit/35c361ffe4d4c43c5c8339a1bcd5df727f1144a3)
  [#1783](https://github.com/OpenH1/goath1/pull/1783), LT2 moving-object
  lighting. Reference only. Neither the xgpu bake queue nor the LT2
  mover shaders run in Forerunner’s OpenRemix backend. The adapted
  emitter, wall clearance and structure culling work is credited
  [separately](THIRD_PARTY_NOTICES.md).

## Ark Preview 49 — MCC bitmap readiness and reflection lighting

On f901146bd0, BirchWoodGod's #4268 counts copies served by the
bitmap cache. The Forerunner integration samples before enqueue
and checks that workers drained before reporting completion.
Both #4270 changes select the correct MCC face for reflection
and horizon lighting. The 360 reader retains its layout.
[Original commits and contributors](CONTRIBUTORS.md).
[Measured scope and remaining limits](TEST_EVIDENCE.md).

## Ark Preview 45 — campaign loading and gameplay

ChupathingyCE main fda22e68ba → 00e6aee375, selective backports to
f901146bd0. [Named credits and PRs](CONTRIBUTORS.md).
[Native observations and limits](TEST_EVIDENCE.md).

| Patch | Integration and scope |
| --- | --- |
| 0038 | Halo 3 scenario camera and credits skip. Forerunner keeps scene playback first and bounds yaw and durations. Compiled camera checks only for the non-MCC credits path. |
| 0039–0040 | Keep bodies with pending weapon drops. Fit wheeled vehicle hull points. Native filter tested and both Warthog and Mongoose adjusted in MCC The Storm. No live flag recycle test. |
| 0041–0042 | MCC pickup prompts and clipping of soft particles at walls. Compiled. No isolated visual acceptance. |
| 0043–0044 | Halo 2 scope aspect and lift response for gravity-driven projectiles. Circular rocket zoom rendered at 16:9. Native projectile filter tested. Live lift traversal unverified. |
| 0045 | Block on actual Halo 3 load, omit CE hold and present the final loading progress before rendering. Two local clients compared with 37. |

The CE executable still defaults to Nightly for these two games.
No CE renderer transplant. OpenH1/goath1 master still af13906878. The reviewed pose reader 07d9eff264 uses xgpu_spirv and hit_skinned.glsl, which the CE bgfx path lacks. The pose, glass shards and water occlusion tips are already ancestors of that master.

## Campaign inventory and shot cameras — Preview 37

- Halo CE co-op now reuses Forerunner’s Ark 0026 reserve check on
  MrBruh’s inventory receiver. CE accepts its native scenario profile
  bound of 256 and preserves local reload prediction. No wire change.
- Host Continue keeps enemy scaling in the existing game header.
  Unmarked saves retain lobby behavior. Solo and Firefight keep their
  own rules. This is a Forerunner extension of the existing host save.
- Patches 0036–0037 connect BirchWoodGod’s Halo 3 shot reader to the
  scripted camera alongside the Halo 2 reader. The shot lookup holds
  frame zero while a section is loading. The observed MCC lens values
  were in degrees. The camera validates the converted command against
  the observer limits. Camera support is partial cinematic parity.
  Ark lacks the scene actor and audio playback needed for full cutscenes.

[Authors and source commits](CONTRIBUTORS.md) · [Verification](TEST_EVIDENCE.md)

## Ark Preview 35 — Halo 3 campaign on PC

[Patch origins, authors, revisions and pull requests](CONTRIBUTORS.md)
are preserved against ChupathingyCE f901146bd0.

| Work | Status | Verified scope |
| --- | --- | --- |
| 0030, OpenCE #89 and Ark #3995 / #3017 | Adapted with a Forerunner first-spawn exception | The Storm, two matched Windows processes. The host supplies the scripted rider before boarding prevents a normal spawn. Both seats persisted from sample two. |
| 0031, Ark #4273 | Integrated | Compiled refusal test. Forced Floodgate door placement retained the BSP 4 floor. An ordinary traversal of the refusal case remains open. |
| 0032, Ark #4274 | Integrated | Compiled queue ordering and stale work cancellation. No claim of hitch-free crossings. |
| 0033, Ark #4267 | Partial | Opt-in MCC page reader only. Forerunner keeps live zlib streams stationary during eviction. The separate multiplayer gather change is excluded. See [timing and memory](TEST_EVIDENCE.md). |
| 0034, distributed network test | Forerunner instrumentation | Sample on game-second boundaries while keeping the real tick and the existing comparison tolerance. Test actions retain their own schedule. |
| 0035, distributed rider state | Forerunner adaptation | Apply the first host seat before attaching the local Halo 3 campaign view. Keep existing seat validation and ordinary player prediction. |

These results concern the compatibility component. They do not change
Halo CE or qualify the full campaign, WAN play or other games.

## Ark campaign vehicle loading — Preview patches 0028–0029

[BirchWoodGod’s scripted seat selection](https://github.com/ChupathingyCE/chupathingyce/pull/3017)
and [co-op roster lookup](https://github.com/ChupathingyCE/chupathingyce/pull/3995)
are available on the f901146bd0 base. The load path still addressed
the first local player at fda22e68ba. [Forerunner’s adaptation](tools/ark-patches/0028-campaign-vehicle-riders.patch)
uses the same resolver as the seat test. The Storm and Tsavo Highway
both name individual players in their MCC scenario expressions.
[Patch 0029](tools/ark-patches/0029-campaign-driver-orders.patch) routes
literal ai_get_driver starting locations to BirchWoodGod’s existing
command and ground drive code in #3017. The upstream dispatcher at
fda22e68ba still required a value node. Keep AI control off every
human driver. No new pathfinding or replication protocol. See [campaign results](TEST_EVIDENCE.md) for the
tested scope and [contributors](CONTRIBUTORS.md) for exact bylines.

## Ark Halo 3 campaign — co-op fall and guest clock

[Patch 0027](tools/ark-patches/0027-campaign-falls.patch) retains
[xshxdex98’s unloaded BSP hold](https://github.com/OpenCommunityEdition/OpenCE/pull/102)
from the pinned branch. The same feet-only check remains at fda22e68ba.
In a controlled Sierra 117 fall the feet and torso were **both** outside
collision. Using the torso alone would still reject all 136 corrections.
No later OpenCE correction was copied. Forerunner adds host confirmation
using MrBruh’s optional unit flags and BirchWoodGod’s active section
identity, plus guest pacing based on local 016dbc727a with Milenko’s
slow-client guard. [Credits](CONTRIBUTORS.md) identify each source.

The packet layout is unchanged. A fall may cause the existing optional
camouflage block to be sent even when the low flags are clear. Older
readers at the pin consume only the two low bits. Unmarked hosts retain
the previous hold. Check flag ownership again before rebasing. [Private
results](TEST_EVIDENCE.md) do not qualify mixed builds or online play.

## Ark campaign inventory — guest reserve limit

[Patch 0026](tools/ark-patches/0026-campaign-reserve.patch) adapts
[MrBruh’s inventory checks](https://github.com/ChupathingyCE/chupathingyce/commit/0d548798e51ef174636be8a881cf86d4a5fa0d06)
to the starting profiles translated by [BirchWoodGod’s Ark adapter](https://github.com/ChupathingyCE/chupathingyce/pull/3017).
Forerunner compares the host snapshot with the local scenario’s reserve
for the same weapon. No change to pickups, AI inventory, clip capacity
or wire format. [Evidence](TEST_EVIDENCE.md) separates source checks
from play. Private Win64 2da97039 verified the reserve correction on
Sierra 117 and after Arrival. Guest movement remains partial. Jonas
Volman’s [OpenCE floor-plane change](https://github.com/OpenCommunityEdition/OpenCE/commit/d17ecdd6adc95a5059e440e63cf3df31287094a1)
([#460](https://github.com/OpenCommunityEdition/OpenCE/pull/460), Claude
Opus 5.5 credited upstream) is already present in Forerunner CE.
It addresses a floor-plane teleport. No evidence confirms that cause
in Ark’s falling-player case. No OpenCE source imported into Ark.

ChupathingyCE main fda22e68ba retains the same inventory
and magazine code as f901146bd0. The intervening matchmaking changes
in [#4324](https://github.com/ChupathingyCE/chupathingyce/pull/4324)
do not change this path. No new GoatH1 master changes at af13906878.

## Halo 3 carry and aim poses — private Win64, rendered on Sierra 117

ChupathingyCE main 3b07f009a4 and GoatH1 master af13906878 unchanged.
The independent bw/birchwood-h3-fix-carry-poses branch retains a
machine gun turret’s own type and selects an animation grid that
matches the authored frame count. [Patch 0025](tools/ark-patches/0025-h3-carry-poses.patch)
adapts BirchWoodGod’s [turret type](https://github.com/ChupathingyCE/chupathingyce/commit/43775eee155e9b15bf1b8064fb09d29f437c3035)
and [blend screen](https://github.com/ChupathingyCE/chupathingyce/commit/6259baa1c2592b9c9b99ac058956b4a588634e75)
to f901146bd0. Forerunner preserves named grips on seat refill, bounds
the grid lookup and rejects invalid dimensions during selection.
[Native checks](TEST_EVIDENCE.md) cover map data, fallback behavior and a
same-binary comparison of the Spartan carrying and firing the turret on
Sierra 117. Win64 5701e1fb, solo only. The turret uses the authored
−45° to +60° pitch range. No installed, Machinima recording, vehicle or
network parity claim.
Milenko’s [exposure readback PR](https://github.com/ChupathingyCE/chupathingyce/pull/4335)
requires coordinated bgfx and backend changes. Not integrated here.

## Halo 2 MCC tutorial — private integration, visual confirmation pending

[0024](tools/ark-patches/0024-h2-training-controls.patch) corrects repeated
control hints after [BirchWoodGod’s decoder](https://github.com/ChupathingyCE/chupathingyce/commit/f8265a563fad02f6bc78d92fd7433265883630d0)
([#3017](https://github.com/ChupathingyCE/chupathingyce/pull/3017)).
Forerunner keeps the original stick instruction and removes only a
complete matching alternate list. Xbox input is unchanged. Four English
MCC rows passed [native readback](TEST_EVIDENCE.md). The entry objective
and switch prompt rendered on private Win64 5701e1fb. The delayed LOOK
hint was absent from the reviewed frames. No installed fix claimed.

## Private Ark campaign starting equipment — verified on Crow’s Nest

[0023](tools/ark-patches/0023-h3-campaign-join-profile.patch) reuses
[BirchWoodGod’s Halo 3 profile selection](https://github.com/ChupathingyCE/chupathingyce/commit/8a43114bc9d44ebb6f12eee9897b86b6e1f96ba3)
at [Milenko’s host join point](https://github.com/ChupathingyCE/chupathingyce/pull/3991).
[Loopback evidence](TEST_EVIDENCE.md) confirms both starting weapons
and checkpoint restoration. The upstream refresh from 1c83578690 to
3b07f009a4 changed RecompLauncher only. No new campaign grant upstream.
The installed level 12 still predates this correction.
The same private build retained the Halo 2 teammate weapon copy through
the uninterrupted Outskirts opening. Guest cinematic clipping remains.

## Private Ark Halo 3 continuation — partial

[Patch 0021](tools/ark-patches/0021-h3-campaign-handoff.patch) adapts
[Milenko’s Halo 2 continuation](https://github.com/ChupathingyCE/chupathingyce/pull/4013)
for [BirchWoodGod’s network campaign](https://github.com/ChupathingyCE/chupathingyce/pull/3995).
[Two local processes](TEST_EVIDENCE.md) transferred from an assisted
Arrival start into playable Sierra 117. Movement and ammunition still
diverged. [Patch 0022](tools/ark-patches/0022-h3-campaign-bitmap-ownership.patch)
corrects the guest bitmap warmup guard from [Ark #3017](https://github.com/ChupathingyCE/chupathingyce/pull/3017).
A two-process forced tour passed the previous Tsavo Highway BSP 2 halt
and loaded The Storm. No installed, online or full campaign claim.

## Installed Windows Ark campaign — partial

[ChupathingyCE f901146bd0](https://github.com/ChupathingyCE/chupathingyce/commit/f901146bd0d360575d3b602ae7c751ab5a0723ca)
with Forerunner companion patches 1–12, executable c1df9d55.
[Local MCC evidence](TEST_EVIDENCE.md) covers the following boundaries.

| Title | Verified in the installed component | Still open |
| --- | --- | --- |
| Halo 2 | The Heretic → The Armory and profile unlock after exit. Outskirts and Cairo Station solo Resume across process restart, including a moved Cairo checkpoint followed by further movement. Cairo pickups, switching, burst, reload, Covenant boarding, four player kills with scripted fire, recovery after two deaths and automatic combat save restored across process restart. Two local views, respawn and in-session revert. Outskirts → Metropolis local split-screen and two-process loopback after host test game_won, both players armed. | Physical sign-in, online co-op and complete combat missions |
| Halo 3 | Solo opening handoff with cinematics off, Crow's Nest solo rollback and local two-player cross-BSP revert after test relocation, Sierra 117 split-screen wipe recovery and third-person view. Forced Crow's Nest → Tsavo Highway transfer preserved both local players and rifles | Terrain missing during forced separation, natural combat mission handoff, persistent checkpoints after exit and Machinima recording |
| ODST | Tayari Plaza local teammate respawn, restart after a wipe before the first safe save and new checkpoints | Full mission progression and cross-region recovery |

**Two-process campaign co-op remains partial.** One PC only. Outskirts
paired 33 samples with no persistent divergence. Its forced wipe
restored both armed players with the opening skipped. The idle opening
did not establish guest spawn. Crow's Nest restored both positions,
but only the host was armed. Both local split views showed rifles.
Sierra 117 failed
position and ammo comparison. The guest retained only 384 of 512 rifle
rounds even at rest. Neither binary log emitted prediction drift metrics.
The local QA reader now handles Milenko's four-count log format
([#2690](https://github.com/ChupathingyCE/chupathingyce/pull/2690)).
No networking protocol change.

## Ark campaign and camera review — private sources only

ChupathingyCE [1c83578690](https://github.com/ChupathingyCE/chupathingyce/commit/1c835786909fcfb2cd41f038f6c5ee8c0df6582c)
fetched. All 20 local patches applied in order to the affected source
files. No executable pin changed. These upstream changes remain unshipped.

- BirchWoodGod [074bae55](https://github.com/ChupathingyCE/chupathingyce/commit/074bae55e83b24668f97f28db893361e3b198f0b)
  [#4267](https://github.com/ChupathingyCE/chupathingyce/pull/4267)
  reuses inflated MCC pages on desktop. Default 1024 MiB budget in
  h3_cache.c. No Forerunner load-time comparison yet.
- BirchWoodGod [aaeca2d2](https://github.com/ChupathingyCE/chupathingyce/commit/aaeca2d2e6878dae3b8a7b6b7ef1d2bb97d5c1c1)
  [#4273](https://github.com/ChupathingyCE/chupathingyce/pull/4273)
  limits recovery to the current BSP when a switch fails.
  [be68ef8a](https://github.com/ChupathingyCE/chupathingyce/commit/be68ef8a792c76d8fefe8d985cebbcbca92d104d)
  [#4274](https://github.com/ChupathingyCE/chupathingyce/pull/4274)
  prioritizes required parts on zone changes.
  [519a1f91](https://github.com/ChupathingyCE/chupathingyce/commit/519a1f91267270255d70bf6d17f867ec88f8a278)
  [#4272](https://github.com/ChupathingyCE/chupathingyce/pull/4272)
  handles H3 credits camera and skip.
- Milenko [4f98c5b3](https://github.com/ChupathingyCE/chupathingyce/commit/4f98c5b3c0be2a492bacf4e26d27a0e47eed21f4)
  [#4255](https://github.com/ChupathingyCE/chupathingyce/pull/4255)
  uses H2 menu sounds on shared screens. The Ark director uses Backspace
  for view cycling and middle mouse for flight. CE Alt+M, Alt+V and
  Machinima recording are separate from these upstream controls.
- OpenH1/goath1 master af139068780e66d85a6f53fe79944521b836cf9b
  contains lt2/objects-rt 35c361ffe4d4c43c5c8339a1bcd5df727f1144a3.
  No additional branch commits. Paul Hontz's
  [8961f182](https://github.com/OpenH1/goath1/commit/8961f1829431f9c711202897b26309e097ee6644)
  changes LT2 wavefront resources and shaders. Forerunner's OpenRemix
  tests do not verify that implementation or either Ark renderer.

## CE extended host rules, private d8f9fab524

PC Custom selection rendered Arena 37 [FILE] and read the named SWAT file.
Six local Blood Gulch sessions verified actual targets and SWAT vehicle
spawns. The previous Infection two-client result remains separate. See
TEST_EVIDENCE.md for limits. Game Setup file reload passed privately, including failure recovery.
Battle Creek Hardcore Oddball synchronized possession ticks and time expiry.
Gun Game ammo diverged. Full guest agreement remains open.

## Earlier CE extended host rules, source checks

- Team vehicles (dcc663f18d) — native helper test passed for file and
  rotation precedence, table order, team counts and preserved defaults.
  Verify actual vehicle spawns on a compatible map before claiming parity.
- Desktop file picker (b922c6bd5a) — Forerunner extension using the existing
  credited ChupathingyCE and OpenCE loaders. Source routing passed. Final
  native compilation and rendered selection remain pending. See CONTRIBUTORS.md.

## PC CE direct play, 9bc47e24d0

Forerunner now connects the existing desktop file: entry to its existing
OpenCE builders and dedicated TOML rule validator for seven extra bases.
The standard ChupathingyCE playlist path remains first (credits in
CONTRIBUTORS.md). Infection timeout passed on rendered loopback clients.
The other six extended bases have discovery evidence only for this path.
Extended TOML is not imported into the legacy profile editor.

## CE audio import — 2f61039a3a, partial GoatH1 #1156

Kaiser-windowed sinc integrated for CE Vorbis and mod rate conversion,
opt-in under Audio Setup → Sound Processing → Resampler. Tested with
synthetic signals and a private CE609 game. Preserves the Xbox default.
The GoatH1 native-rate mixer stream switches and long split permutations
are separate gaps. See CONTRIBUTORS.md for the exact source.

CE dedicated campaign follow-up on 6292f20f8d captured the first music
and dialogue events on a rendered guest. End-of-cue and replay remain open.

## Halo CE campaign sound — private 6292f20f8d

ChupathingyCE #3124 dedicated mixer detection integrated alongside existing
OpenCE linked permutation timing. Forerunner retains an unsent stop until
queue space returns. #2926 dead speaker handling and #2790 idle dialogue
type integrated. No network, map or editor schema changes. See CONTRIBUTORS.md
for authorship. Native tests passed. Live sound and replay timing remain open.

## CE Delta Guide — private 974d82456b

ChupathingyCE #3362 and #3649 mouse selection and cursor feedback,
#2808 and #3188 offline sign-in, party and record prompts, #3360 voice
help. Guide portions only. The local Delta endpoint exception follows
the browser policy. Compiled and native logic checked. No new authored
data, protocol, Spark serialization or live-edit requirement. Attribution
and source revisions in CONTRIBUTORS.md.

## Private ODST 20 — linked and rendered, partial

ChupathingyCE f901146bd0 with existing patches 0001–0020, Win64 f6f3caae.
ONI Alpha Site solo bridge recovery passed in-session. Chasm Ten wave
one did not advance during 75 s with the navigation override. No verified
movement improvement from 0019/0020. [Credits](CONTRIBUTORS.md) and
[run evidence](TEST_EVIDENCE.md). Installed companion remains at 12.

## ODST Firefight navigation — private, partial

Ark f901146bd0, patches 16–18. ChupathingyCE #3699 and #4068 floor
generation adapted for explicit offline arena loads. Original component
grouping reused, with Forerunner budget selection, vertex compaction
and alternate assigned firing positions. See CONTRIBUTORS.md. The
Chasm Ten mesh registered and actors searched it. The first wave still
stalled. No installed change, live editing or online support implied.

## CE rejoining and failed join notices

ChupathingyCE #2745 and #3643 integrated on main dd7180e23a and
bf1964ceba (see CONTRIBUTORS.md). Reused connections refresh invite
identity and visibility. The host Guide defers contended notification
reads. Four focused checks passed. Public broker, Discord and actual
controller notification visibility remain unverified.

## CE 60b3040da5

- Integrated ChupathingyCE #3030 desktop bind recovery and #2966/#3620
  single-map Workshop navigation. See CONTRIBUTORS.md for commits and
  #2700/#2758 dependencies. Native fixture checks passed. Live use pending.
- Equivalent source for #3992 (4e59f5bccb) in infection_melee_rider_target.
  No new live rider melee result.
- OpenCE through 4eab4cdd41, #985 (c5a673981f, chestahh). Preview heap
  fix incompatible as a direct transplant. The four affected menu and
  custom map translation units are absent here.

## CE Online Games mouse - integrated source

ChupathingyCE #3122 and #3649 list behavior with stale invite rejection.
Native pointer, pin and password fixtures passed. Lobby and Delta hover
are separate. Physical interaction and live join remain open.

## CE locked game input - integrated source

ChupathingyCE #3235 controller input with Forerunner masking. Windows
syntax and native handoff fixture passed. Live controller join pending.

## ODST zone-follow routing - partial

Patch 0015 resolves the native lazy surface before rejection and ranks
masked positions for idle follow guards. Focused selection fixture passed.

Patch 0014 returns rejected ground routes to guard selection. It keeps
the native cadence and flying paths. Upstream and patched fixtures passed.
Private level 14 Chasm Ten retained three survivors and 64 invalid starts.
Level 15 logged 56 invalid starts and 32 rejected routes with valid starts.
Wave clearance remains open.

## ODST menu navigation - partial

Patch 0013 applies the upstream survival navigation choice to menu selections as well as direct launches. Native selector checked. Installed patch 12 Chasm Ten failed to clear with either routing override.

### ODST kill credit

Patch 0009 adapts Milenko's Firefight scoring (#3728, see CONTRIBUTORS).
The original watcher can credit an actor again when the dead unit remains
in the actor list. The Win64 object and paired native controls passed.
Companion level 10 includes this fix. The cleanup threshold,
arena navigation, game variant reader and authored score values are unchanged.

### ODST wave lifecycle

Level 10 adapts Milenko's survival implementation (#3254, see CONTRIBUTORS).
A new scenario releases the previous squad bitmap and resets wave history.
Bonus reinforcements keep living squads even with main templates. Empty
placements try another unused candidate within the original pool. Spark
can discover the arena insertion and spare lives for offline MCC launches.
Network play and live wave editing are unsupported.

### Bonus squad selection and automated play (0011–0012)

Milenko's #3728 fallback can retain the bare-spawn filter when returning
to named squads, losing available reinforcements. The adaptation searches
named squads in the selected arena before the bare Chasm Ten fallback.
Paired native selectors passed. Level 12 includes this correction.
BirchWoodGod's opt-in play driver now prioritizes living wave members over
campaign trigger waits. It reached two Alpha Site squads. Chasm Ten exposed
repeated targeting across elevation after a failed route. Neither
the original variant reader nor full bonus-round gameplay is verified.

### CE listing isolation

ChupathingyCE #4108 (Milenko, revisions in CONTRIBUTORS.md) adapted for
the CE client. Internet field 29, signed broker stamp byte 7 and System
Link reserved byte 16 identify Ark Halo 2 and 3. Older unlabelled hosts
retain normal CE version checks, even on overlapping maps. No host packet
change, automatic runtime switch or claim of live cross-game joining.

### PC mod artwork and compiler selection

Reviewed ChupathingyCE main 0077d8bb275c70a923f28a67047b15edc0068d35
through f901146bd0d360575d3b602ae7c751ab5a0723ca (14 non-merge changes).
Milenko's #4256 with the bounded decoder from #3598 is integrated on PC.
See CONTRIBUTORS.md for original commits and [artwork instructions](docs/mod-assets.md).
Native scanner, packer, Spark discovery and rendered CE overrides passed.
#4244 preserves the original author's test compiler selection. Its non-Windows
linking paths remain unverified here. No protocol change is implied.
The Windows companion in 3a20f3cb77 now builds this exact upstream tree
plus patches 0001–0008. Halo 2 bloom, audio routing and per-player tables
are integrated in Preview. Matchmaking bot updates include server-side
paths outside the installed client. These changes still need targeted
render, listening and network acceptance. No increase in verified player
count or protocol compatibility. Android changes excluded from PC scope.

Local Heroic difficulty passed for Halo 3 Preview split-screen and offline
ODST campaign and Firefight. Spark discovery lists the child codes and
distinguishes playable levels from movie entries. The native game reports
effective difficulty on load. Nightly remains pinned separately. See
CONTRIBUTORS.md for Milenko and BirchWoodGod's source references.

### Native sound variation history

Adapted from erin.cena's OpenH1/goath1 PR #1176 (see CONTRIBUTORS.md).
CE map ranges previously allowed untracked repeats beyond 32 and
loose mods refused those ranges. Both paths now track through 256,
keeping the existing on-disk layout and native linked starts.
Cache loading and audible playback require separate acceptance.

### CE dialogue and playback timing

Integrated in source. Paul Hontz's OpenH1/goath1 mixer seed and
tick-driven mouth updates (`d1159f7ba9`, `17a6122b18`) and erin.cena's
scripted speaker fix (`e3f7450020`, PR #1445). See CONTRIBUTORS.md.
Forerunner preserves regional sound selection and private radio routing.
Rewinds discard future lines and traversal stops at the pitch range's
piece count. This addresses mixer-dependent divergence. Native replay
comparison and restoration of active speech across seeks remain open.

### CE co-op script waits

OpenH1/goath1 PR #1322, erincena, `947cacb523`. Integrated in
source including the bounded scanner and tests. Adapted two fixtures
for Forerunner's opt-out and native list checks. A retreat that directs
Marines can proceed without pulling another player back. One-way gates
still check every arrival. Native execution pending.

### CE campaign occupied vehicle rescue

Adapted in source, native acceptance pending. OpenH1/goath1
`8b354f38ba` and `c27aba1a6f` by erin.cena (see CONTRIBUTORS.md)
move the crew together when stranded or gathered at a BSP load.
Forerunner makes this a host option, checks scenery and machines,
rejects saturated neighbor queries and restores the prior pose on
failed placement. Continuous regional transfers remain separate.

### CE combat and repeatable simulation

OpenH1/goath1 f359d9e357 now also supplies full-pool threat tracking.
The first pass previously remembered only 32 actors for the encounter
pass. A check stamp and full datum distinguish slots and generations.
The projectile sub-step table from that commit has no matching consumer
in Forerunner's native projectile loop. No extra projectile storage added.

Source integrated with original authorship for #39 (secondary look),
#472 (speech and particles) and #479 (missing trigger). The #476
line-of-fire fix uses the upstream function without its Linux guide edit.
Forerunner also handles a trigger with no usable projectile. Source
matches and fixture generation checked. Replay and gameplay pending.
These are automatic CE fixes with no authoring, save or protocol changes.

### Campaign AI service

Adapted in source from erin.cena’s OpenH1/goath1 ai-scale-fixes
f359d9e357 and e911dcb75b (see CONTRIBUTORS.md). The configured enemy
growth sets the per-tick perception budget. The original single-slot
branch remains for unscaled play. Forerunner retains its regional
filter and ignores scripted local Firefight. No additional actor walk.
The earlier actor-count policy and separate projectile changes are
excluded. Native timing and gameplay qualification pending.

### Co-op campaign dropship passengers

Partial adaptation of erin.cena's [OpenH1/goath1 91ee2090d7](https://github.com/OpenH1/goath1/commit/91ee2090d7e40c8456dd149202e3cbc4668a7afa).
Installed f7dfe566 verified the queue on B30 in two local processes.
All 16 remaining units appeared on both peers on two rewinds and
host Continue and the subsequent automatic team-wipe recovery. A saved
Ghost placement produced the same replacement on both loopback peers. Scripted command-list filtering still needs a live clear.
Forerunner tracks each placed unit separately so a scaled swarm member
cannot hide an authored member sharing its actor.
Forerunner rebases release delays on each rewind and keeps host rules.
The FRCOOP02 scalar passenger section is Forerunner-specific. It uses
the existing atomic profile record instead of a separate file.

### Local campaign Bigger Battles

Adapted from the same erin.cena change above. Settings > Gameplay exposes
Off, 2x and 3x for solo and local split-screen. The native actor reserve,
Monitor exclusion and Legendary reduction are shared with encounter
placement. Forerunner reuses its own checked queue codec inside the
checkpoint, avoiding a separate profile file. Installed Win64 f7dfe566
confirmed fresh solo squad scaling and Legendary rounding on B40.
[Campaign evidence](TEST_EVIDENCE.md) distinguishes cinematic and live
AI. B40 Normal restored 3x spawning after a process restart with Off.
Two-profile split-screen 2x produced 2 + 8 on B40 Normal before and
after a checkpoint return. The in-game selection controlled a fresh
mission. In two-process loopback, Extra Enemies determined host counts
independently of the local setting. B30 Normal 3x preserved both
Marine squads through landing. Latest continued the older 20b7a857
B40 save. B30 solo recovered eight seated passengers and deployed
32 reserves after a restart with Off using a scripted Spirit drop.
Solo mid-drop rewind and Continue each delivered the same remaining
16. Network recovery is covered by the separate host rule above.
The placement queue adapts g0atbutt's [OpenH1/goath1 #829](https://github.com/OpenH1/goath1/pull/829)
([d6f9cc2699](https://github.com/OpenH1/goath1/commit/d6f9cc269959fe33e7fae7842359b3fd6b666229)).
Only scaled placements awaiting campaign ground are deferred. Forerunner
retains pending rows while the actor reserve is full and checks adjacent
rows against squad membership once per group. Separate regional residency
is unchanged. Actor-sized spacing, airborne rings and firing-position
fallback are integrated in source. Forerunner resolves the final major
variant first and tracks both height and radius. Firing positions require
floor validation even for airborne starts. Deterministic facing and idle phases adapt
[g0atbutt's follow-up](https://github.com/OpenH1/goath1/commit/8487ec0de018c3484a23382ceee2f4a024de8655).
Only extras receive a phase on entering idle. A former padding byte in
the existing appearance refresh lets clients recognize them without
varying all ordinary AI. The seed uses the shared slot, ignoring local
datum salts. This does not synchronize the animation clock. Native and
two-peer verification remain open.

### CE effects spanning more than eight bitmap pages

Source integration pending native verification. Milenko's ChupathingyCE
[1d522d4aaa](https://github.com/ChupathingyCE/chupathingyce/commit/1d522d4aaab144db87f1b2923d7ae20ff0f172f2)
[#49](https://github.com/ChupathingyCE/chupathingyce/pull/49) and OpenCE
[fee00e9c79](https://github.com/OpenCommunityEdition/OpenCE/commit/fee00e9c7919d37575068043dbabdc34a2bec6ce)
document the 56-page case and guard the eight-group limit. The existing MCC
continuation submits full batches before the CE run's radius is known.
Forerunner independently groups oversized CE particle runs by page after
depth partitioning, retaining the existing cut budget and per-batch radius.
No copy of an upstream renderer or larger game-state pool. Unchanged
MCC continuation, Xbox particle grouping and other sprite producers.

### CE sprite reservations, glow placement and weapon depth

Integrated in source. OpenCE #959 (Guven, 39dfc8e93f) and #853 (chestahh,
3be06d21da) preserve upstream authorship in 0533ae06b4 and 3fded9df2e.
ChupathingyCE #3998 (Milenko, b95ff19ebc) gives unused vertices back in
Halo 2. The CE adaptation also unlocks fully culled batches and reserves
only the remaining quad count for later bitmap groups. OpenCE #900
(chestahh, 0800850f57) supplies the wide index and allocator test basis.
Do not infer the larger OpenCE glow pools. bnunu's e3c171f95b changes
the saved game layout and is incompatible with existing checkpoints.
Native harness execution, pixel results and performance remain unverified.

### Loose model and environment shaders

Integrated in source, native verification pending. OpenCE #788 via GulchCE
3c4776db2b, f1bb0dc8c4 and 4b32a98fdf. The existing Mods path loads HEK
visuals while retaining map-owned collision and material semantics. CE
reclassifies shared bitmap channels on changes. See CONTRIBUTORS.md for
authors and commits. MCC, Ark and traced scene refresh are outside this claim.

### Desktop OpenGL dithering

Adapted Guven's OpenCE #955 (bed3fcb44f, CONTRIBUTORS.md) to the existing
brightness shader. Default off. Fixed-point output only. No window depth
change, consistent with upstream's 1d4e44fe25 warning on 10-bit selection.
Forerunner preserves the bound texture during format changes and removes
a duplicate binding query on target creation. Both menu layouts passed.
CPU arithmetic using shader constants on a 64 by 64 grid gave maximum
mean errors of 0.01538 and 0.01929 channel steps for 8 and 10 bits.
Native shader execution and performance measurements remain pending.

### Vehicle EMP

ChupathingyCE #3529 by BirchWoodGod (CONTRIBUTORS.md) is an ancestor
of Ark source pin 0077d8bb27. Halo 3 gameplay remains unverified here.
CE source adapts hull and rider EMP hits, refreshed stalls and driver
power loss to the native campaign vehicle model. No Halo 3 drainer,
vehicle-specific braking tables, audiovisual assets or network messages
were imported. Menu and hook ordering checked. Execution pending.

### CE weapon inspect

Adapted in source from Paul Hontz, OpenH1/goath1 859a7825c5
(CONTRIBUTORS.md). Keyboard binding, menu capacity and fixture generation
checked. Native animation, cancellation and saved profile behavior await
verification. Separate upstream projectile rotation 5040694bf0 requires
its fast simulation substeps. Overcharge smoothing fa2c1fc454 assumes its
frame-phase sampler. Neither patch was applied to Forerunner's existing
tick-to-tick matrix interpolation.

### CE campaign regroup

Source integration of erin.cena's OpenH1/goath1 #1518 gameplay changes
6e8cbbd9b3, 39a68f25df and 61d1c8ef32 (CONTRIBUTORS.md). REGROUP uses
script-tested BSP and volume discovery order, then host preference.
Forerunner uses the existing script traversal, checks player identity
and allegiance, and excludes unplaced anchors. Upstream demo serialization
has no matching demo.c here. Generated menu, server choices and fixture
generation checked. Compilation and gameplay remain pending.

### CE campaign guest presentation

Adapted in source from erin.cena, OpenH1/goath1 5a5283769f, 424b6636eb
and 907e7d70c6. See CONTRIBUTORS.md. An empty presentation slot cannot
supply tick zero. The first applied fade establishes the guest view.
The wait expires on the existing silence budget using wall time even if
simulation is stopped. Older arrivals cannot overwrite a newer slot.
Cutscenes and guests without bodies use combined effects visibility with
Forerunner's foreground BSP checks. No new wire fields or author settings.
Compiler, test execution and rendered acceptance pending.

### Local mission difficulty, companion source only

Pinned ChupathingyCE 0077d8bb27 uses Normal in odst_start. Forerunner
patch 0008 uses the native difficulty setter before requesting a map.
Credits for the upstream start and local roster are in CONTRIBUTORS.md.
All eight patches applied in order to eight pinned files (2,691,825 bytes
after patching, 0.72 s). Four focused checks passed in 0.84 s, peak job
commit 40.8 MiB. No companion link, renderer or gameplay result. The
current level 7 executable does not advertise this feature.

### Halo 3 and ODST frame controls

ChupathingyCE #3017, BirchWoodGod, GPL-3.0-or-later. Both pinned builds
0b53ca82180a and 0077d8bb27 use h3_frame.c for bloom intensity and
automatic versus baked exposure. Forerunner now exposes those controls
without altering the renderer. Source and child environment verified.
Two launcher checks passed in 0.37 s. Win64 syntax passed in 2.41 s.
Rendering, saved settings and binary discovery await grouped acceptance.

### Campaign ally weapon exchange

Partially integrated. GoatH1 #1725 and #1761 by g0atbutt informed the
eligibility checks and AI pose selection (see CONTRIBUTORS.md). Forerunner
retains its host decision, native inventory objects, same-type trades and
region checks. The co-op host writes GoatH1 #1761's swap_given mask into
inventory byte 7. The guest only applies it to matching NPC slots, including
on deferred delivery. No player substitution or new packet. Wire shape
and late delivery passed focused checks. Cross-fork play is unverified.

29 focused cases passed across exchange, current weapon and Gameplay
profile checks. Win64 syntax passed for units and discovery. Native campaign
animation and co-op playback await the grouped run.

### Local CE vehicle hijacking

**Adapted, pending gameplay.** [GoatH1 source](https://github.com/OpenH1/goath1/tree/af139068780e66d85a6f53fe79944521b836cf9b/port/linux/game)
and [credits](CONTRIBUTORS.md#upstream-implementation-credits). Forerunner
adds a default-off profile switch, regional checks, a seat exception scoped
to the exact entry, checkpoint reset and protection against confusing the
equipment key with melee. No OpenH1 hijack messages or host bits are sent.
Network hijacking remains unavailable. Existing OpenCE enemy entry concerns
empty seats only. Compared erin.cena's [OpenH1 #1095](https://github.com/OpenH1/goath1/pull/1095)
[protocol 31 source](https://github.com/OpenH1/goath1/commit/752441cc7903148f92c8c497160d2db0bf397303)
with Forerunner's Delta transport. OpenH1's network_standard machine
classification and reliable type 144 are not negotiated by this runtime.
Forerunner's independent FHJ1 HELLO and HOST_RULES extension is in source.
Every machine must agree to host rules and offer FHJ1. VRP1 remains
last. No capability bit was reused. The sequence now separates host decisions, local rider ejection, local
boarder movement and observer animation. The FHJ1 adapter uses reliable
type 115, validates host, count, tag, length, world and timing, and keeps
the seat exception scoped to a single validated attachment. Existing seat
snapshots carry the result. Disconnect and room downgrade cancel the
sequence. A private two-process B30 run verified guest Warthog takeover
and converged driver ownership. The follow-up also verified guest vault
start without cancellation and clear host ejection on B30. Animation
quality has not been reviewed visually. A third local process without
the FHJ1 offer joined, disconnected and returned while driver ownership
persisted. The rule followed active peer support on the same binary
and with pre-FHJ1 Forerunner 20b7a857 joining twice via discovery.
The older client independently observed the same driver and seat.
A scheduled guest departure now cancels boarding during the delay before
unit retirement. B30 verified driver retention on a normal mid-vault quit.
On B40, the existing GoatH1 local hatch strike reached the host through
Forerunner's damage reporting. Two local peers agreed on driver vitality
after one strike and the host observed the boarder's jump. A separate
B40 session passed lethal takeover on both peers. Adapted erin.cena's
6d3be07ac3 checkpoint reset to both co-op headers, with native tests
for accepted and rejected checkpoint messages. Forerunner also refreshes
idle on-foot actors after revert. The first restored tick uses reliable
delivery and retains regional filters. Two B40 peers recovered before
AI resumed under 50 ms delay and 15% simulated datagram loss.
Forerunner's private test adapter offers FHJ1
only for opted-in Win64 co-op test hosts and direct loopback test guests
with public listing off. Ordinary rooms still advertise no boarding.
Neither online play nor interoperability with protocol 31 is verified.

Twelve Win64 C files passed syntax checks. The generated settings check,
synthetic boarding sequence, network seat permission and hovering Pelican
settlement checks passed. The last three used 5.50 s and 158.8 MiB peak
commit together. The sequence test substitutes movement, impacts and
seat entry. No linked binary or rendered claim.

### CE camera lifetime

Adapted the camera checks from [erin.cena, GoatH1 bdfaf8cd5e](https://github.com/OpenH1/goath1/commit/bdfaf8cd5e510ece95165c629b22a2c3d42c42ce).
Forerunner also validates seat bounds and gunner attachment before sampling
markers. The separate GoatH1 demo snapshot reader does not apply here.
Five Win64 syntax checks and the focused camera detachment test passed
with stubbed objects. Rendered transitions remain pending.

### CE network co-op eye view

Adapted the teammate view and lens behavior from g0atbutt, GoatH1
[PR 948](https://github.com/OpenH1/goath1/pull/948), [credit](CONTRIBUTORS.md).
Forerunner reuses its ally selector and first-person camera, tracks the
viewed body per viewport and retains the external view for vehicle seats.
The same adaptation now smooths aim per viewport and follows the ally’s
native weapon animations. Forerunner keeps weapon ownership with the
player and forwards presentation events to matching spectators. The
watched ally’s name and marker are hidden only in that view. Two focused
checks passed for aim, weapon routing and split-screen names using test
actors. Three changed Win64 C files passed syntax checks. Gameplay is pending.

The active renderer has no matching vehicle sub-step
`frame_blend` for GoatH1 bcdf5f72b4.

Four focused checks passed covering allied selection, split-view exclusions,
lens inputs, settings generation and layout. Five Win64 C files passed
syntax checks. Peak observed check commit was 59.0 MiB with one worker.
Rendered gameplay and compiled discovery are pending.

### CE spectator camera motion

Adapted [GoatH1 #1815](https://github.com/OpenH1/goath1/pull/1815) by
g0atbutt, [source and license](CONTRIBUTORS.md#upstream-implementation-credits).
Use the current director target and the existing interpolated sphere center.
Forerunner retains its own camera selection and HUD. Win64 syntax passed in
0.73 s. The new focused camera test passed in 1.31 s including compilation
and launch, peak job commit 38.2 MiB. Rendered motion remains unverified.
GoatH1 a08148fe8f's temporal target rounding uses a different rendering
backend. The OpenRemix provider owns sizing here. No scale changes.

### CE host Continue and scripted dedicated transitions

Forerunner follow-up after 1c225b681d. Vehicle homes and passenger
snapshots now share the successful native save callback. Host Continue
checks the vehicle section before changing the world and distinguishes
a failed export from an empty table. No new files or capacity increase.
This protects the current checkpoint. It does not implement OpenH1's
separate historical checkpoint selection (#1443). Native checks pending.

* **Adapted** the host checkpoint, lobby lifetime and background write from
  erin.cena in OpenH1/GoatH1, AGPL-3.0-or-later. See the [source credits](CONTRIBUTORS.md#upstream-implementation-credits)
  for 470bb1f7b7, ba8beadf5f and 66ab97dff9 (#659). The first two
  came through the unnumbered `coop-continue` merge. Forerunner uses
  its native PC threads and atomic profile writer. It preserves the
  full state layout expected by CE image validation and keeps vehicle
  homes and replicated objective markers with the same generation.
  Existing solo saves, session reverts and map formats are unchanged.
  The private profile record is specific to this runtime. No portable
  save interchange or external profile upload is supported.
* **Forerunner changes** keep a scripted win from advertising an intermediate
  story mission before the dedicated host resolves its rotation. A successful
  quit notification no longer triggers a duplicate broadcast. Failed
  notifications still have their disposal retry and connections still flush.
  Keep ordinary listen-host progression. No Delta packet or protocol change.
* **Scope** covers the desktop CE campaign. Authored operations, MCC, Stubbs,
  and Ark remain distinct. The editor can describe host Continue through
  `--spark-authoring`. It must never distribute profile checkpoints.

### Dedicated CE campaigns and Windows Ark 0077d8bb27

* **Adapted** from OpenCE #875 and #843. Rotation difficulty is scoped to
  each co-op entry. In-play host notices recognize a network campaign.
  Forerunner adds a campaign picker, dedicated controls, MCC package
  filtering, effective difficulty readback and Spark discovery. A scheduled
  map change is distinct from an authored end-of-level transition.
* **Integrated in the optional companion** from ChupathingyCE
  `6bdc6f6648..0077d8bb27`. Windows changes cover build stamp lookup
  (#4160), title match results (#4146), files-aware matchmaking and
  playlist availability (#4162, #4175). The existing reporting preferences
  and network gates apply. No acceptance against public services. The
  official Nightly binary remains separate. #4158 and #4161 are Deck
  changes. CE gamma and unit lighting (#4152 and #4151) have their own
  CE paths. See [credits](CONTRIBUTORS.md) and [sources](THIRD_PARTY_NOTICES.md).
* **Forerunner adaptation** in Ark patch 0007 uses the upstream profile
  record and mission roster on solo campaign entry. Basic menus can
  restart the last loaded mission. In-mission checkpoint state remains
  in memory. No Reach simulation or additional network protocol.

### Comparing actual Windows levels

The Windows CE benchmark uses [Milenko's stock map selector and
Vulkan driver forwarding](CONTRIBUTORS.md#upstream-implementation-credits)
from ChupathingyCE #1627. Forerunner restricts driver forwarding to
Vulkan requests. It verifies loaded map names, rendered play, requested
backends and replay hashes, and retires each profile after collecting
the result. Recordings remain reusable with an explicit work folder.
[Sidewinder measurements](TEST_EVIDENCE.md) cover the installed Radeon
and GeForce adapters. No cross-adapter API ranking. The unrestricted
environment override and automatic failure retry are excluded.
[Milenko's ChupathingyCE #2189](https://github.com/ChupathingyCE/chupathingyce/pull/2189) at
[9405047b47](https://github.com/ChupathingyCE/chupathingyce/commit/9405047b47f795db6142a646d2238d272308b45c) already matches our two palette hash checks.
Adopting its separate render thread would require verifying OpenXR
submission and path tracing timing. That portion remains separate.

**Forerunner addition.** Packaged 69 Blood Gulch desktop Vulkan
pipeline states measured with the same input on two GPUs. This uses
the existing shader reader and per-map loading path. Retained the
existing Sidewinder list because first-frame results varied by GPU.

### Windows renderer handoff and CE shader scheduling

* **Adapted** from Milenko's ChupathingyCE #2173 at `d5966d5f76`.
  CE matches streamed GL vertex formats, skips inactive light variants
  and moves pending visible model shaders ahead of background jobs in
  request order. Forerunner keeps its existing compiler and save queues
  and moves a pending stage in constant time under the readiness lock.
  The repeated enumeration change is inapplicable to normal Windows
  rendering here. Vulkan and D3D11 skip hidden warm draws, GL has no
  bgfx enumeration, and explicit shader discovery keeps its old behavior.
* **Integrated control** for the Ark Windows renderer interfaces in
  Nightly `0b53ca8218` and Preview/ODST `6bdc6f6648`. Local launcher
  selection, independent of CE's stored renderer, maps Vulkan to bgfx
  for the child. Ark retains its own fallback order and frame pass.
  D3D12 and bgfx OpenGL are experimental choices. The requested backend
  alone cannot verify the renderer. [Developer credits](CONTRIBUTORS.md)
  identify original code and [evidence](TEST_EVIDENCE.md) records checks.

### CE picture, browser and mission completion

* **Adapted** from ChupathingyCE through `f44ab0d485b6` (35 commits,
  21 non-merge since `6bdc6f6648`). Milenko's #4151 restores native
  projectile lighting on units, #4152 adds desktop brightness and #3928
  paces the server list. Local changes preserve neutral internal copies,
  separate headset output, authored light radius and exact invite identity.
* **Adapted from a proposed change** by AndrewGDX in #3065, carried in
  #4059. Only idle vertex buffers can make room. Keep the existing 512 MiB
  ceiling and half-handle limits including the smaller Vulkan dynamic pool.
  #4061 targets a separate pool for repeated writes. Forerunner pools all
  kept Vulkan ranges and already streams volatile ranges. Dedicated fallback
  #4072 overlaps the existing server-only implementation from #4078.
* **Adapted** from chestahh's OpenCE #964 and SutlabSol's OpenCE-Faber
  `ea3c80fa52`. Campaign completion keeps installed credits. A lost empty
  departing Firefight aircraft cannot undo a successful delivery. See
  [credits](CONTRIBUTORS.md) for individual source revisions and terms.
* **Incompatible as written** through Faber `9549c26313`. Suppressing
  unseated AI object updates as in `91b63efe21` would drop rotation,
  lighting, physics rest and recovery state from CE's actor stream.
  The Faber Lite binary is excluded. **Separate upstream work** includes
  ChupathingyCE #4160 and #4146 for other titles. Neither changes the Ark
  preview pinned at `6bdc6f6648`. No service or online support inferred.
* OpenCE `c219dfcf9b92`, GoatH1 `af13906878` and SlipstreamCE
  `3421c76bab4e` retain earlier findings. FractumSeraph through
  `49747e006e` changed Android. GulchCE remains at the last readable
  `1aed93d94a`. A refresh requiring credentials was skipped.

### Halo CE offline play and lobby recovery

* **Adapted** from Milenko's ChupathingyCE #3222, #4109, #2489 and #4091.
  CE now reuses background request controls and the pregame silence rule
  already available in Ark Preview. Forerunner keeps its own System Link
  and Direct IP paths, protects active map transfers, checks Windows
  download redirects and exposes the settings to Spark. No wire change.
* **Attribution corrected** for Milenko's Windows file replacement policy
  (#3931 and #3939), BirchWoodGod's Forge, script and point physics work,
  Paul Hontz's VR sources and the original OpenH1 audio fixtures.
  [Contributors](CONTRIBUTORS.md) identifies source commits, references
  and local work. [Supplemental notices](THIRD_PARTY_NOTICES.md) preserve
  the later source snapshots and dependency terms.
* Local lobby tests cannot establish internet matchmaking, public host
  recovery or compatibility with a different title's networking.

### CE and Windows companion revision 6bdc6f6648

* Adapted in CE. OpenCE #981 preserves per-player waypoint changes on
  refresh. ChupathingyCE #4111 preserves SDR values below paper white in
  the OpenGL ACES curve. #4090 distinguishes Stubbs PC maps from Xbox.
  Unique case-insensitive direct gametype file lookup is local work.
* Included in the private Ark companion. The 095e5b9676 to 6bdc6f6648
  comparison covers 63 commits including merges. See the
  [commit and PR references](THIRD_PARTY_NOTICES.md) and
  [developer credits](CONTRIBUTORS.md#upstream-implementation-credits).
  Halo 2 browser joins, Quickmatch fallback, colors, Turf objects, host
  rules and Halo 3 armor grants belong to this component. Local patches
  0005 and 0006 reuse the campaign lobby and skip unavailable CE menu
  resources in the Ark shell. Nightly 0b53ca8218 stays separate.
* Excluded from the Windows target. Steam Deck packaging and input,
  Xbox build defaults and CI changes. Online services, entitlement
  enforcement and physical controllers require separate acceptance.
  Inclusion in the component does not establish network interoperability.

### Halo CE and optional Ark Preview

* Integrated in CE. OpenCE #900, chestahh b626e9910b. Opening a profile to
  read a checkpoint no longer creates a missing file or resets one from a
  different runtime. Creation and actual writes retain their existing path.
  OpenCE #849, Guven 662301758f and chestahh b3e7878721, plus
  ChupathingyCE 1c8f262058 by Milenko. Use bitmap density and replacement
  metadata for legacy HUD digits without shrinking tagged digits twice.
* Integrated for the CE host and matching guests. OpenCE 775d10d213 by
  biu788, c21647a797 and 47bcead151 by chestahh, plus ChupathingyCE
  e0f135435a by Milenko. Offer enemy vehicle entry without bypassing seat
  occupancy or campaign and Extraction restrictions. CE 44 and 45 remain
  the existing layouts. FR version 1 uses three available advertisement
  bytes before the Delta tag. Do not allocate a game ID or change Delta.
  The client recognizes the unambiguous OpenCE feature advertisement and
  responds with 0x802d. No promise of general OpenCE preview compatibility.
  OpenCE changes retain AGPL-3.0-or-later. ChupathingyCE retains GPL-3.0-or-later
  and the accompanying component notices. See [developer credits](CONTRIBUTORS.md#upstream-implementation-credits).
* Integrated as an optional Ark build. Nightly 0b53ca82180a stays the default.
  The installed 095e5b9676 companion is a multi-title build. Reuse the
  existing executable and notices with separate Halo 2 and Halo 3 profiles.
  Milenko changes include Halo 2 full menus 7ba0b86fc4, Rukus hulls
  617eb0c8fc, classic vehicle drag 65de944274, remote grenades c182d5435b,
  co-op d6427453b9 and ccc560f4b2, and joining ced6d60bd4. Halo 3 includes
  BirchWoodGod navigation 8b25ba3c82, bots 54513859d5, matchmaking
  5d98c4360b and Milenko's menu routing c6bece3155. Source availability in this
  component does not establish multiplayer, host migration, or campaign
  completion. Kirklandsig native compatibility and playable Reach remain
  outside the verified adapters. ODST remains offline.

### ODST local campaign and CE replication

* Halo CE. Integrated OpenCE testing changes from 5ed6e7088d to
  5509a54bcf. Guven and chestahh, #976 (7c953560f1, ad56557485)
  and #978 (eb6a865c96, 7dcaf5b51d), AGPL-3.0-or-later. Local
  e642a406fc uses native region destruction on client wrecks and
  retries inventory changes including MCC grenade kinds. Recovery of
  a missed remote throw is limited to eligible players. Bankable maps,
  scripted control, infection, interrupted visits and checkpoint changes
  are guarded. Host AI repeats only accepted wind-ups. After a live disagreement,
  324ca78b8b adds a presence flag in bit 7 of dead vehicle state and
  uses the otherwise idle 16-bit prediction field for the wreck mask.
  A zero mask preserves a scripted intact death. Unmarked peers retain
  the upstream tag fallback. Both peers need the update to preserve an
  intact scripted hull. The message remains 44 bytes. Cross-fork
  play and general OpenCE protocol compatibility remain unverified.
* Halo CE. d40cae701e adapts Milenko's ChupathingyCE 354315aae8
  under GPL-3.0-or-later to both hosting interfaces. Campaign listing
  defaults to private independently of the competitive host preference.
* ODST local campaign. Pinned ChupathingyCE 095e5b9676, GPL-3.0-or-later.
  Patch 0004 uses BirchWoodGod's d835d8d000 baked atmosphere fallback
  when the lobby requests multiple local players. Standalone nightly
  0b53ca8218 stays unchanged. The private child remains offline.
* FractumSeraph first-parent da5e986ece to fe6feffb54 pulls the
  reviewed Chupathingy base, adds browser/updater changes and repairs
  zlib for its reorganized MCC tree. No matching path error or compatible
  release service here. No import. See TEST_EVIDENCE.md for test scope.

### Halo CE player shields • 7edad9884c

Adapted chestahh's OpenCE `49de08666c`, `5bc2e338ed`, `010e37afc6` and
`01b90687d6` at testing `5ed6e7088d` under AGPL-3.0-or-later. The Win64
port uses translated sprite metadata, a bounded cache request and the
existing hands projection. The shader copy retains native color and
overshield data. The local player controls the display preference and a
competitive host permits it independently of glow and the kill feed.
Reliable 113 is now handled. Reliable 112 remains unassigned here.
No wider v46 protocol compatibility or non-CE support is implied.

#### Companion controls and CE names

* **Integrated, local CE.** Guven's OpenCE `8ea7a71ad6` (AGPL-3.0-or-later)
  toggles teammate names. Forerunner keeps F3 for the Delta guide and
  binds Alt+H through the regular Controls menu. One input edge is
  shared by local views. The host and the existing player-name filter
  can still deny the overlay. No extra action bit or network message.
* **Integrated, experimental Ark.** ChupathingyCE `0b53ca82180a`
  and ODST `095e5b9676` (GPL-3.0-or-later), `h3_frame.c` first-person pitch and
  `h3_hud.c` center anchor and visor distortion. Use the companions'
  own switches. ODST needs flat projection to align a zero-pitch
  sight. The original presentation remains the default for both.
  No replacement child, redistributed content or Reach launch.
* **Incompatible as a direct merge.** OpenCE's lobby reply 112 uses
  `HALO_PORT_JOIN_LOBBY` 0x2000 and pending status 111. This overlaps
  existing Forerunner extensions. The v46 handshake is still separate.

### Halo CE multiplayer • 498f1e08ea

* Adapted OpenCE #958 (Guven and chestahh, `3123b55104`, `1728f5048b`,
  `8428d8369f`, `49992f87ce`, `0d2a97cb8f`) and #974 (`bc3c6b7ed6`),
  AGPL-3.0-or-later. Kept native name colors, Bomb's silent deaths,
  vehicle push, split-screen routing, existing damage packets and
  checkpoint gates. Biped attribution uses bit 4 on dead units and
  bit 3 on damage events. Policy 114 uses the existing host stream.
  OpenCE lobby reply 112 and shield look 113 remain unhandled.
* Adapted team grouping from chestahh's OpenCE `95ee4b8fcc`. The PC
  lobby preserves network slots for profiles, selection and audio.
  The v46 pregame protocol is incompatible with Forerunner's existing
  Forge, regional and VR messages in the overlapping ID range.
* BirchWoodGod's ChupathingyCE `8b25ba3c82` corrects the scenario tag
  lookup in `navf_wanted`. Present in the private ODST component.
  **Missing** in the pinned official Halo 3 child. Forcing the navigation
  switch off for the entire process would also change later multiplayer
  maps. Keep the official H3 binary and isolated ODST profile.

### Windows fb089726a7 • dedicated ballots and map previews

* OpenCE `5ed6e7088d` line, chestahh, AGPL-3.0-or-later. Adapted the lobby
  clock fix from `95ee4b8fcc` and the host's reliable pregame ballot dispatch
  before gameplay gating. Kept sender checks, checkpoint isolation and the
  existing v45 ballot layout. Used `7036e118e1` and `2a664e77ce` for comparison
  on CE/MCC identity. The 1,268-byte extended vote requires negotiated
  join-lobby support and is **incompatible** with this eight-choice v45
  packet. No claim of v46 interoperability.
* OpenCE `db8066fc85` and `aafb3f2a70`. Adapted local browser and post-match
  art selection to Forerunner's existing map catalog and cache worker.
  Private ballot lookup stays local. Stock texture padding remains intact.
* Paul Hontz, GoatH1 `7f91467dc0` provided a resource lifetime comparison. Forerunner
  now unbinds retired desktop texture and palette headers at final release.
  GoatH1 `6319fcfad4..af13906878` flushes the separate Vulkan surface
  synthesis baker. Forerunner has no corresponding baker or queue to
  flush. This part is **incompatible** with the current BGFX path.
* **Verified integrated** on a private Windows dedicated host and Vulkan
  guest. See TEST_EVIDENCE.md for the vote, thumbnail and next-map readback.

### CE recovery, OpenGL particles and ODST

* Integrated OpenCE 2d3751469d via ChupathingyCE a2d6eeb3c5 in 065439eaf5.
  Clear watched units and dead-since ticks across all local camera
  slots on session and checkpoint changes. No network format change.
* 0ccaba7890 adapts chestahh's OpenCE c699627089. Desktop GL can reject
  black additive particle texels before sampling projected depth.
  The blend, render masks, query, texture and combiner gates protect
  other draws. New cache slot 126. BGFX preparation clears this GL flag.
* c35d90640d integrates the nine playable ODST campaign entries from
  ChupathingyCE 0b53ca82180a behind the experimental Win64 adapter.
  ChupathingyCE is GPL-3.0-or-later, including chestahh's co-op change
  under the grant recorded in a2d6eeb3c5. OpenCE's particle change is
  AGPL-3.0-or-later.
* 0f93d7f8e5 extends ChupathingyCE 095e5b9676 (GPL-3.0-or-later)
  with Firefight placement on a distinct MCC insertion BSP and inactive
  encounter lending for overflow squads. aeef0b5aea adds collision on rigid
  upright half-turn scenery and applies the ODST offline check before
  generic Halo 3 network admission. These fixes ship only in the private
  ODST companion. Other titles keep the official Ark 0b53ca82180a
  binary. ce86e2760f validates the Alpha Site map metadata and exposes
  the package and metadata requirements in Spark discovery. No online ODST, Reach simulation or native Gen3 engine claim.

### CE co-op, weapon meters and offline ODST

* CE 6df67117f6 adapts Milenko's ChupathingyCE b19dac9529 and
  95f196e95c (GPL-3.0-or-later). Checkpoint epochs restore guest
  director ownership before clearing presentation state. BGFX splits
  mixed constant alpha and color additive meters into ordered passes
  with the depth write on the final pass. Both states participate in
  shader preparation. Native GL, ordinary draws and occlusion stay
  single pass. No protocol, save or player setting change.
* ChupathingyCE bcc8da317c's campaign hosting is already available
  from Multiplayer > Create Game > LAN or Internet > Select Map >
  Singleplayer or Custom Singleplayer. Existing split-screen and
  Spark host entries retain their own behavior.
* Win64 313b4b9447 applies Milenko's c1711e9f22 arena constraint to
  direct ODST starts via pinned Ark 0b53ca82180a's existing insertion
  flag. The pinned internal menu still uses its original bindings.
  The binary does not include later upstream online or four-player
  changes. No ODST network, native campaign parity or Reach play claim.

### MCC package inheritance and lobby checks on Windows

3f9c0fdc12 extends ChupathingyCE's FromMCC fallback in
`port/common/mcc/game/mcc_resources.c` at 095e5b9676. The existing
GulchCE content v1 framing remains unchanged for primary-only packages.
Only used supplemental files add content frames, 3/4 for campaign and
5/6 for multiplayer bitmaps and sounds. Sync and incremental readers
use the same sequence. Both shared directory spellings are tracked.
No change to packet size, ownership or shared-file distribution.
Single-PC System Link verified partial sound and bitmap companions
in separate packages. Independent machines remain unverified.
Use matching runtime builds for packages that inherit shared resources.

### Halo CE MCC13 PC bank compatibility

Forerunner 32a6214e21 adapts the physical record order used by
`ce_relocate_sound` and the CE retail sound conversion in
`ce_resources.c` (Milenko 338f629133, CC0). ChupathingyCE 095e5b9676
retains group-offset checks in its MCC reader. This integration checks
the paired bank definition before reading grouped samples, including
when an obsolete offset would have read a different valid slice.
No new decoder, redistribution of game data or wire format change.
Verified in rendered local multiplayer on stock MCC Blood Gulch.
No claim for arbitrary inherited Workshop bank combinations.

### MCC shared files and Workshop setup on PC

ChupathingyCE 65d745f757 (Milenko) distinguishes discovering CE files
from opening Workshop or linking Steam. 4f6b46281d and bfd30fef3c adapt that behavior
to the CE resolver. A manifest for a different MCC title can no longer
satisfy a failed CE bank lookup. The four possible campaign and multiplayer
banks are tracked individually. A successful fallback suppresses the setup prompt. The existing refresh resolves pending paths
with local overrides first and rescans the catalog on recovery. The Windows
built-in downloader offers Open Steam for missing base files. Existing
Workshop downloads and the explicit SteamCMD path are separate. This
does not implement 228499d37c's standalone title acquisition.

### Native HUD markers on PC

096868da93 adapts bnunu's OpenCE e60755ee2c from testing 5ed6e7088d
under AGPL-3.0-or-later. Native flag and object markers now use the
64 slots per viewer. The upstream allocation change would move other
checkpoint data. Forerunner mirrors the original four slots per viewer
into the same 192 bytes and stores overflow with a versioned signature,
length and CRC in unused PC GPU save space. The original co-op event
format and eight-per-tick replay remain. MCC breadcrumbs are independent.

### CE player stats, lobby recovery and vehicle impulses on Windows

Local dee5f9afac and d440039f66 adapt OpenCE under AGPL-3.0-or-later.
Forerunner retains its rules, CE resolver, regional damage dispatch,
voice and profile presentation. No new runtime dependencies.

| OpenCE author and source | PC state | Evidence boundary |
| --- | --- | --- |
| chestahh 5f4db5f224 and e2e433a244, Guven a0573ff3fe | Integrated optional full-screen stats, hostile campaign AI credit and co-op reverts. Added post-checkpoint join and stale-handle protection. | Firefight owns its own credit. No campaign score added. Split screen retains stock six-row layout. |
| chestahh e51bdc5639, 0e8715be2b and e0095f55a7 | Integrated guest lobby queue restart, local setup rollback and removed CE map fallback. Existing rules editor guard retained. | Compiled recovery and native picker functions with stand-ins. No public matchmaking claim. |
| Guven b8b4da12f4, chestahh 454dec61d6 | Integrated driver impulse prediction after a marked host event, one matched echo per push and host speed checks. | Harness coverage includes driver change, unrelated effect, expired push and legacy host. Mixed-build driving awaits game verification. |
| chestahh 78e37ab7fa, 04867ef46f and c737af7fe7 | Integrated Windows desktop OpenGL streaming rotation on the AMD vendor path. First allocation failure stops initialization. Extra-pair failure retains a single pair. | Nine controlled cases cover resource and draw behavior. NVIDIA gameplay exercised the one-pair path. AMD frame-time benefit remains unmeasured. GLES fence behavior unchanged. |

### CE import, co-op recovery and experimental campaign selection

Forerunner 4ebf38bae2 and 8c39b10e7f. ChupathingyCE, OpenCE and GoatH1 adaptations retain
the upstream licenses and notices. No new packaged dependencies.

| Source anchor | PC integration | Boundary |
| --- | --- | --- |
| ChupathingyCE Milenko d2c55e9ea6 | Legacy PC, Mac and Custom Edition rules enter the existing CE menu and server TOML parser. Keep title collisions and edits safe. | Read-only input, no save migration. Format credits in server_config.c and test_blam_gametypes.py. |
| Milenko ae2a4299ab | An existing pregame player retry no longer occupies another pending slot. | Same network protocol. |
| Milenko a98343bebf, 336231b7dd | Friendly labels, voice and kill text use visible profile colors, preserving hostile label ink and restoring following text. | Per-view rendering, no protocol fields. |
| Milenko 84c347bcc3 | BGFX texture and vertex page scans reuse an exact entry on the same frame and nonzero write serial. Recheck selected constants, overrides and page writes. | Controlled CPU work counts. No cold compilation or full-frame speedup inferred. |
| Milenko c72c47d0ae | Keep msvc_comdat.c native when LTO is requested. | Verified generated flags, no LTO release claim. |
| Ark 0b53ca82180a | Use the pinned Halo 2 campaign list, shadow and material switches from the launcher. | Experimental child runtime only. No unlock writes, native H2 protocol or Reach support implied. |
| OpenCE Guven e730d82926, 0eabfa2a4f and chestahh 277f8736a5 | Dropping the current weapon releases the trigger. Both glow searches and the spline use the same clamped time, including the trail end. | Replaces the local one-search fallback. |
| OpenCE Marco Cilloni ab16e743d8, chestahh b3a9d9864a and 3a3c7f37f0 | MCC flag 15 protects player units from campaign area hits and corresponding co-op reports. Bounded stop retries recover lost looping sound stops and cancel on restart. | No change to normal multiplayer damage. Existing checkpoint and regional handling retained. |
| GoatH1 erin.cena f74c0587ed | Retired unit references leave the camera on its observer fallback and draw no camouflage. | No full film parity claim. |

Compared ChupathingyCE through 095e5b9676, OpenCE through 782de2ec65
and GoatH1 through 6319fcfad4. Chupa's header and shared UI moves
do not add playable features here. GoatH1 7f91467dc0 drains its own
XGPU queue. Forerunner's BGFX submission path has no equivalent open
stream to drain. VisBuf and Vulkan material changes 17b381a89d and
a459a4e8bc require renderer-specific work. Fractum da5e986ece and
OpenCE testing 5ed6e7088d are comparison refs, not integration claims.

### BGFX cache pressure

Milenko's 1319d9d24c introduced a shared age-based cleanup.
97174bbb5e and 2ed7493a4d store raw driver blobs beside translated
shaders. ac4efa420f skips writing an identical pipeline. It cannot
protect an evicted file. None of the 27 cache-bearing local upstream
refs inspected prioritized translated shaders during eviction.

Forerunner dff08c1ef2 keeps the 64 MiB startup budget. It trims older
finished driver pipelines before translated shaders and map lists.
A compiled fixture verified owned names, order, the exact limit,
non-files and locked-file accounting. Runtime results are recorded in
TEST_EVIDENCE.md.

### Desktop menu, network and lobby follow-up through 156fb65145

| Feature | Classification | Evidence or boundary |
| --- | --- | --- |
| GoatH1 menu frame cap | Verified integrated on Win64 Vulkan | Adapted erin.cena 938e3e1731 (AGPL-3.0) to the existing SDL timer and both desktop menu definitions. Native setting saved. The 30 FPS lobby returned to 100 FPS play. VRR and OpenXR checked with stubs only. |
| GoatH1 network explanations | Verified integrated in desktop probe | Same upstream revision. Host closure, host loss and join refusal retain their specific reason. Existing reconnect and explicit messages take precedence. No public outage induced. |
| CE name colors in pregame | Verified integrated on private LAN | Reuses the CE scoreboard decoder, keeping network names intact. Checked player and machine rows under 156fb65145. |
| CE playtest rule readiness | Verified integrated on private LAN | Selection before first answer and local-client readiness in 99616b7db9. The first guest lobby sample showed the saved Oddball mode. |

### PC integration through ChupathingyCE 8225bd3b3b

Compared the 50 non-merge changes since 428ccf9539 and the earlier
dependencies below. The published Ark nightly stayed at 0b53ca82180a.
This is a source and focused-test comparison. See TEST_EVIDENCE.md for
the exact compiled and played revision.

| Feature | Classification | Evidence or boundary |
| --- | --- | --- |
| CE map selection and startup errors | Verified integrated in native probes | Milenko d97e6d2ab5, 451ace2e4f, c15d2cde5d, 9e45bef601, 037287fd8a and c33002046c. Both stock selectors also respect host rejection. |
| Offline server and virtual peers | Verified integrated in focused tests | Milenko 4c7b70b95a and bfe1ccc8a4, BirchWoodGod 56ec4b97d2. Keeps local WebRTC routing. No remote interoperability claim. |
| PC bitmap text atlas | Verified integrated in draw probe | AndrewGDX 1151d3f633. No GPU speed claim. |
| CE scoreboard and carnage colors | Verified integrated in text probe | ed0c27bace, a98343bebf and a78d39aaa9. Chimera palette credited in network_chat.c. Nameplates and kill feed are separate. |
| Workshop interrupted downloads | Verified integrated on loopback | Milenko 62fd456d81, d30ba15f6a, cfc8788bca, c33002046c and BirchWoodGod 85e90e311b. Win64 tests use synthetic local files. Forerunner stages updates beside playable installs and verifies recovery after either rename (b1f79e5f54, e5ffbd30b3). Real Steam acceptance remains open. |
| bgfx vertex cache | Equivalent | ceff1f87da filters unused register inputs. Existing bg_program_inputs and bg_vertex_cache_get in d3d8_bgfx.inl do that on CE. |
| New Ark server identity, scoring, lobby and camera | Missing from pinned component | 74b1de270d, 1e350ec0a9, dbfdaf7464 and c63494b9e4 postdate the pin. a0eb3dae03 concerns a Halo 2 pass. |
| Standalone MCC acquisition and setup status | Partial | CE file detection and recovery adapted separately in bfd30fef3c. The title download path from 228499d37c is absent. |
| Chupathingy release installer | Incompatible with this release layout | 97e87e2f8f and 903b210037 target upstream release feeds. Keep the Forerunner updater, private releases and both executable names. |

Adapted GPL-3.0-or-later code under the repository license. The Steam
components and fixtures retain their MIT notices for Milenko x Horrible
Dev. No competing runtime, release feed or asset pack was imported.

### CE host game type files

Adapted Milenko's ChupathingyCE 965a7792c4 and built-in copy behavior
from 682e1c2490 under GPL-3.0-or-later. Forerunner uses its existing
variant and PC options, preserving local editors and wire layouts.
The host resolves file selectors before changing maps. Create Game
publishes validated rules before queueing a playlist save and reports
filename collisions and partial saves. No upstream lobby replacement.

### Windows CE gametype and multiplayer cache replacement

Adapted Milenko's ChupathingyCE changes be007c845f and 7866393dfb
(GPL-3.0-or-later) for gametype files, retained map repository documents
and the Delta legacy table. Applied the same rule to the approved map
index and browser replacement writes. Reused Forerunner's Windows
settings writer with exclusive staging, process and thread identifiers,
flush and one replace operation. Narrow cache paths retain the CRT code
page. Browser and config paths use UTF-8. No change to wire formats,
signed-list verification or the separate locked gear and profile paths.

### ODST Firefight integration

Adapted ChupathingyCE 0b53ca82180a h3_menu_basic.c arena table under
GPL-3.0-or-later and bound the existing h3_survival.c starting lives input
to Select Game. Ark still owns insertion, respawn and game over. Upstream
uses stand-in rules pending variant support. Offline experimental only.

The old Nightly 0b53ca82180a had a zero-enemy start at Alpha Site.
The installed offline companion at 6bdc6f6648 includes Milenko's
c1711e9f22 and dd9bc551b1 for arena starts, plus Forerunner's patch
0001 for insertion selection and encounter lending. The Alpha Site
check under ce86e2760f placed 13 living enemies at insertion 5. Keep the
older Nightly evidence separate. The remaining seven offline starts passed
on OpenGL with 6bdc6f6648. The [ten-arena evidence](TEST_EVIDENCE.md)
combines builds. See [per-patch credits](CONTRIBUTORS.md#upstream-implementation-credits).

Upstream wave scripts can report a requested squad even if no actor
was placed. Verify the living count in the [Spark contract](SPARK_INTEGRATION_CONTRACT.md#odst-offline-firefight-on-win64).
Phantom drop points on sc110 and sc130 do not imply a live carrier.
Chasm Ten uses substitute squads. The offline variant reader, full
reinforcement behavior and network play remain incomplete.

### Win64 Online Games pins

FractumSeraph 52b5e565fa provided the behavior reference for favorite
servers. The Win64 implementation uses the CE browser's host key and
existing atomic save helper independently. No AGPL source or assets
were imported. Host key rotation breaks pin continuity. Private 3cd8a16dda rendered the filtered list after token rotation.
Interactive pin controls remain unverified.

### CE Direct Link on Win64

Integrated Milenko's ChupathingyCE Direct IP parser (0b622670a6), search
reply limits (567d817637) and password admission rules through 0b53ca82180a
under GPL-3.0-or-later. Forerunner retains its current list and download
flow. Adapted the threaded IPv4 resolver from Milenko's
direct_join_platform.c (9952ae0199, same license). Names need an explicit
port to protect invite codes. No saved address list or blind join.
Public discovery defaults off with a shared four-reply
burst and four replies per second when enabled. Public password-protected
games still require an invite. Real remote joining remains unverified.

### Ark Direct IP handoff on Win64

Integrated Milenko's ChupathingyCE direct_address.h parser (0b622670a6,
as of 0b53ca82180a, GPL-3.0-or-later). The launcher adapts upstream
launcher_switch_title to a private SDL child environment. Ark's
direct_join_platform.c and direct_join.c own address resolution and
System Link negotiation. Experimental for Halo 2 and Halo 3 only.
A successful launcher handoff does not prove a connected match.

### MCC folder selection for Halo 3 campaign and ODST

Adapted ChupathingyCE 0b53ca82180a content_map_header.h footer checks,
halo2_files.h level list and halo2_files.c local search order under
GPL-3.0-or-later. This checks installed content for the optional external
runtime. Halo 3 and ODST levels are distinguished by the same title
markers as the companion. The files stay in their original folders.

### Reach content recognition

ChupathingyCE `0b53ca82180a` Steam bridge identifies `haloreach/maps/shared.map`. Forerunner uses the same MCC marker for read-only detection. Both Reach folder spellings are excluded from CE packs and no playable adapter is registered.

### Desktop display and audio preferences

Compared ChupathingyCE 0b53ca82180a sdl_platform.c, d3d8_gl.c,
d3d8_bgfx.inl and dsound_sdl.c against Forerunner's native configuration.
Use Forerunner Settings in Ark includes VRR, anisotropic filtering,
speaker layout and the three matching resampling modes. Texture decoding
selection is Android-only upstream and excluded. The Windows launcher
and in-game mixer now share audio.resampler. Legacy files use the
existing renamed-setting migration with the current key taking priority.

### Controller gyro and compatible preferences on Win64

ChupathingyCE febd84216b, 6a07886d47, e43b8fe912, a9d0f2b44e and
466b5e171c (GPL v3) supply the desktop SDL path, input, menu rows,
sensor filter and sample tests. The filter credits Lord BirchWood's
Vita work. Adapted to Forerunner's existing menu generator, virtual
gamepads and OpenXR input priority. No additional platform port.
Optional session preferences are restricted to matching keys and
environment variables in the pinned 0b53ca82180a component.

### Traced terrain and armor on Win64

Compared 470 commits from OpenH1/GoatH1 6a9a51f56e through
[aa14a7364d](https://github.com/OpenH1/goath1/commit/aa14a7364d).
[5d09ce7d12](https://github.com/OpenH1/goath1/commit/5d09ce7d12) informed
the treatment of authored reflection coverage and seam roughness.
Independent implementation. No AGPL shader code or texture assets imported.
Forerunner uses OpenRemix for static surfaces and a separate raster model
pass for worn paint. It does not implement GoatH1's VisBuf, dynamic path
tracing or its secondary PBR evaluation. Classic bypasses both changes.

### Game selection on Win64

* ChupathingyCE main advanced 2,952 commits from 9f7c5b10d2 to
  428ccf9539. The separate [Windows nightly](https://github.com/ChupathingyCE/chupathingyce/tree/0b53ca82180a)
  is pinned to 0b53ca82180a, independent of main. Adopted upstream
  steam_workshop_mcc_folder and ODST level names from steam_workshop.c
  and halo2_files.c under GPL-3.0-or-later. See c94bb62fd7 and
  65587d4804 for the MCC finder, 23a402337e for ODST. As clarified
  by 81c28a6e44 the playable integration is the halo2/ source family,
  separate from the retired --ark duplicate. The optional package retains
  LICENSE.txt and THIRD-PARTY-NOTICES.txt. No title data is distributed.
* Halo 3 MCC mission launch uses the existing HALO_H3_START_MISSION
  branch in ChupathingyCE 0b53ca82180a port/linux/game/halo2_mode.c.
  This bypasses the MCC multiplayer-only basic lobby for a selected
  level. It does not add campaign scripts or replace the game engine.
* The Win64 launcher selects the upstream Halo 2 and Halo 3 file sets
  independently of MCC discovery. Disc setup delegates to the component.
  The CE reader adopts the directory visit budget from ChupathingyCE
  ad17d35e59 (GPL-3.0-or-later), bounding repeated directory tree walks.
* The optional installer accepts the Windows x64 release ZIP with SHA-256
  06c5831acd35b0414ee37a49d9c4933c8d93e558026b559a68b16881741e02dc.
  Run tools/forerunner_playtest.py --install-ark with the local archive
  on Windows. The nightly URL rotates. A different archive is refused.
  Installed verification compares both binaries with the runtime catalog
  and checks for the two notice files.
  Only the first installation is supported. It copies local Xbox Blood
  Gulch into Ark/assets_halo/maps for the upstream kit. No shared profile
  or CE game-mode overrides. Halo 2 MCC Lockout reached tick 480 with
  rendered frames in a standalone private component trial. Halo 3 MCC
  hosted Slayer and ODST offline Firefight rendered on 59d0ac706d.
  The MCC basic front end supports fewer modes than Xbox 360's full UI.
  Shadowrun and Xbox 360 assets remain unverified.
* The [native Windows x86 test build](https://github.com/kirklandsig/halo2-decompiled/releases/tag/port-test-windows-2026-12-26)
  is independently launchable as halo2-port.exe. At 82150ab03e4a,
  port/window/demo.py and port/window/window.c describe separate data
  and display handling. Disc image or original Xbox files are required.
  Its System Link and per-user saves are independent. No source or binary
  imported, no Forerunner handoff or Ark interoperability established.


* [ChupathingyCE, h2-server 90e0682cba](https://github.com/ChupathingyCE/chupathingyce/tree/90e0682cbacf34130d266e1aad16276fe0b7ab7a/port/linux/game/halo2)
  supplies BirchWoodGod's Project Ark and Chupathingy contributor cache,
  map-source and Xbox tag readers under GPL-3.0-or-later. Local adaptations
  use read-only native Windows paths and keep the reader separate from CE.
  The CE simulation bridge and unimplemented decomp entry points are excluded.
* ChupathingyCE main 9f7c5b10d2, including the Stubbs contributors' region
  handling, scripts, character actions, materials and tag validation, supplies
  the experimental Stubbs pack updates. No game assets are included.

### PC material and HUD integration

- GulchCE chestahh d3bfb70f70 (AGPL-3.0-or-later), paired CE ammunition
  digit advance. Adapted the load-time test to the guarded Forerunner CE
  reader. Only paired integer fields in the same view can qualify. Retain
  stock bitmap sizes, decimal layout, anchors and other cache formats.
- Project Rustbelt 5e9066e2a302395053cf6e95446f15cda8c9bb7e, material.rs
  and halo_environment.wesl, behavior reference only. No project license
  found in the tree or Cargo manifest. No upstream code or assets copied.
  Forerunner uses its own Halo environment combiner classification and
  OpenRemix MaterialPbrRemapEXT. For eligible reflective opaque BSP materials
  base alpha varies finish between matte and the native traced response.
  Coverage, detail blending, bump masks and authored lightmaps remain separate.
  Layered materials reuse sampled detail alpha when the provider advertises
  layer gloss. Older providers retain the original layered finish.


### PC portal visibility and Online Games

Integrated Milenko’s ChupathingyCE [portal edge correction](https://github.com/ChupathingyCE/chupathingyce/commit/e20e75a8fc)
and [mouse wheel paging](https://github.com/ChupathingyCE/chupathingyce/commit/3a164e3ee1)
under GPL-3.0-or-later. A synthetic reversed edge now retains the four
visible corners. Removing the check reproduces the failure. The on-map
intermittent report still requires confirmation. FractumSeraph 718808fbdc
already matches the restricted CE/MCC weapon-set decision here.
ChupathingyCE 921ae22db4 requires its Lua and HaloScript OpenSauce
unit readers, absent here. No SPV3 compatibility claim.

### PC settings and upstream delta at 6089b3bedd

- ChupathingyCE c6cd19ea09 through 9b37d1e325 adds host shot accounting,
  rider hit validation and combat logging. Forerunner checks repeated area
  damage by object already. Its regional damage path lacks the upstream shot
  history and impact accounting prerequisites for 87aad2e109. Direct-hit
  parity remains open. No packet or gameplay change in this build.
- OpenCE 1d9600b963 and GoatH1 6a9a51f56e remained at reviewed revisions.
  Compared OpenCE efe2ee683b against the existing local drawn-legs particle
  gate and 406738bcea against device-time GL compiler setup. GoatH1's tall
  settings hit-test and Vulkan LT2 preparation changes target different
  menu/render implementations. No upstream source copied in this pass.

### PC wave, editor and co-op pass

Adapted [Guven's ChupathingyCE dead marker fix](https://github.com/ChupathingyCE/chupathingyce/commit/657f04cfa3)
(GPL-3.0-or-later) to the bounded refresh cursor. Only the host recycles
dead object entries at capacity. Keep flag markers and checkpoint recovery.
Compared c6cd19ea09 against 27ba562244. The client looping sound tracker
and MCC weapon slot handling already exist here. Milenko's 382f132c3f
shadow exclusion needs a different scene builder. Headhunter is a separate
mode. OpenCE 1d9600b963 PR 894 builds a separate local Forge editor.
Keep native host placement, HMV and the shared object browser. GulchCE
1aed93d94a PR 101 introduces mutators with separate authoring and
crossplay rules. GoatH1 6a9a51f56e has PT toggle and secondary-display HDR
work requiring backend-specific comparison. SlipstreamCE 3421c76bab is
unchanged. No protocol or graphics parity claim.


Reviewed 2026-11-14. These are pinned source snapshots, not a claim that every
advertised feature has passed Forerunner acceptance. Source presence, compilation,
automated checks, and gameplay evidence are separate gates. See
[TEST_EVIDENCE.md](TEST_EVIDENCE.md) for run results.

### PC compatibility follow-up against 46e555eeab

- Integrated Milenko's GPL-3.0 ChupathingyCE [profile page visibility](https://github.com/ChupathingyCE/chupathingyce/commit/795d3f70bca463edb02c8799a6a2c5f5ee5c987a) through the existing Delta privacy queue and both PC menus. Site values are friends or everyone. Join permission and clan presence remain independent.
- Adapted only the triangle strip portion of Milenko's GPL-3.0 [legacy model repair](https://github.com/ChupathingyCE/chupathingyce/commit/c2e4ae1fa04c18ae86bc40e51636717d87de4c9d). The CE converter bounds indices in its private copy. Existing node and shader validation remains in force. This supersedes the earlier deferral for strips alone.
- The pinned GoatH1/OpenH1, OpenCE, Faber and SlipstreamCE comparisons below still apply. Chimera's retail hooks are separate from the native CE converter. Keep protocol changes gated on paired compatibility evidence.
- Faber [83ac81fc00](https://github.com/SutlabSol/OpenCE-Faber/commit/83ac81fc00) adjusts the vertical position of pickup icons only after its own half-size fallback for large interface bitmaps. Forerunner uses authored group scale, Xbox button exceptions and separate MCC handling in source/interface/hud_messaging.c. Applying that shift unconditionally would move correctly authored icons. SPV3 visual verification stays open.

### Win64 menu, join and controller pass

- Adapted Milenko's GPL-3.0 ChupathingyCE [initial browser queries](https://github.com/ChupathingyCE/chupathingyce/commit/7bd654aa8951224d8ea22b595e086873854b1d68) and [connection guidance](https://github.com/ChupathingyCE/chupathingyce/commit/686b2af57053c4f820cf63b72b7017e66977cba2) at main 27ba562244. Forerunner retains rotating stale refreshes, its CE bank checks, explicit invite priority and existing protocol. The c2e4ae1fa0 legacy model changes depend on repair and validation behavior that differs here. No model validation was relaxed.
- The [GulchCE reticle proposal](https://github.com/chestahh/GulchCE/pull/96) informed a native HUD-only preference. Video Settings → Menus & Display → Scale Reticle With FOV defaults on. Off leaves the projection ratio intact for weapons and fog. [HaloCEVR HUD control](https://github.com/LivingFray/HaloCEVR/pull/151) informed an independently implemented OpenXR button choice under VR → Buttons → Toggle HUD. Existing bindings remain the defaults. This does not implement a visor gesture.
- [GoatH1 / OpenH1 1916](https://github.com/OpenH1/goath1/pull/1916) uses a different Vulkan stream and shader path. Porting only the water shader would leave its host bindings missing. LT2 parity stays open. OpenCE 1d9600b963 and PR 926 were compared with the scoped profile cleanup in this tree. No global close of unrelated edits. SlipstreamCE 3421c76bab subtitle work and OpenCE-Faber 18d7a70c7b protocol 45 remain separate. FractumSeraph f8a0f31bce, the Redartknight and Ezio000 shared fork base, BirchWoodGod 69d7c1f37, Watanoge 79f509445 and AndrewGDX 0fc984852 were screened for PC differences. No additional platform port or wire change.

### PC controller and Vulkan entry follow-up

- Adapted [OpenCE 66af4bbe8 by chestahh](https://github.com/OpenCommunityEdition/OpenCE/commit/66af4bbe823f3f2925561fabc6fe5614d1d438c8) (AGPL-3.0). Cache input preferences by configuration revision. Add Player uses the owning screen quadrant's controller or a connected fallback. Last-device and hot-plug state stay live.
- Independently implemented the [ChupathingyCE f810c00d8](https://github.com/ChupathingyCE/chupathingyce/commit/f810c00d8f34ce28e964c7c33da46b808b5d9ec4) scripted melee guard (Milenko), also covering an empty first player slot. [SlipstreamCE 643b8ed9](https://github.com/thelinkin3000/SlipstreamCE/commit/643b8ed9a6ba30f88280d021268e226ed3d83887) suppresses digital stick overrides. Forerunner independently suppresses only directions assigned to actions, preserving unbound controls across all four layouts.
- Reviewed [bgfx Vulkan allocation](https://github.com/bkaradzic/bgfx/blob/480b30456b65/src/renderer_vk.cpp) against the existing BSD-2-Clause dependency. Local patch 0019 packs small PC sampled textures created together and retires the full allocation through the existing command queue and memory cache. Dedicated preferences, attachments and mapped resources keep their original allocation paths.
- GulchCE d3bfb70f70 ammo spacing would scale high-resolution digits twice here. OpenCE c443e1d2c depends on its Modern shadow caster pass. Neither was imported.

### PC traced geometry and Vulkan preparation c64d150b8f

Forerunner reuses its native BSP validator and the inherited Chupathingy
shader key writer. Capture f50d6dce-1797602869 supplied Battle Creek's
67 pipeline recipes and 42 additional shader keys. Regenerating stock.keys
renumbered the shared pixel table. All other parsed map sets are identical.
No driver blobs, external source or tag artwork added. The traced provider
keeps one temporary plan through synchronous mesh submission. It preserves
native chart coordinates on opaque sections with no albedo group. A failed
albedo upload or a missing cutout mask does not satisfy this new path.
No change to Classic material interpretation, protocol or Spark schema.
This does not establish GoatH1 dynamic geometry, foam or material parity.

### PC grip steering b501bfd647

GoatH1 6a9a51f56e vr_vehicle.c distinguishes handlebars from wheels using
cabin markers. Forerunner independently uses two OpenXR grip poses and
the native vehicle type and driver flag. No foreign source or assets
imported. This covers relative steering without cockpit hand placement.
[Setup and limits](TEST_EVIDENCE.md#pc-grip-steering-b501bfd647).

### PC pipeline cache and OpenXR controller handoff

Pinned source comparison, no new branch poll or third-party source import.

- ChupathingyCE b6175e247b writes pipeline blobs synchronously. Retain
  ac4efa420f's unchanged-data skip. Forerunner compares the driver's exact
  bytes and schedules changed Vulkan blobs on the existing compiler workers.
  OpenCE f723d52350's Modern GL shadow program and loader timing changes
  (d16b99f1c7) do not implement Vulkan pipeline caching.
- GoatH1 6a9a51f56e supports left-handed input. Forerunner 16fd1ed14f
  also pairs a locally owned hip sidearm on either free hand. Under
  Settings → Virtual Reality choose controller aim and the dominant hand.
  Squeeze the free grip and press Switch Weapon to draw or stow. Keep that
  grip free of push-to-talk. The second gun requires an eligible model
  and immediate primary fire. Network pairing remains unsupported.
- HaloCEVR 18603218f remains a behavior reference only. With Menu Pointer
  enabled the tracked free controller can take over a flat or curved panel
  if the aiming controller loses tracking. Release then press to select.
  Binocular comfort, aiming and haptics require headset checks.
- GoatH1 xgpu_spirv.c uses mapped roughness and metalness. Forerunner's
  pathtrace_provider.c uses material constants derived from reflection and
  physical surface type. Detail and bump support do not establish LT2
  parity for varying surface response, posed models or water and foam.

### OpenXR aim-ray scope correction a1ed8659fa

HAND 3DOF previously suppressed the native magnified inset even with
Zoom Window enabled. Eye cameras use the headset projection, so
ordinary scope artwork alone does not establish magnification.
Enable Settings → Virtual Reality → Buttons → Zoom Window. In
HAND 3DOF the image follows the native aim ray with HUD Depth disparity.
Weapon placement remains available in Controller. The original zoom
camera renders once for both eyes when the window fits. Scale and
aspect are shared across the pair. With Zoom Window off the extra
scene pass remains disabled. Physical alignment remains unverified.

Fetched ChupathingyCE main b6175e247b, OpenCE main f723d52350 and
testing 3147d9336e. GoatH1 6a9a51f56e and LivingFray 18603218f unchanged.
GoatH1 7f02026b59 changes the standalone LT2 bake cache and 36914adc6b
aligns its input trace in report.c. Neither path exists in this bgfx
build. No fork code imported.

### OpenXR controller direction aiming d9ddbd9483

Rechecked ChupathingyCE b6175e247b, OpenCE f723d52350 and testing
3147d9336e, GoatH1 6a9a51f56e and LivingFray 18603218f. No new
upstream revisions imported. The [HaloCEVR setting](https://github.com/LivingFray/HaloCEVR/blob/18603218f96e9c31f887c069c1a112fe1edb943a/HaloCEVR/Game.cpp)
Use3DOFAiming concerns controller direction. The earlier PAD 3DOF
description conflated this with head translation.

Settings → Virtual Reality → Aim → HAND 3DOF keeps positional
head and weapon tracking and uses the controller direction from
Halo's native eye. It keeps support grip, smoothing and the
existing throw path. It bypasses the hand convergence query.
See the subsequent Zoom Window correction above.
CONTROLLER remains the default for hand-ray convergence.
No OpenVR code or external bindings imported.

### OpenXR gamepad view and binocular cinema fit b4d270d17f

Fetched ChupathingyCE main b6175e247b and OpenCE main f723d52350
and testing 3147d9336e. GoatH1 HEAD 6a9a51f56e and LivingFray
18603218f also unchanged. No new upstream patch imported.

Settings → Virtual Reality → Aim → PAD 3DOF removes translation
from the game view while retaining rotation, stereo separation and
relative hand positions. This gamepad view still requires valid OpenXR stereo poses.
The compositor continues receiving the original runtime poses.
Controller remains the default. Use Gamepad for full head tracking
with stick aim. Flat cinematic panels now use the existing binocular
menu width limit so narrow projections can fit subtitle edges.

### OpenXR visor readouts and optional desktop copy 1069caa074

Fetched ChupathingyCE main b6175e247b and OpenCE main f723d52350,
testing 3147d9336e. GoatH1 HEAD 6a9a51f56e and LivingFray 18603218f
are unchanged. No new fork code imported.

Settings → Virtual Reality → Buttons → Desktop Mirror → Menus Only
(vr.mirror_eye = "off") skips the desktop copy of complete stereo
gameplay frames. The window may retain its previous picture. Select
Left Eye or Right Eye for desktop capture. Flat menus and cinematic
panels retain their existing desktop presentation. The headset still
submits both images. Compared with LivingFray’s DrawMirror and
MirrorEye options. Default remains Right Eye.

For an active Zoom Window, crosshairs and zoom-dependent artwork stay
in the inset. Native magazine meters, ordinary ammo numbers, overlays
and grenade readouts use the eye HUD. The sight pass handles weapon
sounds. Normal zoom fallback and disabled readouts keep their gates.
Physical headset acceptance, independent compositor HUD, finer
rebinding and 3DoF emulation remain separate from these changes.

### PC loading effect and adjustable HUD bend 621ac45827

No mainline delta from GoatH1 6a9a51f56e, OpenCE f723d52350 and testing
3147d9336e or ChupathingyCE b6175e247b. Reviewed the split described by
[Chupathingy #1409](https://github.com/ChupathingyCE/chupathingyce/pull/1409).
Forerunner already uses native OpenGL drawing and the CPU fallback on
bgfx. Reuse both existing CPU buffers and compute filter coordinates
once per column and row for that path. Original art, feedback, mask,
refresh timing and OpenGL path unchanged. No new external code imported.

Settings → Virtual Reality → Buttons → Curved HUD enables HUD Curve Amount.
Use Flat, 10%, 25%, 50%, 75% or 100%. The previous enabled setting is
100%. The setting vr.hud_curvature scales the native bend coefficient.
The existing binocular safety margin remains at every strength. This
addresses LivingFray UIOverlayCurvature at 18603218f through the existing
OpenXR eye pass. Independent compositor HUD rendering remains different.

### OpenXR panel fit and flashlight calibration 5300fddf4f

GoatH1 6a9a51f56e, OpenCE f723d52350 and testing 3147d9336e,
ChupathingyCE b6175e247b and LivingFray 18603218f remain unchanged.
[GoatH1 #1928](https://github.com/OpenH1/goath1/pull/1928) changes
DLSS camera identifiers in a Vulkan module absent here.
[Chupathingy #2461](https://github.com/ChupathingyCE/chupathingyce/pull/2461)
targets desktop stereo. Its #1783 overlaps existing first_person_legs.c.
OpenCE #813 and #788 retain the distinctions below. No new fork merge.

The menu fits the more restrictive eye angles before taking tangents.
It reserves measured eye separation at the depth of the outer edge,
including the reduced depth of a cylinder. This changes the panel used
by both the compositor and the pointer. No frame-rate claim.

Tracking and Comfort → Head Flashlight enables the gesture. Left Light Reach
and Right Light Reach each accept Auto (free hand at 22 cm), Off or an
explicit physical hand radius from 10–35 cm. An explicit weapon-hand
radius can activate while aiming. Leave Auto selected to avoid that.
Compared against LivingFray’s LeftHandFlashlight and RightHandFlashlight
options. Implemented with existing OpenXR sampling and Halo light input.

### Two-hand reach and stereo work 56e6d31267

GoatH1 6a9a51f56e, ChupathingyCE b6175e247b, OpenCE main f723d52350
and testing 3147d9336e unchanged. OpenCE cache-stopped-copy 5b8eaec9a2
already belongs to main. Here write_at loops until complete or error,
the completion callback propagates failure and a closed slot is skipped.
No replacement of the desktop file layer.

Settings → Virtual Reality → Hands → Gesture Tuning → Brace Reach.
Default retains the stock forward reach test. Choose 30–100 cm for a
grip-to-grip limit on generic long guns (vr.brace_reach in metres).
Keep the forward and lateral checks to avoid pulling a free hand into
the weapon. A valid vr_support marker still takes priority. Compared
with LivingFray TwoHandDistance at 18603218f, no unrestricted grip and
no legacy hooks. Depth and size are sampled once per visible stereo
reticle pair. Projection and HUD placement remain independent per eye.

### PC team countdown and VR aim 5d90ea241a

Chupathingy main b6175e247b. Adapted Milenko’s GPLv3 changes
[c54adaf9ee](https://github.com/ChupathingyCE/chupathingyce/commit/c54adaf9ee),
35f118ec3f and the synthetic input guard from c1da67eb23. Starting
alone no longer admits two network opponents on the same team while
their settings arrive. Keep local split screen, cooperative, Forge,
regional Extraction, Infection and dedicated director policies.
The retry and automatic team change are confined to the network test.
49755e3a16 and the version 46 rejoin logic require a different protocol.
This client still advertises 45. OpenCE main f723d52350, testing 3147d9336e
and GoatH1 6a9a51f56e did not advance. No frame-rate gain claimed.

Settings → Virtual Reality → Hands → Gesture Tuning includes Crosshair
Size (50–200%, default 100%) and Hand Move Angle (positive left, default
zero). Set movement to Left or Right first. Walking calibration applies
only to valid horizontal controller headings. The projected sight keeps
its own pivot per eye. Inspired by LivingFray’s CrosshairScale and
HandRelativeOffsetRotation options at 18603218f. Native OpenXR only.

### Local PC hosting and VR gesture calibration 5843ed63fe

Chupathingy main fab1d08163 adds Milenko's [local port fallback](https://github.com/ChupathingyCE/chupathingyce/commit/bdcaa31c38438e602c95f6cfb3f19ab21ba39a28)
and client test stub 837e796c0a (GPLv3). Adapted to the existing client
and server managers. Local-only host retries ports 5170–5185 after 5150.
The local client reads the actual choice. Public hosts do not retry.
9033cfb24a changes a Shadowrun store absent from this PC runtime.
OpenCE f723d52350 and GoatH1 6a9a51f56e have no new mainline changes.

Settings → Virtual Reality → Hands → Gesture Tuning adds per-controller
motion melee speed (1–5 m/s, default 2.3), holster reach (10–35 cm,
default 20) and forward, outward and vertical adjustment (±20 cm).
Off disables that physical hand for the gesture. Enable the gesture in
Hands first. The active weapon hand draws the next carried weapon
from its authored marker or fallback location. Tuning moves only the
activation area. Existing ownership, grip and release checks apply.
Unlike [HaloCEVR](https://github.com/LivingFray/HaloCEVR/blob/18603218f96e9c31f887c069c1a112fe1edb943a/HaloCEVR/Game.cpp),
Forerunner checks both room and head-relative movement and retains
Halo hip/back mount selection. No external implementation imported for VR.

### Controller sight calibration and PC settings reads 36ac6edffc

Chupathingy main f67fea0edd added only efb6db5f61, a musl download
mirror for Android builds. No Windows delta. OpenCE f723d52350, its
testing branch and GoatH1 HEAD 6a9a51f56e had no newer mainline PC fixes.
OpenCE's setting search still scans the table. Forerunner retains its
literal fast path and caches matching indices per thread on collisions.

[LivingFray Game.cpp](https://github.com/LivingFray/HaloCEVR/blob/18603218f96e9c31f887c069c1a112fe1edb943a/HaloCEVR/Game.cpp)
offers separate weapon offsets, smoothing levels and hand swap distance.
Implemented those controls independently in the existing OpenXR path.
No mod code or bindings imported.

* Settings → Virtual Reality → Buttons → Zoom Window on, Zoom Position
  Weapon. Select Controller aim. Save changes on each page.
* Virtual Reality → Aim and Sights. Each pistol, sniper and rocket sight
  can move forward, up and right by −10 to +10 cm from the original
  placement. Right mirrors for the left hand. Default means zero change.
  The offset moves the window only. It does not change shot direction.
* Unzoomed Smoothing defaults off. Second Zoom defaults to Match First,
  using Tracking → Zoom Smoothing. Choosing a preset overrides that only
  at higher zoom. Changing zoom levels resets the previous filter state.
* Hand Swap Range adjusts the existing Switch Hands gesture from 10–40 cm.
  Default 20 cm. Release triggers, squeeze the free grip and click its stick.

The adjustments require in-headset fitting. Physical room movement of the
collision capsule, independent HUD composition, holster distance and offset,
per-hand melee tuning and the reference's full rebinding and 3DoF options
are still differences.

### OpenXR panel corners and PC conversion 6678972687

Chupathingy main 9441398246, OpenCE main f723d52350, GoatH1 HEAD
6a9a51f56e and LivingFray 18603218f have no new changes since 4f653e5411.
OpenCE testing 3147d9336e had no commits beyond main. Extended the
existing OpenCE-derived row specialization to three packed color formats
and two depth conversions. Rejected both YUV experiments after measuring
higher CPU time. Scalar fallback and pitch bounds remain intact.

Settings → Virtual Reality → Tracking exposes Crouch Drop from 15 to 50 cm
with Physical Crouch enabled. The existing default stays 35 cm, releasing
below 28 cm. Menu distance now reaches 3 m and HUD depth reaches 5 m.
The OpenXR cylinder and per-eye curved readouts account for vertical
expansion at their corners. Flat panels retain the previous fit.

[LivingFray configuration reference](https://github.com/LivingFray/HaloCEVR/blob/18603218f96e9c31f887c069c1a112fe1edb943a/HaloCEVR/Game.cpp)
informs behavior only. The feature table below does not establish identical
options. Remaining differences include physical room movement versus
capsule movement, per-weapon sight calibration, separate smoothing by zoom
level, holster and hand-swap distance tuning, per-hand melee thresholds,
3DoF emulation and a separate in-game UI compositor layer. No OpenVR
bindings, D3D9 hooks or reference source imported. Physical fit remains open.

### Windows texture channels and VR menu focus 4f653e5411

Chupathingy 9441398246 includes [Milenko's spinner fix](https://github.com/ChupathingyCE/chupathingyce/commit/1ecfcdf4949cd9020dac1bc07da201242eb3827b)
(GPLv3). Forerunner uses native widgets instead of that overlay. Audio
devices and VR settings now show the start of long values off focus and
restart scrolling on selection changes. Both eyes use the UI frame clock.
Point & Click compares motion with the last hover so a stationary controller
does not continuously override button navigation. A reference-space change
resets trigger arming. LivingFray 18603218f remains the feature reference.
Physical headset alignment and the distinct HUD composition path remain open.

OpenCE main f723d52350 and GoatH1 HEAD 6a9a51f56e were unchanged.
Extended the existing OpenCE-derived linear conversion path to two-channel
maps, luminance and alternate color channel orders. Raw shader and material
values still use the scalar decoder's conversion rules.

### Windows PC rows and menu pointing cd091433cd

Chupathingy ec957fba15 adds 2e00aed714 to supply map_kind_flags for its
map fuzz test. Neither this fork's bitmap reader nor the harness references
that global. OpenCE f723d52350, GoatH1 6a9a51f56e and LivingFray 18603218f
remain unchanged. The PC row specialization in 850e8979c7 now covers six
more linear formats using the existing conversion formulas. The OpenCE
shader compiler thread setting already runs once during GL device setup.

Settings → Virtual Reality → Point & Click (vr.menu_pointer, default off)
uses the weapon controller to aim at the native menu and its trigger to
select. The other trigger stays available. Release before clicking after
entering a panel. A cyan mark identifies the hit. The projection uses
the actual fitted panel and preserves window letterboxing. This is an
independent implementation of menu pointing in OpenXR. No hooks or code
from LivingFray are imported. Physical alignment still needs verification.

### PC linear textures and tracked scope 765482367b

Verified unchanged default tips at Chupathingy 6806129f07, OpenCE
f723d52350, GoatH1 6a9a51f56e and LivingFray 18603218f. Chupathingy
f04a5af970 accepts a multi-hill trailer and retains one hill. Forerunner
already reads the extra hills and carries its own Conquest extension.
850e8979c7 extends the OpenCE row-dispatch approach documented below
to PC linear pixels. Short pitches keep scalar bounds checks.

[HaloCEVR's weapon-relative zoom concept](https://github.com/LivingFray/HaloCEVR/blob/18603218f96e9c31f887c069c1a112fe1edb943a/HaloCEVR/Game.cpp)
uses a different renderer. The independent OpenXR implementation keeps
the native magnified camera and existing single inset render. In Settings →
Virtual Reality → Buttons enable Zoom Window and set Zoom Position to
Weapon (`vr.tracked_scope`, default false). Use controller aim on foot.
The rectangle follows the controller and changes angular size with distance.
Pistol, sniper and launcher names use estimated offsets, with a generic
offset for other weapons. These are not calibrated to individual models.
Check eye alignment, close occluders and hand dominance on hardware.
The panel is view-facing and does not simulate a physical optical tube.

### PC upload memory and OpenXR input 8e483e6581

The four default tips remain unchanged. Adapted chestahh's
[OpenCE upload scratch reuse](https://github.com/OpenCommunityEdition/OpenCE/commit/d16b99f1c7c2d28ef2cfb5bd44f47dc3ff1aa623)
under AGPL-3.0 in 30687e5b96. The Windows OpenGL MCC path shares a
conversion buffer within a frame, up to 2048² four-byte pixels. Larger
uploads use temporary storage. The next frame and map teardown release
the retained memory. Asynchronous bgfx upload ownership stays unchanged.

Controller aim now reads vr.left_click and vr.right_click alongside the
face buttons. Auto retains the old behavior based on movement and turn
roles. Both clicks together pause. A click assigned to voice remains
reserved while push-to-talk is enabled. Menu navigation is unchanged.

### Windows texture decoding and HUD a49fe4070a

Checked the same four default tips below. Adapted chestahh's OpenCE
[swizzled rows](https://github.com/OpenCommunityEdition/OpenCE/commit/07a00a1c4f77a302af81a82afd5a74fd871bbfe5)
and [4×4 tiles and reference tests](https://github.com/OpenCommunityEdition/OpenCE/commit/d16b99f1c7c2d28ef2cfb5bd44f47dc3ff1aa623)
under AGPL-3.0 at a74acc46c7. Forerunner's linear and PC pitch paths,
BC7 and native lightmaps retain their existing handling.

Settings → Virtual Reality → Buttons → Curved HUD (`vr.curved_hud`,
default off) bends native text and screen quads during tracked readout
draws. The setting is independent of Curved Menu. The effect is a vertex
approximation using the existing HUD batches. Large unsplit sprites have
straight edges. No extra compositor surface or scene pass is allocated.
Check in-headset readability, meter alignment, reticle and zoom transition
on supported controllers and headset optics.

### Optional curved menu efc32e7edc

The [HaloCEVR overlay](https://github.com/LivingFray/HaloCEVR/blob/18603218f96e9c31f887c069c1a112fe1edb943a/HaloCEVR/VR/OpenVR.cpp)
exposes curvature in OpenVR. The independent Forerunner implementation
uses [XR_KHR_composition_layer_cylinder](https://github.com/KhronosGroup/OpenXR-Docs/blob/main/specification/sources/chapters/extensions/khr/khr_composition_layer_cylinder.adoc)
on capable runtimes. Settings → Virtual Reality → Buttons → Curved Menu
(`vr.curved_menu`, default off) reuses the fitted panel image without
another scene pass. Unsupported runtimes keep the quad. Cinematics stay flat.

Default tips unchanged. Chupathingy cc325966bf has no unique non-merge
commits beyond main. Its separate shadows branch b140e7f9e8 requires
render_device.h and render_device_d3d8.h, absent here. Our native shadow
code already sets D3DRS_PSTEXTUREMODES directly. No renderer migration.

### Windows OpenXR projection and mirror a98ada28d9

Rechecked the four default tips below. Chupathingy's weapon-brightness
change 78f7b6655f and OpenCE's HUD digit change ca774cbfca only updated
documentation. No new runtime code imported. The two cameras, flat HUD
and zoom inset now use the same eight FOV tangents per frame. The fit
reserves horizontal space for convergence at close HUD distances. The
desktop mirror requests the desktop target only when a rendered eye
is unavailable. No physical headset measurement is implied.

### Windows OpenXR modal panels 52c4c31ff3

Default tips checked again at GoatH1 6a9a51f56e, OpenCE f723d52350,
ChupathingyCE 6806129f07 and HaloCEVR 18603218f. No new upstream delta.
The Guide capture state now directs both controller input and rendering to
the existing flat menu canvas. The render and controller checks read the
native menu bit without copying keyboard state or advancing rebinding.
Transient panels retain stereo MSAA targets. Verify Guide, Forge and
Extraction panel readability and dismissal on a physical headset.

### Windows imports and VR 5e2dd95239

All four default branch revisions remained unchanged. Adapted the PC cabinet
and XISO reader changes from [Paul Hontz, GoatH1 e4c22bac88](https://github.com/OpenH1/goath1/commit/e4c22bac886ee7b1d7b9fb0f4c4a4ac4961678f5)
under AGPL-3.0. The disc importer seeks relative to the selected partition
and reads each file sequentially. Cabinet decompression uses memmove for
contiguous non-repeating matches as a ring can physically alias. Overlapping
repeats and wraps keep the original bytewise decoder.

### Windows VR and custom maps 59a0bbe6e9

Rechecked the default branches of ChupathingyCE, OpenCE, GoatH1 and
LivingFray/HaloCEVR. Their revisions remain those listed below. Adapted
[AndrewGDX's packed text fix](https://github.com/ChupathingyCE/chupathingyce/commit/332bf5132f402cd3c9aec86f71c25f79b918c517)
under GPL-3.0-or-later and [chestahh's weapon remapping and tests](https://github.com/OpenCommunityEdition/OpenCE/commit/c6acaa00cf065d33707807ad58bfd9c7ad51e7ab)
under AGPL-3.0. Packed Japanese strings retain their bitmap glyphs. Custom Edition
and MCC weapons in the two repurposed slots survive normal, no-grenade and
custom loadouts while restricted weapon sets retain their substitutions.

### PC and OpenXR follow-up d46372d241

Default branches remained at the three revisions below and HaloCEVR 18603218f.
Adapted Paul Hontz's [GoatH1 Windows event pump](https://github.com/OpenH1/goath1/commit/544b49c1818ede2abf079a847fb469d2af1c9535)
under AGPL-3.0 during shader preparation and fog enumeration.
Forerunner resumes pipeline preparation at the next key. The OpenXR menu
now limits its size using both eyes. Fitted HUD groups include notifications,
spectator messages, chat, powerup timers and votes. Navigation markers, player
names and targeting remain in their existing projections. See the
[comparison](#livingfray-halocevr-interaction-comparison) for remaining differences.

### PC integration on 2026-12-17

Forerunner `d993ad426b` follows the PC changes below. Upstream authors
retain their original licenses. The runtime uses its existing GPLv3 and
AGPLv3 notices. [Focused checks](TEST_EVIDENCE.md#pc-upstream-integration-d993ad426b).

| Source inspected | Integrated behavior | Compatibility boundary |
| --- | --- | --- |
| [ChupathingyCE main](https://github.com/ChupathingyCE/chupathingyce/tree/6806129f0700d2e3f0e14abd8498e4b004015f99), GPL-3.0-or-later | Carlos Pérez `e0e5d6f424` spaces out repeated server map lookups. Forerunner rotates through long lists. Milenko `9b1b3c7a90` makes D3D11 partial DDS chains writable, `76d3a14030` invalidates a reusable cache slot before the first write and covers interrupted copies, `d4a8d51591` guards vertical teleport facing, `53300493de` releases dropped weapon triggers, `5b047b7f5c` releases stale relayed fire. | The local renderer has a dedicated D3D11 flag. Native distributed clients opt into the existing ten-tick silence interval. No packet layout change. Forerunner already reads multiple King hills and has additional Conquest state checks. |
| [OpenCE main](https://github.com/OpenCommunityEdition/OpenCE/tree/f723d523507448e7d44018ddec6c44e8d8a060fd), AGPL-3.0 | biu788 `efe2ee683b` uses world depth for free, structure-colliding particles emitted by a first-person weapon when legs are visible. This keeps casings from drawing through legs. | The co-op body target fix in `997c42b190` already exists in Forerunner's regional camera. The Modern shadow warmup in `d16b99f1c7` depends on OpenCE's material and program preparation passes. The existing Forerunner shader queue remains in use. |
| [OpenH1/GoatH1 master](https://github.com/OpenH1/goath1/tree/6a9a51f56ea0f787ca42e804a376bac36a9e1e4c), AGPL-3.0 | Tip unchanged. Adapted Paul Hontz `e4c22bac88` to read matching 2D DXT resources directly into owned storage. Forerunner also handles 128-byte padding and retains CPU lighting mip tails. | Native swizzling remains for nonmatching layouts. The separate `a50-fps-dip` change `237e4bdd31` relies on the LT2 stream backend and checkpoint screenshot worker. No transplant of that renderer or untested claim about PT stalls. |

### PC source comparison at 5298634eef

Current scope is PC desktop, PC OpenXR and PC hosts. Compared public
branch, tag and pull heads with the earlier pins. Selected code and
patches were inspected. Tip listings alone establish no feature parity.
Local comparison inputs are build/upstream-live-refs.json,
upstream-release-pr.json, upstream-source-compare.json,
upstream-source-pr.json and upstream-pc-diffs.json in build.
The public API rate limit interrupted PR lookup. Direct PR diffs supplied
the remaining selected changes. Large diffs were sampled.

| Source and release reference | Classification and decision |
| --- | --- |
| Chupathingy 4b31dbf79 vs v0.9.2c 23a3d432c | Integrated Milenko's 47c5f34521 in 75799cef6 for legible CE bank instructions and correct map-family names. Already implemented or stronger for 8c8614c76f, since sound_manager.c also caches obstruction within a tick. The newer 6b168df06f and d838f4db0b change host hit history and network tests. Awaiting regional reconciliation and latency replay. |
| Chupathingy #2651, #2424, #2461 | Partial interoperability. The wire and signaling proposals add negotiation and peer changes. Keep existing Delta admission until mixed peers pass. Desktop stereo settings do not implement OpenXR tracking or controller input. |
| OpenCE d75a850e1 build-534 | Partial. #813 ac589bcf9b adds direct OpenGL per-level attachments and validity masks. The native water loop in rasterizer_xbox_water.c starts at level zero and advances consecutively. Our GL and bgfx composite paths handle that case and generate the tail. The PC regression fixture reproduced dropped levels 2 and 3 for mask 0x5 on both paths at 64ddd60bb. Forerunner now tracks authored levels by mask and regenerates only gaps, independently implemented on the existing composite backends. No upstream code imported. #788 ae808bb91f adds loose model and environment shader replacement. Previously missing. See loose model and environment shaders above. #894 57c68e4ae5 adds local Forge camera and viewport handling. Preserve native multiplayer Forge and editor authority. #671 and #662 overlap skulls and MCC script loading, incomplete parity. Android clock revert 978c44a3 excluded. |
| GoatH1 6a9a51f56 vs build-2565 28f7932d4 | Partial. #1916 43536953b5 adds waterfall, foam and sheet response in xgpu_spirv and xgpu_vulkan_stream. The PT toggle change also uses that backend. Incompatible with direct transplantation to bgfx/OpenRemix. b204fe34 overlaps the existing immutable MCC texel bridge. No dynamic model LT2 parity claim. |
| GulchCE 1aed93d94 build-839 | Incompatible direct import. 406738bc avoids resetting GL compiler thread counts between map loads. Our gl_parallel_compile_start is in device startup. No equivalent per-map call found. #101 adds a separate mutator protocol. Preserve the native mode contract and licensing boundary. |
| SlipstreamCE 3421c76ba build-144 | Partial. 3bcb5c90 adds parallel plasma light queries. Requires immutable collision context across active BSPs. #8 adds subtitle footer layout in a separate subtitle UI. No blind replacement. |
| BirchWoodGod cbcdbe8c7 vs v1.1.3 e08267300 | Partial. 05bcacf8 inspired one group read per device role in 4637f25d1. No Vita platform code imported. Retain the regional census because the upstream dirty list relies on a device version and invalidation hooks. 626b0f31 assumes a CE model read-ahead stream absent here. |
| Faber 2b1f63ff5 v2.27.3, Fractum 5d43bfcc2 fs.00424 | Unchanged earlier source decisions. Faber launch routing differs. OpenSauce cache/postprocessing, SPV3 and complete replay remain partial. Fractum tip itself changes CI. |
| Halo Content Evolved fe1ca90f2 vs build-155 7b93a9a18 | Partial loadout and skull functionality. Preserve host inventory and native campaign gates. |
| Chimera e0b13af4d vs 1.0.0r1326 f8859e01e, OpenSauce d200c970c | Incompatible direct transplant of retail hooks. Tip changes concern zstd and issue templates respectively. No additional scripting or shader runtime imported. |
| OpenRemix 13c3a1001, forward-plus-renderer fb505e1c | Awaiting matched denoising and provider tests. Keep installed provider and its notices intact. |
| HaloCEVR 18603218f vs 1.4.0 ada2d3ba2 | #151 HUD toggle and #143 vehicle transition logging use OpenVR and hooks. Independent OpenXR comfort testing remains open. |
| bitmoda/OpenCE-Mantle ccedcec37 | Forerunner stronger for playtest isolation. Mantle 1fb583a97 restores init.txt on launch. Our private launcher stages a separate data root. No license inferred. Could not verify a separate mastercheese runtime from the supplied name. |

### Chupathingy follow-up at 1a390e1d

Read-only upstream head checks matched the existing review pins for
GoatH1/OpenH1, OpenCE, Faber, FractumSeraph, Chimera, GulchCE, SlipstreamCE
and Halo Content Evolved. This checks default branch movement only.
Chupathingy advanced. Selected GPL-3.0-or-later changes by Milenko retain
authorship and original commit references in Git.

- e7613098d1 drops glow particles with invalid position or size before
  sprite bounds are computed. 781103e094 respects the MCC default shadow
  flag unless the object explicitly excludes shadows. No LT2 parity claim.
- d4b6e0ec00, 0c436c3fb4 and 6cf3f966aa keep high-rate camera turns while
  preserving original tick steps and scripted snaps.
- 13461ca05d preserves one-shot input latches during packet silence.
  Forerunner still clears input and selections when the player has no
  resident BSP. The virtual-machine check in 25ac514a66 depends on upstream
  network bot support absent here. No blanket change to late join timing.

### Chupathingy presentation ragdolls

The Windows x64 backend comes from BirchWoodGod and ChupathingyCE at
`7d6cf0d4c4835bf64b8e3b5ca202c2452087608b`. The latest change to its rig and
death-animation handoff is `5df89f01d5fa783020b6d6fe76c4456c42a96fb8`.
The C bridge retains GPL-3.0-or-later notices. The unmodified Jolt Physics 5.5.0
vendor tree retains its MIT license. Forerunner uses the existing Gameplay
setting and the renderer pose path. Its single native Jolt world simulates
limp bodies in the foreground BSP. Other regional simulation slots use the
classic death pose. Other platforms retain their existing backend.

## Foundation and provenance

The selected Windows x86 foundation is FractumSeraph's combined OpenCE/Chupathingy tree at
`eae91445333bc8ebfb1604e08fcedffbd5c3a558`. It contains the inspected OpenCE
HEAD as an ancestor; their left/right divergence is 0/3,734 commits. Its common
ancestor with inspected Chupathingy HEAD is
`a42702df52416de4008e91fe18c49f94d9efabb0` (1/1,760 commits).
Ancestry establishes traceability, not behavioral equivalence.

The sole missing Chupathingy commit, `78d28a70839998775322af8aa571fa494966c0c8`,
was cherry-picked with `-x` as `b2bd604329c71f06c1109c632ff19ea4c29e4027`,
retaining Milenko's authorship. It validates Workshop filenames and preview paths
in `port/linux/src/steam_workshop.c`, with parser/fuzzer regressions. The overlap
with Fractum's narrower dot-name check was resolved using the stronger upstream
component validator. Validation of the resulting tree is recorded separately.

| Repository | Inspected commit | Common ancestor with inspected OpenCE | Decision |
| --- | --- | --- | --- |
| [OpenCE](https://github.com/OpenCommunityEdition/OpenCE) | `1519c65facbb068e44b956da2769198a83a17847` | Same commit | Retain current fixes through the combined foundation; use as comparison build. |
| [Chupathingy](https://github.com/ChupathingyCE/chupathingyce) | `78d28a70839998775322af8aa571fa494966c0c8` | Shared ancestry is preserved through Fractum; see comparison above | Retain combined implementations; import missing changes individually with author credit. |
| [FractumSeraph/OpenCE](https://github.com/FractumSeraph/OpenCE) | `eae91445333bc8ebfb1604e08fcedffbd5c3a558` | `1519c65facbb068e44b956da2769198a83a17847` | Selected after repairs, Windows x86 compilation, swapped-host native movement/combat and hidden OpenGL gameplay. Other acceptance gates remain open. |
| [OpenCE-Faber](https://github.com/SutlabSol/OpenCE-Faber) | `e4ffe0fe9874870b4fca1fca76beb83514c793f4` | `da8d455623cf50002e6a798b1980068fd3ca0292` | Adapt Firefight and object editing incrementally. Whole-branch adoption would replace newer core fixes. |
| [Watanoge/halo-content-evolved](https://github.com/Watanoge/halo-content-evolved) | `61fd80aafc3e1af551124516c4c6915cafd16511` | Pinned commit inspected read-only from the local Git object database | Tag import, bundles, profiles, Forge, Firefight, Floodfection, randomizer and client-side Delta baseline. See the [implementation audit](#halo-content-evolved-at-61fd80aa). |
| [Mota's OpenCE-Forge, main](https://github.com/SutlabSol/OpenCE-Forge) | `91099ce375632167e425edd7fd40dadf83ab93d2` | Source refresh, 13 commits after the prior `2467e708` pin | Version 2.10.11 source uses Forge protocol `0x4630`, separate from stock sessions. Reused compatible OpenCE transfer commits `ebfa05b7` and `796df195` with original authorship; Forge streaming/placement and live compatibility remain unimplemented/unverified here. |
| [OpenH1/GOAT H1, dev](https://github.com/OpenH1/goath1) | `baed77571d53abe32b27434b4ba869f11db00fe9` | `6ec42856d73e258e5a8c7e9cd19161f46d89d0e4` | Separate optional VR/renderer adaptation; do not merge its protocol and simulation changes wholesale. |
| [GulchCE](https://github.com/chestahh/GulchCE) | `66b4df0bc9afeb09189a7f9c0fff0c5b1f5d51b2` | `1519c65facbb068e44b956da2769198a83a17847` | Compare individual MCC fixes against already inherited MCC modules; preserve map-family boundaries. |
| [DamnationCE](https://github.com/xshxdex98/DamnationCE) | `d31736d3748f1156995e6bba13126f87aeff40ee` | `0b2c6759bb4cb3ee5dcc3d650de2dcda74d79620` | Older CE/co-op reference; avoid copying AI/network systems already present in newer ancestry. |
| [OpenCE-PS4](https://github.com/iHaiDeeZ/OpenCE-PS4) | `dcf1b836085829999a004afef86bb3c45d361642` | No common Git ancestor: patch/toolchain repository | Optional console adapter. `patches/BASE.txt` separately pins engine base `9662f0f6cb60746444bee9549e4271e387fdc659`. |

## GoatH1 RT2 review

The earlier upstream RT2 pin [d3edcc5c](https://github.com/OpenH1/goath1/commit/d3edcc5ca716c9273cdede7f3ba155a7a8ea80c5)
keeps the new GPU glow pass off by default and documents an exit crash when
enabled. Its direct-light visibility and model-reflection fixes belong to LT2's
Vulkan light buffers and model materials. Forerunner's existing OpenRemix BSP
bridge has its own geometry winding conversion and excludes surfaces without
an opaque shader. LT2's reference winding and baked sun-visibility corrections
therefore do not supply corresponding engine fixes here. A direct lighting
port still needs the LT2 renderer data and a matched performance check on
MegaWorld and Zombie Apocalypse.

- [Executable LT2 branch at 9c027aab](https://github.com/OpenH1/goath1/tree/9c027aab10edabb9ee47acb6644755cb2159500e) descends from GoatH1 master 8176e6a0. [Retirement audit at 249e735d](https://github.com/OpenH1/goath1/commit/249e735deb368934dfa7a6a01b76cc260a5ea41c) is a sibling documentation commit. LT2 is AGPL-3.0-or-later with the repository's existing third-party notices.
- LT2 replaces GoatH1's lighting pass behind HALO_LT2=1. It reuses GoatH1's Vulkan geometry and acceleration structures, material and visibility buffers, sky, prepass and compose. Forerunner submits maps, materials and lights to OpenRemix through its C API and composites a shared image through bgfx. The OpenRemix interface does not expose LT2's required inputs or light buffer. GoatH1's 4K performance target uses 1080p internal lighting with DLSS. The reported RTX 4090 figures are not a native-resolution OpenRemix comparison. [GoatH1 LT2 design and benchmark settings](https://github.com/OpenH1/goath1/blob/9c027aab10edabb9ee47acb6644755cb2159500e/docs/lt2.md)
- Forerunner takes the shared structure culling portion of [644d727c](https://github.com/OpenH1/goath1/commit/644d727cc8472e4ba0cc5ba4ae3cf7e732dbceb2), an LT2 ancestor. It reuses fog-clamped source box results inside each cluster and rejects an empty facing cone before calculating distance. Resident BSP and portal selection rules retain their existing semantics. Windows x64 compiled and 53 culling cases plus 37 negative controls passed.
- Matched Windows 3840×2160 runs on RTX 4070 Ti, 621.40, used stock Blood Gulch and Chill Out with identical maps, SDL and OpenRemix binaries, native resolution, AA off, and 2 path samples per frame. Mean FPS before/after was 120.00/120.00 in raster for both scenes (paced), 9.68/9.85 in OpenRemix Path on Blood Gulch, and 25.80/26.42 on Chill Out. One eight-second sample per scene and mode is insufficient to establish a speedup. The lighting pass is unchanged. Evidence is in the existing build/pathtrace-queued-qa area under rt2-before and rt2-after.

- Follow-up at [GoatH1 master 28f7932d](https://github.com/OpenH1/goath1/commit/28f7932d41f377c666356ee811639ffb9936d114): Forerunner adapts the first-person flashlight emitter placement and collision clearance from [d00bc7b4](https://github.com/OpenH1/goath1/commit/d00bc7b4de) and [c59aecdfd](https://github.com/OpenH1/goath1/commit/c59aecdfd20ba86c9b9840d3ea0522d8fb551a78) to OpenRemix. It reuses the local unit's native flashlight, its cone and the camera aim ray. LT2 glass, reflection and bake changes require its own GPU material, visibility and lighting buffers.

## Adjacent-region pacing and upstream reuse

- The reviewed OpenCE and Chupathingy tips remain d75a850e and
  9f49b09a. OpenH1 and GoatH1 currently resolve to the same 6a9a51f5
  tree. Its bounded [BSP cache](https://github.com/OpenH1/goath1/blob/4549a984dc3a87708c652a77b449af7731686e59/port/linux/game/structure_bsp_cache.c)
  avoids repeated reads. Forerunner keeps its own separate resident
  geometry windows and uses a spare preview slot after a simulation
  hold ends. This is the same reuse principle with no upstream code
  import or added memory budget. Multi-BSP material preparation and
  the OpenRemix renderer boundary still apply.
- [GulchCE 5504ed04](https://github.com/chestahh/GulchCE/commit/5504ed0496f86b1f02aba16aaa3eab954213b2db)
  cuts redundant OpenGL pixel shader compilation by ignoring unused
  combiner state. GulchCE is AGPLv3 and its original graphics work is
  offered under AGPLv3 or GPLv3. A local port needs an equivalent-key
  draw comparison with Forerunner's existing Classic combiner and
  shader cache. The published result uses OpenGL and does not cover
  Vulkan or OpenXR pipelines.
- [SlipstreamCE 632c2990](https://github.com/thelinkin3000/SlipstreamCE/commit/632c299079ff7770c35d200d9a4f089e4d55b7c7)
  removes file lookups and map-list rebuilds while drawing LAN rows.
  Its AGPLv3 implementation is a candidate for lobby responsiveness.
  Keep MCC and CE package ownership checks when adapting it. The
  in-match profile has no map-browser work.
- [Chimera e0b13af4](https://github.com/SnowyMouse/chimera/tree/e0b13af4d02a6b8b36191e585e7885cd6a2ef878)
  uses tick-swapped model and device snapshots in its GPLv3
  signature-hook interpolation code. Forerunner already has native
  render interpolation and peer correction. Compare reset rules for
  seats, teleports and region changes within that path.
- [Faber 2b1f63ff](https://github.com/SutlabSol/OpenCE-Faber/tree/2b1f63ff5d4161ecd9c70447cc97a934178938ce)
  integrates an AGPLv3 OpenSauce loader and post-processing for SPV3.
  Its reviewed admission changes concern OpenSauce caches. They
  supply no direct fix for stalls in the standard MCC crossing.

## Creator runtime pass, 12 December

Adapted Milenko's GPL-3.0-or-later
[rigid node reuse](https://github.com/ChupathingyCE/chupathingyce/commit/98af585389ab330961803a2b98d7fa9f5a957577).
Win64 client builds can define HALO_ENABLE_NODE_MATRIX_MEMO for comparison.
Leave it off by default. It costs about 2 MiB and the stationary comparison
did not establish a pacing benefit. The compiled test checks pose keys, map
reset and exclusion of animated, parented and interpolated objects.

Private MegaWorld c0837526 / 3ebc17a6, OpenGL 640×480, first person at
two nearby UNSC HQ starts. Each row uses 1,000 map frames after skipping
the first 120 in frames.csv. Times in milliseconds.

| Runtime / private session | Median | p95 | p99 | Worst |
|---|---:|---:|---:|---:|
| 98063d5bb563 / zq9kgu1k baseline | 10.000 | 10.266 | 10.539 | 173.140 |
| 1eb6728a8b26 / kq3eqszr reuse enabled | 10.000 | 10.047 | 12.859 | 175.437 |

These samples cover neither BSP crossings nor sustained combat or VR.

At ChupathingyCE 993be47c85, adapted Milenko's GPL-3.0-or-later
[split spawn](https://github.com/ChupathingyCE/chupathingyce/commit/ac82f68eeae0c96cfc04d0030e7f8613910688f1)
and [timeout context](https://github.com/ChupathingyCE/chupathingyce/commit/e70940a760c4330a086883679091fc222cc3c969).
The no-variant fallback still requires an active-BSP start and excludes
Extraction. Preserve the configured reliable timeout. Chupathingy's LAN bot
patch spans queues and wire negotiation and its vehicle escape uses mpbots,
absent here. Its console join patch does not govern Windows MCC admission.
Fractum 5d43bfcc25 merges Chupathingy b568999e1 and OpenCE d75a850e
with separate compatibility choices. No wholesale merge.

OpenH1 and GoatH1 resolve to the same 6a9a51f5 tree. LT2 vehicle shadow
156e43d735 is already in that lineage and requires traced owner geometry.
The earlier pinned reviews still apply to OpenCE d75a850e, Faber 2b1f63ff,
Chimera e0b13af4, GulchCE 1aed93d9 and SlipstreamCE 3421c76b.
Live head checks do not certify those engines or establish tracing parity.

## 12 December upstream performance and stability review

Reviewed [OpenCE d75a850e](https://github.com/OpenCommunityEdition/OpenCE/commit/d75a850e1342ecfa7365fec55d383773cc3d4b30),
[Chupathingy 9f49b09a](https://github.com/ChupathingyCE/chupathingyce/commit/9f49b09afba6516625f6b2ea0c705aca350bd787),
[GoatH1 6a9a51f5](https://github.com/OpenH1/goath1/commit/6a9a51f56ea0f787ca42e804a376bac36a9e1e4c)
and [Fractum OpenCE fd9cb577](https://github.com/FractumSeraph/OpenCE/commit/fd9cb5777e18517d01797271d2ea51645f734013).
OpenCE and Fractum still point to the earlier reviewed tips.

- Integrated [OpenCE 2f0188d3](https://github.com/OpenCommunityEdition/OpenCE/commit/2f0188d3f948e30634a7b67b147766fef876a211)
  to reuse native Xbox swizzling and clear the target once. No authored
  format or creator workflow changes. [Matched evidence](TEST_EVIDENCE.md#mcc-texture-packing-on-vulkan).
- [GoatH1 df1d0a00](https://github.com/OpenH1/goath1/commit/df1d0a00df6f1f5393eb1882ec4b17dc440469d7)
  prepares compatible materials from inactive BSPs via its rewritten
  stand-in enumeration. Forerunner's earlier enumeration uses the
  current BSP. A compatible adaptation must cover actual target,
  blend and depth combinations through Forerunner's bgfx recipe cache
  before claiming the crossing pipeline miss is fixed. GoatH1's
  separate RT2/LT2 pipeline and stream patches require its Vulkan
  renderer. Its threaded MCC decoder keeps its own Morton packer.
  The native swizzle backport uses shared masks and must remain serial.
- Integrated chestahh's AGPLv3-compatible [OpenCE 03aa35e1](https://github.com/OpenCommunityEdition/OpenCE/commit/03aa35e1402485cde3a45d8bc5d6c20adc0638f1)
  for OpenGL flare visibility. Forerunner preserves its existing AMD and
  legacy query fallback, fenced slot ownership and console readback. The
  stock Library drew 79 visibility rectangles in its first batch with
  4x MSAA. The [matched frame-time sample](TEST_EVIDENCE.md#batched-opengl-lens-flare-visibility)
  applies to desktop OpenGL only. Vulkan BSP uploads and simulation are
  separate gates.
- Integrated [Chupathingy 8aae5800](https://github.com/ChupathingyCE/chupathingyce/commit/8aae5800b6c1c3884c4c0c88207ec125becfcb6c)
  for the widget teardown also fixed by [OpenCE 2fd06579](https://github.com/OpenCommunityEdition/OpenCE/commit/2fd06579dd9256236329fe8faa7d0826b639c4eb).
  [Native and automated evidence](TEST_EVIDENCE.md#menu-teardown-during-a-screen-replacement).
- Chupathingy's level-sized co-op table allocation
  [a110df6c](https://github.com/ChupathingyCE/chupathingyce/commit/a110df6c99154b5766331a41bbf99011c621a841)
  targets growing tables. Forerunner currently uses static tables here.

### PC follow-up through ChupathingyCE 4388c1c2e1

Forerunner cfa90ebdc adapts Milenko's GPLv3 changes 9405047b47
(P8-only stage palette hashing) and 64242cf701 (Guide row caching).
The local Guide checks dynamic Steam and Workshop visibility and reads
setting values live. MCC shadow flags from 781103e094 and glow behavior
from e7613098d1 were already present. OpenCE d75a850e and GoatH1
6a9a51f56ea0 were unchanged at review. See TEST_EVIDENCE.md for the
matched PC replays and remaining cold MCC crossing hitch.

### Chupathingy follow-up at c6c40bdd

OpenCE d75a850e, GoatH1/OpenH1 6a9a51f5 and Faber 2b1f63ff still
resolve to the reviewed heads. Chupathingy advanced from 9f49b09a
to [c6c40bdd](https://github.com/ChupathingyCE/chupathingyce/commit/c6c40bddcbd998f1c18b2927d2812a2e494a2fee).

- [6c06b0e7](https://github.com/ChupathingyCE/chupathingyce/commit/6c06b0e7dbfe4790ceb183b6c220aea7c239d0f1)
  identified an error written on every draw in some MCC Workshop campaigns.
  Its GPL-3.0 diagnostic gating is integrated with a native tag-slot bitset
  cleared on map load. The same invalid modifier falls back to the regular
  object draw. Spark can use the reported shader name, type and object tag.
- [0bfbd8f2](https://github.com/ChupathingyCE/chupathingyce/commit/0bfbd8f29d8c1e2686baeb946b63f64b9376a598)
  makes batches of pipelines in parallel through a renderer callback
  absent from Forerunner's pin. Its memory branch also updates renderer
  resource ownership. Both require dependency and lifetime validation,
  including Classic and OpenRemix, before integration.
- [b33fd797](https://github.com/ChupathingyCE/chupathingyce/commit/b33fd7970b3002ec0fd113bcc535d09e585bee08)
  binds valid volume textures when warming plasma-effect pipelines.
  Forerunner's current warm path excludes plasma-model keys. Retain the
  upstream fix if compatible volume preparation is later enabled.
- [22e12cd9](https://github.com/ChupathingyCE/chupathingyce/commit/22e12cd920452d13ff1974dc66f2615f99d25ccc)
  allows one safe player to anchor an online checkpoint. Compatibility
  with independent regional residency and Extraction recovery must be
  established before changing Forerunner's native save eligibility.

The Death Island command trace places the cold stall in texture staging
spill, with thousands of texture updates queued at the transfer.
The upstream bgfx [parallel callback](https://github.com/bkaradzic/bgfx/commit/7122fbf77965fc9b7fcd1d1f1b75c66c3f042027)
parallelizes pipeline and shader preparation. Its newer [transient targets](https://github.com/bkaradzic/bgfx/commit/a84e4ddbd280976537944d55f3d77d6bf17fc6ef)
address render target memory. Forerunner's bounded spill pages reuse the
pinned staging implementation and fence ownership. The current
[Chupathingy head](https://github.com/ChupathingyCE/chupathingyce/commit/933e702e1e00e2869e9da512a2139d12b95a807e)
adds bot goal and replay work since the earlier rendering review. The
recorded OpenCE and GoatH1/OpenH1 heads still match. The pinned OpenH1
inactive-BSP material walk targets preparation before the first draw.
The previously prepared Death Island run still had the upload stall.

## Current Chupathingy Delta and GoatH1 OpenXR reconciliation

Reviewed [ChupathingyCE dafdbd1f](https://github.com/ChupathingyCE/chupathingyce/commit/dafdbd1f5a31aed01ff4544779dd4abe4d31bf9f)
and [GoatH1 6a9a51f5](https://github.com/OpenH1/goath1/commit/6a9a51f56ea0f787ca42e804a376bac36a9e1e4c).
Adapted Chupathingy's [correction attachment refresh](https://github.com/ChupathingyCE/chupathingyce/commit/aad9fc12be4101bff490df5b246b262194de4359),
[map-authored aim rules](https://github.com/ChupathingyCE/chupathingyce/commit/563eba213898e985884ae4ff356e9e5dff5b5724),
[map settings restoration](https://github.com/ChupathingyCE/chupathingyce/commit/190ac5175718c7afcf11fd157d8ccdf5de383d40)
and [version-gated packet field sizing](https://github.com/ChupathingyCE/chupathingyce/commit/372abf19fccb9a30bd3f1ed3ee7a10800eebf750).
GoatH1's [haptic session fix](https://github.com/OpenH1/goath1/commit/e4f67ed694697498f5ecbbbf0ef06d9a490d405d)
now drains controller pulses before OpenXR session teardown and focus loss.

| Delta item | Compatibility decision |
|---|---|
| Plain version 45 join | Existing Forerunner client admits 45 using the native 44 layout. Its baseline host announcement is 44. Signed table facts and explicit supported settings select newer announcements. |
| Capability bits 27–29 | Blocked on verified peer identity and migration. Chupathingy assigns these to grenade counts, biped seats and match tickets. Existing Forerunner builds use the same numbers for Forge physics, guest edits and guest placements and can advertise the same HELLO build label. |
| [Layout-2 project tags](https://github.com/ChupathingyCE/chupathingyce/commit/450621fab3bd9af73fa11ba46246b661b755d190) and [signed platform floors](https://github.com/ChupathingyCE/chupathingyce/commit/0d53cb6a47606a14fce5c7ed205585871a031d50) | Reviewed. These remain separate admission integrations requiring negotiation, legacy fallback and cross-project fixtures. |

The adapted fixes use the existing multiplayer wire, authority and Spark
authoring contract. See [test evidence](TEST_EVIDENCE.md#upstream-network-and-openxr-regression).

## 12 December rendering and OpenXR reconciliation

Reviewed the current heads of [ChupathingyCE b0ddc0e0](https://github.com/ChupathingyCE/chupathingyce/commit/b0ddc0e08207c35efe91aec41643faff50b0f0ec),
[OpenCE d75a850e](https://github.com/OpenCommunityEdition/OpenCE/commit/d75a850e1342ecfa7365fec55d383773cc3d4b30),
[OpenH1 and GoatH1 6a9a51f5](https://github.com/OpenH1/goath1/commit/6a9a51f56ea0f787ca42e804a376bac36a9e1e4c),
[GulchCE 1aed93d9](https://github.com/chestahh/GulchCE/commit/1aed93d94a51ea75df35a600ed3e4081b3dcd7d9),
[SlipstreamCE 3421c76b](https://github.com/thelinkin3000/SlipstreamCE/commit/3421c76bab4ed18fd6c741608656dc6d630a4dc6),
[OpenRemix 13c3a100](https://github.com/TheGreatHMMMM/OpenRemix/commit/13c3a1001be4d5eb40a8037c136ca6efca8461eb),
[Fractum fd9cb577](https://github.com/FractumSeraph/OpenCE/commit/fd9cb5777e18517d01797271d2ea51645f734013)
and [Faber 2b1f63ff](https://github.com/SutlabSol/OpenCE-Faber/commit/2b1f63ff5d4161ecd9c70447cc97a934178938ce).
OpenH1 and GoatH1 resolve to the same master head. This refresh compares
the affected paths and builds on the earlier licensed-source reviews.

| Capability | Status and reuse decision |
| --- | --- |
| BC7, PC multipurpose, mipmaps | Local source contains the CE BC7 marker fix f47d4c06 and mixed-use PC multipurpose bitmap split 7d425537. MCC BC7 decodes in mcc_bitmaps.c. Authored mip lengths carry forward through d6935781. Upstream Chupathingy fe769b35's package-owned renamed resource lookup is already covered by local 80c349fa. The current resource tests use the full BSP admission entry point. Native BC7 texture parity on a representative custom cache remains open. |
| Reflections, lighting, transparency | Local source retains native object shadow centering and whole-tick lightning and contrails from compatible earlier work. Chupathingy's latest contrail change also resets its clock when maps change. OpenCE's OpenGL flare batching remains a measured-workload candidate. GoatH1 LT2 glass and OpenRemix use distinct material and lighting paths. Keep the bounded stock Spartan reflection receipt and the original-runtime reference gate for black terrain. |
| HDR and shader keys | GoatH1 45d2b809's secondary-display fix uses its DXGI display adapter and Vulkan swapchain. Forerunner's OpenGL tone mapping and current bgfx targets need a native secondary-display/HDR output check before adapting that boundary. GulchCE 5504ed04's OpenGL combiner key canonicalizer remains an unintegrated optimization. It needs draw equivalence and cache measurement against local Classic shaders. SlipstreamCE's reviewed list changes target lobby drawing. |
| OpenSauce | Chupathingy and Faber have reference implementations for header and tag loading. Directional material sampling needs a validated authored directional-lightmap cache and matching banks. Preserve CE admission gates for memory upgrades and mod data. |
| First-person animation | Adapted GPL-3.0-or-later [Chupathingy 965b0d24](https://github.com/ChupathingyCE/chupathingyce/commit/965b0d2436e2828e4acbdeceb849cba12e22cc29) to the local per-player pose record. Native zero-blend state changes preserve the cut for that tick. The next tick can blend normally. Tracked hands are posed after the native animation pass. |
| OpenXR | The existing OpenXR path supports independent support-hand rendering, per-finger tracking where XR_EXT_hand_tracking is available, trigger/squeeze fallback, opt-in physical reload, holsters, motion melee, offered-seat/device interaction and native haptics. This change adds angular HUD sizing to the existing binocular transform. Physical interaction acceptance across Vive, Index and Touch remains bounded to the recorded hardware sessions. GoatH1's optical and vehicle views depend on additional render passes and compositor layers. Offhand grenade aim needs a host-authoritative native throw direction. No verified native dual-wield implementation was found in the reviewed projects. |

[Focused tests and native replay](TEST_EVIDENCE.md#upstream-first-person-animation-and-openxr-hud-fit)

## 10 December rendering, lighting and AI placement review

Compared Forerunner `c00719eafd` with [Chupathingy `ca96c447`](https://github.com/ChupathingyCE/chupathingyce/commit/ca96c4478f9a0cfdd8629bb8045a640d60b7728f),
[GoatH1 `28f7932d`](https://github.com/OpenH1/goath1/commit/28f7932d41f377c666356ee811639ffb9936d114),
[OpenCE `d75a850e`](https://github.com/OpenCommunityEdition/OpenCE/commit/d75a850e1342ecfa7365fec55d383773cc3d4b30)
and [Fractum's OpenCE `fd9cb577`](https://github.com/FractumSeraph/OpenCE/commit/fd9cb5777e18517d01797271d2ea51645f734013).
These findings are source comparisons.

| Capability | Status and reuse decision |
| --- | --- |
| Vulkan pipeline cache reuse | ChupathingyCE's unchanged-blob write suppression [ac4efa420f](https://github.com/ChupathingyCE/chupathingyce/commit/ac4efa420f885f803f8d1da079bfb4ad25d45a0a) is integrated and verified on a matched Win64 route. The pinned backend processes one pipeline at a time. Cold pipeline preparation and sustained MegaWorld performance stay open. [Cache evidence](TEST_EVIDENCE.md#vulkan-warm-cache-writes). |
| Classic bgfx texture mip levels | Integrated and verified in `d693578188`. [Chupathingy `a36253f0`](https://github.com/ChupathingyCE/chupathingyce/commit/a36253f0c8) preserves the stored mip count, including Xbox DXT chains ending at 4x4. Forerunner retains PC multipurpose channel conversion and cube-face ordering. Matched Timberland captures on Vulkan and D3D11 brought the selected foliage crop closer to the OpenGL reference. [Native evidence](TEST_EVIDENCE.md#10-december---timberland-authored-mip-levels). |
| Native AI placement and routes | Already implemented and verified for the [Spark CE609 two-peer Firefight fixture](TEST_EVIDENCE.md#10-december---spark-authored-firefight-in-native-co-op). [Chupathingy `4e4d07a6`](https://github.com/ChupathingyCE/chupathingyce/commit/4e4d07a6e7) provides Forge-authored sidecar routes. Our creator workflow uses Spark's native encounters, squads and patrols. [GoatH1 `7552d9e5`](https://github.com/OpenH1/goath1/commit/7552d9e5ef) defers a scripted patrol until its BSP loads. Integrated in `cb3e645b45` using the actor's navigation BSP and checked residency. The stock Library order resumed after loading BSP 2 and the Monitor's movement replicated to the guest. |
| Empty AI script references | Integrated and verified in `95ea06a208` from [GoatH1 `14e17c4a`](https://github.com/OpenH1/goath1/commit/14e17c4af0). The native iterator returns empty for invalid references and preserves valid traversal. Focused regressions and the CE609 native smoke passed. |
| OpenSauce directional lightmaps | Implemented upstream and absent locally. [Chupathingy `c035ae06`](https://github.com/ChupathingyCE/chupathingyce/commit/c035ae06a1) loads per-BSP lightmap and sky sets. [`17d60571`](https://github.com/ChupathingyCE/chupathingyce/commit/17d605713b) samples the three directional maps on bgfx for opted-in OpenSauce materials. The feature also depends on Chupathingy's [OpenSauce tag loader and schema](https://github.com/ChupathingyCE/chupathingyce/commit/9112576772) and [memory-upgrade admission](https://github.com/ChupathingyCE/chupathingyce/commit/3561f96ca6). Forerunner refuses caches declaring those upgrades. No compatible directional-lightmap fixture was found in the installed runtimes or retained playtest maps, so loader and material integration are blocked pending such a fixture. The Classic terrain defect uses a standard lightmap and still awaits its original-runtime reference. |

### Vulkan loading-screen pipeline preparation

- [Chupathingy `ded6318b`](https://github.com/ChupathingyCE/chupathingyce/commit/ded6318b1c19fb5d31216e0cd0b58c5667022ee0)
  and [`71378181`](https://github.com/ChupathingyCE/chupathingyce/commit/71378181487869f1bebd4300d469f2c7f96eef4e)
  supply the shader-list pipeline records, reserved loading-screen views
  and duplicate-sweep policy. Forerunner keeps the pinned bgfx backend,
  driver cache validation and existing map/graphics settings. Native
  Vulkan recordings seed the UI and Silent Cartographer. Other levels
  can learn recipes from play. Keep the exhaustive sweep out of normal
  Vulkan gameplay.
- GoatH1's [LT2 weapon-light caster change](https://github.com/OpenH1/goath1/commit/117dae21aa9859f6adcafc72ae16c23f6859b5d4)
  and [LT2/RT resource lifetime changes](https://github.com/OpenH1/goath1/commit/7fc43a9fc13be39f56048c8800867321056572b4)
  depend on its standalone Vulkan shader and acceleration-structure
  ownership. The retained Forerunner RT2 culling reuse and OpenRemix
  compositor are separate paths.
- OpenCE's [empty sun-depth reuse](https://github.com/OpenCommunityEdition/OpenCE/commit/37a66aa5d70fcdcd6e9f9a251f2f51d3f41c8285)
  and [additive particle shortcut](https://github.com/OpenCommunityEdition/OpenCE/commit/c699627089ed1708ff4b8a39ee985c12aa567b3d)
  target GL shadow attachments and particle draw state. They remain separate
  from Vulkan pipeline creation. No dark-terrain or directional-lightmap
  reference changed.
| OpenCE lighting | The [modern-lighting port](https://github.com/OpenCommunityEdition/OpenCE/commit/07a00a1c4f) and [baked-sun preservation fix](https://github.com/OpenCommunityEdition/OpenCE/commit/328811c56d) operate in OpenCE's OpenGL shadow pass. Forerunner already resets BSP-local flare history on a successful BSP change and submits attached lights from interpolated markers, covering the main behavior of OpenCE's [flare reset](https://github.com/OpenCommunityEdition/OpenCE/commit/11fa733b9b) and [reversing-headlight fix](https://github.com/OpenCommunityEdition/OpenCE/commit/4f2ac5447b). OpenRemix has the previously integrated GoatH1 flashlight fix. |

- [GoatH1 wide-view near-plane fix](https://github.com/OpenH1/goath1/commit/561a0ebd15) is integrated in `4fed274d1c` in the shared camera frusta. Forerunner already uploads MCC cubes, volumes and palette textures through its native upload paths, so GoatH1's [MCC texture bridge workaround](https://github.com/OpenH1/goath1/commit/1d29ee1fef) is unnecessary here. The [soft-particle fix](https://github.com/OpenH1/goath1/commit/a4361488179ecbbf30d28c1790f48adec7deeca2) targets GoatH1's Vulkan effects pass.

The Ice Fields BSP 10 dark connector reproduces at a matched pose under
OpenGL, D3D11 and Vulkan. Native cache readback identifies the authored
lightmap pages for Spark's corridor bake. The standard-lightmap Zombie
Apocalypse reference and the OpenSauce directional fixture remain separate
gates. [Matched Classic evidence](TEST_EVIDENCE.md#ice-fields-corridor-interior-lightmap-comparison)

## Optional path tracing source audit

- [OpenH1 master at 1b00fcfb](https://github.com/OpenH1/goath1/blob/1b00fcfb1210cbed44e3495f6292a747ca2c6899/docs/rt-plan/4-path-tracing.md) documents an optional opaque path tracer sharing Halo material records, scene acceleration structures, native sky and lights, raster transparencies and the HUD. Its performance figures are targets and have no Forerunner measurement.
- [NVIDIA DXVK-Remix direct SDK](https://github.com/NVIDIAGameWorks/dxvk-remix/blob/c63f9dd9eb81e7351e4d5823882952e49753f4f5/documentation/RemixSDK.md) can accept camera, mesh, material, and light data without intercepting Forerunner's legacy draw calls. The zlib-licensed renderer's Windows SDK uses a versioned C interface in the runtime library and owns its acceleration structures. Review bundled binary terms separately. Compare a thin optional adapter over Forerunner's scene data with the native Vulkan path before deciding which renderer to ship.
- [TheGreatHMMMM's Halo compatibility mod](https://github.com/TheGreatHMMMM/halo-rtx-compat/tree/2eaf31db8a5580dd812a38649f153696a65523e3) targets the 2003 PC executable (GPL-3.0). Use it to compare Halo material and effects handling. The [Halo DXVK-Remix fork](https://github.com/TheGreatHMMMM/halo-dxvk-remix/tree/d35f037e463ca7bb17809f0e7764c4c151d5cf09) is zlib-licensed, and [OpenRemix](https://github.com/TheGreatHMMMM/OpenRemix/tree/13c3a1001be4d5eb40a8037c136ca6efca8461eb) offers a Remix API-compatible vendor-agnostic candidate under Apache-2.0. The pinned Windows exporter now has bounded native Vulkan acceptance for Ray and Path Tracing on an RTX 4070 Ti, as recorded below. Full Classic material parity, cross-vendor acceptance and regional resource budgets remain open.

### Direct integration decision

- First test the official Remix C SDK with one stock scene on Windows x64. Submit the resident render BSP and one native model, camera and light through the versioned API. Prove GPU-only output handoff into the existing compositor before adding another scene or shipping controls. The SDK exposes an external Vulkan swapchain path, but sharing images and synchronization with Forerunner's bgfx device is unproven. Its public API takes mesh data and instances and builds its own acceleration structures. The native Vulkan route is the one that can share Forerunner-owned structures when its render-geometry ray-tracing support exists. Keep the two paths on the same native geometry, material and light inputs. [Pinned SDK header](https://github.com/NVIDIAGameWorks/dxvk-remix/blob/c63f9dd9eb81e7351e4d5823882952e49753f4f5/public/include/remix/remix_c.h)
- Use the Halo PC compatibility mod as a fidelity reference for materials and effects. Its D3D9 proxy is tied to the PC executable. Keep the Halo DXVK fork as a comparison when the official SDK reproduces a Halo-specific gap. Test OpenRemix as the alternative provider if the official path cannot meet interop, licensing or device support. Its advertised cross-platform builds and vendor-agnostic design still need driver and API feature checks. OpenH1's native plan remains the fallback architecture, including shared render-geometry acceleration and native raster passes for unsupported effects. Its Metal proposal covers hybrid ray tracing. [OpenRemix platform notes](https://github.com/TheGreatHMMMM/OpenRemix/blob/13c3a1001be4d5eb40a8037c136ca6efca8461eb/docs/platforms.md)
- The Remix C header carries MIT terms and the DXVK-Remix source carries zlib terms. Check the exact runtime and third-party binary redistribution terms separately, especially optional NVIDIA AI components. Retain upstream notices and authorship for any actual reuse. [DXVK-Remix notices](https://github.com/NVIDIAGameWorks/dxvk-remix/blob/c63f9dd9eb81e7351e4d5823882952e49753f4f5/ThirdPartyLicenses.txt)
- Accept with identical native inputs in Classic, Hybrid and Path Traced, starting with native resolution and frame generation off. Record rendered FPS, median and 95th-percentile frame time, peak dedicated VRAM and system RAM, and repeated BSP transitions to check resource retirement. Compare sky and baked lighting mood, emissives, foliage cutouts, glass and water, decals and particles, weapon silhouettes and HUD. Test native and upscaled modes and denoiser settings independently. The Windows host enumerates an RTX 4070 Ti and AMD integrated graphics. Enumeration proves no backend support or performance. A second RT-capable vendor needs its own run. Missing capabilities must leave Classic and Hybrid playable. Publish only verified graphics settings and native-tag material overrides through Spark's existing discovery, launch and readback.

### Native direct SDK startup result

NVIDIA RTX Remix 1.6.1 x64 release archive SHA-256
`7dd1d44492a609050e44b0e3581cec31135d1ed88b4a91123b4faae91955716a`.
The packaged DLL `81b7c6407361d376ed9274f9c52f6de2b09dfcee385cd2c3e651baca538b0321`
reports `remix-main+5a7eec84`; the public release tree pins source
`0a6cd5b1ee814ec390c358e0c9c32ece8895ddc0`. Keep these identities separate.
The matching public 0.6.5 C SDK sample initialized against the package and
returned success from 120 direct Present calls at 800×450 on an RTX 4070 Ti.
It used NVIDIA's sample geometry and direct window presentation. The runtime
logged a shutdown warning about 41 device objects. Default crash reporting
initialized with no probe-specific settings file. No consent was granted.
Retained logs and package identity: `build/remix-1.6.1-direct-probe`.
The temporary download, expanded runtime and probe executable were removed.
[Official release](https://github.com/NVIDIAGameWorks/rtx-remix/releases/tag/remix-1.6.1)
· [Sample source](https://github.com/NVIDIAGameWorks/dxvk-remix/blob/0a6cd5b1ee814ec390c358e0c9c32ece8895ddc0/tests/rtx/apps/RemixAPI_C/remixapi_example_c.c)

The public implementation returns a raw image and two binary semaphores
owned by the Remix Vulkan device. Forerunner's independent bgfx device cannot
use those handles directly. The next interop test needs a supported
cross-device memory/synchronization export or shared device integration.
Reserve the provider choice until this path has evidence. This probe did
not load Halo geometry, verify compositor output or measure gameplay frame
times and memory. No provider, binary or Spark capability was added.
[External presenter source](https://github.com/NVIDIAGameWorks/dxvk-remix/blob/0a6cd5b1ee814ec390c358e0c9c32ece8895ddc0/src/d3d9/d3d9_swapchain_external.cpp)

**Native D3D11 sharing result.** The same pinned 1.6.1 package accepted a
caller-created DXVK D3D9Ex device and returned a handle for an 800×450 shared
render-target texture. DXVK reported that it could not write the shared
resource metadata, and a native hardware D3D11 device rejected
`OpenSharedResource` with `0x80070057`. No final-color copy or compositor
frame was verified. The public D3D9 texture code uses an opaque Vulkan Win32
KMT handle for this path. A different consumer must prove import of that
specific handle type and synchronization on the selected adapter, or use a
provider with explicit shared-device or external resource support. Do not
treat the returned handle alone as proof of compatibility. Evidence and
package identity are in `build/remix-1.6.1-shared-image`.
[Shared-texture source](https://github.com/NVIDIAGameWorks/dxvk-remix/blob/0a6cd5b1ee814ec390c358e0c9c32ece8895ddc0/src/d3d9/d3d9_common_texture.cpp)

**Windows Vulkan sharing result.** Native driver queries accept export and
import of the tested mutable BGRA8 opaque Win32 KMT image and a Win32 binary
semaphore on both the RTX 4070 Ti and AMD integrated adapter. On the RTX, a
producer and consumer on independent Vulkan logical devices shared a
32×32 image using that memory handle and an exported semaphore. The producer
released queue ownership to EXTERNAL and the consumer acquired it before
copying. A verification readback matched all 1,024 pixels. Logs are in
`build/vulkan-win32-image-preflight` and `build/vulkan-win32-image-roundtrip`.
This proves GPU/driver interop for an explicitly described allocation, not
a Remix frame or AMD path-tracing support. Vulkan requires the exporter's
allocation size and memory type for opaque handle imports. The official Remix
public handoff reviewed here supplies neither with its KMT handle and does
not supply compatible exported semaphore payloads for that texture.
[Win32 memory import specification](https://docs.vulkan.org/refpages/latest/refpages/source/VkImportMemoryWin32HandleInfoKHR.html)

OpenRemix already exposes a shared-frame contract with allocation size,
memory type, GPU UUID, and paired acquire/release semaphores. The pinned
implementation exports Linux file descriptors. Prefer a provider using that
existing synchronization contract for the first compositor integration.
On Windows evaluate adapting the same contract to Win32 external handles
using the verified transport above. Then submit an owned Halo BSP and model,
validate composition and compare gameplay frame times, memory and fidelity
against the stock paths before adding settings or Spark capability discovery.
[OpenRemix shared-frame API](https://github.com/TheGreatHMMMM/OpenRemix/blob/13c3a1001be4d5eb40a8037c136ca6efca8461eb/public/include/remix/remix_editor_ext.h)
· [OpenRemix implementation](https://github.com/TheGreatHMMMM/OpenRemix/blob/13c3a1001be4d5eb40a8037c136ca6efca8461eb/src/native/runtime/shared_frame.cpp)

**OpenRemix Windows exporter.** The [pinned provider patch](tools/openremix-patches/0001-export-shared-frames-on-win32.patch)
extends the existing headless frame allocator and queue synchronization.
The Windows ABI returns caller-owned opaque NT handles for the RGBA8
image and paired semaphores with allocation size, memory type and GPU UUID.
The Linux FD ABI remains intact. Patch application and Windows x64 syntax
checks passed on the pinned provider's `device.cpp`, `runtime.cpp`, and
`shared_frame.cpp` using their actual transitive headers. The matching NT
RGBA8 memory and semaphore transport passed a native RTX 4070 Ti pixel
round trip (1,024/1,024). Logs: `build/openremix-shared-frame-win32` and
`build/openremix-win32-transport-roundtrip`.

The same patch now links in one private native Windows build. Provider
`498d633959daff7cb66a9034c3e5e641f0b70c1b7cdcbe1a3f448f942df531a2`
rendered three successive path-traced frames of OpenRemix's upstream sample
at native 320×180 on the RTX 4070 Ti. An independent Vulkan device matched
the exported GPU UUID, imported the NT memory and both semaphore payloads,
then waited, acquired, copied for verification, released, and signaled each
frame. The initially blank frames preceded provider readiness. The provider
reported path tracing active on frames 9–11, with three different RGB
checksums from the imported image. Upscaling and denoising were disabled.
Evidence and the single incremental build are in `build/openremix-win64`
(`consumer-cold-start-runtime.log`). Next import these frames into the
Forerunner compositor and render Halo geometry; no Spark graphics capability
is advertised yet.

**Forerunner shared-frame import.** The Windows64 Vulkan build now includes
the native image importer and EXTERNAL queue ownership barriers. With the
same pinned OpenRemix provider, the native probe ran those functions on an
independent Vulkan device. It rejected mismatched GPU identity and allocation
size, imported the exact provider image, and acquired and released three
successive path-traced frames with distinct checksums. Evidence is in
`build/openremix-win64/consumer-forerunner-bridge-runtime.log`.
The Windows64 engine build `133B8775` initially linked the importer.

The next Windows64 build `C63CD3AC61D6AA8299FB82F6DF39C453D450D60250E920785B05A45AF2283419`
adds GPU-only transfer into a regular bgfx RGBA8 texture. The same-thread
Vulkan renderer waits on ready, copies, releases ownership and signals the
provider. A separate native Win32 window running the game's patched bgfx
library imported and copied three active OpenRemix sample frames with
different checksums from the bgfx-owned destination. Setup and warm-up
frames are recorded in `build/openremix-win64/consumer-bgfx-window-runtime.log`.
The probe used readback only to verify the GPU copy. Draw the resulting
texture through Forerunner's presenter with Halo geometry before exposing
the renderer option or Spark capabilities.

**Stock Halo geometry and camera.** Private Windows64 build
`639324A139D4E768E96A3BE846674D46F549EEFE46C7A607279E7A824BB612D0`
captured the loaded Xbox Blood Gulch render BSP and the same-tick raster
frame. The native map SHA-256 is
`50FE52406F075D975E24100A65B26FF696458023DD3509878953052AB0EF858F`.
The scene snapshot SHA-256 is
`D41DA4C4D917DF0C48A04E1D34D6DE5EA783A76C82C6187ACC3B8984FFC8EB13`.
The private adapter traced 5,503 triangles from 79 source material groups
at 640×480 and copied the result through bgfx Vulkan. The adapter converts
camera handedness and reverses triangle winding for the reflected basis.
The matched images show the same base entrance and canyon silhouette.
Evidence is in `build/native-bsp-pathtrace-stock-bloodgulch/window00684.bmp`,
`build/openremix-win64/native-bloodgulch-matched-handed-bgfx.bmp` and
`build/openremix-win64/consumer-native-bsp-matched-handed-runtime.log`.
The probe uses a neutral material and a test light with upscaling and
denoising disabled. Live in-game presentation, stock materials, lighting,
sky, dynamic objects, HUD composition, hardware coverage and real gameplay
frame time and memory measurements remain open. No renderer mode or Spark
capability is advertised from this probe.


**Native BSP material data.** The native scene visitor now supplies each
bounded material section directly from the loaded render BSP, including
the shader and permutation, the baked lightmap group and page, and both
UV sets. The stock Blood Gulch smoke run on Windows64 build `29972727`
matched all 79 material groups, 5,790 vertices and 5,503 triangles from
the earlier capture exactly. It also read 5,534 secondary UVs. The
snapshot SHA-256 is
`4f38e623f0c9a02c01e68692d9dac1e5907a72e2ba2a718d01be6dfde33e36ec`.
Evidence is in `build/native-bsp-pathtrace-stock-bloodgulch/process-lightmap-stream-one-player.log`
and the adjacent `data/bloodgulch-lightmaps.obj`. Provider-side material
uploads and live HUD composition are pending.


**Stock material upload.** Windows64 build `CC6DEF98` captured 25
distinct native bitmaps through Halo's texture cache and CPU sampler.
The stock Blood Gulch geometry and UVs match the earlier capture. The
private OpenRemix probe uploaded all 10 resolved base textures for the
35 supported environment material sections and used a neutral material
on the other 44 sections. Three active frames reached bgfx Vulkan with
different checksums. The reference view shows the original red-base
walls and cliff colors. The probe uses the same earlier camera and a
test light. It captures baked lightmap bitmaps, but their contribution
is pending, as are terrain detail layers, live HUD composition,
cross-hardware coverage and gameplay performance measurements.
Evidence is in `build/native-bsp-pathtrace-stock-bloodgulch/process-materials.log`,
`build/openremix-win64/consumer-native-bsp-matched-textured-runtime.log`
and `build/openremix-win64/native-bloodgulch-matched-textured-bgfx.bmp`.
No runtime renderer option or Spark capability has been released.

**Live in-game preview.** Windows64 build
`6328B8BBB4F043B899C3A153480EC8BFDD8577B7A905D66564CFE5AD97A28FB6`
submitted the resident Blood Gulch BSP, the current player camera and
native base textures straight to the pinned OpenRemix C SDK. Forerunner
copied the active Vulkan frame at an 800×600 render extent and drew the
native HUD afterward. The in-game view shows the traced canyon, weapon
reticle, ammo, shields and radar. The provider bound 35 of 79 material
sections and uploaded 5,505,024 bytes of decoded base textures. The other
sections used the neutral preview material. This is upload payload size,
separate from actual GPU memory use.
Evidence is in
`build/native-bsp-pathtrace-stock-bloodgulch/process-live-pathtrace-vulkan-textured.log`
and `live-pathtrace-vulkan-textured/window00146.bmp` beneath the same folder.
The screenshot SHA-256 is
`a12695d35872f9fbc15f485107e3cf57ff1f7188b08056fe65e04a89230d8c60`.

The preview is private and requires the pinned OpenRemix SDK include
directory during Windows64 Vulkan build configuration and an explicitly
selected trusted local DLL. Release builds need no provider dependency.
It currently replaces the raster world color behind the HUD, so the
sky, viewmodel, dynamic objects, transparencies, baked lighting and
terrain detail layers are missing or incomplete. It uses a test light
and native resolution with denoising disabled. An isolated scripted-look
run kept the HUD over the updated view, and a missing provider returned
to the native raster view with simulation continuing beyond tick 150.
Evidence is in `process-live-pathtrace-vulkan-motion.log` and
`process-live-pathtrace-missing-provider.log` beside the earlier log.
Alternate GPUs, motion fidelity, performance, VRAM usage, resize and
long-run acceptance remain separate gates for a supported mode. Latest,
Previous and Spark are unchanged.

**Native sky and first person.** Windows64 build
`E84F12A5E1CBE2071A17857B136811F660E5A5C2F66FB5B581B784AF71C7BB38`
keeps the original draw order. The preview uses the native first-person
stencil and far-depth coverage, painting the traced color only over
covered world pixels. Blood Gulch shows the stock sky, weapon, hands, ammo
display and HUD around the traced terrain. It was visually verified
with antialiasing off and with 2× MSAA. The viewmodel visibility setting
still hides the weapon over the traced scene. The final runtime log is
`build/native-bsp-pathtrace-stock-bloodgulch/process-live-pathtrace-vulkan-layer-verified.log`
and its visible frame is
`live-pathtrace-vulkan-layer-verified/window00156.bmp` in the same folder.
The sky is raster-composited. It still needs to illuminate the traced
world alongside the baked lightmaps and native lights. Dynamic scene
coverage and performance certification are still open.

**Authored outdoor lighting.** Windows64 preview build
`15E62ABE8152D7072366E5A441E9DEC6D657C335C676A210B62F20B63B6BF950`
uses the current native sky slot. It submits that sky's strongest outdoor
directional light and ambience to the pinned OpenRemix provider. Blood
Gulch's live sun direction was `(-0.754, -0.643, -0.133)` in provider
coordinates. Sidewinder used `(0.668, -0.438, 0.601)` on the preceding
integration build `594A3DB8`. Both showed visibly distinct traced lighting
with the native sky and first-person viewmodel. Chill Out stayed in
raster at its indoor spawn without a trace mesh upload in the final build.
Evidence is under `build/native-bsp-pathtrace-stock-bloodgulch` in
`process-live-pathtrace-authored-sky-*.log` and the adjacent capture folders.
Baked lighting, indoor clusters and the provider's single-sun limit remain
open. Sidewinder showed white scenery silhouettes at the sky edge where the
current depth-based composite needs a BSP coverage mask.
[Invader HEK sky tag layout](https://github.com/SnowyMouse/invader/blob/master/src/tag/hek/definition/sky.json)

**Opaque BSP coverage.** The private preview now composites over the visible
opaque foreground BSP depth owner. Native scenery, vehicles, sky, viewmodels,
and later transparency and decals keep their existing raster passes. In the
matched stock Sidewinder pair under `build/native-bsp-pathtrace-stock-bloodgulch`,
tree-trunk and Ghost pixel samples matched the native image exactly while the
snow showed traced lighting. The final Win64 executable
`5b63063e2ed96b4ba0ecef1a5b86c4f8daee4c2383482bb3221b7660245ba7ca`
also captured these elements with 2× MSAA in
`live-pathtrace-coverage-sidewinder-msaa/window00149.bmp`. These are private
renderer smoke checks. Dynamic objects still do not participate in traced
lighting, and baked indoor lighting, regional scenes and performance remain open.

**Native BSP emitters.** The private OpenRemix preview now sends opaque Halo
shader radiosity power and emitted RGB as material emission, with separate
material identities for shaders sharing a base texture. Stock Xbox Chill Out
`81819e9d7037a6b6c4e9a7472a431ebb53ed25ea00d8af634ac8384f1fe13d8b` on
Win64 `945fcefd8cd8fc3ea086f6e372b9213125751ff4d96e6b8369d3dcc7c146b264`
uploaded two emitting materials and drew with zero sun and sky ambient. At
the same spawn, the traced and Classic frames retain the same HUD and weapon.
The traced lighting is darker and noisier than the original. Logs and
`window00320.bmp` are under `build/native-bsp-pathtrace-stock-bloodgulch`,
in the `pathtrace-radiosity-chillout-{traced,raster}` trial sets. This does
not transfer baked irradiance or shader-animation masks. An indoor BSP with
no supported emitters still uses the native raster frame.

**Native-resolution sample budget.** Private Win64 preview
`91a8700dec8531a6193eb9ce43b989d5a1f1495e72957cd63dd725f6d8ceb3e9`
exposes `debug.pathtrace_samples` (1–16, default 1) through the existing
runtime config. It forwards the value to OpenRemix without changing native
resolution. The originally retained provider was configured with `nrd=false`.
NRD 4.18.0 carries a separate NVIDIA RTX SDK license. It remains disabled
pending license review and native validation.

Stock Chill Out at the same fixed spawn on Windows Vulkan, RTX 4070 Ti,
VSync off and a 200 FPS ceiling. FPS is the existing engine frame-time log
over eight steady-state seconds. Memory is Windows process dedicated GPU
usage (peak of six one-second samples), with working set recorded separately.
These private renderer runs do not cover combat, camera motion or simultaneous
regions. Four samples still leave visible noise.

| Resolution | Mode | Mean FPS | Median / p95 ms | Dedicated GPU MiB |
|---|---|---:|---:|---:|
| 800×600 | Classic | 200.0 | 5.000 / 5.019 | 422 |
| 800×600 | Traced, 1 sample | 199.6 | 4.991 / 5.406 | 1053 |
| 800×600 | Traced, 4 samples | 103.3 | 9.607 / 10.395 | 1110 |
| 1920×1080 | Classic | 200.0 | 5.000 / 5.006 | 471 |
| 1920×1080 | Traced, 1 sample | 48.3 | 16.050 / 40.479 | 1642 |
| 1920×1080 | Traced, 4 samples | 28.8 | 34.605 / 35.286 | 1696 |

Raw frame times, memory samples, logs and captures are retained under
`build/native-bsp-pathtrace-stock-bloodgulch` in the `pathtrace-performance-*`
trial sets. [Pinned NRD license](https://github.com/NVIDIA-RTX/NRD/blob/fca9486957dececb7a7d5b5646d0829c667a01cf/LICENSE.txt)

**Optional FSR 3.1.** The private OpenRemix preview accepts
`debug.pathtrace_fsr` with Off (default), Quality, Balanced or Performance.
It reuses OpenRemix's existing Vulkan FSR 3.1.4, verifies the active backend
and internal resolution with the provider's reconstruction diagnostics,
and composites the native weapon and HUD at output resolution. The existing
BSP upload generation is sent as the camera world epoch for temporal history.
The FidelityFX MIT notice is retained with the pinned provider dependency;
it must accompany any distribution of that provider.
[FidelityFX SDK license](https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK/blob/c6efa6bf7f2027b3ec94f28578bb5965eabb9e55/LICENSE.txt)

Same fixed stock Chill Out view, RTX 4070 Ti and 1920×1080 output, one
sample per pixel, denoising and frame generation off. First build
`d8036d6420dcb30e23a0a7d9ee2c5c84c2c16220deff5ec5a890ac9609848788`.
Frame times are engine submissions over eight steady-state seconds and
memory is peak sampled Windows process dedicated GPU usage. Captures,
frame times and memory logs are under `build/native-bsp-pathtrace-stock-bloodgulch`
in the `pathtrace-fsr-1080p-*` trial sets. FSR retained the HUD and weapon but
indoor sampling noise remains visible. This fixed view does not verify
motion, BSP-transition history, or another adapter.

| Mode | Internal resolution | FPS | Median / p95 ms | Dedicated GPU MiB |
|---|---:|---:|---:|---:|
| Off | 1920×1080 | 62.6 | 14.371 / 21.756 | 1696 |
| Quality | 1280×720 | 115.8 | 8.429 / 9.855 | 1485 |
| Balanced | 1129×635 | 141.3 | 7.026 / 7.767 | 1357 |
| Performance | 960×540 | 166.1 | 5.973 / 6.840 | 1329 |

Final executable
`eed25fb13921ed5bd70d23a7668cc1fb97ee34d591608d5ff10afc7ff2e6ae67`
reports reconstruction only after the traced backend becomes active. The
`pathtrace-fsr-final-*` native repeat verified Quality at 1280×720 and
confirmed that an invalid preference retains native 1920×1080 tracing.

**Native temporal filter.** The private preview's
`debug.pathtrace_temporal` setting defaults to OpenRemix's existing temporal
resolve. Off exposes raw native-resolution tracing. Stock Chill Out at
1080p on the RTX 4070 Ti reported 16 history frames with the filter active,
and zero in the raw run. NRD was inactive in both. In a matched wall crop,
mean adjacent-pixel luminance difference fell from 4.70 to 3.59 on a 0–255
scale. Grain remains visible. The raw cold run required about 12 seconds
of provider configuration preparation before the native trace became ready.

The rotating-camera harness on the same map verified FSR Quality at
1280×720 → 1920×1080 with the FSR resolve active and the native filter
inactive. It averaged 143 FPS in this scripted view, with the weapon and
HUD retained. This is same-BSP motion evidence. Cross-BSP history is open.
Private log and capture sets `pathtrace-temporal-*` are under
`build/native-bsp-pathtrace-stock-bloodgulch`. Filter and motion build
`520833e05a557688afaca42d1bda934dd08fba06dd48dabd8d9049046c4db3e4`.
Final raw build with provider status diagnostics
`137f11e9adc7881a04d6019039db4cf3c9834f5bf1f364523514b4734db6da18`.

**Adapter preflight.** Win64
`1efd81f8890d03d570c6ebc3779fddc433c48ff927d316aff481730dfdb03b12`
checks the provider's ray-tracing capability after device startup, before
exporting a shared image or uploading BSP assets. While the provider
prepares, the engine displays its native raster view. It still requires an
exact adapter UUID match before importing any provider GPU resource.

Stock Chill Out at 800×600, with process-local selection of each installed
Vulkan driver, imported successfully on both tested adapters. RTX 4070 Ti
activated the trace with 936 MiB peak process working set. AMD Radeon
integrated (1002:164e, driver 26.3.1) reported tracing capability and
continued raster gameplay through tick 1110, but did not activate tracing
within 44 seconds. Limiting the provider to one pipeline worker still
reached 19.5 GiB peak process working set. These are CPU working sets, not
dedicated GPU memory. AMD tracing is unverified and this configuration
fails the release resource check despite the positive capability bit.
The driver/compiler memory cause is unconfirmed. Native logs are in
`build/native-bsp-pathtrace-stock-bloodgulch/process-live-pathtrace-adapter-workers-*.log`.
A Vulkan device reporting the ray-tracing capability absent remains
untested.

**Camera and map history.** Win64
`fc03ac491d6066a6011b876c5d80ecf6ff6c13115c37c364ac4791dae0f24970`
passes native director cuts and sky changes to the provider as history
epochs. This covers bookmarks, camera-mode changes, restored games and
instant scripted cuts. A separate world epoch still identifies each BSP
upload. In the private native round trip log
`build/native-bsp-pathtrace-stock-bloodgulch/process-live-pathtrace-history-roundtrip.log`,
two Chill Out bookmark cuts kept world epoch 1 and advanced history to
2 and 3. Switching to Sidewinder and back to Chill Out re-uploaded 80
then 45 sections and advanced world epochs to 2 and 3. The provider
confirmed resets 1 through 5 in order. The bounded harness ended the
process after the console quit request failed to close it. The renderer
checks had already passed. This checks changing maps in one process.
A physical BSP seam and FSR history across that seam remain open.

**MegaWorld base textures.** The private preview now resolves MCC bitmap
identities through the same converted texture registry as the native
renderer and reuses its ARGB decoder, including DXT and BC7. The prior
Win64 preview displayed the released MegaWorld `fcfe9d44` spawn with zero
uploaded texture bytes. Win64
`e3984d6dbc22d3afd567804ce5d1d4fa96edeb8d5bec3500d65caaeb7708fdf4`
on the same map/receipt `d7c07e86` and BSP 0 uploaded 33,423,360 bytes
across 90 of 152 opaque sections and composited at the same player spawn.
The 32 MiB upload budget remains. Some surfaces still use fallback
materials, and this dark spawn is insufficient to accept visual fidelity.
Logs and matched screenshots are under `build/native-bsp-pathtrace-stock-bloodgulch`
in the `pathtrace-megaworld-released-{spawn,textured-final}` sets.
These are scripted startup renderer checks. Physical seam traversal and
matched lighting comparisons remain open.

**MegaWorld texture budget.** Win64
`593ad2131fc6d646ec2c248b3b2c5f4e377780f22a460eebba08b404cd1601b8`
preplans unique BSP textures and fits them using the map's authored mips.
On released `fcfe9d44` BSP 0, 54 textures used a coarser mip and 152/152
opaque sections bound textures within 33,423,360 bytes. The matched stock
Sidewinder control retained 80/80 textured sections and 8,650,752 bytes
with no mip reduction. The private Vulkan logs and views are in
`build/native-bsp-pathtrace-stock-bloodgulch`, trial sets
`pathtrace-megaworld-released-mip-final` and
`pathtrace-megaworld-stock-mip-control`. This measures coverage at the
tested BSPs. Visual quality and cross-BSP streaming costs remain open.

**Physical Infinity seam.** Win64
`4b9175e24be19e9cf7e0c9ebb7707b14555fcb8bdeeefdc807e0b7144002a7c1`
keeps the native frame and skips preview mesh and texture uploads in
a BSP with neither sky lighting nor a supported emitting shader. In a
private solo trial on the retained `9eb74c92` map and `f50dc937` receipt,
one setup placement preceded normal inputs for both legs of BSP 0→12→0.
The player kept full vitality. BSP 12 was the held foreground at tick 300.
BSP 0 held again at tick 600. FSR Quality resumed at 533×400 → 800×600,
all 149 opaque sections were textured again, and the provider confirmed
the new history epoch. The original dark tunnel remains visible in the
raster capture. This does not accept the old tunnel art, a traced
interior, the released map's geometry, or multiplayer. The log is
`build/native-bsp-pathtrace-stock-bloodgulch/process-live-pathtrace-megaworld-infinity-9eb74c92-fsr-return.log`.
Adjacent capture `window00904.bmp` is the tunnel and `window01667.bmp`
is the return outdoors.

**Released MegaWorld seam check.** The same preview executable also
passed BSP 0→12→0 on the released map `fcfe9d44` with receipt `d7c07e86`.
The private solo trial used one setup placement followed by normal
movement. Holds changed from BSP 0 at tick 150 to BSP 12 at tick 300 and
back to BSP 0 at tick 600. The weapons and shields stayed stable during
both switches. Halo's native lighting made the tunnel floor, walls and
ceiling visible. FSR Quality resumed outside at 533×400 → 800×600 with
history reset 5 and all 152 opaque sections textured. The process
exited normally. In `build/native-bsp-pathtrace-stock-bloodgulch`, see
`process-live-pathtrace-megaworld-infinity-release-fsr-return.log` and
the matching capture folder. `window01151.bmp` shows the tunnel and
`window01994.bmp` shows the traced return. This verifies local renderer
fallback and restoration on released content. Multiplayer and traced
indoor lighting remain open.

**Authored MCC mip chains.** Win64
`3db7b4ac47eb4942e121fb54256cd4c58f7436f47390ab35b4ec6fc79d075515`
uploads each affordable native 2D mip chain to OpenRemix and sets the
environment base sampler to linear filtering and repeat addressing. On the
released `fcfe9d44` Infinity round trip, both BSP 0 uploads bound 152/152
opaque sections with 802 mip levels in 33,552,448 bytes. The provider
used the native baked frame in BSP 12 and resumed FSR outside with fresh
history. The private log
`process-live-pathtrace-megaworld-infinity-release-mipchain-verified.log`
and matching captures are under `build/native-bsp-pathtrace-stock-bloodgulch`.
One initial setup placement was followed by movement inputs. The run
checks complete uploads and playback through the seam. Texture shimmer
and performance deltas remain unquantified.

**World Tracing in Settings.** Windows64 build
`f68f57dc38d56c8e4128432c50ac72f2c79f0881bce5d63a93e2f3bee0c3a00d`
uses the pinned OpenRemix Win32 provider `498d6339`. Select Vulkan in
Display → Rendering, then choose Ray Tracing or Path Tracing under
Display → Lighting → World Tracing. Off is the default. Ray Tracing uses
direct light and shadow rays. Path Tracing enables indirect bounces. Both
trace the opaque world and retain the native sky, weapon and HUD. FSR 3.1
is optional and native resolution is the default.

The normal Display menu saved Ray Tracing. Both modes composited in a
stock Blood Gulch match at 800×600 on an RTX 4070 Ti. The title screen
stayed raster. See `build/world-tracing-release-check` for the recorded
menu input, captures and runtime logs. This is a Windows Vulkan preview
for supported NVIDIA GPUs. Dynamic object lighting, baked-lightmap
fidelity, VR, split-screen and wider hardware coverage remain open.

Windows64 build `1713d483` restores the Renderer row by passing the
actual bgfx build flag to the menu compiler. The ordinary Settings menu
saved Vulkan and Path Tracing from an OpenGL start. After restart,
Blood Gulch used Vulkan and composited the traced world before the HUD.
Evidence is under `build/vulkan-settings-release-check`.

**Ultrawide tracing repair.** Win64 `a78e9ee1` shares the native raster
projection with OpenRemix and uses ray-traced primary visibility. Fixed
exposure, no provider bloom and two default samples reduce blown highlights
and grain. Stock Blood Gulch reproduced overlapping silhouettes on the old
build with and without FSR at 2560×1080, 8× MSAA and 80° FOV. In the repaired
captures the overlapping silhouettes are gone in the checked views. Fine
grain and missing baked-lightmap fidelity remain. Native-resolution and FSR
Quality captures and logs are in `build/tracing-ultrawide-{baseline,repair}`.

**Traced world materials and nearby lights.** Windows64 Latest
`988921ec` and OpenRemix `135d01a3` replace the previous combined texture
bake (`529b574e`) with separate authored base, detail and microdetail
sampling. Native local lights feed the traced world. Path Tracing emphasizes
diffuse bounce light with the same direct exposure as Ray Tracing.
[Material patch](tools/openremix-patches/0002-sample-authored-diffuse-detail-layers.patch)
· [Bounce patch](tools/openremix-patches/0003-control-diffuse-bounce-emphasis.patch).

On RTX 4070 Ti Vulkan at 1600×900 with FSR Quality, both matching stock
Blood Gulch views (`50fe5240`) restored visible fine terrain detail across
35 textured sections. A matched shadowed rock sample rose from 37.74 in
direct ray tracing to 52.44 in Path Tracing on an 8-bit luma scale. The
native flashlight raised nearby soil from 123.61 to 134.67 and back to
123.65. Evidence and exact hashes are in `build/bloodgulch-bounce-review`;
the source match is in `build/bloodgulch-material-match`. Bump, animated
materials, baked irradiance and dynamic model transport remain incomplete.

**Campaign tracing compatibility.** Windows64 Latest `0a0c7276` keeps
native lighting and visibility during campaign cinematics and in solo/co-op
clusters without authored outdoor lighting. Eligible gameplay still traces.
The retained OpenRemix provider `135d01a3` now uses four indirect bounces
and bounds rare bright samples. The private REBLUR SH build reduced grain
but dropped a 2560×1080 matched Blood Gulch view from about 92 to 52 FPS,
so this release retains the lighter pipeline.

Stock Pillar of Autumn launched from Campaign → Normal with the saved
Extraction setting enabled and no Extraction admission or prompt. The 343
Guilty Spark opening and The Library gameplay retained native lighting,
and 343 resumed path tracing as control returned in the swamp. The recorded
343 opening improved from about 29 to 96 FPS in that scripted window.
Evidence, frame times and exact map/runtime hashes are in
`build/campaign-dark-levels`. Full indoor path tracing and dynamic model
transport remain incomplete.

**Indoor world tracing.** Windows64 Latest `7458d437` with OpenRemix
`c7ab43f8` samples the original BSP lightmaps at their own chart coordinates
during primary ray shading. It retains authored static lighting and computes
live direct light, shadow visibility and up to two indoor indirect bounces.
Already-baked energy is applied once. Empty local-light sets skip the
indirect estimator, and checkpoint rewind invalidates temporal history
while keeping the same BSP resources.
[Lightmap integration](tools/openremix-patches/0004-bridge-native-baked-irradiance.patch)
· [Indoor ray budget](tools/openremix-patches/0005-skip-empty-indoor-light-paths.patch).

The Pillar of Autumn cryo bay (178/178 opaque sections) averaged about
98 FPS and The Library (332/332) about 72 FPS in the recorded 10-second
windows at 2560×1080, FSR Quality, RTX 4070 Ti. The Library's normal
flashlight lit nearby ground, and turning and walking left the static
lighting stable. The trace retained the same mesh across cinematic skip.
Exact hashes, frame times and captures are in `build/indoor-pathtrace-qa`;
the outdoor Blood Gulch check is in `build/indoor-pathtrace-outdoor-control`.
Animated models and transparent effects still use their native passes.
Hardware and map coverage remain limited to verified runs.

**Live indoor fixtures.** Windows64 Latest `c9145340` with the same OpenRemix
`c7ab43f8` uses authored radiosity triangles as live area lights in Path
Tracing. The native atlas supplies most static fill because caches do not
retain individual fixture light contributions. BSPs without eligible metadata
or over the 512-triangle fixture budget keep their full bake. Two direct
samples, one indirect bounce and bounded light outliers reduce frame cost
and variance. Missing base mip chains are generated within the existing
texture budget without editing map assets.

Stock Chill Out (155 fixture triangles) averaged 90 FPS versus 58 prior,
and The Library (120 triangles) averaged 85 versus 72 in the respective
10-second windows at 2560×1080, FSR Quality, RTX 4070 Ti. Walking and camera
turns were exercised, and The Library flashlight still lit the adjacent
floor. Chill Out still has some grain. The exact reported cave seam and
broader map coverage remain unverified. Native captures and hashes are in
`build/pathtrace-fixture-light-qa`.

**Retained traced geometry.** Windows64 Latest `85d8da5f` registers each
resident BSP once with OpenRemix and reuses its static scene records until the
BSP retires. Legacy providers can still draw the mesh per frame. At 2560×1080
with FSR Quality on the RTX 4070 Ti, The Library's matched gameplay window
improved from 85 to 95 FPS. Chill Out's longer controlled pan stayed near
100 FPS on both builds, and its measured wall grain was unchanged. The Library
flashlight retained the same floor response. An alternate area-light sampling
budget increased grain in Chill Out and was discarded. Exact captures and
frame times are in `build/pathtrace-retained-bsp-qa`.

**Queued traced frames.** Windows64 Latest `652643a4` and OpenRemix
`ea19599d` submit the shared-frame handoff without a redundant CPU wait
after every traced frame. GPU ready and release semaphores still protect the
image. Legacy shared-frame consumers retain the synchronous contract. In
Chill Out at native 4K on an RTX 4070 Ti, matched camera pans improved from
27.2 to 28.7 FPS and from 37.8 to 35.4 ms at the 95th percentile. The exact
release pairing verified Path and Ray Tracing with FSR Quality at 2560×1080.
Alt+M starts with a clear view inside the local biped and draws the player
again from outside. Brief stalls during initial map and renderer setup
remain. Captures, timing and hashes are in `build/pathtrace-queued-qa`.

The restored Zombie Apocalypse comparison uses current
[GoatH1 LT2 source and design at 6a9a51f5](https://github.com/OpenH1/goath1/blob/6a9a51f56ea0f787ca42e804a376bac36a9e1e4c/docs/lt2.md)
as the feature reference. Its [MCC PBR integration](https://github.com/OpenH1/goath1/commit/2ab0d89294154a1dd34068851a7b82f09c65fff3)
feeds primary and secondary hit evaluation from the native model and
material passes. Forerunner's OpenRemix scene submission covers opaque BSP
materials and native emitters. Models, first-person weapons and transparent
effects still use native raster draws. Sharing the Demo's authored
irradiance in both tracing modes closes the dark-room regression on this
cache. Traced model geometry, material masks and imported normal/ORM maps
remain integration requirements. See [matched evidence](TEST_EVIDENCE.md#restored-zombie-apocalypse-traced-lightmaps).

## Implementation and acceptance boundaries

| Capability | Actual source examined | Current integration decision and evidence |
| --- | --- | --- |
| Classic simulation and independent rendering | `source/game/game_time.c`; `port/linux/src/port_config.c` (`display.interpolation`); `tools/windows_build.py` (`-ffp-contract=off`); vendored musl math | Retain 30 Hz behavior and stock options. OpenCE and Fractum Windows x86 candidates compiled and ran local Blood Gulch player ticks. Full campaign/physics/rendering acceptance remains open. |
| Multiplayer, co-op, dedicated servers | `network_distributed.c`, `network_actors.c`, `network_coop.c`, `network_rules.c`, `server_*.c`; `halo_port_limits.h` | Retain host authority and existing per-peer serializers. Capacity is 128 players/machines in source; a 128-player session has not been demonstrated. Cross-play requires its own native gate. |
| Infection and conventional extra modes | `port/linux/game/infection.c`, `game_modes.c`, `gun_game.c` | Retain the inherited modes. Two verified native clients pass one Longest Infection match: normal movement/skull melee, conversion, zombie victory, lobby return and fresh next countdown (`build/native-infection-longest-complete/result.json`). Human timeout victory, other maps/modes/platforms and human acceptance remain open. |
| Xbox, PC, CE, HaloMD, MCC assets | `map_families.c`, `ce_*.c`, `mcc_*.c`, `steam_workshop.c`; `docs/mcc_maps.md` | Preserve distinct loaders/resource ownership. Xbox smoke tests do not establish CE or MCC fidelity. Workshop parser fix imported; broader format/gameplay testing remains open. |
| Forge and live object editing | Faber `port/forge/src/forge_3d_mode.c`, `forge_network.c`, `forge_hooks.c`; build-time symbol replacement | Faber's separate implementation remains an upstream reference. Forerunner's existing native Forge and Spark HMV file exchange passed one fixed object, two-peer placement, Undo/Redo and round-trip readback. Multi-object authoring, live dependency transfer and that upstream wire mode remain open. |
| Firefight | Faber `firefight.c`, `firefight_spawner.c`, `firefight_generators.c`, `firefight_stats.c`, `firefight_network.c`; Forerunner `coop_enemies.c` and native callbacks | Faber-derived actor/wave handling extends existing co-op. Bounded two-account native combat, resupply, healthy paid respawn, victory, defeat/loss, lobby return and restart pass in the current master checkpoint. Authored HaloScript encounters keep the separate finite director OFF. Other content/rules/platforms and human acceptance remain open; no foreign native-struct packet was imported. |
| Extraction and AI zombie survival | No corresponding native mode found in the reviewed foundation/Faber trees; Forerunner `extraction.c`, `gear.c`, existing native inventory/HaloScript/AI/transport | Shared authoritative gear and Extraction are implemented. Two verified clients in separate squads pass an owned native combat/loot/physical Spirit evacuation/independent banking/hub exit/same-ID redeployment slice. The separate original and Enhanced Zombie Apocalypse loops have bounded cooperative gameplay evidence on their respective caches. The complete Spark Black Echo mission, combined two-faction transport, original Demo parity, and larger squads/platforms remain open. |
| Vulkan/Metal | Inherited `tools/bgfx_build.py`, `port/linux/src/d3d8_bgfx.inl`; OpenH1 host renderers | Keep existing optional bgfx path before replacing stable rendering. Windows64 has bounded OpenGL, D3D11 and Vulkan gameplay evidence. Physical Windows SteamVR OpenXR also passed on the recorded Vive setup. Other backend and platform acceptance remains open. |
| OpenXR, tracked input, hand interaction | OpenH1 `port/linux/host/host_vr.c`, `port/linux/src/vr.c`, `port/linux/game/vr_*.c`; Forerunner `vr_render.c`, `xinput_sdl.c`, `win32_openxr.c` | Optional Windows64 OpenXR uses bgfx/Vulkan, native stereo and aim, handed inputs and PTT. Offered-weapon pickup and two-handed bracing adapt OpenH1 `baed7757`. GoatH1 `28f7932d` supplies holster draw reach, thresholds and cue. Forerunner feeds its native inventory rotation and retains button switching. Input/stereo fixtures and XR-off LAN pass. The earlier physical Vive HMD with Index controllers passed local menu, stereo, locomotion, aim and fire. Stock A30 passed automated mixed SteamVR/desktop LAN. Physical interaction and two tracked peers remain open. |

GoatH1 direct source comparison at `28f7932d41f377c666356ee811639ffb9936d114`:

- `vr_reload.c` and `vr.c` supply the pouch, grip latch, tracked magazine
  and tube insertion, haptics and bounded native reload request. Forerunner
  adapts those through `vr.manual_reload` and the native input and animation
  path used by GoatH1 clients. This keeps native ammunition authority for
  solo, host and guest. Forerunner now poses the model magazine subtree
  during manual reload. Shell-by-shell input remains upstream.
- `vr_holster.c` draws the first-person stowed models. The reach-to-draw
  input is integrated here. The first-person holster visuals remain open.
- `vr_aim.c`, `vr_scope.c`, `vr_grab.c` and `vr.c` cover eye-aligned scopes,
  hand grip, two-hand handling, snap turning, posture and room-scale
  movement. Forerunner has tracked aim, snap turning, native stick
  locomotion/interact, grip pickup and bracing. Optional physical crouch
  adapts GoatH1's standing threshold and native crouch camera compensation.
  Room motion and eye-aligned scopes remain upstream.
- `vr_hands.c::hands_learn` identifies the native wrist and finger nodes and
  distinguishes arms from weapon geometry. `vr_hands_pose` follows the
  support controller and blends back onto the foregrip. `left_fingers_free`
  curls the fingers from the squeeze action. Forerunner has the upstream
  pose-mirroring pass, two-hand aim blend and independent support pose
  with reach and finger curl (316c79c31d). The stock fallback uses grip and trigger
  actions for curl. Forerunner also consumes available XR_EXT_hand_tracking
  joints per finger, falling back independently for missing joints.
- `vr_vehicle.c`, `vr_cabin.c` and `vr_seat.c` provide tracked vehicle
  grips, steering and cabin poses. Forerunner uses native seated controls.
- Public head review found VR on `master`. The checked
  `input-held-one-source` and `mac-input-wait` branch tips address keyboard or
  queue timing. `vk-serial-hang-fixes` and `vk-gpu-hold` touch GoatH1's
  standalone Vulkan LT2/RT resources. `report-hitch-times` aligns report
  timestamps. These changes supply no replacement for the bgfx/OpenXR frame
  loop. Headset timing still requires measurement.
- GoatH1 suggests Touch and Steam Frame and can use runtime remapping. The
  existing Forerunner adapter suggests explicit Index and Touch profiles. It
  now also includes Khronos Vive wand paths and maps the pad to the same
  native actions. Physical wand and Quest Touch acceptance remain open.
| Audio, HUD, input | Inherited SDL3 platform/audio/input and HUD modules | Retain existing implementations and artwork notices. Headless dummy-audio runs prove no audible/spatial audio result. |
| Recording and replay | Inherited `network_recording.c`, `guide_record.c`; Fractum viewer/service code | Existing private HREC camera capture and native Camera Review have gameplay evidence, and the local browser viewer played and exported an actual camera take. Historical actor/effect replay, campaign-native recording and a complete creator round trip remain open. |
| Spark adapter and MegaWorld | Forerunner `server_mode.c` capability contract v1, `tools/spark_runtime.py` reference client and native regional transfer code. Spark authors and compiles the connections. | Read-only discovery verified on Win64. Latest ships the ground preview. Private builds have native walking and banking evidence on specific map hashes. Regional transfer log context is implemented, discoverable and verified during native foot crossings at both repaired seams in the private Win64 build. The retained Death Island bridge passed one native independent-BSP Warthog round trip on LAN. The sealed 14-BSP candidate also passed a bounded BSP 0 to 12 Warthog round trip. The pine obstruction, full-width geometry, connected 19-region world, persistent AI and complete editor workflow remain open. |

### LivingFray HaloCEVR interaction comparison

[Source snapshot](https://github.com/LivingFray/HaloCEVR/tree/18603218f96e9c31f887c069c1a112fe1edb943a)
reviewed for behavior only. No project license found at that revision. No
code, bindings, assets, DLL hooks, OpenVR or D3D9 dependencies imported.

| HaloCEVR advertised feature | Forerunner Windows OpenXR behavior through `a1ed8659fa` |
| --- | --- |
| Controller rotation aim | HAND 3DOF keeps gun position visual and uses the native eye for shots. |
| Rotation-only view | Aim → PAD 3DOF fixes the head midpoint at native eye height while keeping stereo. |
| 6DoF synchronized stereo | Vulkan eye targets use each eye's tracked pose and asymmetric projection. Standing mode uses STAGE when available. Seated and LOCAL fallback recenter to the native eye height. Physical room walking does not translate the collision capsule. |
| Tracked controllers | Vive, Index and Touch bindings, tracked grip and aim poses, finger curls when supplied. Independent support hand with grip, shot and hit feedback. |
| 6DoF weapon aiming | Controller aim uses the dominant pose and native line tests. Floating hands are the default. Optional animated arms and hand-relative walking are separate. |
| 6DoF grenade aiming | Set Tracking → Grenade Aim to Free Hand. Local play uses the free hand’s position and direction at release. Network play sends direction through native facing during wind-up and in-hand states. The host retains the native origin. Invalid poses, blocked reach and occupied hands keep normal aim. Network timing needs live validation. |
| Picture-in-picture scope | Experimental Zoom Window draws one additional native zoomed view into both eyes while in view. It shares the existing desktop target, supports direct and MSAA paths and falls back to native zoom outside the binocular area. The zoom pass keeps the sight artwork and leaves ammunition, grenades and general HUD to the eyes. Aim placement uses HUD Depth. Weapon placement projects a tracked sight from each eye independently. Aim and Sights exposes pistol, sniper and rocket placement. Physical alignment remains open. |
| Two-handed aiming | Reach the authored grip or support region on eligible long guns. Squeeze the free hand, release and regrip. Tracking also offers toggle grip. Gesture Tuning sets generic Brace Reach. |
| Rebinding and left-handed preset | Choose dominant hand and stick side independently. Buttons assigns each of four physical face buttons and two stick clicks to Jump, Switch, Use, Reload, Melee, Zoom, Crouch, Light, Grenade Type or Off. Grenade Type cycles the selected type without throwing. Menu navigation stays fixed. Triggers and every runtime-specific chord are not independently remappable in game. |
| Motion melee | Opt in under Hands. Either-hand mode also accepts the free grip. Set each controller’s minimum speed in Gesture Tuning. Tracking loss, push-to-talk, bracing and reload suppress competing gestures. Halo resolves the native action from player aim. |
| Flashlight gesture | With Head Flashlight on, bring the selected grip near the visor without touching it, then move it away to rearm. Auto follows the free hand. |
| Motion crouching | Enable Physical Crouch and choose Crouch Drop in Tracking. Rise above the 80% release threshold to stop crouching. |
| Shoulder holsters | A steady grip near the next carried item's authored back or hip socket requests Halo's normal switch. No extra inventory slots. Gesture Tuning adjusts each hand’s range and draw location. |
| Swapping weapons between hands | Enable Switch Hands. Bring grips within Hand Swap Range (default 20 cm), release triggers, squeeze the free grip and click its stick. Release all controls to resume. The active hand changes for this session. Pause and voice retain priority. |
| Detached UI | Menus and Guide-captured panels use an adjustable OpenXR quad or optional cylinder. Native mouse targets support optional controller pointing. Cinematics use the quad. In-game readouts use per-eye sizing, convergence and optional vertex curvature in the eye pass. They do not use an independent compositor layer. |
| Floating crosshair | Per-eye unzoomed world hit projection with optional depth cap, hide and size control. |
| Controller rotation and smooth turning | Controller Fit in Hands adjusts pitch, yaw and roll for either physical weapon hand. Smooth Turn Speed scales tracked stick turning. No raw tracking translation or pointer remap. |
| Rotation-only aiming preferences | Hand 3DOF has separate unzoomed smoothing and zoom window size. Both inherit the existing values by default. |
| Joystick vehicle steering | Native sticks, separate turn and look multipliers, seated head marker and native seat offers. |
| Desktop mirror | Select Left Eye, Right Eye or Menus Only under Buttons. |

Use **Settings → Virtual Reality**. **Hands** controls tracked interactions,
**Tracking** controls gestures, movement, vehicle rates, crosshair and depth,
and **Buttons** controls bindings, mirror, panel width, curvature and zoom inset.
Find Melee Hand in **Hands** and Zoom Smoothing in **Aim and Sights**.
Save changes on each page. The default controller layout keeps Jump on left
primary, Switch on left secondary, Use on right primary and Reload on right
secondary. On Vive wands, click the upper or lower pad for primary or
secondary. Click the centre for a stick press. Enable Manual Reload to use
Reload for ejection. Restart after
changing headset activation or resolution.

[OpenH1 scope reference](https://github.com/OpenH1/goath1/blob/6a9a51f56ea0f787ca42e804a376bac36a9e1e4c/port/linux/game/vr_scope.c)
informed the shared zoom view. Forerunner uses its own native render window and
bgfx copy path. See `vr_render.c`, `xinput_sdl.c`, `win32_openxr.c`,
`d3d8_bgfx.inl` and the [focused evidence](TEST_EVIDENCE.md#openxr-controller-and-display-options).
These are feature-level counterparts. The original mod's complete configuration
surface, including individual 3DoF scope scaling and custom OpenVR
action files, is outside this test result.

### Standalone co-op and VR comparison, 12 December

| Pinned source and license | Forerunner decision |
| --- | --- |
| [DecompRemix VR f9ef816e](https://github.com/moistman42069/HaloCE-DecompRemix-VR-PC-Android/tree/f9ef816e9a15d94070b4c8f62a616436f8eb8349/port/linux/game), AGPLv3 license | `vr_manual_reload.c` requires release after tracking loss. Apply that principle to stick remapping with the existing OpenXR snap-turn pattern. Its `network_vr_pose.c` has a separate capability exchange and joint layout. Retain Forerunner pose negotiation. |
| [MCCVR 8d675cf8](https://github.com/MOTYSHIZ/MCCVR-Halo-Build/tree/8d675cf87181b0e1f353bddbec21b22adb762fba), MIT with authorship note | `native_vr_actions.cpp` relies on MCC-specific runtime addresses and profile layouts. Keep native OpenXR actions and the Halo input path. |
| [Halo2 VR fd000990](https://github.com/Rankiseth/halo2-vr/tree/fd000990555922d8d7d155f89a77fcbb908d28b9) | Bindings documentation and posters only. No reusable dual-wield implementation or project license found. |
| [Coop Evolved 2af1075f](https://github.com/Sledmine/coop-evolved/tree/2af1075fb1dacf16118404914fa20bd3ee7965c2), GPLv3 license | Balltze/Blam Lua gameplay integration. No project license found for [Mimic ccf2c0f9](https://github.com/Sledmine/mimic/tree/ccf2c0f9ad947931090418e599ee115014852474). The loaded-peer event and campaign checkpoint cache already exist in Forerunner. |

No code or assets imported from these candidates.

### Authored seats and campaign checkpoint reuse

- Chupathingy [42c3d356](https://github.com/ChupathingyCE/chupathingyce/commit/42c3d35644)
  and [deafaad4](https://github.com/ChupathingyCE/chupathingyce/commit/deafaad452)
  are already adapted through Forerunner's native co-op pause menu in
  a20be535ba. Keep the Forerunner mode-ownership gate for Extraction and
  Firefight. The OpenCE lineage also supplies the skippable-cinematic
  save arbitration integrated in 4c6fb66a74.
- OpenSauce's [unit extension contract](https://github.com/MirisWisdom/OpenSauce/wiki/Doc_Halo1_UnitExtensions)
  attaches a boarder to a native seat, targets another seat, and declares
  effects at authored animation keyframes. Chupathingy
  [c6ed42bf](https://github.com/ChupathingyCE/chupathingyce/commit/c6ed42bf42)
  retains seat extensions and
  [2cc966df](https://github.com/ChupathingyCE/chupathingyce/commit/2cc966dfb2)
  retains boarding and ejection animations. The nearby Delta gate concerns
  biped seats. The adaptation relies on the OpenSauce loader and schemas.
  Forerunner still refuses memory-upgrade caches. Select a reviewed asset and
  compatible admission boundary before offering this workflow in Spark.
  [Upstream release scope](https://github.com/ChupathingyCE/chupathingyce/releases/tag/v0.9.2c).
- No compatible dual-wield or allied weapon exchange implementation was
  identified in the inspected upstream inventory and interaction paths.
  Forerunner now supports opt-in allied exchange through its existing
  held-action offer, native inventory and weapon ready transition.
  [Verification](TEST_EVIDENCE.md#native-allied-weapon-exchange).
- Chupathingy [fb4c3252](https://github.com/ChupathingyCE/chupathingyce/commit/fb4c3252d95162f9316088a16ca4e9866b4e8d82)
  supplies the wind-palette transition fix now integrated in Forerunner.
  A new BSP can have fewer palette entries or an entry with no wind tag.
  Pending the next wind tick, those cases return still air through the
  native sampler.
- OpenCE [8bc7401d](https://github.com/OpenCommunityEdition/OpenCE/commit/8bc7401d7e4b06b03b5090a2f54e84ff537b5400)
  supplies the current-weapon parent check now integrated in
  `unit_ready_desired_weapon`. Retaining a stale slot can no longer stow a
  rifle the host has dropped or transferred. The upstream fault controls and
  native LAN regression are in the [test evidence](TEST_EVIDENCE.md#current-weapon-ownership-during-a-co-op-switch).
- OpenCE [cbb69c69](https://github.com/OpenCommunityEdition/OpenCE/commit/cbb69c6950fd153752a542b0caf5349c63c55328)
  supplies the client map disposal policy for rider ejection. The local
  adaptation resets the live client value when leaving the map and preserves
  the existing HaloScript restoration of saved settings for downloaded maps.

Recent gameplay deltas checked against those retained decisions:

| Reference | Status |
| --- | --- |
| [Chupathingy `ca96c447`](https://github.com/ChupathingyCE/chupathingyce/tree/ca96c4478f9a0cfdd8629bb8045a640d60b7728f) and [OpenSauce `d200c970`](https://github.com/MirisWisdom/OpenSauce/tree/d200c970c918921d40e9fb376ec685c77797c8b7) | Boarding and ejection require extension admission and the powered-seat/keyframe fixture. The existing first-person seat-camera interpolation, Jolt death handoff and player contacts are already integrated. OpenSauce's actor-transform weapon drop is a scripted transformation, separate from an allied equipment exchange. |
| [OpenCE-Faber `1473a9e7`](https://github.com/SutlabSol/OpenCE-Faber/commit/1473a9e7e7b4f08fca338771f7d884f1afa6f1f5) | Supplies `.yelo` discovery, a 64 MiB tag backing reservation and 64-bit resource spans. Its unit changes concern OpenSauce scripting and transforms. Chupathingy's `c6ed42bf` supplies seat access, host-owned boarding and keyframe actions, and `2cc966df` retains the 33-entry extended seat animation block. Integration requires the exact powered-seat fixture and resource layout from the Spark contract. |
| [Halo Content Evolved `fe1ca90f`](https://github.com/Watanoge/halo-content-evolved/commit/fe1ca90f28b011516852dfb4ef4414c80e9005e0) | Campaign loadout and skull changes use that fork's tag injector and randomizer. This is scripted loadout selection. No paired wield or allied exchange path was identified in this delta. |
| [GoatH1 `117dae21`](https://github.com/OpenH1/goath1/commit/117dae21aa9859f6adcafc72ae16c23f6859b5d4) | Held-weapon caster changes target LT2's visibility inputs. The current Forerunner OpenRemix and bgfx paths do not use that shader. |
| [GulchCE `1aed93d9`](https://github.com/chestahh/GulchCE/tree/1aed93d94a51ea75df35a600ed3e4081b3dcd7d9) and [OpenCE `d75a850e`](https://github.com/OpenCommunityEdition/OpenCE/tree/d75a850e1342ecfa7365fec55d383773cc3d4b30) | GulchCE's scripted rider pose delta exercises its reconciliation path. The published OpenCE effects changes include desktop flare batching, an additive particle lookup shortcut, and an empty sun-map clear optimization. The particle shortcut was subsequently adapted in 0ccaba7890 with local serialization. OpenCE 37a66aa5d7 targets modern_environment_gl.inl, absent from this renderer. |
| [DecompRemix VR `75112a07`](https://github.com/moistman42069/HaloCE-DecompRemix-VR-PC-Android/commit/75112a07a9f89b1fd3fe22535073bf6dc7735b80) | The native stowed-model draw overlaps the existing verified Forerunner third-person holster path. Keep the current mount, model markers and placement evidence. Physical hand interactions are part of the fork's VR implementation. |

## MegaWorld and authored gameplay upstream review

| Source reviewed | Reuse decision |
| --- | --- |
| [OpenH1 BSP cache at 4549a984](https://github.com/OpenH1/goath1/blob/4549a984dc3a87708c652a77b449af7731686e59/port/linux/game/structure_bsp_cache.c) | Keeps checked byte images by map checksum, file range and original address, with a 128 MiB cap and 32 entries. Restore writes one active window and uses bounded offset reads for inactive materials. Forerunner already reuses resident MCC geometry without copying or revalidation on a warm hit. Use the bounded-read approach where cold-load profiling shows repeated work in that loader. A copied image cannot serve as an independent physics scene. |
| [SutlabSol OpenCE-Forge at 084da2a6](https://github.com/SutlabSol/OpenCE-Forge/blob/084da2a60c9408b460575c95898511acb9d810c5/port/linux/game/forge_network.c) | Holds custom placement until its dependency arrives. The stream bounds offers and chunks, verifies the decompressed digest and schema, and heals placement/object update ordering for late joiners. Adapt that readiness and ordering behind existing Forerunner replication, retaining native HMV. The fork's separate wire protocol needs explicit compatibility. |
| [Watanoge Halo Content Evolved at 9c50f047](https://github.com/Watanoge/halo-content-evolved/tree/9c50f0472dcc17a09d97cc726f628d167eb58913) | Source still separates CE and MCC tag dependencies, native CE export and MCC package export, host Firefight objectives, Floodfection's rendered forms, and deterministic placement rolls after a seed is selected. Keep the feature-level reuse decisions below. [Milenko's merged Delta layout bridge](https://github.com/Watanoge/halo-content-evolved/pull/5) is a separate interoperability comparison with Forerunner's existing bridge. |

Spark can surface supported layouts, dependency profiles, objective roles and seed choices in its existing editors and export dialog. Forerunner owns cache admission, dependency readiness, authoritative objectives and replication. Each reviewed repository carries the AGPL v3 license. Preserve per-file authorship and notices when adapting source, and keep runtime code out of Spark's MIT editor.

## Halo Content Evolved at 61fd80aa

Source audit of [61fd80aafc3e1af551124516c4c6915cafd16511](https://github.com/Watanoge/halo-content-evolved/tree/61fd80aafc3e1af551124516c4c6915cafd16511).
Reuse individual implementations at the owning milestones. MegaWorld stays first.

| Capability | Upstream source finding | Forerunner and Spark handoff |
| --- | --- | --- |
| Native tag import | `port/linux/game/tag_import.c` queues selected roots, walks dependencies and admits loaded tags. Its donor path reads local Xbox v5 caches and compact packs, including compressed Xbox spans. | At the tag-loading milestone, compare the importer with our checked cache schemas and resource ownership. Preserve map, resource and root identity. Spark's current asset library selects an owned source and a root. Keep the loader in Forerunner. |
| Tag bundles and profiles | `docs/custom_edition_caches.md`, `docs/tag_injector.md`, `tag_bundle.c`, `tag_injector.c`, `mcc_tag_bundle.c`, and `port_tag_profiles.c` implement closure, schema validation, dependency bytes and persistent profile selections. CE uses its external resource maps. MCC has its own donor, texture and audio adapters. Import packs and profile `.tagbundle` files serve different paths. | Reuse the bundle reader/writer and validation in the runtime when adopted. Spark already extracts loose tags through `crates/spark-core/src/tag_exchange.rs`. Expose profile selection in the asset library and preserve creator/source/resource identities. Use a supported runtime operation or validated file exchange. Do not add a second bundle writer or profile database. |
| Forge injection | `port/forge/src/forge_runtime_tags.c` imports selected profiles into the Forge palette. `forge_network.c` supplies a separate live protocol. `forge_engine.h` selects Forge protocol `0x4777` at this pin. | Reuse compatible importer, catalog and ordering logic behind Forerunner's existing Forge/SparkLink interfaces. Keep HMV and the supported Mota sidecar path for base placements. Require dependency agreement before spawning imported tags, including on late join; accept a live operation only after a private mixed-runtime test. |
| Standalone map rebaking | `forge_cache_builder.c::forge_export_scenario_map` and `forge_export_mcc_scenario_map` emit native CE and MCC outputs. The MCC path writes a Forge map package and can still rely on the base MCC resource banks. Forge collects saved AI tags before export. | Use those writers where they fit the runtime Forge export milestone. Spark's existing Build & Playtest remains the authoring compiler and can validate a returned map identity, required resources and target support. Test CE and MCC separately. Preserve originals and do not assume a standalone map includes redistribution rights or every resource. |
| Firefight | `firefight.c`, `firefight_spawner.c`, `firefight_objectives.c`, `firefight_generators.c`, `firefight_network.c` and `forge_ai_routes.c` contain a director, lives, skull/vitality scaling, objective progress and authored routes. | Select compatible objective, wave and scaling code where the existing Forerunner director has a gap. Preserve native HaloScript ownership of authored encounters. Spark exposes supported variants, spawns, routes and objectives through its existing Firefight and scenario editors. |
| Floodfection | `infection.c` calls `floodfection_forms.c` for player-controlled infected forms. It blends Flood presentation from existing movement and melee state. | Partial CE integration 362b5b4bc1. Both map-resident forms rendered in two-client loopback Infection with third-person views. Custom biped animation paths supported. No donor pack, replicated initial-infected distinction or Spark UI claim. Zombie Apocalypse and Survival retain their separate mechanics. |
| Campaign randomizer | `randomizer.c` hooks native Xbox, CE and MCC load paths and selects tags for encounters and loadouts. It also exposes pools used by Firefight. | Reuse its reviewed pool selection and actor hooks through the native campaign lifecycle. Spark can author the eligible pool and launch a supported runtime configuration through Build & Playtest. Co-op must prove that the seed, selected content and replacements agree before gameplay. |
| Delta merge | [Milenko's merged client commit](https://github.com/Watanoge/halo-content-evolved/commit/ce9ea00a441275fc79a25058bc27df6ca1df5415) adds advert detection, a join mark and client HELLO/WELCOME/BYE via `network_delta.c` and the MIT `delta_ref.c/.h`. The game still uses the selected native protocol. | Keep Forerunner's existing Delta implementation. Compare reference behavior only where it fills a gap. Verify compatible ordinary joins separately from Forge/Firefight sessions. The merge alone establishes neither mode interoperability nor authenticated identities. |

**Xbox extraction.** The audited version-5 importer is a starting point for a
checked Xbox donor adapter, while the upstream profile export UI and
`tools/ce_tags.c` command cover CE/MCC workflows and CE bundles, respectively.
Spark already discovers
Xbox sources and routes selected tags through its Invader extraction workflow.
First read back one owned v5 weapon with dependencies through that workflow.
Where the toolchain misses a required Xbox resource, reuse the donor header
and inflate logic with the bundle schema walker. Verify compressed and
uncompressed input, tag bounds, bitmap/model/sound resources and unchanged
source hashes. Record capability separately for each cache family.

**License boundary.** This pin's root license and Forerunner's are AGPLv3.
Retain WataNoge, Mota/Faber and other authors' notices and relevant history
when adapting their actual code. The separately marked reference files retain
Milenko x Horrible Dev's MIT notice and the supplied `LICENSES/MIT.txt`.
Spark remains MIT and can drive the separately built runtime or consume data
through its existing interfaces. Keep AGPL engine implementations out of
Spark's MIT source tree. Tag provenance and permission to distribute assets
remain separate requirements. This was source inspection only.

## Licensing and repository rules

Mota's 14 November community lead identifies Watanoge's Forge/Firefight additions
and describes Mota's newer streaming-tag/placement-sidecar work. The inspected
Watanoge snapshot credits Mota and contains `port/forge/src/forge_runtime_tags.c`,
`forge_network.c`, `forge_cache_builder.c` and `port/linux/game/firefight*.c`.
Its documented pack path imports tags on demand, preloads network actors in
matching order, and its saved-map reader also reads placement text from a CE
cache trailer. Mota subsequently supplied his separate OpenCE-Forge main branch;
its sidecar reader/writer and format are now identified in the existing Spark
contract. Watanoge's Forge session selects a distinct network version and uses
fork-specific messages; CE-file loading alone is not live Forge/Firefight
protocol compatibility. `port/linux/TAG_INJECTION.md` requires matching import
roots/order and locally available packs across peers. Our existing `mods.c`
is visual-only replacement, not gameplay-tag admission. No upstream code was
imported or executed in this audit. Follow the existing Spark contract before
adding a placement-file reader; preserve original maps and locally owned data.

Mota's later update refreshed the pin to `91099ce3` (2.10.11). Its Forge-specific
changes cover client-to-host compressed bundle retention/re-serving, held-object
slot mapping, missing-tag cache handling, reliable backlog pacing and MCC preview
decode bounds/swizzle output. Those modules are absent here; do not import a
second editor/preview layer or call them accepted Forerunner capabilities.
The compatible OpenCE map-transfer commits already present in local object
history were cherry-picked with `-x`: `ebfa05b7` and its required slow-peer
follow-up `796df195`. No fetch/remotes/branch changes were needed. Requests stay
within existing wire limits (eight host, two peer, 32 in flight); transfer
arithmetic uses 64-bit intermediates and catalog streams close each serving
frame. Forerunner's additional status caller now shares the same rate helper.
The upstream author reports its own tests in commit messages; **no Forerunner
tests, builds or launches ran**, and all local behavior/performance is UNVERIFIED.

Campaign/co-op source from that same pin now also reuses `ac152e44`, `8c70e633`,
`511da10e`, `8903981f` and `958cd833` via `cherry-pick -x`, retaining bnunu's and
chestahh's authorship. Native unattended scripted cameras, old-server fallback
and owning-thread/campaign destination handling share existing engine systems.
Local adaptation uses Forerunner's CE map families, preserves MCC order/menu and
mode safeguards, clears pending destinations through native restore/lifecycle
hooks and retains reduced-feature stubs. Source only, UNVERIFIED; upstream
validation is not local acceptance and no network version/capability changed.

Voice audit (owner-requested, source only): native desktop Chupathingy voice is
already connected through `voice_game.c`, Delta Peer, `voice.c`/Opus and
`dsound_voice_*` in the existing Halo mixer. Host proximity routing admits nearby
enemies as well as teammates; team/party radio is global within the session.
Range, PTT, open-mic opt-in, mute and channel/master volumes already exist.
Capture defaults off and uses SDL recording-device selection on Windows; no
Vive/Meta microphone SDK or second VOIP implementation is needed for that path.
None of this source inspection proves current audio or headset gameplay.

Outstanding connections: the cross-session `voice_game_set_party_path` interface
has no external caller, and `docs/delta.md` still marks the OpenCE/Delta voice
bridge planned. Proximity streams use Halo's 3D/HRTF mixer, but do not acquire
portal/collision occlusion from the native sound-source path. Host routing uses
world positions and one primary player per machine, not a region audio context.
New UNVERIFIED source converts proximity voice through the native listener
matrix before Halo/DirectSound playback, instead of passing world coordinates
to the canonical-origin mixer. Optional OpenXR builds derive a centered listener
from the actual eye cameras before their single sound pass, with native acoustic
location lookup and stale/invalid fallback. Multi-region cave/tunnel acoustics,
VR PTT ergonomics and actual Windows headset capture remain unverified/open.

Focused Forerunner source repair keeps an unavailable explicitly named microphone
closed instead of substituting the system mic. Mode/device changes close old
capture and discard buffered/encoded voice and encoder history. Existing settings
and codec/network framing are retained; hardware/privacy transitions are untested.

The combined foundation uses [AGPL-3.0-or-later](LICENSE), retaining
Chupathingy's [GPL-3.0-or-later notices](LICENSE.GPL-3.0). This is inherited work;
its authorship/history must remain intact. OpenCE, Faber, OpenH1, GulchCE, and the
PS4 repository carry AGPL notices at the inspected snapshots. Damnation's root
`LICENSE.md` is CC0; imported and third-party files still need individual review.

Read each candidate's agent/contribution guidance before adapting it. Keep
third-party versions, checksums, notices, fonts, and art credits. OpenH1's
`port/assets/hud/NOTICE.md` explicitly places Aerocatia/Jessie art outside its
engine license. Console SDK permissions do not grant rights to SDK/game assets.
No proprietary game data belongs in this repository or release packages.

Future integration uses source comparisons and small author-preserving commits.
No public release, push, or upstream submission is authorized by this ledger.


Graphics parity review, 15 November 2026: retain compatible options from every
reviewed fork using the existing setting/menu/render paths. Names alone do not
establish parity: Chupathingy's FOV defaults/units differ, while OpenCE/Fractum
display declarations already overlap the foundation. OpenH1 `baed7757` contains
actual Vulkan ray-query AO (`xgpu_vulkan_rt.c`), world SDF/object-proxy occlusion,
enhanced dynamic lights, per-pixel lighting, HDR controls and projection/view
options. Its ray-traced mode covers ambient occlusion; full path-traced global
illumination is not established. These paths are NOT imported merely by recording
them. The owner's subsequent Universal Halo Graphics directive authorizes the
shared-renderer AO extension. A second OpenH1 renderer remains outside that scope.

Faber shadow-budget reuse adapts SutlabSol/OpenCE-Faber commit
`d67d7922a96e9a24e16cbbe4015c3fe8abc1473f`,
`source/render/render_objects.c`, under AGPL-3.0-or-later. The original
screen-size ranking/fade behavior is retained in Forerunner's native shadow
path, with stock-off default, bounded history, map reset and one shared
per-window threshold per frame for stereo passes. Existing generated graphics
menus expose it. Focused/native evidence is in TEST_EVIDENCE.md; this is not
measured large-horde performance or physical VR acceptance.

## Universal graphics source audit, 15 November 2026

Current local source and retained Git objects were read directly, without a
second checkout. OpenCE `1519c65f` declares 62 `display.*` settings and Fractum
`eae91445` 127: every declaration is present locally. Chupathingy `78d28a70`
declares 93; its three differently named FOV/reticle controls require semantic
mapping, not blind aliases. OpenH1 `baed7757` declares 83, of which 36 names are
absent locally; their capabilities are classified below. Declaration counts
include UI options and prove no renderer behavior. Local source now declares 140
display settings; `graphics.preset` is a computed menu action, not another one.
Their `port_config.c` files were also read through GitHub at the existing pins:
Faber `e4ffe0fe` (blob `b30f66dd0a73b5888723021d48ccdfabee019c9d`),
OpenCE-Forge `91099ce3` (`163da52b5e9c991ba9494340a7250f94b6c638fb`),
and GulchCE `66b4df0b` (`ff81603972d3dae67ed8486a28fc5b99b58ea816`).
They declare 64, 62 and 86 distinct display names respectively. All Forge
names and 63 Faber names exist locally; Faber's `xbox_buttons` is addressed
below. Twelve GulchCE effect names now connect to the inherited effects through
Custom; its fourteen remaining absent names are classified below. Same-name
presence does not establish full consumer/default parity. Their old boolean
`match_timer` differs from Forerunner's string-valued clock selection.
No checkout or upstream/Spark file was created/changed. Earlier provenance-query
lazy fetch attempts were stopped; these reads did not fetch local Git objects.

Implemented means a connected source consumer; verification remains a separate
column. Partially implemented identifies actual backend/semantic gaps. Missing
means no connected equivalent. Unsupported means unavailable on the named current
backend. Unverified means the required current source or execution is unavailable.

| Graphics capability/options | Source classification and current consumer | Verification/remaining work |
| --- | --- | --- |
| Classic/Enhanced/Custom (`OpenH1 display.graphics`) | Implemented as native `graphics.preset`, `menu_functions.c::graphics_preset_*`, existing generated Video controls/writer. Groups AA, model lighting, light effects, shadows/budget, door light blocking, LOD, filtering, far clip and HDR-off. Resolution, FOV, timing and simulation remain individual choices. | Source menu preview/Cancel/Custom/save/reopen pass; actual native UI and identical-camera comparisons open. This is not an alias for OpenH1's broader simulation-inclusive preset. |
| Per-pixel model lighting | Implemented on inherited OpenGL and now shared bgfx via `bg_model_program`, twelve native light-register uniforms and existing NV2A translators. Prepared variants match draws, asynchronous/failed programs fall back together. | Focused C/shader-source checks pass; Vulkan, Metal, D3D11, stereo and real model appearance unverified. Android direct Vulkan still lacks this connection. |
| Enhanced shots/plasma/muzzle/emitters (`OpenH1 display.dynamic_lights`) | Partially implemented: inherited GulchCE-derived effects and native OpenGL paths. `display.light_effects` selects off/low/high/auto/custom with twelve individual saved controls. bgfx now shares model vertex/per-pixel falloff, selected native lights and collision-filtered 3D fields through `bg_model_program`, `bg_model_effects_*` and the existing texture cache. Fixed sampler units 6/7 preserve material stages; capabilities, missing fields and pending/failed shaders retain ordinary lighting. Both native Video styles explain source/hardware limits. | Fifteen actual-source resource/variant/preparation/GLSL-rewrite workflows and ten prior lighting regressions compile/pass; three broken controls detected. Existing choice/menu evidence retained. No live driver/full engine/stereo/cost proof. OpenH1's newer world-light-list/normal-map path remains unfinished. Collision-filtered light visibility is not ambient occlusion or ray tracing. |
| Dynamic/specular-light quality/budgets | Implemented source `display.dynamic_light_limit`, `specular_light_limit`, `light_effects`, native ranking/culling. | Existing limits are reused; dense Firefight/MegaWorld profiling and platform parity unverified. |
| World-space and hardware ray-query AO (`display.ambient_occlusion`) | Missing runtime integration. OpenH1 `world_ao`, `world_scene`, `world_sdf`, `world_proxies`, `world_rt` and `xgpu_vulkan_rt` were reviewed at the retained pin. No inert setting/menu switch added. | Requires ambient-only shader slot, scene/geometry upload, bounded cancellable SDF resources, collision BLAS/TLAS, Vulkan capability/descriptor/barrier/retirement adapters. Must preserve baked BSP self-occlusion and fallback. No RT GI claim. |
| HDR/exposure/tone curves/output | Partially implemented: OpenGL `hdr_read`/`halo_screen_tone_map`, `xgpu_post_tone_map`, existing calibration. Current GT7/neutral/ACES/Reinhard curves and exposure are retained. | bgfx renders SDR; Video help now says so. Real HDR displays, calibration and targets unverified. |
| OpenH1 `hdr_mode` | Partially implemented intent through existing exposure/tone curves, without an asserted faithful/punchy equivalent. | No silent rename; OpenH1 transforms still need shader comparison. |
| OpenH1 `hdr_paper_white_nits` | Implemented equivalent control `display.hdr_paper_white` on the OpenGL HDR path. | Actual output/calibration unverified for this change. |
| OpenH1 `hdr_ui_nits` and `gamma` | Missing separate UI-nit control and configurable final SDR gamma path. | Must preserve HUD brightness, output encoding and VR exclusions. |
| Shadow quality/budget | Implemented native shadow resolution and Faber-derived soft `shadow_limit`; shared selection per native frame/window. | Prior source/build/render evidence retained; sample shortfall and dense/stereo performance remain open. |
| MSAA | Implemented source on OpenGL/bgfx; OpenXR now uses two owned multisampled eye targets resolved into single-sample runtime images. Common eye/BGRA8 intermediate/depth sample masks, cached failure fallback, resize/off retirement and prepared alpha variants share existing renderer machinery. | Nine source lifecycle cases compile/pass on MSVC x64; three negative controls detected. GPU/runtime APIs are fixtures. Real Vulkan, headset rendering/encoding, memory and GPU costs unverified; Video help states that limit. |
| FXAA | Implemented source on OpenGL/bgfx through `halo_screen_anti_alias` / `bg_screen_anti_alias`, shared GLSL and one bounded source copy. The native reader now keeps FXAA rather than remapping it to MSAA; only SMAA/SSAA retain that fallback. Clipped per view, RGB-only output, cached jobs and resize/off retirement. | Ten connected setting/pass/lifecycle cases pass, alongside retained shader-rewrite evidence. The old native remap is reproduced before repair and guarded. Actual driver compilation, split/stereo appearance, encoding and GPU costs open. |
| SMAA/SSAA | Implemented OpenGL postprocess/supersampling, unsupported on bgfx and explicitly explained. | Retain pre-HUD ordering, split-screen bounds and real GPU validation when adapted. |
| OpenH1 `supersampling`, `render_scale` | Partially implemented through existing SSAA2x, `resolution_scaling`, `resolution_limit`, `dynamic_resolution`. Arbitrary supersampling and OpenH1's mobile fractional policy are missing. | Different units/target policy; do not alias silently. |
| Texture filtering/detail/transcoding | Implemented anisotropy, native mip/LOD and existing decode controls. OpenH1 `astc_textures` is only partially equivalent to `dxt1_astc`/current decoding. | No invented texture-quality setting or altered assets; full compressed-format/target comparison open. |
| Model LOD, particles, visibility | Implemented native `model_detail`, `full_model_detail`, `particle_limit`, `particle_ticks`, far clip, performance controls and structure culling. | No measured huge-horde/19-region performance claim. |
| Widescreen/ultrawide/FOV (`draw_distance`) | Implemented source with existing aspect/FOV/reticle and `far_clip_distance` consumers. | Preserve Forerunner's 16:9 degrees; Chupathingy's `field_of_view`, `viewmodel_field_of_view`, `reticle_scales_with_fov` are partial semantic mappings. |
| OpenH1 `vehicle_fov`, `scale_scoped_fov` | Missing independent vehicle/scoped projection controls. Existing FOV is not an equivalent. | Native seats, zoom transitions, cinematics and VR require separate proof. |
| OpenH1 `panini`, `panini_vertical` | Missing connected projection/postprocess and reticle/viewmodel compensation. | Needs reuse in existing postprocess; off/HUD/stereo behavior must be preserved. |
| OpenH1 `viewmodel_offset_x/y/z`, `viewmodel_pitch/yaw/roll` | Missing configurable six-axis flat-screen viewmodel adjustments. Native/VR weapon pose is not an equivalent setting. | Preserve authored animations and physical VR ownership. |
| OpenH1 `lowered_reticle`, `lowered_reticle_amount` | Missing configurable lowered flat-screen reticle/projection pairing. Existing FOV reticle scale does not implement lowering. | Requires aim/projection alignment; never move gameplay aim just to change the HUD. |
| Frame interpolation/V-Sync/VRR/limits | Implemented source through current interpolation, pacing, direct camera and frames-in-flight settings. | Native determinism remains separate; display/VR/backend timing needs target-specific validation. |
| OpenH1 `low_latency`, `vrr_cap_margin` | Partially implemented intent, missing its just-in-time pacing and configurable VRR margin. | Not equivalent to turning V-Sync off or changing packet/simulation rates. |
| OpenH1 `battery_saver` | Missing automatic power-aware preset/pacing policy. Existing performance mode is partial manual control. | No headset throttling policy imported. |
| Lens flares/plasma effects/CRT | Native lens-flare tests, inherited plasma paths and existing CRT option retained. | Backend-specific light effects and resource pressure remain unverified. |
| OpenH1 `show_frame_rate` | Implemented equivalent reporting through `display.show_fps`, `frame_rate`, existing stats. | Does not prove GPU cost measurements or a performance increase. |
| OpenH1 `movies`, `menu_pictures`, `menu_engine`, `menu_fade` | Partially implemented presentation intent through current movie/loading/menu systems; newer OpenH1 menu engine/pictures/fade are absent. | No additional menu engine or upstream art copied. |
| OpenH1 `frame_style`, `picture_shape`, `picture_position`, `orientation` | Missing those picture-frame/mobile-orientation policies. Existing widescreen/round-screen/window sizing are not exact equivalents. | Target-specific; no authoring or gameplay capability implied. |
| OpenH1 `overshield_layer_color` | Partially implemented related shield color/glow/overshield controls; separate newer layer-color semantics unverified. | Preserve existing option meaning and licensing. |
| OpenH1 `spartan_link` | Missing that presentation option; unrelated to Spark capability discovery. | Requires actual HUD behavior review before adoption. |
| Faber `xbox_buttons` | Partially implemented intent through existing per-controller `hud_button_style_*` and `menu_button_glyphs`/button appearance workflow. No blind boolean alias. | Exact all-prompt console override semantics remain unverified. Existing controller assets/attribution retained. |
| Faber/Forge/GulchCE `match_timer` | Partially equivalent: existing Forerunner string-valued clock selection also supports off. Upstream booleans are not drop-in config values. | Preserve local menu/writer behavior; no automatic rewrite of user configs or silent type alias. |
| GulchCE `third_person`, `third_person_smooth`, `third_person_left_shoulder`, `third_person_distance`, `third_person_height`, `third_person_offset`, `third_person_crosshair_smooth`, `third_person_crosshair_size` | Partial. On-foot third person, distance, signed shoulder offset and height are wired through tools/port_settings.py and source/camera/following_camera.c. | Independent cover-aware reticle and smoothing parity remain unverified. |
| GulchCE `shield_look` | Partially implemented related shield color/glow/arm/overshield controls; missing its classic-with-sprinkles, honeycomb and CMT shield profiles. | Custom assets require individual license/ownership review. No CMT assets or copied shader look claimed. |
| GulchCE `shader_prepare` | Partially equivalent to inherited `display.prepare_shaders`, `render_enumerate.c`, shader-key preparation/cache. | Its observed/bounded material recipe policy is not established as identical; no second preparation/cache manager. |
| GulchCE `texture_prepare_mb` | Missing general Xbox/CE texture preparation budget; existing `mcc_texture_prepare_mb` applies only to MCC. | Keep separate map-family/resource limits; do not alias MCC preparation to native caches. |
| GulchCE `dynamic_lighting_reset` | Unsupported migration marker, rather than a visual feature. Custom reuses effect names without importing its one-time reset. | Existing saved preferences are not reset or overwritten. |
| GulchCE `changelog`, `menu_frontend` | Missing those optional presentation workflows; existing menus remain authoritative. | No second frontend or changelog subsystem added. |

The existing bgfx Vulkan XR patch exposes queue/image handoff, not OpenH1's
ray-query device features, acceleration-structure descriptors, early build
commands or safe frame-serial resource retirement. Those must be extended in the
current backend, not replaced with OpenH1's guest/host renderer. AO must affect
ambient light alone, keep authored/baked BSP lighting intact, exclude first-person
weapons/transparents as upstream does, share scene preparation across eyes and
reset/cancel safely at BSP/map/device transitions. Actual World/Ray Traced fallback,
hardware execution, screenshots, GPU costs and individual target acceptance stay
open. No graphics change in this checkpoint changes network data or simulation.

### PC host replication, insertion and local recording checks

- Chupathingy 9b37d1e325 and FractumSeraph 872f338caa have the Delta vitals retry and join pass in network_objects.c. Forerunner 13cef7a0f9 changes refresh scheduling locally. It preserves the wire format and three critical sends. Mixed-build play remains unverified.
- Faber 2b1f63ff5d firefight_spawner.c uses hover, passenger exit and departure. Forerunner keeps authored native recordings and verifies both legs before boarding. Watanoge 79f509445 network_rules.c has a Firefight label. That entry alone supplies no wave director. No source transplant.
- OpenCE-Forge 2467e708 forge_network.c uses FTST offers and chunks for missing tags. This requires separate protocol support. No unnegotiated tag stream in ordinary games.
- Existing Fractum personal HREC capture and retention now share one Network Setup page. Admin recording stores identifiers and stays out of the player menu. Actor history, sound and complete seek fidelity remain partial.
