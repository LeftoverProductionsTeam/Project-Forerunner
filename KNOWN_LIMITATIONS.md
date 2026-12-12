# Forerunner known limitations

## Forerunner 1.0 feature freeze

Feature freeze is active. Release work covers confirmed defects, compatibility,
performance and verification. The public version stays at 0.9.1 while these
acceptance gates are open.

- **MegaWorld Extraction:** Verify both factions through occupied deployment,
  recall, return and banking on one complete Spark handoff. The installed
  ground preview and private passenger candidates have separate acceptance.
- **Zombie Apocalypse:** Preserve the pinned full cooperative baseline.
  Exact Demo parity and broader enhanced rules remain open. The separate
  Enhanced 4f916e2b / 710d7ada handoff passed two-peer waves, scoring,
  original-weapon resupply, victory, defeat and restart.
- **Distribution:** Verify release packages and retained settings on supported
  platforms. Local harness results are separate from native package acceptance.

The earlier engineering checkpoint follows.

Checkpoint date: 2026-11-14. This is an active engineering project, not a completed
unified-engine release. Refer to [TEST_EVIDENCE.md](TEST_EVIDENCE.md) for current
run outcomes and [UPSTREAM_FEATURE_MATRIX.md](UPSTREAM_FEATURE_MATRIX.md) for
source provenance.

## Current evidence limits

- The original OpenCE and combined Fractum Windows x86 candidates compiled with
  LLVM 23.1.5, installed MSVC 14.51 libraries, and Windows SDK 10.0.26100.0.
  Portable builds disabled PGO/LTO; the combined candidate also disabled FFmpeg
  for the baseline. These results do not certify other architectures or releases.
- The repaired baseline renders Blood Gulch through native OpenGL 4.5 on an
  NVIDIA RTX 4070 Ti and exits cleanly. Hidden-window capture and dummy audio
  do not prove audible sound, comfort, visible-window performance or human play.
- The latest focused regression suite passed 390 tests and skipped 87. Skipped tests
  are unverified; this is not the complete upstream suite. Fractum's agent guide
  also records that its CI excludes OpenCE Stagekit because its cache loader
  differs. That coverage gap remains open.
- Early mixed-peer failures exposed duplicate native layout fields, a loading
  transition admission race and unreliable test automation readiness. Those
  repairs now pass four movement sessions on two maps/both hosting directions.
  Bounded scripted damage/death/respawn sessions also pass. Some transient
  grenade/player comparisons differ within unchanged persistence tolerances;
  these results are not bit-identical simulation or full-match acceptance.
  Failed runs remain recorded in the evidence history.
- Current integrated-source compilation, restored Workshop parser tests,
  Windows comparison-runner checks, and subsequent peer runs must be read from
  their explicit evidence records. A commit or source review alone is not a pass.

## Unfinished acceptance requirements

| Capability | Current classification and remaining acceptance |
| --- | --- |
| Classic rendering and original materials | Partially verified. Chupathingy mip fidelity passed matched Timberland captures. Stock Spartan reflections passed for the recorded pose and backends. Restored Zombie terrain still needs an exact usable original-runtime reference. Ice Fields BSP 10 passed OpenGL on c202d3fe and D3D11/Vulkan on b2b5adf2 with the respective authored bakes. OpenSauce directional lightmaps are upstream and need compatible authored material and cache data. |
| Ray tracing, path tracing, dynamic lighting and shadows | Partially verified. OpenRemix Ray and Path Tracing and the traced flashlight have bounded Windows Vulkan acceptance. Inherited GulchCE effects and the existing lighting controls are the reuse path. Broader material and shadow parity, cross-vendor acceptance and regional rendering budgets remain open. |
| Performance and frame times | Partially verified. The queued OpenRemix handoff improved sustained pacing in measured scenes. The tested Vulkan UI and Silent Cartographer recipes build most pipelines at load, including on an empty application cache. A matched 90-second MegaWorld BSP 0 replay verifies the Vulkan vertex expiry fix. The Ice Fields LAN route still shows a 156.9 ms host simulation tick on the return crossing and a 67.3 ms cold guest pipeline. The short Death Island seam passed occupied transfer and warm reuse on both Vulkan peers. The first guest crossing still had a 149 ms rendering and present spike. A separate 1,500-tick BSP 0 combat replay measured one 326 ms allocation retirement batch. The reverse-order replay did not repeat the outlier. Both candidate runs still had higher p99 than their respective baselines. Representative cross-region combat budgets and headset compositor pacing remain open. |
| Ragdolls, physics and dropped equipment | Partially verified. Optional Chupathingy Jolt ragdolls pass stock local wake, push and settle. An imported Covenant Elite passed death-animation handoff, settling and player contact in private LAN. Other custom rigs, busy corpse interaction, regional persistence and performance at the corpse budget remain open. Native authoritative item drops and pickups have cooperative evidence. |
| Weapon holstering and animation | Stock full-size back and thigh stow is verified during movement, crouch and switching. Animated retrieval and custom biped and weapon attachment coverage are incomplete. Use native animation graphs and attachment markers for authoring. |
| Dual wielding, hijacking and allied weapon exchanges | Native allied exchange is off by default. Both initiators passed same-machine LAN with stock assault rifles. The host also traded a Needler for a Marine's assault rifle on both peers after a ground pickup. Live combat, broader weapon classes and custom handoff animations remain open. No compatible native dual-wield implementation was identified. OpenSauce and Chupathingy occupied-seat boarding requires a verified CE609 LAN cache with a boarding seat linked to an occupied powered seat and authored ejection and transfer keyframes. CE admission still rejects caches declaring OpenSauce memory upgrades or mod data. [Spark handoff](SPARK_INTEGRATION_CONTRACT.md#extended-vehicle-boarding-handoff). |
| Playable Covenant and multiplayer customization | Partially verified. Authored Extraction has native Covenant biped and starting-profile acceptance on specific caches. Be Native bce7a0a3 passed two-peer Elite profile colors and native movement. The playable biped needs player physics, usable animations and seat labels. General multiplayer species selection, campaign progression with that biped, authenticated reconnect and matching first-person presentation remain open. |
| Campaign scripts, cinematics and insertion | Partially verified. Stock Silent Cartographer passed host-controlled LAN checkpoint restoration and same-level restart. Authored insertions use native HaloScript, recorded flight and seat state. The stock B30 opening and checkpoint workflow have LAN evidence. Two native profiles also saved stock A10 Normal completion in a controlled co-op transition to A30. Black Echo 85ece60a passed natural private OpenCE LAN insertion, cameras, dialogue cue, Marine escort and shared objective progression. The host clip was separately verified. Delta deployment still needs profile sharing. Controlled Marine loss restored the escort on both peers and replay reached the facility. After recovery only the host can restart fresh for banking. Guest animation, natural loss, clean mission completion, ordinary campaign transitions and the sequel remain open. |
| Cooperative AI and multiplayer | Partially verified. Host-authoritative encounters, combat, deferred BSP patrol orders and bounded LAN matches have native evidence. Late join across additional modes, mixed-runtime sessions and 128-player load need separate acceptance. |
| Forge and Spark | Partially verified. Private native LAN placement, HMV readback, Undo and Redo passed for a fixed stock object. Spark desktop launch and stop also passed independently. A Spark-authored door opened, closed and let both LAN peers cross on exact Owner Review Arena. Local Battle Creek saved and restored a health pack and overshield together. Same-PC LAN guest rotation, move, removal and host restore passed for these two pickups beyond the item purge. Broader dependency readiness and live Spark editing remain open. |
| VR | Partially implemented. A physical Vive with Index controllers reached stock Derelict gameplay and verified headset-relative walking and independent aim. Stock A30 passed automated mixed desktop/SteamVR LAN on one PC, including cinematic quad submission, stereo resumption and a bounded compositor pacing sample. Independent support-hand posing, individual OpenXR curls with controller fallback, and tracked magazine ejection and insertion passed focused checks. Physical weapon fit and reload, Vive wand and Quest Touch play, first-person holster visuals, physical vehicle controls, two independently tracked peers and sustained headset pacing remain open. [Stock A30 evidence](TEST_EVIDENCE.md#stock-silent-cartographer-vr-interactions-and-mixed-lan). |
| Legacy maps and native modding | Partially verified on exact Xbox, PC/CE and MCC fixtures. Keep their native loaders and resource banks distinct. OpenSauce memory-upgrade caches and extended model, script and material support need independent admission and evidence. Halo Content Evolved's importer and export writers are upstream references. |
| Firefight | Verified for bounded stock and Spark-authored cooperative matches. Runtime Waves also passed an eight-to-twelve-enemy LAN escalation, resupply, defeat, restart and victory. Larger waves, broader objectives and rules, and reconnects remain open. |
| Zombie Apocalypse | The legacy carrier-driven MCC13 conversion passed a pinned cooperative round. The separate 3de182c7 Enhanced cache passed two-peer combat and victory at 400 points with the original pistol. The exact 4f916e2b Enhanced run also passed original-weapon resupply and both restart outcomes. The native melee cue reached the final mix on a separate exact cache. Broader rules and original Demo parity remain open. |
| Extraction and MegaWorld | Ground preview is released. There is private two-peer Pelican banking/redeployment and Death Island Warthog traversal evidence. The earlier Spirit seat-2 return and bank stand. Private bc16a94d passed Squad 02 evacuation in seat 1, settlement, exit, gear reissue and second boarding. The next insertion stalled at command 7. Repeat clearance, a second bank, full regional persistence and 19-region acceptance remain open. |
| Squad operations and progression | Existing native code has scoped mission gates, notices and radio, equipment ownership, recovery escrow, incapacitation and biofoam. Exact private fixtures verify bounded squad and settlement flows. Live authored branching and restart with authenticated owners, cross-squad alliances and shared-world outcomes, six independent players and larger squad load remain open. |
| Voice and mission presentation | Regional proximity routes have native harness evidence and stock positional audio has a real mixer sample. Live cross-region voice and wider platform interoperability remain open. Spark can author native sound and script cues, and uses the existing scoped radio and notice conventions. Full per-squad cinematics and dialogue remain open. |
| Machinima and Theater | Native private HREC camera capture and Camera Review passed, including seeking across BSPs on the retained MegaWorld preview. The local browser viewer passed HREC camera playback and export. Native historical actor/effect replay, campaign-native recording and Spark's complete editor round trip remain open. |
| Installation and distribution | The asset-free Linux64 managed Classic package passed a local clean install, settings retention, rollback, glibc 2.31 compatibility, Spark discovery and mixed Windows/WSL2 dedicated CE gameplay and recovery on one physical PC. Native reviewed-index CE transfer and Spark package installation have independent Win64 evidence. The full portable Linux package passed Bink playback, software Vulkan and the OpenGL fallback. Native hardware Vulkan, additional supported packages, installation on an independent clean machine, accessibility and signed public distribution remain open. [Package evidence](TEST_EVIDENCE.md#managed-portable-linux64-package). |

See the [native evidence](TEST_EVIDENCE.md), [upstream inventory](UPSTREAM_FEATURE_MATRIX.md)
and [creator contract](SPARK_INTEGRATION_CONTRACT.md) for exact build, map and authoring boundaries.

## Owner verification

- **Tracked VR.** Play stock A30 with a Vive and Index controllers through
  the cinematic into combat. Check binocular health and ammo, headset-relative
  movement, one-handed pistol aim, independent fingers, support-hand release
  and regrip, holster draw and weapon switching. Confirm a single tactile
  cue on successful regrip and silence on a miss. Include Spark's
  vr_approach.map (6a61d147) through Rally and Exit. On the pistol or assault
  rifle, eject and remove the magazine, take one from the hip and insert it.
  Check a native vehicle seat and recovery from a tracking interruption.
  Repeat representative controls with Vive wands and Quest Touch. Use two
  independently tracked players, swap host and guest and include a desktop
  peer. Capture application and compositor CPU/GPU frame times, presented,
  dropped and reprojected frames against each headset's target refresh.
- **Integrated authored gameplay.** Use Spark's matching cache receipts
  for occupied Pelican and Spirit runs through reboarding and a second
  bank. Traverse the repaired MegaWorld seams in vehicles while another
  peer occupies a different BSP. In Black Echo verify guest animation,
  natural rescue failure, clean completion and a supplied sequel. Play the stock
  campaign through ordinary transitions and exercise authored Firefight at
  representative load. Verify live Spark Forge editing and Spark's
  Machinima round trip.
- **Authenticated and community play.** Use two authorized profiles for
  reward, bank, process restart and reissue. Verify a live Spark invitation,
  matching cache join and recovery on independent computers and a
  supported community server. Repeat on Windows and a GPU-rendered Linux
  setup.
- **Fidelity and distribution.** Compare the exact restored Zombie map
  against a usable original-runtime reference. Measure representative
  Classic, Hybrid and traced gameplay on supported GPUs. Verify a clean
  native install and settings-preserving upgrade on an independent Windows
  and bare-metal Linux machine. Complete accessibility and public signing
  when preparing distribution.

## Integration constraints

- Network version numbers alone are not compatibility proof. OpenCE and Fractum
  currently advertise 44; OpenH1 Legacy is 41 with a separate Standard agreement;
  GulchCE's base 44 still carries additional agreements. Preserve explicit
  profiles and reject unsupported feature combinations.
- Faber Firefight transmits native structures through `csmemcpy`; ABI, padding,
  endianness, and semantic validation need review before adapting it. Its
  fake-world harness does not prove real peer synchronization.
- Keep Xbox, PC/CE, HaloMD, and MCC loaders/resources separate. MCC loading is
  inherited source, not verified full gameplay fidelity. The inspected
  `HALO_64BIT` MCC path explicitly refuses maps whose pointer layout it cannot
  represent; wider address space alone is not a solution.
- Preserve stock 30 Hz simulation and deterministic math. Modern rendering,
  alternate substeps, and VR must not silently change a classic session's rules.
- Preserve all upstream licenses/authorship and per-asset notices. The engine
  license grants no rights in Halo data. Game data stays in authorized disposable
  test copies, outside tracked source; existing installations and Guilty Spark
  are not replacement/build-output locations.
