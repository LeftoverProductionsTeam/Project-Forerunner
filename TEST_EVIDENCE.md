# Forerunner test evidence

## CE installed campaign — stock B40 win, host credit and playable C10

Installed 9bc47e24d0 and the unchanged caches identified in the dedicated
entry below. Run tools/test_coop_checkpoint.py::test_windows_campaign_sessions
with FORERUNNER_TEST_COOP=1, FORERUNNER_TEST_COOP_ENDING=1 and
FORERUNNER_TEST_EXECUTABLE set to the absolute Latest/forerunner.exe path.
Use the isolated test profile with ten clear mission masks. The check
works on a disposable copy and launches a private listen host and one
Vulkan guest on the same PC. Only B40 was requested. No rotation, forced
win or next-map command.

Assisted setup bypassed the combat route. After the opening insertion
the host switched BSP at tick 1336, moved both players to extraction
flags and activated control_door_d at tick 1486. Both voted to skip the
ending at tick 1740. The stock script completed B40. The profile's fifth
mission byte changed from 0 to 2 (Normal), the other nine stayed zero
and the solo save hash was unchanged after both processes exited.
The guest had no saved profile and logged the expected missing-profile
message. This run does not verify guest credit.

Both clients loaded 343 Guilty Spark. Pilot dialogue events were logged
at ticks 468/467 and 781/781. Both players were alive, armed and on foot
on both machines at ticks 840, 870 and 900. Guest frame 2970, SHA-256
ec0419c0f403bd9adb34ea4f00ca8e9c540a4ea55bd0bc55e4af2e3a65b2583d,
showed the swamp, rifle, reticle, ammo, shields and motion tracker.
103.86 s, 3,262,977,353 staged bytes, 497 MiB peak desktop VRAM delta.
Minimum free RAM 12,744 MiB and commit headroom 16,929 MiB. Test-only
changes. No full combat route, WAN, sound output or unskipped finale credit.

## CE installed campaign — B40 stock ending to C10 on a dedicated server

Installed 9bc47e24d0 forerunner.exe SHA-256
f7dfe566f19d11ecbbd3ff8a882783f8b1b003cc08b369085db65c9be496477f.
Two local guests and a private dedicated host used unchanged Xbox caches
b40 0a7b26d6d828e7b773d36d9d5c798b9bf4b143332301a0c0e7a3d685782eab48 and
c10 d65683f92e2f78cf8ba4d31c26b212869652b5d5ec037add480865a49e18434e.
One-off variant of tools/test_dedicated_server.py run_coop_rotation.
After both clients showed the insertion landing on Easy, the host
switched BSP 3 to 2, placed players at the extraction flags, powered
control_door_d and requested it open. Both guests sent A for cinematic
skip. The shipped game_win_script watches that door and issues the win.
No test game_won, round-end or direct next-map command. Server ended
by score. The rotation started 343 Guilty Spark on Heroic with the same
two distinct players. Both reported tick 90. Broadcast, private notices
and clean shutdown passed. Vulkan guest 640×480, 30 FPS cap. B40 HUD
frame 1350 SHA-256 87b4bcd9c14458f5e7f1c3902859d535a7b5169e85299bf9d0af3d16f8b031be.
C10 intro frame 2070 e6f8693efb1273dc87c0e1d642af79755848f32e4b4e2ecd5633b83ce550286c.
78.8 s, 4,374,439,263 logical bytes before cleanup, 477 MiB peak desktop
VRAM delta. Assisted mission ending only. No profile, full cinematic,
unassisted traversal or remote-machine credit. Separate from case count.

## CE dedicated server — six guests, two missions and graceful shutdown

Private Win64 30669535a2, executable SHA-256
fe7be2ccbf43abe2961148a9981be049bf946a0c82bbf41a4daa4f3cdc461f44.
Run tools/test_coop_checkpoint.py::test_windows_campaign_sessions with
FORERUNNER_TEST_COOP=1, FORERUNNER_TEST_COOP_SIX=1 and the candidate's
absolute FORERUNNER_TEST_EXECUTABLE. This opt-in phase uses a private
loopback dedicated host, six guest processes and separate data roots on
one PC. One guest renders Vulkan at 640×480 capped to 30 FPS. No bots.
12 GiB scratch reservation, exclusive multiplayer guard, no public listing.
Xbox b30.map a6e2ae628f96b666922d6429541068c3e117e8aa5031d00d187b3c853630be0f
and a30.map 4875fa105e6c517589a796cfdcc7fcaa07e98df13d14e601bfc9eb1eab7e30b5.

The host's game_won test command ended The Silent Cartographer on Easy.
The configured next entry Halo used the server's Heroic default (hard).
Six join events, exactly two game starts. Each guest reported six distinct
machines, six living armed players and its own active local slot on B30
ticks 1140/1170/1200 and A30 ticks 900/930/960. All six reached A30 tick
1080. Every guest received the broadcast and its targeted notice on each
mission. Server quit returned 0 and all six guests saw the orderly shutdown
and disposed their network clients. No guest rejoined between missions.

Native frame checks passed B30 frame 1500 SHA-256
2cc4a1afc62d6a680baf288a0e0c638dc23e96a3ac0ff5e9c45bdfd4361a542f and
A30 frame 2760 071f7918574e52554d1eade1585977962ffff5d35d18d7c662fcd1850bd134f0.
Reviewed captures show the B30 Pelican approach and A30 rifle, HUD and
lifeboat. 106.19 s, 8,993,239,481 bytes staged before disposal. Minimum
available RAM / commit 11,518 / 8,811 MiB. Desktop VRAM delta 531 MiB.
Peak process commit 1,621.0 MiB server, 1,627.8–1,628.2 MiB headless guest,
2,728.1 MiB Vulkan guest. Guard released, disposable staging removed.
No natural objective, stock story-order, independent PC or WAN credit.

## CE B30 — six separate local processes recover the beach checkpoint

Win64 30669535a2 private halo.exe fe7be2ccbf43abe2961148a9981be049bf946a0c82bbf41a4daa4f3cdc461f44.
One Windows PC, isolated profiles, six loopback addresses, distinct local
and machine indexes 0–5, one player each. Existing net_compare ownership,
multiplayer lease and 10 GiB scratch reservation. Xbox b30.map SHA-256
a6e2ae628f96b666922d6429541068c3e117e8aa5031d00d187b3c853630be0f.
Host start 16 s, five direct guests, actor interval 0.5 s. One Vulkan
guest at 640×480 capped at 30 FPS. Others headless, no audio or bot input.

The opening held four characters until the first pair left their aircraft.
All six alive and armed at 1140. Host test cues at 53, 58 and 66 seconds
after two units spawned saved at 1591, killed player 5 at 1741 and reverted
390 ticks at 1981. Every process reported five living armed players at
1800 and 1950, then all six at 2010, 2070, 2250 and 2460. All six weapon
lists including rounds matched across machines at each recovery sample.
Maximum player position delta there was 0.001 world units. All processes
reached 2490. All five net_compare checks matched 83 seconds with no field
mismatches, worst separation 0.029479. Each damage-required actor comparison
passed 96 snapshot pairs with 52 damaged units and 23 deaths in common.
Maximum same-parent distance across the five was 0.192522 world units.

Reviewed guest BMPs 1920, 2400, 2880 (SHA-256 prefixes 27a348ed, 52d36fd3,
cfad7e48) showing rifle, HUD and beach combat. After 150 of 2,487 B30 frame
intervals, P95 / P99 / maximum 33.346 / 33.361 / 33.740 ms. 103.97 s elapsed,
6,764,606,523 bytes staged before disposal. Peak commit 2,742.5 MiB for
the rendered guest and 1,627.4–1,628.0 MiB per headless process. Minimum
available RAM / commit 12,481 / 10,503 MiB, desktop VRAM delta 430 MiB.
All six managed processes stopped and the workspace was removed. Bounded
in-session recovery only, no WAN, profile restart or natural completion.

## CE B30 — airborne co-op checkpoint and host-ordered seats

Same map, names, rendering and guard as the death-camera check below.
Both players idle. On installed 9bc47e24d0, a save cue at tick 601 then
revert at 1171 restored only 59 ticks. The beach checkpoint had superseded
the earlier one. Host saw the guest on foot at 1110, guest still reported
seat 1 in e6040003 (1.809 units difference). Both on foot at 1140.

For the airborne check use host cues 20 (game_save_totally_unsafe) and
30 (game_revert) after both players spawn. Actor interval 0.2 s, 62 s goal.
Installed pair restored 300 ticks at 901. Both tracked seat 1 in separate
Pelicans e6040003 and e6030001 before and after revert. The beach exit
again lagged on the local guest at 1410, 2.074 units apart, resolved by
1440. At 60 the guest already reported the remote player on e6040003 while
the host sample still showed their starting position. The 229.288-unit peak
was between these two origins. Both cameras were at (-7.6, -187.5, 2.2)
with the island cinematic. Both saw both players riding at 90. No evidence
of a 229-unit camera jump. BMP frames 390, 1230, 1275 and 1800 had SHA-256
prefixes 50fdf28f, 38f11676, ae26209e and 2011108f. Guest alive in 63/63
matched seconds. Capped B30 P95 / P99 / max after 150 samples were
33.338 / 33.349 / 33.655 ms. 76.92 s elapsed, 2,729,318,822 bytes before
cleanup. Host / guest peak job commit 1,627.9 / 2,721.3 MiB, desktop VRAM
delta 487 MiB.

Private fix 30669535a2 preserves prediction grace when the local player
changes seats first. If the local co-op seat still matches the last agreed
unit, vehicle and seat, a newer host transfer goes through normal seat
validation immediately. No wire change. Five new cases cover host transfer,
voluntary entry, voluntary exit, older packet and multiplayer isolation.
Two negative controls remove the fast path or ignore the previous vehicle.
19 passed in 6.86 s with 56.8 MiB peak job commit. Guarded Win64 incremental
link and compile took 7.42 s, four workers, peak job commit 202.1 MiB.
Windows64 directory 470,744,829 → 470,745,395 bytes.

Repeat with the same installed host, private guest build/windows64/halo.exe
SHA-256 fe7be2ccbf43abe2961148a9981be049bf946a0c82bbf41a4daa4f3cdc461f44.
Revert at 901 restored 300 ticks. Same vehicles and seats before and after.
At 1410 both reported both players on foot, including the local guest
(-67.736, 34.686, 0.753) vs host (-67.736, 34.686, 0.765). At 1440 and
1860 the guest's position matched exactly. Guest was assigned index 0 in
this run vs 1 in the installed airborne run. Both seat assignments had
previously exhibited the delay. 63/63 guest-alive seconds, no sustained
divergence. Vulkan captures 390, 1275, 1800 and 2175 (09b40095, 7b82dafd,
059c21c3, b60757da) show the island, airborne view, landing and beach combat.
B30 intervals after the first 150 of 1,848 were 33.338 / 33.344 / 33.436
ms P95 / P99 / max. 76.89 s, 2,724,961,099 bytes before cleanup, host /
guest peak commit 1,627.5 / 2,656.1 MiB, desktop VRAM delta 564 MiB.
All three disposable sessions cleaned up. No promotion.

At tick 60 the guest had received host tick 61, both riders already on
aircraft locally vs the host's earlier on-foot sample. 229.290 units peak,
same cinematic camera on both. No more seat disagreements in the remaining
one-second samples. The latest host clock does not date individual object
updates. Retain it with the raw peak and leave tolerances unchanged. One
new regression in seven passing comparator checks. No credit for exact
per-tick synchronization, independent computers or a full campaign.

## Installed CE — Silent Cartographer death camera and co-op rewind

Private System Link on one Windows PC. Staged both installed names from
9bc47e24d0, SHA-256 f7dfe566f19d11ecbbd3ff8a882783f8b1b003cc08b369085db65c9be496477f.
Xbox b30.map a6e2ae628f96b666922d6429541068c3e117e8aa5031d00d187b3c853630be0f.
Forerunner.exe hosted without graphics. Halo.exe joined at 640×480 Vulkan
capped to 30 FPS, isolated [display] death_camera = "coop_eyes". Idle inputs,
audio off. Cues after both spawned were game_save_totally_unsafe at 38 s,
unit_kill on one member of (players) at 42 s and game_revert at 53 s.
Identify the victim by the network player sample, since list order differs.

Host death (list index 1). Save at 1141, player 0 killed at 1261,
450 ticks restored without resetting the 1591 clock. Guest retained its own
(-61.6, 39.7, 1.8) eye position during the host death and after the revert.
Guest frame 1635 showed first-person rifle, HUD and beach combat. Both were
alive at 1620 through 1950. Comparator matched 65 seconds, no sustained
divergence. Two transient position and seat mismatches, worst 227.692 world
units. Do not count this as clean vehicle sync. Guest frame intervals after
the first 150 of 1,919 B30 records were 33.339 / 33.357 / 33.790 ms
(P95 / P99 / max). This was capped functional capture. 78.86 s elapsed,
2,702,801,337 bytes before disposal, host and guest peak job commit
1,628.2 and 2,705.3 MiB, desktop VRAM delta 515 MiB. Cleanup confirmed.

Guest death (list index 0). Both binaries advertised coop_eyes under
campaign_coop["display.death_camera"] via --spark-authoring 1. The runtime
capabilities overview alone does not contain this entry. Death at 1261,
own body visible in frame 1605, then frames 1710 and 1845 showed Player's
rifle, SPECTATING Player and Waiting to return to combat. Guest camera at
ticks 1380–1590 was (-66.9, 33.7, 1.1) compared with host camera
(-66.8, 33.7, 1.1) at logged precision. After the 450-tick rewind at 1591
guest camera returned to (-61.6, 39.7, 1.8) by 1620. Frame 1980 restored
rifle, reticle, radar, shields and ammo without the spectating overlay.
BMP SHA-256 prefixes in that order: 8ce80783, 39cb8be8, 2be84a82, ad0618bc.
Both alive through tick 1950. 65 matched seconds, 54 guest-alive samples,
no sustained divergences. At 1110 guest still reported riding as the host
reported on foot, 2.074 units apart. Resolved by the next sample. This does
not explain the first run's larger outlier. After 150 of 1,917 B30 records,
P95 / P99 / max were 33.339 / 33.351 / 33.699 ms. 78.84 s elapsed,
2,715,985,628 bytes before cleanup, peak job commit 1,628.6 / 2,704.8 MiB,
desktop VRAM delta 373 MiB. Both disposable environments removed.
Session-only checkpoints, stationary ally, one PC. No credit for profile
persistence, natural completion, moving targets, six-player or WAN play.

## Private ODST 20 — ONI Alpha Site checkpoint and Chasm Ten

Local main 42d409cc94. Private Win64 companion SHA-256
f6f3caae2d5fb42cae5f063731594511740019c116c75f6d59b1e5549ac7261b,
51,794,944 bytes. ChupathingyCE f901146bd0d360575d3b602ae7c751ab5a0723ca
plus the existing 20 patches. SDL3 3.4.16 matched the installed library
1f98969319302a100931f4385e5918a0bd53ab07773040682d22e7edb54858c0.
[Contributor records](CONTRIBUTORS.md) include BirchWoodGod's play driver
and the follow logic by Jonas Volman, BirchWoodGod and Milenko.

Two sequential isolated MCC sessions, --mode=halo3odst, Vulkan 640×480
capped at 30 FPS. Normal mission scripts for sc130, cinematics off,
dummy audio, networking and updates off. Per-level frame statistics
exclude the first 150 samples except the entry-inclusive maximum.

**Solo ONI Alpha Site recovery passed.** Normal, no forced location,
no arena insertion, no walker. The automatic save retained script clock
42, zone set 0 and structure BSP 3. Killed player 0 at 255 with unit_kill.
At 347 the game reverted and restored the script clock to 42. At test
ticks 120 and 410 @pos reported identical (267.73, 2.43, 14.72), local
BSP 0 leaf 2596. The structure and local indices come from different
logs. Reviewed 165 and 445 captures. Both showed a solid bridge, nearby
character, weapon and HUD. Exit 0 at 620. BMP SHA-256 before disposal
4a2143a774585fdeeabe83e28612ef06f8ebdbaa7162e945edb0a0b8fa55168b and
d035ced374e4989004104ca727ef18748c134a81aeae44af612541244af825de.
No process restart, mission completion or multiplayer recovery claim.

**Chasm Ten failed wave advancement.** MCC l200 insertion 6, Easy,
seven spare lives, HALO_H3_SURVIVAL=1, HALO_H3_RUN=play:75,
HALO_H3_NAV_ACTORS=1, survival and AI1 logging on. Set 1, round 1,
wave 1 placed five of five squads, five enemies. At 1885 the AI log
reassigned e3610000, e3640003 and e3650004 to survival_bottom_far_left.
This does not establish physical travel. At 75 s survival_mode still
waited on survival_wave_living_count below the cleanup threshold,
since 17 s. One driver stall, zero forced waits, zero navigation
assists. No next wave. Exit 0 was the time limit. 18 BMPs. The first
showed a corridor and the last a very dark view with HUD. Their SHA-256
values were 6e2fce2e966ca614f8449e406c2ee038f55b371692336db6339598e570f6e11f
and 34a52c12419b2faaff315d3e7dc0943c0be533ef0828ef5693cc14673cb4f13b.
No numerical claim on missing starts, score or path-search improvement.
Future changed runs should retain complete follow and position summaries.

| Session | Wall s | Frames | P95 / P99 / max ms | Max incl. entry ms | Peak commit MiB | Session bytes |
| --- | ---: | ---: | --- | ---: | ---: | ---: |
| sc130 | 64.98 | 922 | 34.260 / 37.451 / 54.037 | 895.841 | 3719.4 | 903458437 |
| l200 | 111.61 | 2160 | 54.294 / 85.340 / 233.065 | 1096.716 | 6044.3 | 902482867 |

**Build and storage.** Disposable index, autocrlf off, portable --halo2
--game-browser with PGO and LTO off. Upstream FFmpeg 7.1 digest verified.
The Git sh fallback alone failed after 67.84 s configure and 4.44 s
media preparation because ../src/configure resolves a path with spaces.
In the disposable FFmpeg tree expose src inside its build folder via
local file hardlinks to the extracted source, invoke sh.exe src/configure
with --prefix=../out and the upstream codec/target flags, then run
mingw32-make.exe SHELL=sh.exe with the admitted worker count. Compile
the Ninja FFmpeg stamp separately at -j1 to avoid nested parallelism.
No tracked build script or system settings changed.

Successful grouped build under the shared guard, four workers. Configure
68.70 s, media 89.98 s, compile/link 137.80 s, peak tree commits
121.9 / 213.2 / 897.2 MiB. Existing Expat LNK4217 warnings. Minimum
available RAM/commit 13830/20387 MiB while building and 12438/16205 MiB
in play. Peak desktop VRAM delta 1465 MiB. Sampled temporary logical
bytes 1269529989 after link, 3075471293 after both games including
hardlink names. Both disposable trees removed. No new retained cache.
Build before and after 7077521227 of 34359738368 bytes, including
110997713 Windows x64 object bytes, 11011364 downloads, 271372479 bgfx
and 933938077 toolchain. Latest 3388472358, Previous 2507067452,
playtest-data 1175320923. Both installed CE executable names matched
f7dfe566f19d11ecbbd3ff8a882783f8b1b003cc08b369085db65c9be496477f.
Installed Ark c1df9d55 unchanged. No promotion or scoped count change.

## Ark Preview c1df9d55 — split-screen mission transitions

**Halo 2 local transition passed with a test win.** Installed Win64
component copied into an isolated workspace. MCC, Vulkan 640×480,
30 FPS cap, dummy audio. Campaign → Cooperative → Outskirts → Normal.
All Levels enabled, two local players requested in place of physical
controller sign-in. Skipped at ticks 60 and 120. Both players in leaf
3318 at 430. The test issued game_won at 455. The game recorded 5/15
unlocked and selected 03b_newmombasa on difficulty 1. Skips at 90
and 625. At 700 both players were in BSP 0, leaves 1730 and 1725.
Reviewed both views at Outskirts 445 and Metropolis 740. Each had its
own HUD and a rifle showing 36 rounds. No solo savegame_h2.bin.
BMP hashes 2c4bc8707d34aad7b9a599a88dcfe1a68da42216bb766da3f5e095b7ea31257a
and 9d1dd33d9d7d6956c9e71461da201a1d2449f99a2f4d4143e97ca8e0b68f62a8.
No claim for normal combat completion, permanent unlock or network play.

Outskirts 590 frames, P95/P99/max after 150 frames 48.580/51.290/313.617 ms,
worst including entry 2129.674 ms. Metropolis 902 frames, 34.310/36.486/73.689 ms,
worst including entry 2153.451 ms. Exit 0 in 71.27 s, peak process commit
6171 MiB, minimum free RAM/commit 12018/15879 MiB, peak desktop VRAM delta
1526 MiB. Workspace 900623564 bytes before disposal.

**Halo 2 two-process local System Link handoff passed.** Two isolated
clients on one PC. Online services off. Same Vulkan cap. Both peers
armed at tick 451 in Outskirts, f5d:144 and f72:180 each. Only the
host received game_won at 455. The host announced 03b_newmombasa and
started it for both machines. Both logs had 15 tick samples for
Outskirts, then 31 for Metropolis. Compare the two maps separately as
network tick 31 appears twice. Skipped the new opening at 90. At tick
740 both processes placed the players at (-424.80,321.25,-3.87)
and (-425.84,325.58,-3.87), BSP 0 leaves 1725 and 1726. Matched
101b:108 and 1030:240 on both players on both machines at 332/331
and 932/931. The host explicitly lacked a profile to persist this
progress. No guest win command or second launch. No physical LAN,
complete prediction or independent sign-in claim.

Metropolis host 875 frames, guest 888. After 150 frames P95/P99/max
33.365/33.678/35.841 and 34.538/35.967/45.090 ms. Entry-inclusive
peaks 4994.773 and 2023.725 ms. Target reached in 90.73 s. Peak
process commits 3834 and 3935 MiB. Desktop VRAM delta 1679 MiB.
Temporary workspace 1751750982 bytes before automatic cleanup.

**Halo 3 Sierra 117 stress result.** Two local players, one-second
HALO_H3_TEST_TOUR stops and deathless player enabled. This disables
ordinary mission scripting and relocates player 0 alone. Of 44 stops,
30 moved the player and three lacked a named object before the time
limit. At 340 the first player was in BSP 3 leaf 1280 while the second
was still at the starting point, leaf -1. Multiple full level remakes.
871 frames, P95/P99/max after first 150 frames 102.651/934.446/16303.304 ms.
No Crow's Nest frames. This stress path does not establish ordinary
movement behavior. Exit 0 in 149.42 s, peak process commit 7241 MiB,
minimum free RAM/commit 11071/15379 MiB, peak desktop VRAM delta 1473 MiB.
Workspace 884709681 bytes before disposal. A separate 29.64 s capture
ended on a BSP reload because the M command follows map generation,
not mission identity. Do not use that marker alone to accept handoff.

**Halo 3 local handoff under forced traversal.** Crow's Nest 020_base
with two local players, cinematics off, one-second HALO_H3_TEST_TOUR
and deathless player. The first 120.33 s window reached the next mission's
loader but no frames there. Peak process commit 6798 MiB, workspace
894490298 bytes. The longer test waited for the 44th stop, verified
the level end and matched the next scenario to its frame log. At tick
1390 player 1 was still in BSP 9 leaf -1 while player 0 was in leaf 0.
Tsavo Highway 030_outskirts started with both player bodies 0.6 units
apart. Its starting profile specified an assault rifle (32 of 300)
and battle rifle (36 of 144). Both views at 16 showed geometry,
rifles with 32 displayed and separate HUDs. At 33 and 63 the second
view lost terrain after the first player's forced zone change.
BMP hashes 7630bb76471d3d4ea41b79902313b7284813d291b2b925963606315551b42018,
42170d586000948073d3c4b2df3917a76f56b60f16b9896b9f3f23acc5485ff2
and e693ab01408c92be95923a884fa73b15de03572135534b36cd964d4ef38731dc.
The seven Tsavo stops finished. No 040_voi frames. The tour bypasses
mission scripts. It verifies local transfer and exposes stress failures,
without proving normal traversal or combat progression.

Crow's Nest 2032 frames, P95/P99/max after 150 frames 36.339/428.267/5579.627 ms.
Tsavo Highway 240 frames, 33.366/177.222/372.375 ms, worst including entry
9032.984 ms. The log recorded waits of 2717/6588/1451 ms for BSPs 3/4/5.
Exit 0 in 169.41 s, peak process commit 8058 MiB, minimum free RAM/commit
9773/13674 MiB, desktop VRAM delta 2291 MiB, workspace 889847517 bytes
before disposal.

**Tsavo Highway unforced opening control.** Direct 030_outskirts on
Normal, two local players, cinematics off, ordinary scripts. No tour,
deathless mode or movement. At 32, 102 and 310 both positions were
in BSP 0 leaf 101, 0.6 units apart. Two Warthog encounters and the
wounded group were placed at 17. Script checkpoint at 55. Both views
kept the room, rifles and HUD at 16, 63 and 340. Both showed checkpoint
confirmation at 63 and “Full Contact Safari” at 340. Frame SHA-256
prefixes 54b786e3, c3ee52b9 and bb232943. This checks the starting area
only. It does not clear the forced separation failure.
445 frames, P95/P99/max after 150 frames 33.897/34.234/44.467 ms,
worst including entry 1195.798 ms. Exit 0 at tick 449 after 46.77 s,
peak process commit 4120 MiB, minimum free RAM/commit 12706/17649 MiB,
desktop VRAM delta 647 MiB, workspace 883368159 bytes before disposal.
All runs used the shared guard and disposed their isolated data.
No release changes. These private checks do not add focused test cases.

## Ark Preview c1df9d55 — MCC checkpoint and starting weapons

Private copies of installed level 12 on one PC, same Vulkan and loopback
setup as below. Idle players, 44 s gameplay target. The host scheduled a
save at 555, moved the guest at 665 and killed both units at 730. This
isolates restoration from combat. Death, return and loadout are separate
checks. Neither Ark network run supplied prediction drift telemetry.

**Outskirts (03a_oldmombasa).** With no input through the opening, both
logs showed a dead guest for all 45 samples through 1351. No wipe credit.
With @skip scheduled at 60 and 120 on both machines, the host logged
two weapons copied to player 1. Both peers saw the guest move from
(-592.160, -630.937, 1.596) at 631 to (-588.355, -630.979, 1.803)
at 691. Both players were dead at 751 and 781. The host reverted 234
ticks at 822. Both were alive for 14/14 matched samples at 901–1291.
At 1351 both peers showed weapons f5d:144 and f72:180 on both players.
The guest returned to (-592.160, -630.936, 1.596). Across 45 paired
samples the maximum positional difference was 0.080 units. One aim
mismatch. This verifies checkpoint recovery after skipping the opening.

**Crow's Nest (020_base), cinematics off.** Host saved at 588. At 630
both peers saw positions (-23.635, 43.007, -6.001) and (-24.037,
43.007, -6.001). Test relocation produced a transient 13.959 unit
mismatch at 690, resolved by 750. Both players dead at 780 and 810.
The host restored AI tasks and clock 588 at 822, then saved again at
1021 with script clock 787. Both players were alive at 15/15 paired
samples at 900–1320. Their positions matched the save at 900, 1050
and 1290. No persistent difference in 41 common samples, yet player 1
had no weapon before or after the wipe on either peer. Host carried
62d:64 and 642:108. A synchronized empty loadout is still a gameplay defect.

**Split-screen control.** Two local bodies at tick zero. Both Vulkan
views showed rifles with 32 loaded at 165 and 365. Both showed the
objective “Secure perimeter defenses” at 365. BMP SHA-256 before cleanup
1f4dc55955a39f37003c45eaa5571d41d261f5b0068f408ee32fb8c963bd278d and
23b6158e33c27b06fa81ca2033e80f693a813fbf8ba4c4bf2682c93157700ae8.
The network guest gained a body only at 121. In ChupathingyCE f901146bd0
and 1c83578690, port/linux/game/halo2/h3_campaign.c checks the spawn
profile at script clock 2. h3_campaign_devices.inc selects an armed
chief profile once per mission when profile zero is empty. Late arrival
is a plausible cause. No runtime fix tested.

| Case | Host / guest peak process commit MiB | P95 / P99 / worst ms after first 150 frames, host then guest | Worst incl. entry ms |
| --- | --- | --- | --- |
| H2 idle control | 4941 / 5101 | 33.917 / 40.190 / 189.528 and 33.707 / 37.064 / 204.336 | 3454.372 |
| H2 skipped opening | 3824 / 3798 | 34.918 / 36.171 / 75.594 and 34.027 / 37.196 / 59.083 | 2286.154 |
| H3 network | 4303 / 4104 | 35.561 / 38.323 / 70.024 and 34.942 / 41.675 / 90.994 | 6192.738 |
| H3 split | 4917 | 35.754 / 38.951 / 51.442 | 1196.785 |

H3 network and H2 idle took 102.86 and 83.67 s. Combined workspace
3511299383 bytes before disposal, peak desktop VRAM delta 2649 MiB.
H2 skipped opening and H3 split took 80.67 and 50.25 s with separate
workspaces of 1750089561 and 882496994 bytes before disposal, VRAM
deltas 1881 and 961 MiB. No performance comparison across different scenes.

**Comparator.** 12 focused checks passed including four new spawn cases.
Replaying the previous Sierra 117 logs found 28/35 samples where both
peers saw the guest alive. Existing position and ammo failures stand.

## Ark Preview c1df9d55 — two-process MCC campaign co-op

Two private Win64 copies on one PC, separate profiles, SDL3 1f989693,
loopback System Link only, Vulkan 640×480 capped at 30 FPS, dummy audio.
HALO_NETWORK_TEST host with the full scenario path and coop, guest join,
18 s start delay, 34 s gameplay target, bot seeds 9 and 12. Native
campaign chooser without the lobby screen. The guard ended both clients
at the target. No WAN, independent-computer or controller sign-in credit.

**Outskirts.** Host added guest with two weapons. 35 host and 33 guest
samples through 1050. Host observed 25 distinct positions for player 0
and 20 for player 1. Guest observed 25 and 19. At the 33 common ticks
there were 52 living player pairs. Maximum separation 1.164 units, two
position mismatches, two grenade differences, one aim and one life-state
difference. No mismatch lasted long enough to trigger a persistent
divergence. The companion does not emit prediction drift samples.
The drift gate remains unverified for both titles.

**Sierra 117, opening cinematic disabled.** Host saved at 249, 423
and 618. It reported a player 1 death at 1005. Both peers showed one
death at ticks 1021 and 1051. The guest had already counted it at 991.
The original comparator could not read four grenade counts. Rechecking
the same 36 host and 35 guest tick lines with the corrected reader
yielded zero parse errors. All 35 common ticks aligned without offsets.
39 of 63 living player pairs were over one world unit apart. Maximum
6.620 at 961, player 1. Persistent divergences under unchanged tolerances
were 14 position and 2 ammo. No synchronization pass.

**Stationary control.** Same mission with bot input off, 22 s target,
weapon and spawn logging on. Both machines read chief_initial assault
rifle 32 loaded of 512. All 42 paired live positions matched at 23
common ticks. Ammo differed in 41 comparisons, persistent on both
players. Host rifle 62a showed 512, guest 384 even at 691. This rules
out firing and motion as prerequisites. At f901146bd0 h3_level.c
converts 512 to 480 reserve and players.c uses the profile on spawn.
network_objects.c clamps received reserve against the weapon definition.
This is a candidate cause. No corrected game binary tested.

| Mission and side | Frames | Worst incl. entry ms | P95 / P99 / max ms after 150 frames | Peak process commit MiB |
| --- | ---: | ---: | --- | ---: |
| Outskirts host | 962 | 2136.039 | 35.293 / 42.530 / 158.812 | 3952.5 |
| Outskirts guest | 931 | 3781.558 | 33.367 / 33.617 / 85.031 | 4013.5 |
| Sierra host | 1003 | 2689.367 | 41.768 / 44.660 / 81.091 | 4163.2 |
| Sierra guest | 1008 | 3600.936 | 33.361 / 33.614 / 41.288 | 3914.0 |
| Stationary host | 657 | 2675.093 | 42.797 / 49.853 / 75.153 | 4041.9 |
| Stationary guest | 638 | 2673.815 | 33.621 / 36.710 / 39.236 | 3905.5 |

Wall time Sierra 75.09 s, Outskirts 70.53 s. Workspace 3511830360 bytes
before cleanup. Minimum available RAM/commit 10894/13583 MiB, peak
desktop VRAM delta 2331 MiB. Stationary control 61.88 s, 1760402090
bytes before cleanup, 11087/13944 MiB minimum, 1450 MiB VRAM delta.
No installation changes. The three new focused comparator cases cover
four-slot agreement and divergence and rejection of three and five slots.
Legacy two-slot parsing and missing drift checks remain enforced.

## Installed Ark Preview level 12 — local campaign recovery boundaries

Private copies of c1df9d55 and the corresponding SDL3, MCC content,
Vulkan 640×480 capped at 30, offline, dummy audio.

**Outskirts, two players.** The title's Campaign → Cooperative →
Outskirts → Normal path ran with HALO_H2_COOP_PLAYERS=2 and All Levels
enabled. The count substitutes for controller sign-in. Two opening skips,
HUDs and battle rifles visible in both views at tick 445. The test killed
one unit at 465. At 490 the upper view showed the death camera and the
lower view remained in first person. At 685 both had weapons and HUDs
again. At 750 game_revert returned to 373 per the AI log. At 915 both
views again showed the original HUD ammo counts. Both position samples
at 940 matched the pair at 390 to displayed precision (-592.15, -629.94,
1.55) and (-592.16, -630.95, 1.60). No solo savegame_h2.bin was written.
This is local co-op only, without physical controllers.

Reviewed BMP SHA-256 prefixes 345b0c85, 0381638d, 63041407 and 3e7587db
in tick order before disposal. 1376 mission frames, exit 0 in 65.39 s,
5218.3 MiB peak commit. Workspace 902362874 bytes before cleanup.
Minimum available RAM/commit 12235/16371 MiB, desktop VRAM delta 1458 MiB.

**Crow's Nest local split-screen cross-BSP revert passed.** 020_base
Normal, two players with mission scripts running, opening cinematic off.
No tour, walker or post-revert positioning. HALO_TEST_COMMANDS_FRONT_END=1.
Requested game_save_no_timeout at 40. The engine saved at 55 in BSP 0.
At 93 both players were in valid leaves. A single test relocation at
115 (@goto -60.95 91.12 0.4) triggered a 57 ms native switch to BSP 5.
Both were in BSP 5 leaf 1663 at 119 and 128. Requested game_revert at
130. The AI task state restored once and the script clock returned to
55. At 156 both positions matched tick 93 to displayed precision.
A new checkpoint at 207 recorded two BSP changes. Both positions
remained valid at ticks 275 and 600.

| Player sample | Tick 93, BSP 0 | Tick 128, BSP 5 | Tick 156, BSP 0 |
| --- | --- | --- | --- |
| First | -23.63 43.01 -6.00, leaf 4695 | -60.96 90.95 0.11 | -23.63 43.01 -6.00, leaf 4695 |
| Second | -24.72 42.62 -5.65, leaf 4699 | -60.56 90.95 0.47 | -24.72 42.62 -5.65, leaf 4699 |

1141 frames, max including entry 1805.020 ms. After excluding 150
frames P95/P99/max 35.144/36.834/44.584 ms. Exit 0 in 74.30 s, peak
commit 5219.7 MiB. Workspace 880279252 bytes before cleanup. Minimum
RAM/commit 11983/16373 MiB, peak desktop VRAM delta 1209 MiB.
This verifies recovery after a forced crossing, not walking the seam,
completing a mission or synchronization between separate machines.

**Crow's Nest with the opening cinematic enabled.** Direct 020_base
on Normal with HALO_H3_COOP_PLAYERS=2 and HALO_H3_TEST_DIE=12:a.
Both players started 0.9 units apart. The script clock and game tick
differ during the opening. Both deaths registered at game tick 1657.
The last checkpoint was tick 0. At 1748 the engine reverted and both
players returned at tick 0 at their original positions. The cinematic
zone set ran again and BSP 5 bounds were logged. This proves split-screen
start recovery only. It does not prove restoring a later save across BSPs.

2316 level frames. After excluding 150 frames, P95/P99/max were
33.413/37.467/2045.307 ms. The spike remains unattributed. Exit 0
in 115.31 s, peak commit 4246.2 MiB, workspace 880954247 bytes before
disposal. Minimum available RAM/commit 12702/17308 MiB, peak desktop
VRAM delta 860 MiB.

**Crow's Nest solo cinematic revert.** HALO_TEST_COMMANDS alone suppresses
direct mission start via front_end_testing in halo2_mode.c. That menu-only
run (71.36 s, peak commit 3040.2 MiB, workspace 872490110 bytes before
cleanup) gets no gameplay credit. Setting HALO_TEST_COMMANDS_FRONT_END=1
kept the requested mission active. The cinematic switched to BSP 5 in
50 ms at tick 6. Positions at 36 and 220 were in BSP 5, leaf -1. At 230
game_revert restarted the opening. The scene switched back into BSP 5 in
46 ms and continued past tick 650. No intervening safe checkpoint or
proof of player collision in the cinematic BSP. 957 mission frames,
2877.962 ms worst including entry, P95/P99/max 33.340/33.513/2038.615 ms
after excluding 150 frames. Exit 0 in 71.38 s, 4307.1 MiB peak commit,
902099880 bytes before cleanup. Minimum RAM/commit 12640/17288 MiB,
peak desktop VRAM delta 1008 MiB.

**Crow's Nest BSP test tour.** With HALO_H3_TEST_TOUR=10, cinematics
off, HALO_TEST_COMMANDS_FRONT_END=1 and game_save_no_timeout at 40, the
game saved at 73 in zone set 9, BSP 0. At 225 the position was in leaf
254. At 308 the tour had moved to BSP 5 leaf 1663. game_revert at 312
restored AI task state (one save and one restore) and script clock 73.
The tour immediately placed the player at stop zero and later repeated
the BSP 5 stop. A kill volume then killed the player at (-61.0, 90.3,
-6.3). The tour suppresses normal mission scripts and sets position, so
this checks the engine restore path only. No normal traversal credit.

643 frames, P95/P99/max 33.757/47.452/3458.212 ms after the first 150.
Exit 0 in 63.25 s, peak commit 4506.2 MiB. Workspace 902717908 bytes
before cleanup, minimum RAM/commit 12711/17115 MiB, peak VRAM delta
1012 MiB.

## Installed Ark Preview level 12 — opening mission handoff

Private c1df9d55, Halo 3 MCC, Normal, Vulkan 640×480 capped at 30 FPS.
Direct 005_intro, cinematics disabled, no scripted win input or walker.
A two-player environment request did not start split screen. The launcher
restricts this cutscene to solo. mission_intro called game_won at tick
17. The engine handed off to 010_jungle and recorded the solo mission
on difficulty 1. It placed the Arbiter and four Marines at tick 11 and
saved scripts for zone set 1, BSP 0 at ticks 55, 173 and 340.

| Level | Frames | Max including entry ms | P95 / P99 / max (ms), excluding first 150 frames |
| --- | ---: | ---: | --- |
| 005_intro | 377 | 1123.620 | 33.337 / 33.357 / 33.386 |
| 010_jungle | 1872 | 2225.286 | 34.504 / 44.510 / 58.971 |

Exit 0 in 88.25 s, 4480.2 MiB peak commit. Workspace 901608577 bytes
before disposal. Minimum RAM/commit available 12238/17174 MiB, desktop
VRAM delta 916 MiB. Entry stalls remain. This covers one scripted solo
transition with cinematics off. Combat mission completion, co-op transfer
and uninterrupted cinematics are separate.

## Installed Ark Preview level 12 — Halo 2 profile restart

Pinned c1df9d55, MCC, local Vulkan 640×480 at 30 FPS, offline with a
disposable profile. Drove the native Campaign → Select Level → Outskirts
→ Normal flow with All Levels enabled. The menu needs the full scenario
ID in HALO_H2_MENU_PATH. A bare map name stopped at Select Level and
earned no campaign credit. On the correct path the menu acquired a
profile. Issued two opening skips and game_save_no_timeout at tick 300.
The game wrote savegame_h2.bin at ticks 3, 333 and 373 (52/37/37 ms).
After exit, a fresh process using that same private profile offered a
third menu entry. Campaign → Resume selected Outskirts, difficulty 1.
The first checkpoint log was tick 373 (38 ms). Four position samples
showed BSP 0 leaf 3318. No movement credit from the stationary samples.

- Start 1021 mission frames, exit 0 in 52.25 s, peak commit 5047 MiB.
- Resume 736 mission frames, exit 0 in 38.16 s, peak commit 4550.5 MiB.
- 20971520-byte profile save SHA-256 before Resume
  35c817a4cb7e0f80e91818962119fc42ab280921884f16c3c05b466a369af1a6.
  Rewritten on resume. Workspace 918700810 bytes before disposal.
  Minimum available RAM/commit 12424/16444 MiB, desktop VRAM delta
  1558 MiB. This covers solo profile resume, not co-op or full progression.

Halo 3 has different behavior. ChupathingyCE f901146bd0
port/linux/game/halo2/h3_menu.c, RESUME SOLO GAME, retains the mission
and difficulty only. See the existing Ark solo restart evidence for
the basic menu's Restart Solo. In-process checkpoint recovery is separate.

## Installed Ark Preview level 12 — campaign camera capture

Same c1df9d55 companion as below, Vulkan 640×480 capped at 30.
Native test input after the first 165 mission samples, three holds of
fly:Backspace and fly:R after the first hold. Reviewed the actual BMPs
before disposal. Sierra 117 first person at frame 540 (3a335d09),
weapon and reticle hidden at 633 (a3b176f4), HUD without weapon at 711
(d45fa445), player visible from behind at 787 (17804031). No confirmation
of return to first person or of a clean recording without overlays.
Outskirts frames 307/400/479/553 (e3a8953b/5c93022c/a0ca33ca/fb0d36a4)
overlapped the scripted opening and ended in 2x zoom. No Halo 2 camera
parity credit. Neither test demonstrates Forerunner Machinima playback.

Exit 0 for both. Outskirts 40.23 s and 3829.4 MiB peak commit, Sierra
117 69.31 s and 4056.5 MiB. Joint workspace 1783172381 bytes before
cleanup, minimum available RAM/commit 12441/17441 MiB, peak observed
desktop VRAM delta 1005 MiB.

## Installed Ark Preview level 12 — in-session recovery

Isolated copies of the installed c1df9d55 companion and matching SDL3,
owner's MCC maps, Vulkan 640×480 capped at 30, Normal, dummy audio.
HALO_H3_RUN=play:72 with cinematics disabled. This automated harness
uses infinite ammo and initially prevents death. The native test hook
turns off death protection before killing the specified player.

Crow's Nest 020_base solo saved at ticks 55, 207 and 1156. At 54 s
HALO_H3_TEST_DIE=54 killed the player. The game restored the tick 1156
checkpoint (38.5 s, BSP 0), script clock 1156, 1,350,700 bytes of encounter
data and 81 machines. The walker resumed command_exit_trig, targeted the
door control and cave_a_entry_trig, and advanced to 72 s without forced
waits or zone assists. No claim of crossing the cave trigger. Exit 0 in
131.75 s, 5145.4 MiB peak process commit. 2698 mission frames, P95/P99/worst
36.092/43.393/93.204 ms after the first 150 frames. This verifies a
same-session rollback, not a cold profile restore.

Sierra 117 010_jungle, two local split-screen players. Test input
HALO_H3_TEST_DIE=12:1,32:a. Player 1 died at tick 361, and both were
dead at tick 961. The game restored 1,509,728 bytes of encounter data
and script clock 194. Both players had bodies at tick 194, 5.6 units
apart. The game took a new checkpoint at tick 423 and the walker
targeted tv_cc_08 after passing the original wipe time. No forced
waits or zone assists. Exit 0 in 117.23 s, 4235.1 MiB peak process
commit. 3012 level frames, P95/P99/worst 34.654/36.829/74.252 ms
excluding 150 frames. The wipe case does not establish online recovery.
Largest sampled workspace for these two runs 1782893093 bytes. Minimum
available RAM/commit 12398/16491 MiB, peak observed desktop VRAM delta
1399 MiB. Cleaned up.

Outskirts 03a_oldmombasa, same companion, Vulkan 640×480 at 30 FPS.
Bot seed 9. Requested game_save_no_timeout at tick 300. At tick 600
game_revert rolled the mission back to 388 per the Halo 2 AI log.
The player then moved through BSP 0 leaves 3318, 3316 and 3318 at
ticks 630, 780 and 900. A 20 MiB savegame.bin existed in the temporary
tree. This does not verify a selected profile's savegame_h2.bin or a
cold restart. 1476 frames, P95/P99/worst after 150 frames
34.471/38.963/69.719 ms. Exit 0 in 58.25 s, 4131.2 MiB peak commit.

ODST Tayari Plaza sc100, local split screen, play:61, test deaths
15:1,34:a. Player 1 died at tick 451 and regained a body at 543, 0.4
units from player 0. No safe checkpoint before both died at tick 1021.
The game reverted at 1112 and both players resumed at tick 0 with their
original 2.8-unit separation. Saved checkpoints at ticks 162 and 1440,
including the transition to enc_training02. Zero forced waits. This
verifies the start fallback and new saves only. 2862 frames, P95/P99/worst
after 150 frames 44.788/67.529/467.592 ms. The slow frame is unresolved.
Exit 0 in 130.81 s, 5850.1 MiB peak commit. Joint workspace 1753564029
bytes before disposal. Minimum RAM/commit available 12505/15894 MiB.
Peak desktop VRAM delta 1607 MiB. No installed files changed.

## Installed Ark Preview campaign verification — level 12

Private copies of Latest/Ark/forerunner-odst.exe (SHA-256
c1df9d555b7ee813af446d50dea96d4e67e44301e1609c4a119f221f2a884766)
and pinned SDL3 used isolated saves, cache and configuration with MCC.
640×480 at 30 FPS, dummy audio. Frame percentiles exclude 150 mission frames.
Direct renderer value vulkan selected OpenGL fallback. The launcher
already translates Vulkan to bgfx.

- Cairo Station 01b_spacestation rendered 1858 level frames.
  P95/P99/worst 34.592/35.016/35.546 ms. Six living actors, three deaths,
  1914 script calls including 90 no-ops. No player kill proved.
- Outskirts 03a_oldmombasa rendered 1267 level frames. The @h2run request
  produced no timeline. Five @pos samples from tick 90 through 1080
  stayed at (-592.15,-629.94,1.55), BSP 0 leaf 3318. No movement credit.
- Crow's Nest 020_base stayed on the menu under HALO_NETWORK_TEST=log.
  Ark's front_end_testing bypasses direct launch under that setting.
  Without it the mission saved scripts and checkpoint at tick 33,
  entered BSP 5 at tick 42 and returned to BSP 0 at tick 1674.
  2572 frames, P95/P99/worst 33.334/33.348/170.244 ms. Still waiting
  on cin_base_insertion at 86 seconds. No conclusion about a hang.
  Peak process commit 3043.5 MiB. Paired workspace measured 1753883844
  bytes before disposal. No reload or mission-end proof.

Using the launcher's bgfx renderer value confirmed bgfx-vulkan on both.
Direct mission starts on private copies, no CE network logger.

- Crow's Nest 020_base, Normal, opening cinematic disabled, play:59
  automated walking with the harness's infinite ammo and deathless aids.
  Zero forced waits, 16 jumps, cave_a_marines01 placed five at 45.3 s.
  Checkpoint saved at tick 1391 with scripts, zone set 0 and BSP 0.
  Door control targeted at 56 s. The highway trigger was still pending.
  1756 mission frames, P95/P99/worst 37.473/48.583/89.189 ms.
  Wall 95.55 s, peak commit 5351.4 MiB, bgfx reported 2046 MB.
- Outskirts 03a_oldmombasa, controller bot seed 9 and two cutscene skip
  inputs. Five @pos observations reached leaves 3318 and 3316. Position
  (-592.10,-629.92,1.53) at tick 90 to (-589.17,-629.41,2.25) at tick
  1080. Movement only. No checkpoint logged. 1180 mission frames,
  P95/P99/worst 35.182/39.908/67.037 ms. Wall 49.22 s, peak commit
  3946.2 MiB, bgfx reported 1352 MB.
- Both exited 0. Peak sampled workspace 1774198298 bytes, disposed.
  Minimum available RAM/commit 12503/16239 MiB, peak observed desktop
  VRAM delta 1406 MiB. No claim of full missions, human play, parity,
  checkpoint restoration or validation of a new companion build.

## Private CE d8f9fab524 — matched host-only file games

Two local Win64 clients, D3D11 640×480 at 30 FPS, separate profiles.
Only the host had hostrules.toml. Both clients reported playing and game
over with the same limit, 67 samples each through tick 2010. First game
over sample at tick 1830 in all three games. These were loopback matches.

- Battle Creek Hardcore Oddball, file SHA prefix 68816d6efdd821f9. The
  existing pickup test positioned the last player at the ball and held
  action on the guest. Both credited player 1 with 148 possession ticks.
  net_compare paired 60 playing samples, two transient score mismatches,
  one position mismatch, zero persistent divergences. Time victory only.
- Wizard Gun Game, 27ab80f2d5e50496. Both applied target 8 from score
  38. Two players, no kills, no evidence of live level changes on guest.
  82 ammo discrepancies and five sustained ammo divergences over 60
  playing samples. Tick 120 player 0 pistol 50 vs 79. Not a sync pass.
- Battle Creek Hardcore CTF, 1adc371f13f5ff3e. Both logged flag 0 attached
  to object 43 at tick 180. Final individual scores zero. Capture unproven.

Elapsed 82.0, 80.3 and 80.2 seconds respectively. Largest process commit
2606.6 MiB. Minimum free RAM/commit 12135/16379 MiB. Peak observed desktop
VRAM delta 340 MiB. Largest sampled test tree 1819934083 bytes. Cleanup
confirmed. No change to installed releases or focused test count.

## Wizard file matches — private Win64 d8f9fab524

Wizard e782ad19071efa1c73f30be44feb6b7e073e15f00337e23d877a8e9776f2f3ad,
D3D11 RTX 4070 Ti, 640×480 capped at 30, one local player and seven
Heroic bots, one-minute file limits. Frame statistics exclude the first
150 map frames. Local play only. Separate from the scoped test count.

Gun Game parsed score 38, played to the eight available levels, then
reported game over to 8 from tick 1380 through 1560. Player 4 ended at
9 kills, score 9, 3 deaths. Observed tick / score / weapon definition
(hex) for this player, sampled once per 30 ticks.

    30/0/171   90/1/3c3   420/2/215   690/3/81   810/4/81
    840/4/274  990/5/4a1  1020/6/31a  1170/7/371 1380/9/371

Score 4 retained the prior weapon in one sample and changed by the next.
There was no score 8 sample. Exit 0, 83.39 s, 2607.2 MiB peak commit.
1973 frames, 30.0 FPS, 28.71 FPS 1% low, P95/P99/worst 33.57/33.89/48.07 ms.

SWAT and all four Hardcore bases entered game over at tick 1830 through tick 2010.
All exited 0. Each row lists target, elapsed seconds, peak job commit MiB,
frames, FPS, 1% low FPS and P95/P99/worst frame time in milliseconds.

    SWAT       37  83.14  2582.3  2036  30.0  29.50  33.53/33.83/34.48
    Hardcore   39  83.14  2579.8  2035  30.0  29.42  33.52/33.84/34.33
    HC CTF      4  83.14  2584.1  2036  30.0  29.41  33.51/33.86/34.35
    HC Oddball 43  83.14  2595.2  2037  30.0  29.41  33.58/33.87/34.43
    HC King    47  83.14  2585.1  2036  30.0  28.90  33.56/34.15/35.91

Final individual score fields were all zero in CTF, Oddball and King
despite kills. Timed endings only. No objective scoring or guest claim.
Across six jobs the largest sampled workspace was 888,713,264 bytes.
Minimum available RAM/commit 8995/5319 MiB. Maximum observed desktop
VRAM delta 146 MiB. This is not a per-process GPU allocation measurement.

## CE Gun Game equipment — isolated inventory boundary

The existing game_modes harness compiled the native postspawn, tick,
equip, slot deletion and pickup handlers with the kill and score callbacks.
One host kill replaced the weapon once after a grenade throw. A client
tick left it alone. Shared slots were cleared with one deletion. A failed
inventory insertion deleted the rejected object and retried next tick.
Removing the client guard or skipping the empty-hand retry failed the
corresponding check. Storage, ammo exhaustion and insertion were simulated.
Twelve selected checks passed in 4.88 s at 43.2 MiB peak job commit.
Four were new. No guest replication is inferred.

## ODST 19 and 20 — private Windows compilation

Applied the existing 20 patches from d8f9fab524 to ChupathingyCE
f901146bd0d360575d3b602ae7c751ab5a0723ca with original line endings.
Default dependency preparation stopped in FFmpeg with WinError 2.
Configured with --halo2 --game-browser --without-ffmpeg --without-bgfx.
Ninja generated the MSVC tags and compiled h3_ai_round1.o (276,196 bytes)
and h3_campaign.o (1,864,328 bytes) using two workers in 5.34 seconds.
Peak compilation tree commit was 114.8 MiB. The disposable tree measured
202,582,963 bytes after compilation and was removed. Minimum available RAM
was 8,848 MiB and minimum free commit was 7,600 MiB. No link, renderer,
movie playback or Chasm Ten gameplay result is implied.

## CE Gun Game score progression — isolated native fixture

On 36dcd0f4ec sources the existing game_modes harness compiled the actual
Slayer score adjustment and kill handlers with gun_game_player_level,
gun_game_levels_build and gun_game_player_killed_player. Eight host kills
advanced the weakest-first list from pistol to rocket launcher, with team
and individual counters incrementing once despite replaying each callback
as a client. Score 8 still indexed level 7. Melee demotion respected the
host setting and client guard, and first-level suicide stayed at zero.
Removing the demotion setting check failed the fixture as expected.
Three new cases passed in 2.43 s, peak owned commit 41.5 MiB.

The harness supplies map weapon availability, score storage, player records
and the melee flag. No live inventory replacement, match end or network
delivery claim. The separate Wizard gameplay batch did not start because
free commit was 8015 MiB at admission.

## CE Game Setup file recovery — private d8f9fab524

D3D11 640×480, 30 FPS cap. Opened chupathingy/host/setup_screen directly
with a temporary hostrules.toml. Game Type left from Slayer selected
Arena 37 [FILE] and the log confirmed engine 2, score 37. Replaced the file
with SWAT score 1001 and pressed A. The screen kept Arena 37, reported
"Reload failed. Previous rules kept. Check the TOML file." and the parser
logged rejection. Repaired the same file, pressed A, saw Arena 41 [FILE]
and "Reloaded game type." Log confirmed engine 2, score 41. All three
frames inspected. Exit 0, 24.30 s, peak job commit 2466.5 MiB. This
closes the desktop selector and reload check only. No connected server
or guest. Private rendered checks remain outside the grouped test count.

## CE native file reload recovery on 02f8c71fb3 runtime sources

test_reload_keeps_last_valid_rules_until_repaired passed in the existing
Win64 import fixture (1.72 s suite, 80.4 MiB peak job commit). The actual
gametype_choose_file, folder I/O and standard parser retained score 37 and
enemy vehicle entry through malformed TOML, removal and an invalid catalog
index. The repaired Team Slayer file applied score 41 with entry disabled.
Only two UI writes occurred. Catalog lookup, variant construction and UI
write were fixture boundaries. This does not exercise the extended OpenCE
parser, rendered button feedback or a connected server.

## Private Win64 d8f9fab524 — CE local file gameplay

Blood Gulch SHA-256 50fe52406f075d975e24100a65b26ff696458023dd3509878953052ab0ef858f.
One local bot on D3D11, RTX 4070 Ti, 640×480 window, 30 FPS cap.
First 150 map frames excluded. Times below in ms. No GPU time or
uncapped performance claim. Files parsed with one-minute limits.

- SWAT 01cd7f8d3b52, engine 2, playing to 37 through tick 1740.
  Tick 90 showed separate Warthogs 0 and 2 at (29.23,-90.65) and
  (102.28,-144.73), excluding the turret. 1620 frames, 30.0 FPS,
  29.46 low 1%, P95 33.49, P99 33.84, worst 34.42. Exit 0.
  The capture ended before time expired.
- Gun Game 27ab80f2d5e5, engine 2, parsed 38, playing to 8 through
  tick 1800. gun_game.c sets the winning score from the available weapon
  count. No kill progression observed. 1676 frames, 30.0 FPS, 29.42
  low 1%, P95 33.57, P99 33.86, worst 34.22. Exit 0.
- Hardcore Slayer d7ce4959aab6, engine 2, playing to 39 through tick
  1800. 1676 frames, 30.0 FPS, 29.36 low 1%, P95 33.59, P99 33.86,
  worst 34.81. Exit 0.
- Hardcore CTF 92f274b76d6a, engine 1, playing to 4 through tick 1800.
  1675 frames, 30.0 FPS, 29.40 low 1%, P95 33.45, P99 33.83, worst 34.61.
- Hardcore Oddball 81cc3e8b14ef, engine 3, playing to 43 through tick 1800.
  1676 frames, 30.0 FPS, 29.41 low 1%, P95 33.52, P99 33.84, worst 34.66.
- Hardcore King 8e8b740e0adb, engine 4, playing to 47 through tick 1800.
  1677 frames, 30.0 FPS, 29.46 low 1%, P95 33.61, P99 33.85, worst 34.19.

All six exited 0. 10,000 post-warmup frames. Largest measured job commit
2744.8 MiB. Lowest free RAM 7261 MiB, commit 5467 MiB, desktop VRAM
5829 MiB. Largest sampled workspace 890,939,114 bytes. No observed match
end or peer result. The one-minute capture window is not timeout proof.
These private sessions do not increase the grouped case count.

## Private Win64 d8f9fab524 — PC Custom file selection

PC Select Gametype → Custom → Arena 37 [FILE] → OK. D3D11 640x480
showed SWAT, Teams and Score to win 37. Host log recorded loading
hostrules.toml. Exit 0, 17.25 s and 2509.1 MiB peak commit. This verifies
the file picker through selection. The final image was unavailable for
inspection. Game Setup arrows and lobby acceptance remain separate.

The native server_toml parser, server_rotation and tomlc17 returned the
authored values for all six pending files and the named menu file.
SWAT vehicle_set=2 and Gun Game order=1. The misplaced vehicle_set
control failed on line 3 and identified [universal]. Isolated helper
staged 155935 bytes and was removed. No extra grouped cases counted.

Paired Blood Gulch D3D11 attempt ended before tick data. The guard stopped
both clients at 4792 MiB free commit. No multiplayer acceptance.

## Private Win64 d8f9fab524 — native checks

Both final CE menu translation units passed syntax checks. 19 passed in
4.36 s (17 legacy cases, file cycling, ODST wave routing). Two more passed
in 1.64 s (short ODST pursuit and CE compiled authoring discovery).
ODST fixtures compile the selected functions in isolation. CE incremental
Win64 build 12.56 s, three workers, peak job commit 211.8 MiB. Nonfatal
XML_StopParser LNK4217 warning. Build tree 7,077,496,352 to 7,077,521,227
bytes between scratch admissions. Private CE executable SHA-256
39ff9087d929a2dfc4dec714844b093dd22314a8585bb798ad87f4f08004653b.

## CE file rules, local main after 9bc47e24d0

Six latest_queue cases passed including the new multiplayer opt-in case
(4d7350e8c4). The native team vehicle precedence test passed (dcc663f18d).
The file editor routing test passed in 0.22 s (b922c6bd5a). These are
three additional distinct focused checks. No installed gameplay claim.
The guarded compilation threshold is 4096 MiB each for available physical
RAM and commit. Available commit fell below admission. No guard override.

## Win64 Latest 9bc47e24d0, Infection and direct play

Both installed executable names returned the same infection_forms choices
and seven custom_mode.opence_file_bases via --spark-authoring 1 with no
writes in disposable data. SHA-256 f7dfe566f19d11ecbbd3ff8a882783f8b1b003cc08b369085db65c9be496477f.
The catalog test passed. Deployment and network readiness checks passed
37 cases. No recount of existing focused checks.

Before the desktop loader fix, base = "infection" failed in the desktop
playlist parser. On 9bc47e24d0 a private host alone supplied looktest.toml
as documented in SPARK_INTEGRATION_CONTRACT.md. Two OpenGL 4.5 clients on
one PC reached tick 1950 on the isolated restored map (941c55ae, no
Survival sidecar). The host loaded engine 2, score 50, reported active
Infection with one infected of two players, then result and winner 0
with one human and one infected. Each client resolved its own preference.
This establishes timeout progression, not melee conversion or public play.
Peak individual commit 2137.8 MiB, desktop VRAM delta 1241 MiB, 1946798688
logical QA bytes before disposal. On the preceding fb481163 build a
scripted PC Video Setup click and right press selected Flood Human and OK
saved it to config.toml. A second process read the same config and retained
the value. No claim for physical interaction or distinct shadow poses.

Incremental compile/link 7.89 s, 203.7 MiB peak commit. Guarded promotion
70.0 s after admission, sampled staging peak 469820726 bytes. MegaWorld
c0837526 / 3ebc17a6 and original forest 941c55ae / 10ff8461 passed rendered
startup and simulation advancement in 31.02 and 30.98 s. Logical sizes in
bytes excluding links: Latest 3388458251, Previous 2507067452, playtest-data
1644367318, build/windows64 470719954 including 110985655 obj. Latest config
and Previous binary and config hashes unchanged. No FPS comparison.

## CE Infection combat forms, private 362b5b4bc1

Win64 SHA-256 99760013d284f1ff072c6d4b24e75b4fa8458578d0d93a446482dd1adb676393.
Incremental build 8.86 s, 202.8 MiB peak job commit. The extended native
test rejected unrelated bipeds and stale graph IDs and accepted the
matching biped graph. Both existing PC menu layout checks passed.
No extra focused cases counted.

Two private loopback pairs on one PC, separate copied data, third person,
640×480 capped at 30, seeds 3 and 7, start delay 6 seconds. Temporary
mcc_maps/forest.map was byte-identical to restored 941c55ae, without the
Survival sidecar. The map's own Zombie Apocalypse banner still appears.
Host selected Infection, logged two players and one infected. Host and
guest reached tick 660 in each session. Eleven captures per peer per run.
Sampled frames showed the original uninfected player and the guest's
selected combat form. These were not Survival or online tests.

| Requested renderer | Host / guest preference | Desktop VRAM delta | Largest single process commit | QA bytes before disposal |
| --- | --- | ---: | ---: | ---: |
| D3D11 | human / elite | 303 MiB | 2539.1 MiB | 1941244999 |
| Vulkan | elite / human | 646 MiB | 2623.6 MiB | 2213195450 |

The measurements are functional test observations, not a speed comparison.
The two clients used environment preferences. Menu save/reload, distinct
shadow poses and a full round on this cache were not verified.

## CE Infection presentation, private 5fc49ef67e

Win64 incremental build 12.44 s, 977.6 MiB peak job commit, minimum
13,500 MiB available RAM and 20,963 MiB commit headroom. Binary SHA-256
c972fa4eac0949323a8bd28e2e14b3624cebfc16365fb19805437a024f891e70.
Two new tests in tools/test_infection_forms.py cover generated menu
agreement and native map admission, animation selection, role loss,
seating and death using synthetic data. Five existing round and state
checks including negative controls passed, excluded from new counts.
Seven installed maps_ce multiplayer tag sections lacked both paths.
be_native is solo Extraction. No changes to approved packages.
Player appearance, shadow, multiplayer and settings persistence in live
Infection remain unverified. No release promotion.

## Installed Windows CE 2f61039a3a

Both executable names match the private SHA-256 below. Both returned
2f61039a in discovery. Ark 0b53ca82180a and existing ODST package passed
verification. MegaWorld c0837526 / 3ebc17a6 and original forest 941c55ae /
10ff8461 passed rendered load and simulation advancement, exit 0, 30.89 s
each. These are startup checks only. Peak process tree commit 2346.3 and
1983.8 MiB respectively. Desktop VRAM peak delta 137 MiB. Guarded update
210.17 s including lease wait, 0.30 s incremental check.

Logical sizes in bytes, excluding linked directories. Latest 3388418752,
Previous 2507067452, playtest-data 1644367318, build/windows64 470583643,
including 110910373 in obj. Scratch before and after 7077360041 of
34359738368, highest observed during staging 7546916512. No new compiler
cache. No private Ark promotion.

## CE Sinc import — 2f61039a3a

Private Windows SHA-256 34a7c14bd8dc5a62c77f53dbc3e6582f6a9fb60f5475fdacd96e3e9cd42d6b83.
Build 11.77 s, peak commit 977.4 MiB, LNK4217 XML_StopParser warning.
Two Windows syntax checks and four compiled fixtures passed. A 44100 Hz
input containing 16537.5 Hz and 2205 Hz tones yielded the wanted lower
tone within four sample units outside edge transients at 22050 Hz.

A disposable copy of CE h2-lockout_final.map with a synthetic mono 48 kHz
Vorbis test signal at offset 5044584 loaded in local Slayer with Sinc.
Cache SHA-256 678c81df68b2dc9360e59f148e01342ffbe46c573931a0ba0bccf7045877fd37.
2984 tags, 607 model parts, 246 decoded permutations, one conversion to
22050 Hz. Tick 240 alive, five window frames, last SHA-256
8dca2fad2adf75986a9d120245db3a16600c1dd462e1dd7523d1821fa1c51624.
15.89 s owned tree, 2043.3 MiB peak commit, 140 MiB desktop VRAM delta,
1368004830 staged bytes before disposal. This validates import and play,
not audibility of that specific Elite bark. The original map was not edited.

## CE A10 dedicated guest audio, private 6292f20f8d

Follow-up to the headless tick 990 case below. Same executable 9942d469e7db,
one dedicated loopback server and one hidden rendered 640×480 guest. The
guest reached tick 1290. Its 48 kHz native mixer log recorded x10_music01
once and keyes01 once during the 35-second capture. Script impulses keyes01
and cor01 reached the guest at ticks 1041 and 1141. Six window frames,
last SHA-256 88b18f22a1f1662a2bf67feb67959824a7ce6c2b7ac8ba5ad21fd6f156d48999.
Guest 52.56 s and server 58.94 s, peak commit 2045.8 and 1620.8 MiB,
desktop VRAM delta 156 MiB. Staged footprint before disposal 2316382982
bytes. No recordings retained. This checks mixer events on the guest
using dummy audio output. No claim for human listening, the end of the
long cue, speech animation, seeking or internet play.

## CE dedicated campaign sound, private 6292f20f8d

Windows x64 SHA-256 9942d469e7db6ecb9a02609a571a8193518f0d40ce4c6226f945fe69a47ff996.
Guarded incremental build 8.06 s, 202.8 MiB peak commit, LNK4217 XML_StopParser
warning. Scratch before build 7,077,338,736 bytes. Three syntax checks and
36 host sound cases plus two targeted cases passed. Four new cases including
a negative control. The idle type change compiled only.

Stock Xbox A10, isolated loopback --server and one guest with audio and
rendering disabled. Server started co-op, guest reached tick 990. Process
tree peak commit 1620.2 MiB server and 1626.9 MiB guest, elapsed 48.42 s
and 42.09 s. Staged footprint 2,266,570,249 bytes before disposal. No
matching script impulse or looping sound lines in stdout. This proves
neither cutscene sound expiry on a live client nor jaw sync or replay.
Keep paired audio acceptance open. No installed or public session.

## CE Delta Guide, private Windows 974d82456b

Win64 SHA-256 529e69118a42c07b6b73fb98e115c60a0346b6a06fda416ccee3a1cbcd678cbf.
Grouped build elapsed 106.08 s including lease wait, owned tree 9.94 s
and peak commit 265 MiB. LNK4217 XML_StopParser warning. Three source
checks and two new native Guide cases passed. Browser offline policy
case also passed. Native cases check cursor sound calls, not audible output.
Isolated Blood Gulch 640x480 capped at 30, exit 0, live tick 240,
five frames, 2023.4 MiB peak commit. Staged files measured 931202944
bytes before disposal, not a continuously sampled peak. No FPS claim.
The underlying game buffer omitted the Guide even with DELTA: opened.
HALO_SCREENSHOT_WINDOW=1 captured the composed 640x480 window. Reviewed
Party with "Internet play is off." and no party action rows, PNG SHA-256
74f917dbb98ca8d0cd13fad711f133509a962237d264740b9c1cb87b571c16a4.
No release change. Captures and temporary directories disposed.

## Private ODST 20 — source verification

On f901146bd0 all 20 patches applied and reversed across 14 paths,
3,513,957 bytes patched and 3,491,111 restored. Original file hashes
matched. The scratch directory was removed. The existing Ark credits
test passed with patch 0020 included. No runtime promotion.

## Private ODST 19 — source check only

ChupathingyCE main matched the pinned f901146bd0. The offline player used
horizontal waypoint distance and immediately retried even paths exhausted
on the search tick. These are potential contributors to the 694 searches
in run 18. Their effect on gameplay remains unmeasured. 8afbe064eb uses
3D squad waypoint distance, retains the normal search interval for an
immediately exhausted path and retries a different live squad on stalled
headway. It makes no changes to enemy AI or wave scoring.

All 19 patches applied to 14 paths and reversed to the original bytes with
command-local core.autocrlf=false. Patched tree 3,513,530 bytes, restored
3,491,111 bytes, scratch removed. Patch source credits passed. No build,
wave clear or performance result. Commit headroom below 4096 MiB.

## Private ODST 18 — added-floor search verified, Chasm Ten still stalls

f21057de2d, base f901146bd0. Win64 SHA-256
e428fcb0c698ec941b19c7bd56bc5268a546bf4ee749ea5025414524c849edf9.
All 18 patches apply and reverse. Credit checks passed. The budget fixture
initially missed TRUE in its stand-in header, then passed after correction.
Configure / media / Win64 68.62 / 84.67 / 135.80 s, peak commit
119.4 / 216.9 / 908.5 MiB. Disposable build 1182224121 bytes.

Identical settings to 17, MCC l200 insertion 6, Easy offline Vulkan 640x480,
30 FPS cap, 75 simulated seconds, HALO_H3_NAV_ACTORS=1. 111.47 s wall,
5557.1 MiB peak commit, 1410 MiB desktop VRAM delta, 901623865 bytes staged.
18 frames, last 16fae4ba4e0dacb759b8ac2660e61f8dd98c724d446e569a881528a373721b78.
Mesh registration passed. 29405 extra surfaces beside 82894 originals,
52365 extra vertices and 89762 extra edges. Zero damaged rings reported.
Navigation indexed 27058 of those surfaces. At tick 1800, 904 searches on
added floors and 46 on original. Accepted follow orders 13/55 vs 1/86 on
17, missing starts 22/55 vs 56/86. These are samples, not stable rates.

Wave acceptance FAILED. One kill, 50 points vs two kills and 70 on 17.
All 22 missing starts belong to e3610000. No survivor moved over 0.5
units during the final sampled intervals. At 67.2 s the automated player
was behind surface 28716 at (146.7,-21,-41.6) targeting (145.5,-20.5,-39)
with a zero-step path. It made 694 searches, 394 unsmoothed, up from
170 and 4. No forced waits. Do not enable by default or infer a speedup.
No human or online result. All three private kits and session copies removed.

Installed checks after disposal passed, CE bf1964ce and ODST c1df9d55.
Bytes Latest 3388407716, Previous 2507067452, playtest-data 1644367318,
build/windows64 470557467 including objects 110897360. Build usage
7077333865 before and after. Shared guard released.

## Private ODST 17 — instanced floor build rejected

06f0cb72ce, Win64 SHA-256 1113e5219cd936e5cf2600dc7c82961c3008dddf4f8757ebdb5b34257d93343b.
Patch application and reversal, attribution and compiled loading conditions
passed. Configure / media / Win64 70.80 / 78.86 / 134.91 s, peak commit
120.4 / 221.2 / 908.7 MiB. Disposable build 1182205137 bytes.

Chasm Ten, same private Vulkan case with the override enabled. 111.64 s,
peak commit 5736.9 MiB, VRAM delta 1473 MiB, staged 901632763 bytes.
18 frames, last cd2bb79cfbdb608935db80996e886a51b663d534fd93c3c3d6d8d7c2fe83a150.
Two kills, 70 points. One route accepted of 86, 56 missing starts.
Initial wave stalled with no forced waits. The process exited normally
but the required surface addition check failed. The loader now gathered
63442 faces from 1893 objects. The resulting 38942 faces, 116608 edges
and 143680 vertices could not fit in the remaining collision storage.
Even before the original map is counted, vertices exceed the existing
131072 limit. No promotion. Temporary kit and session removed.

## Private ODST 16 — alternate follow positions

Base f901146bd0, patch series through 70b377466c, binary SHA-256
d68838872cfeab1f6aa0c81398841ef8e831fdcb7abfd010e7ee548329668e4a.
All 16 patches applied and reversed. Compiled selector and retry checks
and packaged credit check passed. Configure, FFmpeg and Win64 build
78.56 / 79.41 / 135.94 s, peak commit 119.0 / 222.9 / 910.2 MiB.
Disposable build 1182203916 bytes. Private kit and both sessions removed.

Chasm Ten l200 insertion 6, Easy, offline Vulkan 640x480 at 30 FPS,
75 simulated seconds, five squads of one. No forced waits. E3640003
tried 16 distinct goals with native navigation and 27 with the override.
Neither run cleared the initial wave. Both rendered 18 frames.

| HALO_H3_NAV_ACTORS | Seconds | Peak commit MiB | Desktop VRAM delta MiB | Stage bytes | Missing start / attempts | Accepted routes | Kills / score |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | 109.89 | 5907.7 | 1473 | 901573135 | 56 / 87 | 1 | 2 / 70 |
| 1 | 108.97 | 5906.8 | 1602 | 901681849 | 65 / 110 | 0 | 1 / 50 |

Final frame SHA-256 respectively
05313508e3edd8a99ec54b5b1d69b1abc72761503d4314ae2fb9f66f1a655a37
and dc875988080efb4ffe229674fc653cf9f70b51636c4cca5a2b9a38ded5ec335d.
The on/off comparison did not actually exercise an added floor mesh.
The installed MCC l200 header names levels\atlas\l200\l200. Upstream
navf_wanted excludes atlas at construction before actor routing runs.
No score or timing benefit inferred.

## Win64 CE bf1964ceba

Installed forerunner.exe and halo.exe both report bf1964ce. SHA-256
5737be0b5173c2ab4c6b6d482995b20bb5101442755c5d0434006528ca878b80.
Spark discovery and installed Ark checks passed with level 12 unchanged.
Two source checks and two compiled fixtures passed covering rejoin
identity, public to private probe reuse, password and offline gates,
singular/plural host notices and deferral on a busy lock. These fixtures
use simulated peer state. No external broker or Discord test.

Four-worker incremental build 10.19 s, peak commit 223.4 MiB. Total update
79.27 s. Rendered startup with simulation advanced on MegaWorld c0837526
with 3ebc17a6 (30.84 s, 2347.5 MiB peak commit) and forest 941c55ae with
10ff8461 (30.86 s, 1984.2 MiB). Desktop VRAM delta 136 MiB. After cleanup
in bytes: Latest 3388407716, Previous 2507067452, playtest-data 1644367318,
build/windows64 470557467 including objects 110897360. Build storage
7077330433 before, observed high 7547088305, 7077333865 after.

## Win64 CE 60b3040da5

Installed forerunner.exe and halo.exe both report 60b3040d, SHA-256
984e5224f9d8ed419797a46b3504dc9cf8cf828bab494de820f593f3115d0b70.
Ark verification passed with ODST level 12 unchanged. Native loopback
tests in test_p2p_host_port.py passed (3), Workshop history and Guide
checks passed (9). These include three new cases. No broker session
or interactive Workshop subscription was used.

Four-worker incremental build 8.53 s, peak commit 203.5 MiB. Total update
77.53 s. Rendered startup and simulation passed for MegaWorld c0837526
with 3ebc17a6 (30.92 s, 2348.1 MiB peak commit) and forest 941c55ae with
10ff8461 (30.86 s, 1984.7 MiB). No mission or wave completion claimed.
Desktop VRAM delta 136 MiB. Bytes after cleanup: Latest 3388405992,
Previous 2507067452, playtest-data 1644367318, build/windows64 470554035
including objects 110895044. Build storage 7077305169 before, 7547084869
observed high, 7077330433 after, budget 34359738368.

## Installed CE 92d11e1670 and private companion 15

Both Win64 names report 92d11e16, SHA-256
599f94b447fc242ec4504c173929dea87ccf7ffd53e109bd5da50f36e0e723ac.
Installed Ark checks passed, retaining level 12 c1df9d55. CE incremental
8.73 s, peak commit 204.4 MiB. Total update 229.25 s including queue.
Current MegaWorld c0837526/3ebc17a6 and forest 941c55ae/10ff8461 both
rendered and advanced simulation in startup checks of 30.95 and 30.91 s.
Peak commit 2347.2 and 1983.1 MiB, desktop VRAM delta 136 MiB. These
checks do not establish mission or wave completion. Native browser pointer,
pin and password fixtures passed. Live broker/controller acceptance open.

Bytes after cleanup: Latest 3388402589, Previous 2507067452, playtest-data
1644367318, build/windows64 470528771 including objects 110887889.
Build storage 7546845406 observed during update, 7077305169 after.
Spark d1b3b3af reported both peers regrouping at tick 360 and reaching
group two at 384 on the prior installed CE 955f121a, not this revision.

Private Ark f901146bd0 through 0015, SHA-256
b343592af851b8e82c22d0504b9711db9f79f5b51a86c5a109158968bc161b85.
All patches applied and reversed. Native follow fixture and notices passed.
Configure/FFmpeg/companion 81.94/80.22/135.88 s, commit peaks
119.3/222.0/899.5 MiB. Temporary build 1182200381 bytes.
Same Chasm Ten Vulkan 75 s case as level 14, 109.78 s wall time,
5906.8 MiB peak commit, desktop VRAM delta 1474 MiB, staged 901704677 bytes.
18 frames, final 8d5b204a6779f9d9efd93b1b87b3a04276afac1db4e9bddb2a1e15f01f20d308.
Two kills, 70 points, no forced waits. No clear. All 88 logged route
attempts returned false. Surface NONE for e3610000 (46) and e3630002 (10).
Valid starts for e3640003 (27, including 80216 to 80161) and e3620001 (5).
At 70 s the play driver reported no headway for 25 s on a one-step path
from (159.8,-28,-37) to (151.3,-28,-30) with no floor ahead.
No evidence of player route completion. Workspace and private kit disposed.

## Private 3705353046, CE controller entry and ODST routing

CE Windows incremental 11.7 s, peak commit 206 MiB, SHA-256
d90d94c4d89058fb961e5b60f6742a4b69017b899777314d169cdcb65df063c7.
14 browser and credit checks passed including masked controller entry,
cancel, invalid input, 32 characters, and typed submission. Broker and
physical controller acceptance pending. No installed changes.

Ark f901146bd0 plus 14 patches applied and reversed. Paired compiled
guard fixtures checked rejection, retry, flying and non-follow behavior.
Configure / FFmpeg / companion took 84.52 / 79.41 / 135.44 s with peaks
120.8 / 219.6 / 898.1 MiB commit. Staging 1182196092 bytes. Private binary
ac6d501c9652465666d52bd4e1096ae3dd396b42aefec83ac33f85168cb8077b
ran the same native Chasm Ten case below for 109.77 s wall time,
5160.9 MiB peak commit, 1537 MiB desktop VRAM delta, 901532434 staged bytes.
18 frames, last 77aeba3d21a0e64fd3ec3b1decf7428523fc20bcb3532f5868e90a9c08102d93.
Two kills, 70 points, no forced waits, no wave clear. All 64 logged follow
attempts had surface -1. Three survivors remained, none moved over 0.5
units between samples at ticks 1521-2121. Retry did not resolve the stall.
Direct start with explicit routing does not exercise menu selection.
Private workspace and companion disposed. Latest remains 3849b85b81.

## Chasm Ten navigation comparison

Installed companion c1df9d55, Vulkan 640x480 at 30 FPS, Easy insertion 6, 75 simulated seconds each. Added/native routing took 109.94/109.88 s, peak commit 5201/5081.5 MiB, desktop VRAM delta 1473/1409 MiB and staged 901499157/901614816 bytes. Both scored 70 with three survivors moving under 0.5 units between samples at ticks 1520-2120. Native route e3610000 from surface -1 to 80657 failed. No clear or human-play conclusion. All 13 patches applied and reversed, three compiled selector tests and notices passed. Patch 13 awaits companion integration.

### Installed 3849b85b81

Both Windows names report 3849b85b and SHA-256
955f121ac60a5c3f35ebc115d005477ae54feb54bb9376943d7d15fb3532865a.
Ark verified, level 12 companion identical to the private tests below,
notices 4109fb9bafd7da663f78df5757c89b8c40506063b2898e1b2be1ad88aedd92ba.
76.62 s update, incremental 6.98 s (202.4 MiB peak commit). MegaWorld and
restored forest passed rendered startup and simulation in 30.95/30.94 s.
Bytes: Latest 3388396195, Previous 2507067452, playtest-data 1644367318,
windows64 470514813 including obj 110880968. Build usage 7649328624
observed during staging and 7077291211 after kit disposal. No added cache.

### ODST companion 12, offline MCC gameplay

c1df9d555b7ee813af446d50dea96d4e67e44301e1609c4a119f221f2a884766
on f901146bd0 plus patches through 0012. All twelve applied and reversed
in a private index. Four workers, 79.55 s configure, 79.27 s FFmpeg and
136.09 s target. Peak commits 119.9, 221.2 and 897.1 MiB respectively,
1182196430 bytes staged. CE incremental 7.53 s, 204.2 MiB peak commit.
Fourteen focused cases passed in 1.50 s. Includes play-driver targeting,
launcher discovery, replacement, rollback and packaged credit checks.

Vulkan 640×480, cap 30, Easy, seven spares, upstream play driver with
infinite ammo, deathless off. No forced waits. The driver now seeks living
wave squads. This changes test movement only. Neither run demonstrated
wave clear or live bonus reinforcements.

- Alpha Site sc130/5, start 11, BSP 2. Four squads, 13 enemies. Six
  credited Grunts, 60 points. 85 path searches, one script stall, no
  abandoned goals. 180 simulated seconds in 215.06 s, 4882.6 MiB peak
  commit, desktop VRAM change 1403 MiB, 924003590 bytes staged.
  Last complete frame 8f44dac741393221e99e295545944bff8de6a913a3321ca9c38cb0e49876837c.
- Chasm Ten l200/6, BSP 6, zone set 9. Five squads, five enemies. Jackal
  sniper and Brute captain credited 20 and 50. Seven abandoned targets,
  256 path searches. The driver repeatedly selected sq_sur_wave_07 at
  (151.3,-28,-30) from near (159.7,-27.9,-37) facing surfaces 17843/4.
  240 simulated seconds in 280.36 s, 5259.1 MiB peak commit, desktop
  VRAM change 1473 MiB, 935962832 bytes staged. Game exit 0 but the
  shared-arena-only insertion message assertion failed before frame checks.
  A 75 s focused capture checked the actual l200 survival mode, insertion
  setting 6, BSP 6, set_survival, five living enemies and complete frame
  c0f08ceb13a62c1b1ee77e5efda59e6db7dbb41372ba08c848c793b425c87ff3.
  Same score 70. Elapsed 109.61 s, 901554391 staged bytes, 5248.9 MiB
  peak commit, desktop VRAM change 1474 MiB. Temporary sessions disposed.

### ODST bonus families and opening-wave diagnosis

0011 adapts Milenko's #3728 search on f901146bd0. Native before/after
fixtures compiled the actual search loop with classified squads. Upstream
returned no family with a named B2 wave available, or selected a bare
fallback when both existed. The correction selected B2, accepted the
local initial family if necessary, retained dedicated bonus priority,
and still populated bare-only encounters. No available family terminated.
Two cases and packaged credit check passed in 0.65 s. Eleven patches
applied to an isolated index and reversed to an exact clean base.
Pending companion build and live acceptance.

Separate installed level 10 Alpha Site Vulkan check, sc130 insertion 5,
BSP 2, start 11. HALO_H3_PLAY_ENEMY_HOLD=1, 150 s simulated, 184.80 s
elapsed, 4 squads, 13 enemies, 4 credited kills to 40 points. One
abandoned goal, zero path searches or forced waits, no wave clear.
This predates bonus selection. 30 frames, last complete frame
8668b0a96ca7510b771a404ae17a43b0f63a55cc7c6312a92b63297d94713b6f.
Peak commit 5551.6 MiB, desktop VRAM delta 1404 MiB, 916497224 bytes
staged at exit and disposed. Do not repeat the enemy-hold comparison.

### CE host recovery with two profiles, 20ef68fac2

FORERUNNER_TEST_COOP_PROFILES=1 in test_windows_campaign_sessions
reproduced host profile unavailable on 51291c22. ChupathingyCE f901146bd0
also looks up directories without refreshing a dirty catalog. Local correction
uses the native list lock order. Six focused checks passed including invalid
prefixes, case, separators, playlist compatibility and cached enumeration.

Private Win64 bd8c2eef31c8a729e52784e0f53ae61962731321cdd345339e6fde5fc5ed96f4
saved and resumed B30 tick 184, checkpoint 21290356 bytes. Two distinct
catalogued folders with identical profile data, remembered path selected.
Sibling contents and solo save unchanged, no guest checkpoint. Fresh local
host and guest reached 330 then 360, five and six paired samples, maximum
position deltas 0.003606 and 0.355970 within harness tolerance. Guest frame
d74fe79ed47251197e4f96943b12cf6ddac19e35515d560d8336f73c298300a0.
42.33 s, 2523624842 bytes staged, largest job commit 2497.6 MiB, desktop
VRAM delta 326 MiB. No interactive profile switch or remote PC claim.

Latest 20ef68fa installed after revision relink. Both names SHA-256
30856f610a27be33a9e98870cf33bdb511749789b19e473ecb5b1b93b10c744d.
Discovery and Ark verified. MegaWorld and restored forest loaded and
advanced in rendered smoke tests, 30.92 and 30.88 s. Guarded updater
174.61 s including queue, incremental build 5.45 s, 202.3 MiB peak commit.
Bytes: Latest 3388394285, Previous 2507067452, playtest-data 1644367318,
windows64 470514810 including obj 110880966. Build usage observed at
7546824367 during staging and 7077291208 after cleanup. No added cache.

### Offline ODST level 10 and CE launcher 51291c2237

Private MCC Alpha Site sc130, insertion 5 chose start 11 on BSP 2.
Easy, seven spare lives, Vulkan 640×480 capped at 30, upstream play
driver, infinite ammo, deathless off, no forced waits. Four of four
squads spawned with 13 enemies. Four Grunt minor kills scored 10, 20,
30, 40. One driver stall and abandoned goal. No wave clear, second
wave, multiplayer or human acceptance inferred. Exit 0 after 120 s
simulated, 155.28 s elapsed, 25 frames, last complete frame SHA-256
53bfc8fadb735b2664aadc74820ef7ad0eb4947a9809bd98399dcd82c7e9152b.
Peak process commit 5721.7 MiB, peak desktop VRAM change 1664 MiB,
minimum physical/commit headroom 12424/16650 MiB. Disposable session
910314075 bytes at exit. Companion SHA-256 d9426a12f1d9528b03bcd7da3068738130fd0f2ad5bdaf9a55e14707f2405b1e.

Grouped Windows build at four workers. Configure 80.55 s, FFmpeg 7.1
80.30 s (222.3 MiB peak commit), target 136.33 s (904.4 MiB). Two
prior setup failures (70.66 and 74.94 s) required Git sh.exe, relative
../src and SHELL=sh.exe for mingw32-make under a spaced project path.
Staged 1182193748 bytes before disposal. Incremental CE 13.11 s,
204.4 MiB peak commit, existing XML_StopParser LNK4217. Fourteen checks
passed in 1.95 s including a new native wave lifecycle case, discovery,
transaction rollback and credits. Only one new case counted.

Installed Latest 51291c22. Both executable names report the same build
and SHA-256 f64ef30035064654728ac6fd81f45ba5ac2cbb55124e3334a3b06641b1f1dfb2.
Ark package verified. Guarded update 101.88 s including queue, 7.17 s
incremental link. Rendered startup and simulation advanced on MegaWorld
c0837526/3ebc17a6 (30.91 s) and forest 941c55ae/10ff8461 (30.89 s).
Bytes after promotion: Latest 3388394285, Previous 2507067452, playtest-data
1644367318, windows64 470514484 including obj 110880640. Build tree
7649325161 observed during staging, 7077290882 after verified kit disposal
under the 32 GiB budget. No separate compiler cache created.

### ODST scoring watcher, private source patch 0009

On the pinned f901146bd0 scoring code, retaining a dead actor with a recent
player attacker gave 20 points for one 10-point kill over two ticks. The
patched watcher awarded 10. Both native controls passed in 0.48 s using
simulated actor and attacker records. Covered first-observation death,
handle reuse, actor removal before resolution, allied and invalid attackers,
credit expiry, tick wrap and 600 simultaneous watches. Credits check passed.

All nine patches applied in a temporary index and reversed to the upstream
tree. Patched h3_survival.c SHA-256
2470549dd1fd815cb889e8a3a6c70231dd8132f6212f2ab74ae81cbe987c42b4.
Win64 Clang compiled its non-stub object (89126 bytes) against upstream
headers with h2_port.h, Windows POSIX includes and the local generated
MSVC tags. 0.95 s, 25 MiB peak commit, 21678185 staged bytes, disposed.
No companion link or gameplay claim. A retained dead actor is a conditional
reproduction, not a finding that this caused either arena's lack of a kill.

### Offline ODST progression on the installed companion

Guarded disposable copies of efb53019, MCC, Easy, seven spare lives,
640×480 bgfx Vulkan at 30 FPS. Upstream play driver with infinite ammo,
deathless disabled, no forced waits. These are partial gameplay results.
Both runs exited 0 at their limits, neither showed a scored kill, wave
clear or populated second wave. No claim about human play or online.
No retained QA directory.

- Chasm Ten l200/6, five squads and five enemies. 100 simulated seconds,
  134.41 s elapsed, peak commit 4468.9 MiB, desktop VRAM delta 827 MiB,
  905790608 bytes at exit. 22 captures, last SHA-256
  64f05de4ce80ff97e4fe6f70ce47da5bfc5bc395a90baf5f43b971ff6762821a.
- Lost Platoon sc110/4, six squads and 24 enemies. Respawn observed
  with six lives remaining. At 60.5 s the player pursued a visible enemy
  in BSP 4. The wave living count was still above or equal to the cleanup
  threshold at the 115 s limit. 168.83 s elapsed, peak commit 4189 MiB,
  desktop VRAM delta 1026 MiB, 915050476 bytes at exit. 28 captures,
  last SHA-256 da4299134114c97cdd13a9959b0e494816f79e10b269b142e83757605db4b1a1.

### Installed Windows c3ac0f489e

Latest/forerunner.exe and hidden Latest/halo.exe both reported c3ac0f48
through Spark discovery. Both SHA-256
4cc35a9abf900385db681588773a7b19fa7f7546505cd29141160728b03bc95d.
The installed checker separately verified Ark nightly 0b53ca82, the
patched ODST companion efb53019, and both existing map/mode pairs.

- MegaWorld c0837526 / 3ebc17a6 loaded and advanced with rendering enabled
  in 30.88 s, peak commit 2348.1 MiB.
- Original forest 941c55ae / 10ff8461 did the same in 30.89 s, peak commit
  1987.0 MiB. Neither is an end-to-end mission or independent network test.
- Grouped update 77.47 s. Ninja 7.12 s, four workers, 203.9 MiB peak commit.
  Minimum available RAM/commit 13131/19552 MiB, desktop VRAM delta 136 MiB.
  Managed build bytes 7077280536 before, 7546810026 sampled at promotion
  (469529490 increase, not a continuous peak measurement). Windows64
  470504138 bytes including 110877215 object bytes. Latest logical size
  3388374655 to 3388385362, Previous 2507067452 and playtest-data
  1644367318 unchanged by size. No separate compiler cache added.
- The B30 result below belongs to the private executable. Only evidence
  changed from that source to this installation.

### Private d830efd8a5 Windows gameplay

SHA256 521922a425b742af914c45399e7fdf688762fa89dcb8b023de9182d95a982f52.
Incremental Ninja 11.45 s, 249.5 MiB peak commit, 357.42 s including
queue. LNK4217 XML_StopParser warning. Scratch 7,077,278,037 to
7,077,280,536 bytes before gameplay.

Two local B30 peers, 3x enemies, FORERUNNER_TEST_COOP_SCALED=1.
Save and Continue both read tick 2311, 21,290,356 bytes. Actor checker
passed 794 and 744 observations across 10 and 11 snapshots. Common
moving/damaged/dead counts 31/10/2 and 33/13/1. Max position differences
0.112 and 0.230. Zero persistent divergences at default tolerances.
Guest Vulkan frame 0cd6bf47560ee2b1cfcbb6427706366fbfb9f7f0374c4e0a39158014f8872aca.
123.64 s, largest process peak commit 2580.3 MiB, desktop VRAM delta
379 MiB. Staged 2,579,347,908 bytes at exit, disposable directory gone.
This is private local coverage, not an installed or independent PC test.

### CE idle actor vitality

Checkpoint epoch, vehicle push, kill feed and actor comparison suites
passed 83 cases in 9.60 s. The host aftermath harness covered body and
shield damage, excluding player and lethal hits. An idle actor outside
its distance update phase retried after the first datagram was dropped.
The matching region received current vitality twice and the actor left
the send list. Peak test tree commit 43.5 MiB. No packet format change.

Spark reported e2c70026 body 0.583333 vs 1 at tick 555 on 3a20f3cb77,
cache 378a7e30fddcb093e206925c5cf8b3f1a8324343fe79cdb56dc3d8357137ba3a.
The temporary cache was disposed. The sender case verifies a possible
cause and does not establish that this exact gameplay discrepancy is fixed.

### CE game discovery and master protocol on Windows

102 passed in 59.81 s, one skipped. Online Games, lobby intake, master
protocol and enemy vehicle entry. Peak test tree commit 99.2 MiB. The
master's external repository was absent, so only the checked-in vectors
were exercised. Tested older lists, key and lock preservation, future
columns, both Ark names and all 256 byte values on LAN and broker paths.
The newer-host negative control now models a table extended by one
version when the built-in maximum equals the running version. No live
service or public joins tested.

### CE co-op B40 checkpoint under simulated datagram loss

- FORERUNNER_TEST_HIJACK=restore-loss on the existing Win64 private campaign runner. Both peers confirmed 50 ms receive delay and 15% simulated datagram loss configured. This is loopback, not measured WAN loss. Both sessions passed the same restored health, seat and position checks at ticks 1350 through 1530 in 30-tick steps before AI resumed. Both reached 1770.
- Baseline 8db126f1, driver e48500e1, max axis difference 0.037442. 72.78 s, host/guest peak commit 1634.3/2676.6 MiB, desktop VRAM delta 451 MiB. Vulkan guest frame 4b65482e7c1282f0020256d47ac266fdc03eae513dacfdf51b050b68bec5560c. 2593263683 staged bytes at exit.
- Candidate 9c10241f33f4bc5742c0ac30270484dda46322ab73761382b6e69105073c9700, driver e48600e4, max axis difference 0.035744. 72.86 s, host/guest peak commit 1634.4/2694.1 MiB, desktop VRAM delta 448 MiB. Vulkan guest frame 3b994c3c2f6d6824bb543c78e9d6072719d9df1ddde829e90d5ad35691236e6b. 2584734569 staged bytes at exit. Ninja 8.08 s (164.19 s including queue), 202.9 MiB peak commit. Scratch baseline 7077277460 to 7077278037 bytes. No performance claim from these randomized samples.
- A separate native sender test discarded every datagram, exercised full and partial batches for two regions and counted reliable deliveries. Only the restored tick used the stream. The next two used ordinary datagrams. Starting a new map cleared pending delivery. This isolates sender behavior, not end-to-end delivery under complete loss. No installation.


### B40 checkpoint revert during a private co-op Scorpion boarding

- On 6eba97a0 the host restored e48500e1 on foot with full health, but the client still had the actor seated in e2ab003c at 0.675720 until AI resumed. Revert from 1291 to the image at 1171, preserving the network clock. Clearing local boarding alone did not refresh an idle actor.
- FORERUNNER_TEST_HIJACK=restore, FORERUNNER_TEST_COOP=1. Private Win64 SHA-256 8db126f16c6a1d0a2bf1e634c203e62757d284c41cc41b4e30e511bd97154417. Ninja 2.94 s, 176.3 MiB peak commit, 353.83 s including shared queue and admission. Scratch baseline 7077277350 to 7077277460 bytes.
- Same B40 sequence with restored on-foot actors included in the existing transition retries. Guest struck the hatch, both saw damage before the revert. Host and client both saw e48600e4 alive, at full health and unseated at 1350, 1380, 1410, 1440, 1470, 1500 and 1530, before the resume cue. Maximum absolute per-axis difference 0.021549 world units. Both reached 1770. Guest Vulkan frame completeness SHA-256 83855b50bc23404e0acdba2a7edc5f8f10c8cce1318c86f32830c8b66108a221.
- 72.78 seconds, host/guest peak commit 1628.0/2644.6 MiB. Minimum RAM 12852 MiB and commit 17618 MiB available, desktop VRAM delta 420 MiB. Staged 2586812893 bytes before disposal. This verifies same-PC loopback, without induced packet loss. No release update.


### Private B40 lethal hatch takeover and checkpoint handling

- Win64 SHA-256 6eba97a03e2c2e478b32e9f9c8ccd1e90dfada962e6a1f146fe598cfe2b4a7fb. Ninja 6.84 s, 214.8 MiB peak commit, 7.67 s with admission. Scratch admission baseline 7077277266 bytes before and 7077277350 bytes after compilation.
- FORERUNNER_TEST_HIJACK=takeover with the same two-player B40 setup. Halt unrelated AI fire for the strike sequence. Guest e45301e4 boarded e2ab003c. Driver e48800e7 dropped from 1.0 to 0.353277 host / 0.353271 client in the sampled strike window. Both saw death, detachment and at least two subsequent observations of the guest driving seat 0 before AI resumed. No Warthog-style ejection. Both reached tick 1770. Automated Vulkan guest frame check 97ee00d86feb912dc2d3dde565d4607449870698c59b05e1bfd733828b96252a.
- 72.75 s, host and guest peak commit 1628.7 and 2639.5 MiB, minimum available RAM 12973 MiB and commit 17817 MiB, desktop VRAM delta 416 MiB, 2574150907 staged bytes at exit before disposal. Same-PC loopback, no promotion.
- All 11 test_checkpoint_epoch.py cases passed. The new native case invokes both production boundary handlers with a counted boarding reset. It requires a reset on a newer trusted boundary and rejects duplicate, stale, unauthorized or unreliable examples. test_local_boarding separately verified the real reset releases a held boarder.


### Private Win64 Scorpion hatch damage and jump

- FORERUNNER_TEST_COOP=1, FORERUNNER_TEST_HIJACK=tank with FORERUNNER_TEST_EXECUTABLE pointing to private SHA-256 67b6516f77d98eab0a041ed3e06c87f22d2830c2e47b1a102ead3342979a6e9c. Stock Xbox B40 on loopback, non-rendering host and 640x480 Vulkan guest. Both reached tick 1500. Automated frame completeness b749e2d004f8ea3aa3dfcc2a2eb889f10499e48e9ac1be3a1e344e4eff415056.
- Reposition the map's existing Scorpion and stage a hostile in seat 0. Temporarily suspend AI through the stock cue at 37 seconds to isolate the strike, request resume at 46. Guest e45301e4 vaulted onto e2ab003c and hit the hatch. Both peers reported seated driver e48700e6 vitality 1.000000 to 0.666565. Host logged the guest jumping off. This exercises the existing local hit report and host damage path. No second damage source added.
- Earlier live combat run lost its driver before the jump, both processes logged the guest taking seat 0. Cause of death not isolated. No lethal melee, public networking or visual quality claim.
- Incremental Ninja 2.98 s and 177.2 MiB peak commit, 119.11 s including admission. Passing session 63.59 s, host/guest commit peaks 1627.5/2639.6 MiB, minimum available RAM 12896 MiB and commit 17745 MiB, desktop VRAM delta 420 MiB. Staged 2574267888 bytes at exit before disposal. No promotion.


### Private Win64 B30 guest leaves mid-vault

- FORERUNNER_TEST_HIJACK=interrupt uses the normal controller quit request on the first guest frame held by the boarding sequence. Before the fix, 19743d1e11ecdd63dc0debccd24bd86eebcf5f335bd1c7d0cb1227bbe6b9d346 threw e62003a4 out before the departing player retired. Network removal schedules quit_out_of_game_time ahead of the final quit flag.
- Fixed private executable 25fd6a7d41b7fcc3e9afac48dff4bf19f6dedf9fe92712b5ab3ad8b7d22e52a3. Same stock B30 setup, guest e5f9038a quit at tick 1332 during the host-authorized leap. No ejection. Host saw driver e62003a4 on e2810012 at 1380, 1410, 1440, 1470 and 1500. Automated guest frame completeness c16911b4be570ea6939177ce25c94af2bb523e6a48294638ebed9b98851960e6. Local graceful departure only. Focused native test_local_boarding passed for both pending and retired players.
- Ninja 2.91 s, 177.9 MiB peak commit, 134.02 s including queue and admission. Session 64.11 s, host and Vulkan guest peak commit 1627.8 and 2674.4 MiB. Minimum available RAM 12822 MiB, commit 17758 MiB. Desktop VRAM delta 467 MiB. Staged 2556891469 bytes before disposal. Scratch baseline grew 4151 bytes across both builds. No promotion.


### CE B30 with an actual pre-FHJ1 guest

- FORERUNNER_TEST_HIJACK=historical. Host and Vulkan guest 97d1186c87764b20a69e599d7ed91631d2c99129868ebb6285f8300356dac52c. Late guest 20b7a857cf9ae3f6e63f9981efb777a75395919b961510de49f6dcf7ffa2bfcb, isolated copy of Previous via loopback discovery.
- All three observed guest 1 driving e2810012 in seat 0 at ticks 1920 and 2430. Both newer peers disabled boarding with the historical guest present and restored it at 2040 after its process exited. The old guest reports seat state only. Three matching samples per phase. Automated Vulkan frame check a97bfa78fd064b2ecead8de79c9abb1d5854609f99f7158feda8f58d5f1a2878. No WAN or cross-fork claim.
- 95.52 s. Host, rendered guest, historical join and return commit peaks 1627.8, 2695.1, 1636.5 and 1643.7 MiB. Minimum available RAM 13018 MiB, commit 16003 MiB, desktop VRAM delta 460 MiB. 3616225476 staged bytes at exit before disposal.


### CE boarding across a changing roster, private Win64

- On 2cd6e55db8 plus the accompanying changes, SHA-256 97d1186c87764b20a69e599d7ed91631d2c99129868ebb6285f8300356dac52c. Incremental build 2.39 s with admission, 177.6 MiB peak owned commit. No installation.
- Same B30 takeover, guest slot 0 in e2810012 seat 0. Third local process opted out of FHJ1 and joined after tick 1500. All three saw that driver with boarding disabled at 1890. The third process was stopped via its QA job. Both survivors saw the driver and boarding restored at 2010. Same third profile and address rejoined, all three saw the same driver with boarding disabled at 2370. Each phase required three matching samples per participant. Vulkan guest frame 2ac33892ce8c1aa5b450d6621a8e2842f55a57c9f69b869e065c91c8899922a8 passed automated completeness.
- Guarded run_boarding_late_join exercised directly. For the saved Windows runner select FORERUNNER_TEST_COOP=1, FORERUNNER_TEST_HIJACK=late and FORERUNNER_TEST_EXECUTABLE. 93.25 s, host/rendered guest/late/rejoining process commit peaks 1628.9/2684.1/1627.2/1627.6 MiB. Minimum available RAM 12929 MiB, commit 16116 MiB, desktop VRAM delta 453 MiB. 3632703482 staged bytes before disposal, not a high-water measurement.
- Earlier diagnostics counted retained quit records as live. The corrected fixture excludes them. Focused C test separately verified a retained quit record cannot keep or start a vault or retain the Action latch. Mid-vault disconnect is synthetic. Same binary on one computer, no historical binary, WAN or independent-machine claim.

### Private Win64 CE boarding follow-up on 8d9cd30be6 plus the accompanying changes

- Candidate b07bd01fdab33c3f3d23c4c2caefd7074c8fc1f4d748606187d30177e067d98f. Incremental build 7.47 s including admission, 203.3 MiB owned peak commit. No promotion.
- Same B30 opt-in phase below, this time through test_windows_campaign_sessions. Both peers reached tick 1530. The host recorded the guest vault and enemy ejection without fallback. The guest started the vault without a cancellation or a duplicate throw. The same guest held the same vehicle and seat across the final samples. Vulkan guest frame 0d40bb17a6c2441e3708a7fe563f581004ce39bf72d217befa409b4a74748bd3 passed automated completeness. No human animation review.
- 64.72 s, process tree peaks 1628.3 and 2682.6 MiB commit, 451 MiB desktop VRAM delta. At least 12933 MiB RAM and 17733 MiB commit headroom remained at samples. 2607573385 bytes staged at exit before disposal. No peak disk claim.
- Focused native boarding test uses real rider and hold checks for interrupted authority, arrival before local animation completion, and detached rider without a seat grant. The result reader rejected eight negative controls across both slot assignments.
- Three focused Delta checks passed in 6.60 s. Deterministic in-process sessions covered FHJ1 revocation on an unknown third peer, older peer join, departure and host disable. C89 wire compilation and type 115 validation passed. DELTA_TEST_ITERATIONS=0 excluded unrelated randomized cases. No live third peer tested.

### Private Win64 CE boarding on 6429f7940b plus the accompanying changes

- Private SHA-256 4466836f8d9f2f3ab3f6ffd0cba237fd71f96e2ce3f8c07818026afd9aed6f3a. Incremental 3.89 s including guard, owned build peak commit 178.1 MiB. No promotion.
- Stock B30 loopback co-op, non-rendering host and 640x480 Vulkan guest. Stage the empty overturned Warthog upright, put a hostile in seat 0 and position the guest at its entrance. Only normal guest Action and host logic can take the seat. Guest slot 0, unit e5f9038a, host logged vault and ejection of e62003a4. Vehicle e2810012 seat 0 observed on host at tick 1350 and on both from 1380 through 1530. Guest frame SHA-256 791c83dc8b52e82f745f6510d77bbed5e7f465efeac062ae188b0d2b40814847. Automated frame completeness only.
- 64.66 s session, 1628.2 and 2678.8 MiB individual process tree commit peaks, desktop VRAM delta 451 MiB, 2611812000 staged bytes at exit before cleanup. No temporary fixture retained.
- Reuse tools/test_coop_checkpoint.py::test_windows_campaign_sessions with FORERUNNER_TEST_COOP=1, FORERUNNER_TEST_HIJACK=1 and FORERUNNER_TEST_EXECUTABLE pointing at the private candidate. The guarded run exercised the phase directly. Final parser separately checked both possible guest slots and ten rejection cases. Twelve focused boarding and MCC seat checks passed, including synthetic host seat recovery after loss of negotiation.
- Guest prediction logged rider departure before the local yank. Host used fallback ejection placement. Visual continuity, clear landing, live downgrade, late join, tank boarding, disconnect and checkpoint recovery remain open. No public enablement or online claim.

### Windows 3a20f3cb77 and Ark f901146bd0 with patches 0001–0008

Installed SHA-256 identities

- Latest/forerunner.exe and Latest/halo.exe ec63fff1b54ff2c1b9764419e1d2f5d78075fe06a69477e91c8ead46f9440531
- Ark/forerunner-odst.exe efb5301905ebccd438a5907775fd76b9b410fbdbed814319c7c3246b38f5cd06
- Ark/odst/THIRD-PARTY-NOTICES.txt 9db19e699ebd95b314aee92f05383f09d79c751e6b3aebede7fa6a6adb6405e7

Select Game → H3 + ODST Difficulty. Choose Preview for Halo 3. Nightly
is unchanged. Five focused checks and 14 release cases passed, with two
attribution cases shared. Heroic direct launches used the candidate
companion and isolated profiles, Vulkan 640×480, RTX 4070 Ti, audio off.
Measured times cover launch through capture and stop, not frame latency.

| Title | Loaded state | Frames after readback | Seconds | Peak commit MiB |
| --- | --- | ---: | ---: | ---: |
| ODST Alpha Site | sc130 difficulty 2 survival 1 coop 0, four lives, insertion 5 start 11 BSP 2 | 3 | 40.58 | 4720.5 |
| ODST Tayari Plaza | sc100 difficulty 2 survival 0 coop 0, profile solo sc100 2 | 3 | 37.50 | 4302.1 |
| Halo 3 Sierra 117 | 010_jungle difficulty 2 survival 0 coop 1, two local bodies 2.3 units apart | 2 | 22.48 | 4151.5 |

Last frame hashes in table order
031a3b966a31d8696e5465f1f20d46dcff1ce47e9ee79d0886853bea9234866e,
795a85749ce66640883bb7f912922faf0da578f354fb03c29497f218b372fec5,
c59b22ac8abf46209ee5f7b3b16c72dbefba3d61a66d47171219acfc15b6cd71.
Desktop VRAM peak delta 880 MiB. Staged gameplay bytes 2561117331.
No human controller, online, mission completion or audio qualification.

Build from temporary Git index, exact eight patched files verified, reverse
in descending order recovered the upstream tree. Upstream generated license
body matched after revision substitution. FFmpeg 7.1 via Git sh, relative
build/src/configure, mingw32-make limited to four workers. First successful
link took 136.64 s but the staging check expected halo.exe. Corrected batch
used upstream windows64/chupathingy.exe. FFmpeg 79.73 s, configure 78.36 s,
link and compile 136.38 s, peak commit 914.1 MiB. Stage sample 1182379394
bytes. CE incremental 10.28 s, 203.4 MiB peak commit. Existing Expat
import warning. Updater 68.11 s, sampled staging 520988279 bytes.
MegaWorld and restored forest advanced simulation in separate 30.88 s
checks. Settings, Previous executable, SDL and official Nightly hashes
unchanged. Disposed temporary output. Post-update bytes for build 7077250673,
Windows 470474275, objects 110862088, Vulkan cold precache 4713396,
Latest 3388374655, Previous 2507067452 and playtest-data 1644367318.

### Windows Latest 1c8c5e4ad9

Both installed executable names matched SHA-256
cc7c2df4b15591d2297fc0823e9ec69fa780576eb252e4d35d64d8cb8cdcf2de.
Incremental build 14.00 s, compiler tree peak commit 268.4 MiB. Existing
XML_StopParser linker import warning. Host profile lifecycle, kill feed,
mod harness, packer and Spark native discovery passed. No human UI claim.

Blood Gulch Slayer, 800x600 RTX 4070 Ti. Loaded one local double_kill
override of 48. A test medal event drew a magenta and green PNG. Two
complete screen captures per backend contained its adjacent color runs.
No actual multikill required or inferred.

| Renderer confirmed by log | Last tick | Frame numbers | Process peak commit MiB |
| --- | ---: | --- | ---: |
| Vulkan | 810 | 360, 1020 | 2550.9 |
| Direct3D 11 | 180 | 360, 390 | 2675.0 |
| OpenGL 4.5 | 390 | 570, 600 | 2043.0 |

Desktop VRAM peak delta 349 MiB. Final staged QA bytes 3008281791,
disposed. Update took 67.58 s and sampled peak staging was 1258659865
bytes. MegaWorld c0837526 / 3ebc17a6 and restored forest 941c55ae /
10ff8461 both loaded and advanced simulation, 30.91 s each. This excludes
mission completion and survival scoring. Post-update bytes for build
7077238203 (Windows 470461805, objects 110852516, Vulkan cold precache
4713396), Latest 3389146407, Previous 2507067452, playtest-data 1644367318.

### Silent Cartographer combat recovery on 33771f4389

The private Win64 executable matched both installed hashes below. Two local
processes, host requested 3x enemy scaling, normal b30 script, no bot input.
Host saved during combat at tick 2311, after the timed unsafe save cue.
Fresh host and Vulkan guest resumed that tick. Unchanged solo hash, host
record 21,290,356 bytes and no guest profile copy. Reproduce with the
existing Windows campaign session test, FORERUNNER_TEST_COOP=1,
FORERUNNER_TEST_COOP_SCALED=1 and the exact FORERUNNER_TEST_EXECUTABLE.

| Phase | Paired snapshots | Unit comparisons | Common live / moved / damaged / died | Max AI position gap |
|---|---:|---:|---:|---:|
| Save through tick 2610 | 10 | 780 | 44 / 29 / 1 / 1 | 0.13564 |
| Continue through tick 2640 | 11 | 825 | 44 / 27 / 5 / 1 | 0.16121 |

Native actor comparator passed both windows with no attachment mismatches
or sustained differences. It treats nonpositive corpse health as equivalent
when both peers report death. Maximum player differences 0.00448 and 0.
Complete guest gameplay frame SHA-256
`bb02c6c5d970ca59346fb4f977337b5ffb3268a466065f60d741da8ebc8c4176`.
123.12 s, 2,536,936,725 staged bytes at cleanup, peak individual process
commit 2,495.8 MiB, desktop VRAM delta 328 MiB. No proof of exact triple
population, recovery between passenger releases or remote play.

### Windows Latest 33771f4389a971d5677091d89da1e420694f7514

Both installed names match SHA-256
`d0526c67afa76c464591e131c3e91958a8b80958a34d07a524df127fd5020761`.
The private launcher recovered its sole enumerated profile. Previously
the menu reopened a translated Windows path as a virtual game path.
The native writer regression now exercises separate virtual and real
paths. Both storage checks passed in 2.85 s. The integrated test now
requires distinct stable player slots without assuming who joined first.

* Fresh listen host and guest on b30 saved and resumed tick 184 across
  process restart. Host record 21,290,356 bytes, no guest record, unchanged
  solo SHA-256 bbbdc64f9fb78662951f921d557e7f91d4904c4ed7d4803264827067e2f510d1.
  Five paired samples through 330 and six through 360 after Continue.
  Maximum position differences 0 and 0.35436 world units respectively,
  no sustained divergence under net_compare tolerances. Complete visible
  640x480 Vulkan guest frame after resume, SHA-256
  e980323d4dfba7aa03da2e76ed45e21ce707ef393cf18e22f3c9efe2ee2c14de.
  42.25 s, 2,502,605,033 staged bytes before cleanup, peak process commit
  2,494.3 MiB, desktop VRAM delta 325 MiB. This closes both phases of
  the campaign case across revisions with the earlier dedicated run.
  No independent PC, authenticated restart or six-player claim.
* Additional diagnostic rebuilds used 1.59 and 5.00 s of owned time.
  Final incremental build 8.42 s, 203.1 MiB peak job commit. Guarded
  update 68.61 s, sampled peak staging 469,712,066 bytes. MegaWorld
  c0837526 / 3ebc17a6 and restored forest 941c55ae / 10ff8461 loaded
  with rendering and advanced simulation for checks lasting 30.92 and
  30.84 s. These are not complete mode playthroughs or FPS measurements.
* Final logical bytes build 7,077,119,095, Win64 470,342,697 including
  objects 110,761,271, Vulkan precache 4,713,396, Latest 3,389,121,007,
  Previous 2,507,067,452 and playtest-data 1,644,367,318. No remaining
  campaign, fixture, update or promotion staging folders from this batch.

### Windows grouped verification after streaming

Private Win64 c90caf9574 SHA-256
`5d773b2de5c627c0149c42af15e998eaf0c128bd0a7bc7f6847d87ca7d36b4cc`.
Inspect registration failed compilation. Incremental attempts took 51.33 s,
2.06 s diagnostic and 9.23 s to finish (4 workers, 977 MiB peak commit,
13,952 MiB physical and 20,948 MiB commit minimum available). Build tree
7,076,301,383 to 7,077,114,662 logical bytes including Win64 470,338,264,
objects 110,758,353 and Vulkan cold precache 4,713,396. Latest 3,388,885,778,
Previous 2,507,067,452 and playtest-data 1,644,367,318. No new cache.

Unique pytest IDs across grouped lists: 357 + 372 - 62 shared + 96 new.
762 focused cases passed after repairs. Case 763 covers both campaign
phases below. Durations 72.27, 71.28, 12.14, 10.47 and 1.85 s including
failed attempts. Checked sound history, speech, camera cuts, co-op gates,
stale handles, rescue, campaign combat, checkpoint storage, boarding,
seats, Inspect and model cleanup. Both Spark discovery queries passed on
the executable. Delta sessions, C89 wire, rules and vote checks do not
establish online parity. Corrected script fixture stack and union definitions
and explicitly marked unused MCC stub parameters. Kept compiler warnings.

Dedicated scripted rotation on c90caf9574 passed b30 easy to a30 hard.
Tester and Ranger saw broadcasts and targeted private messages at ticks
30 and 60 respectively on both maps. Elapsed 30.16 s, staged 3,871,845,691
bytes at completion, largest process peak commit 1,627.8 MiB. Local
headless guests and scripted win, no claim of natural completion.
The separate listen host timed out before writing the profile copy.
Moving the cue past the intro did not help. Diagnostics on 53057d0a39
(6.42 s incremental build, 206.6 MiB peak) identified a missing active
profile in 14.36 s. A session save alone cannot establish host recovery.

### CE host Continue and scripted campaign rotation, Windows source checkpoint

Engine changes through `4f8cf0a8fa`, Windows verification through `9df9771a78`.
The [matrix](UPSTREAM_FEATURE_MATRIX.md) separates the GoatH1 host resume
work from Forerunner's dedicated rotation and shutdown changes.

* 114 distinct focused checks passed. The first group passed 77. The test
  harness lacked the new lobby reset hook. After adding it, all 29 affected
  shutdown cases passed, including failed-notice retry. Seven further checks
  covered corrupt and incompatible records, both campaign pickers, new games,
  host profile changes and mode exclusions.
* The final check compiled the actual Windows writer, thread pool, file backend
  and bundled CRC against a controlled state image. It read the frozen copy
  after the live bytes changed, verified both CRCs, preserved the previous
  SHA-256 with a competing profile lock and saved synchronously with all
  worker slots occupied. 3.55 s including compilation and launch, 80.4 MiB
  peak job commit, 21,100,681 bytes peak scratch in 34 samples. Cleanup passed.
* Win64 compiler checks for the 11 changed C files took 10.80 s, peak job
  commit 45.4 MiB. The final mode exclusion check took 0.66 s. No Windows
  game link or installer ran. The pending Ninja regeneration needed 6,144 MiB
  each of physical and commit headroom. Best simultaneous headroom in 480 s
  was 5,236 MiB. The final preflight measured 5,017 MiB RAM and 5,811 MiB
  commit available. The guard stayed in place.

| Logical storage | Before and after, bytes |
| --- | ---: |
| Latest | 3,388,885,778 |
| Previous | 2,507,067,452 |
| playtest-data | 1,644,367,318 |
| build total, 32 GiB cap | 7,076,301,383 |
| build/windows64 | 469,524,985 |
| Retained Win64 objects, 1,327 files | 110,319,104 |
| Retained Win32 objects, 287 files | 18,260,567 |
| Ninja log and dependencies | 2,609,144 |

The build subdirectories and object totals overlap. No retained growth in
these directories. Both installed Windows names still have SHA-256
`2455056b26ccccf1bcc74542370986016ee5618d48e96e900de7d1b287450198`.
Settings and companion hashes and the file inventories with sizes and
timestamps for Previous, maps and saves matched.

**Pending qualification.** After the guarded incremental build, use
`FORERUNNER_TEST_EXECUTABLE` set to the candidate and
`FORERUNNER_TEST_COOP=1` with
`tools/test_coop_checkpoint.py::test_windows_campaign_sessions`. This test
holds one shared lease for a scripted b30 → a30 rotation with two guests and
a fresh host/guest pair resuming b30. Compare the restored tick, paired
players and solo hash. The guest frame is a capture for review. Check
`tools/test_spark_discovery.py::test_authoring_catalog_matches_native_contract`
on the same binary. The earlier administrative rotation below does not
establish a scripted win or a cross-process resume.

### Campaign rotation, guest notices and Ark solo restart on Windows x64

**Ark Preview and offline ODST.** The first rendered check found that the
title file shim held the temporary profile in memory. The corrected patch
stages the write beside the player's real profile on disk. It records the
mission and active difficulty on the first local gameplay tick. Start each
MCC story mission in an isolated profile, exit and launch the same title
again without the start variable. Select **Restart Solo** in its basic menu
(automated Up, Up, Accept). Both fresh processes read the profile, selected
the expected mission on Normal and rendered gameplay. The logs include checkpoint tick
340 in Sierra 117 and 42 in ONI Alpha Site. This tests a mission restart
from the beginning. Checkpoint recovery and network play are separate.

| Mission | Run | Gameplay frames sampled | FPS | 1% low | P95 / P99 / max ms |
| --- | --- | ---: | ---: | ---: | --- |
| 010_jungle | Start | 534 | 30.00 | 29.76 | 33.47 / 33.55 / 33.60 |
| 010_jungle | Restart | 580 | 30.00 | 28.63 | 33.74 / 33.84 / 34.93 |
| sc130 | Start | 265 | 30.01 | 28.67 | 34.21 / 34.62 / 34.88 |
| sc130 | Restart | 308 | 29.99 | 27.97 | 34.69 / 34.93 / 35.76 |

Statistics cover the last 120 mission frames per process at 640x480 with a
30 FPS limit. These are bounded functional checks. The ODST level worker
took 18.93 and 18.26 s. Its longest reported game-thread wait was 34 ms in
both. Final restart frame SHA-256 values were `f5734f6847a20d6b12d2c2a58569fda564800efec7882f3df9efe20170aa8438`
and `4091be63093a45c6206ea36a818dec4173dd12c524ec6482588ec1759232f994`.
Peak job commit was 3,034.6 MiB. Desktop VRAM availability fell by up to
278 MiB. Private game staging peaked at 915,137,242 bytes, including up to
25,813,018 bytes of capture/cache files in the two sequential profiles.

**Companion build.** ChupathingyCE `0077d8bb275c70a923f28a67047b15edc0068d35`,
Forerunner patches 0001–0007, SHA-256 `293db06ed899a851cd02f115f8c1939c3eebf8368ef6b8e72eba3996f91bea78`.
Configuration took 7.53 s and FFmpeg 119.52 s. The companion took 212.33 s,
then 24.98 s to recompile and relink the save fix. Peak job commit was
873.3 MiB. The disposable source and dependency stage reached 537,512,674
bytes during preparation and 1,010,629,105 during the build.

**CE host and guest.** `807696c13d` served the exact admin HTML and JS
(normalized line endings, 11,561 and 79,599 wire bytes). The discovery and
native catalog checks passed. The API listed campaigns separately, then
accepted full Xbox paths with a first-entry Easy override and a server
default of Heroic. The live Windows guest exposed a false network failure
on quit. `b0d917e330` corrected the postgame handler's failure return. A
trace still showed normal shutdown status routed to the generic connection
error. `cde21677d3` now keeps the reason through the desktop message and
client disposal. The regression waits for disposal before checking the log.

`tools/test_dedicated_server.py::run_coop_rotation` ran against the final
Win64 binary with a private headless server and one guest on the same PC.
The host authenticated the test admin, applied both entries, reported real
difficulty `easy` on b30 and `hard` on a30, then quit with code 0. The
same guest reached tick 30 in both, received both broadcast and private
messages on each, logged "the host ended the session" and disposed cleanly.
The server still logged two reliable endpoint failures during teardown. The isolated three-map fixture had no Bink
menu movie. This used `sv_end_game` for the advance, not a scripted mission
ending. No public network, physical second machine or interactive browser
claim. The final two-mission check took 25.81 s. Server and guest job peaks
were 1,619.8 and 1,627.8 MiB commit. Each process had six cache files
totalling 767,557,632 bytes. Staging peaked at 2,690,801,658 bytes on the
final run and 2,814,589,873 bytes with the discovery checks included.

**Focused validation.** The 27 server UI tests include out-of-order refresh,
stale save responses, a changed mission in an open dialog and a custom
gametype picker. One stale negative control was updated for the new catalog
implementation and passed. The corrected mission selector, component pin
and credit checks passed. Eight upstream title and matchmaking checks ran
offline. Windows skipped one case-sensitive file lookup control.

**One grouped install.** Windows x64 `cde21677d3442fad9a182d923f91b14ac34c833e`.
`forerunner.exe` and `halo.exe` have SHA-256
`2455056b26ccccf1bcc74542370986016ee5618d48e96e900de7d1b287450198`.
Ninja took 10.09 s, 7.28 s and 11.39 s across the integrated build and two
guest shutdown fixes. The first queue timeout never started a compiler.
The final CE build peaked at 233.4 MiB job commit. Observed compiler temp
and Win64 tree peaks were 177,698 and 509,186,520 bytes. The updater took
73.73 s, including a 0.36 s incremental check and hidden rendered startup
and simulation checks of MegaWorld Extraction (31.03 s) and the original
Zombie forest (30.98 s). Both verified map/mode pairs advanced and exited
normally. No new mission or zombie behavior claim.

Sampled peaks in bytes were 52,022,565 for the companion payload,
1,310,445,027 for updater staging and 265,330,947 for the promotion
transaction. Samples across phases are not additive. The disposable
Ark source/build tree was removed (1,010,332,580 bytes). Final logical
sizes in bytes were Latest 3,388,885,778, Previous 2,507,067,452,
playtest-data 1,644,367,318, build/windows64 469,524,985,
and the whole managed build tree 7,076,301,383 of 34,359,738,368.
The retained x64 object cache contains 1,327 files (110,319,104 bytes,
up 23,513). The build tree grew by 63,750 bytes. One grouped promotion
does not establish the long-term build-frequency reduction.

Both installed names passed Spark discovery and the package, contributor
and notice checks. Config checksum, Previous executable checksum and
metadata inventory, map packages, saves and the unchanged Ark files
matched their pre-install snapshots. See [credits](CONTRIBUTORS.md) and
[upstream differences](UPSTREAM_FEATURE_MATRIX.md).

### Blood Gulch Vulkan preparation • Windows x64 e53904baed

**Controlled comparison.** Used installed 352104ffd0 (same shader
scheduler) for both conditions. Each level had one new 600-tick
Slayer recording, seed 137, bot 7. Replayed at 640×480 uncapped, no
VSync, MSAA 2×. Each process had its own empty game cache, except that
the prepared cases received just the pipeline states from the initial
Radeon run via the normal per-map list. No driver caches copied or
cleared. Same shaders and simulation, no graphics preset changes.
AMD Radeon Graphics (1002:164e) baseline then prepared, RTX 4070 Ti
(10de:2782) in reverse order. All four runs per map replayed the same input
and matched 600 tick hashes. No new state combinations on any replay.

* Blood Gulch input SHA-256 `d3d8ca5943cc4645fb08299abafa70b2dde6872d05eb0af0a7196ceb36367056`,
  tick trace SHA-256 prefix `82d44a4c40d4d01b`.
* Sidewinder input SHA-256 `fc0634cced79a1d97be9583abec2a769a10ac267bfa601afafb3022139e936fe`,
  tick trace prefix `9e82247683f9c73a`.

The first two times run from launch request and scenario load to the
first positive frame for the correct map. The first frame interval can
overlap loading. Later max covers every subsequent map frame. FPS,
1% lows and percentiles start at tick 120. All times in ms.

| Map, adapter and case | Launch | Loaded | First interval | Later max | FPS / 1% low | P95 / P99 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| bloodgulch-AMD-baseline | 8994 | 244 | 275.71 | 46.28 | 449.38 / 151.19 | 3.45 / 4.92 |
| bloodgulch-AMD-prepare | 8950 | 68 | 101.73 | 11.28 | 456.11 / 152.55 | 3.47 / 5.23 |
| bloodgulch-RTX-baseline | 8964 | 158 | 192.31 | 47.34 | 444.90 / 144.31 | 3.50 / 4.96 |
| bloodgulch-RTX-prepare | 8761 | 62 | 94.75 | 13.62 | 452.94 / 144.74 | 3.40 / 4.62 |
| sidewinder-AMD-baseline | 9132 | 91 | 124.42 | 14.92 | 434.90 / 110.64 | 3.98 / 6.55 |
| sidewinder-AMD-prepare | 8622 | 61 | 94.69 | 13.23 | 435.34 / 117.00 | 3.90 / 5.96 |
| sidewinder-RTX-baseline | 8766 | 117 | 152.63 | 18.21 | 624.19 / 146.81 | 2.64 / 3.87 |
| sidewinder-RTX-prepare | 8925 | 57 | 91.25 | 11.33 | 617.44 / 159.91 | 2.67 / 3.78 |

Blood Gulch submitted 69/69 states on both GPUs alongside its original
90 programs. Each baseline included one later interval above 33.33 ms,
neither prepared run did. The Radeon logged four slow pipeline creations
(88.0, 24.5, 27.5, 21.4 ms) at baseline and none with preparation.
No broad steady-state speed claim. The AMD P99 rose by 0.31 ms.
Sidewinder had no later interval above 33.33 ms in this comparison.
Despite its shorter first interval the RTX launch took 159 ms longer.
Kept that level unchanged. One observation per condition, no claim of
a driver-cold test or elimination of all entry stalls.

Individual durations for the two recordings and eight replays were 28.20–29.20 s.
The sampled group storage peak was 924,773,785 bytes. An individual
stage measured 956,120,962 bytes at exit, higher than the periodic
samples. Largest end cache 166,375,755 bytes. Peak job commit
2,566.7 MiB, minimum free RAM / commit headroom 12,116 / 10,740 MiB.
Desktop VRAM delta 316 MiB. No estimate of AMD shared VRAM from that
counter. All disposable profiles and input files removed.

**Checks.** The stock-list round trip caught an out-of-order pixel table
already in the checkout. Regenerated with the existing writer and
compared decoded records. All 2,236 program keys and all 358 original
pipeline states are unchanged across 26 maps. Only Blood Gulch gains
pipeline states. Stock round trip, native key reader, embedded assets,
desktop settings, benchmark lifecycle and source author checks passed.

**Built candidate.** `e53904baed8c19e36c13814adc4f74ed82cd9645`,
`c01c27ac6779739fed63891bfdde0bdf72b70abaed40f3dcfcba48d0a408d933`.
One guarded four-worker incremental build. The owned process tree ran for
16.11 s (17.33 s total). Ninja logged five object compilations and one
2.281 s link. Peak commit 976.8 MiB, minimum available physical memory
13,165 MiB, commit headroom 12,943 MiB. Compiler scratch sampled up to
177,698 bytes and Win64 build output up to 509,112,440 bytes.

A separate 600-tick Blood Gulch recording
`67f5cabc8a82fcecbe91604eceedbde25dbe4e7b1ce017a1ff4b19df511e0caa`
exercised the actual embedded list and the saved opt-out. Both fresh
profiles matched the recording (tick trace prefix `8881d8fdd704c4b9`).
These two configuration checks use different GPUs and are separate
from the paired timings.

* Radeon default. All 90 programs came from the executable and compiled
  without failure. The loader submitted 69/69 states. The draw log
  contained 68 of those 69, no additional states. Launch 10,185 ms,
  loaded to first frame 70 ms, first interval 104.93 ms, later max
  18.45 ms. 51 slow driver creation reports over the process lifetime.
  At 120 ticks and later, 443.19 FPS, 159.75 low, 3.61 / 4.78 ms P95 / P99.
  This fresh launch still involved significant compilation work.
* GeForce with `prepare_shaders = false` under `[display]` in private
  TOML. No preparation submitted. 69 states used, 9,132 ms launch,
  75 ms from load, first interval 108.98 ms, later max 56.66 ms and
  three later intervals above 33.33 ms. 442.29 FPS, 116.31 low,
  3.48 / 5.03 ms P95 / P99 after warmup.

The record and two replays took 28.34 / 30.31 / 29.25 s. Peak process
commit 2,559.6 MiB. The largest observed stage at exit was 955,630,897
bytes, including 165,789,051 bytes in cache. The 500 ms samples of the
workspace reached 788,586,626 bytes and missed that larger end state.
All three profiles, temporary executable and recording were retired.

**Installed check.** The 71.78 s updater reused the linked binary
(0.39 s readiness check). MegaWorld `c0837526/3ebc17a6` and the restored
forest `941c55ae/10ff8461` loaded and advanced simulation with rendering
in 31.12 and 31.03 s. These are update checks only. Peak process commit
2,346.5 MiB, minimum RAM and commit headroom 12,290 and 11,072 MiB.
Updater stage and promotion transaction sampled peaks 1,209,114,838 and
161,290,651 bytes, measured separately. No separate stage cache was
observed at the monitored paths. Both installed names matched the
candidate, advertised `display.prepare_shaders` default true in the
Spark catalog and retained all four Ark renderer declarations.
Ark receipts and installed upstream credits verified. Settings hash,
Previous, saves, installed map packages, runtime libraries and Ark
snapshots stayed unchanged.

| Logical bytes | Before | After cleanup |
| --- | ---: | ---: |
| `Latest` | 3,388,835,327 | 3,388,836,624 |
| `Previous` | 2,507,067,452 | 2,507,067,452 |
| `playtest-data` | 1,644,367,318 | 1,644,367,318 |
| Guarded build total | 7,076,236,941 | 7,076,237,633 |
| `build/windows64` | 469,460,543 | 469,461,235 |
| `build/bgfx` | 271,372,479 | 271,372,479 |
| `build/downloads` | 11,011,364 | 11,011,364 |
| `build/.ninja-wsl` | 1,382,727 | 1,382,727 |

Win64 retained 1,327 objects (110,295,591 bytes). The build total
includes subfolders and stays under the 34,359,738,368 byte guard.
Ninja log / dependency database sizes 602,965 / 1,985,320 bytes.
One additional Win64 link across the measured-state comparison and
promotion. No test profile or extra installed release was retained.
OS driver caches were outside the measured workspace.

### Sidewinder on two PC adapters • installed 352104ffd0

Adapted [Milenko's map selection and Vulkan driver pass-through](CONTRIBUTORS.md#upstream-implementation-credits)
in the existing CE benchmark. From the repo root, use
`python tools/bench.py --maps Latest/maps --map sidewinder --renderer vulkan --renderer d3d11 --size 640x480 --ticks 600 --warmup 120 --seed 137`.
On Windows a fresh `--json` file keeps hashes, timing including the
entry peak, and the largest observed end-of-run cache and stage per
renderer. Use a fresh `--work` folder to retain just the input file
for later `--inputs` comparisons. Temporary profiles end before the next
recording or replay. Existing paths and recordings are preserved.

Guarded run with hitch timings and GPU stats enabled. The Vulkan
process used only the installed AMD 64-bit driver via the per-process
Vulkan variables. The active devices below come from the runtime logs.
Installed map SHA-256 `210f7a01bac7b4c242483b1a640e0bc32fb0a2b4f97f56e69668720563b34912`,
recording `c86eed92c877b893a0ed3d3db979bbed61749837fe8d7af2b2053debb3cd108e`.
Read back the Sidewinder scenario in the headless recording and
both replays, verified actual rendered map frames and matched all
600 simulation ticks. These GPUs differ. API speed cannot be isolated
from that hardware difference. Game caches started empty. Timings are uncapped MSAA 2×
with no VSync, after 120 ticks except the last timing column.

| Renderer and PCI ID | FPS | 1% low | P95 / P99 / worst ms | Worst including entry ms | End cache bytes |
| --- | ---: | ---: | ---: | ---: | ---: |
| Vulkan, Radeon Graphics 1002:164e | 427.66 | 124.62 | 4.05 / 5.80 / 51.65 | 228.80 | 2,790,393 |
| D3D11, RTX 4070 Ti 10de:2782 | 884.58 | 239.58 | 2.10 / 3.30 / 9.34 | 98.85 | 489,833 |

The Radeon presented a 51.6 ms frame at 12 seconds, with 48.4 ms
recording Vulkan commands and 0.1 ms submitting the command buffer.
The individual driver call remains unidentified. The interval
including entry started before the level loaded. The loaded-to-first
frame timestamps were 194 ms for Vulkan and 65 ms for D3D11.
The three stages took 28.19, 29.31 and 28.91 s (88.03 s group).
Sampled folder peaks were 792,244,678 / 792,498,691 / 790,826,297
bytes respectively. Peak job commit 2,624.7 MiB. Minimum RAM and
commit headroom 12,007 / 10,827 MiB. The desktop GPU monitor's 73 MiB
delta is not Radeon memory usage. No recordings or stages retained.

### Windows renderer selection and shader work • 352104ffd0

**User workflow.** The Win64 candidate at
`352104ffd0ba0a4a9881328121dc8ecc9d800324`, SHA-256
`5454b16dbbf5ab14d9844e17d67470664758e65c5cb8ce3625fba4bf4f35de3f`,
ran from a disposable profile. The existing launcher input fixture
opened Play → Select Game, selected Vulkan, used Tab to restore Ark
Default, reselected Vulkan, changed spare lives from 2 to 1 and chose
ODST Firefight → Alpha Site. Read the actual 640×480 launcher frames
for each change (`fc53f4622f4f6a06`, `1accb7e859dcc0e6`,
`c8db26adb5ef51dc`, `cd3cdde33397cabf`). The resulting launcher keys
were `ark_renderer = "vulkan"` and `odst_firefight_lives = "1"`.
Session sharing was off. The CE display setting remained absent and
the companion's on-disk display renderer stayed `gl`.

**ODST.** The launcher started Ark `6bdc6f6648`, offline companion
`4b40a759b942c8e2203027d6708481a1b95de4fe1b2016b27a99121ce62a616b`.
The child logged `renderer=bgfx-vulkan` and Vulkan on an RTX 4070 Ti.
The player's start was 11 on BSP 2 of MCC sc130, insertion 5. The
first set started at tick 471 with one spare life. The initial
`sq_sur_b_initial` wave placed 4 squads, 13 enemies. The existing
companion death fixture killed the player at mission seconds 20 and 27.
Observed first-person play, a respawn with zero spares and the Last Man
Standing HUD (event tick 692), then the second death. The Game Over
event ran at tick 993. The engine logged its stand-in menu return and
the frame log changed to the shell's Blood Gulch map. No final menu
image was reviewed. This checks the real respawn and defeat logic with
scripted deaths, without claiming an enemy kill, a cleared wave,
full authored ending, online play or human acceptance.

The 92.89 s owned job includes 13.83 s in the launcher. Peak job commit
was 4,881.3 MiB. Minimum free RAM and commit headroom were 11,288 and
8,744 MiB. Desktop VRAM delta peaked at 1,128 MiB. Sampled work folder
peak 1,039,765,457 bytes, including a 22,119,372 byte capture cache.
Child profile peak 806,599,949 bytes, child cache 17,036,671 bytes.
These nested figures are part of the folder total. Automated cleanup
removed the disposable profile and all captured frames.

**Nightly handoffs.** Both launches selected pinned ChupathingyCE
`0b53ca82180a897d584881acdf241f2add0f3d03` with separate test
profiles, session settings sharing off and the companion's saved
renderer still `gl`. With D3D11 saved in the parent, process override
`HALO_RENDERER=vulkan` selected `bgfx-vulkan` in Halo 3 MCC on the
RTX 4070 Ti. Sierra 117 (`010_jungle`) produced 1,174 level samples,
checkpoint messages at ticks 55, 173 and 340, and a reviewed
first-person forest view with HUD. Last 150 samples at a 30 FPS cap
averaged 30.00 FPS, 1% low 29.53, P95 / P99 / worst 33.40 / 33.86 /
33.87 ms. The peak across all level-labelled intervals was 3,995 ms.
No claim of smooth entry or a complete mission. The job took 71.25 s,
4,148.0 MiB peak commit, 1,028,717,820 bytes sampled workspace peak,
13,979,372 bytes child cache.

Halo 2 MCC on the same adapter honored D3D12 via the launcher row
(`renderer=bgfx-d3d12`). The first attempt contained a Lockout
string but only main menu frames. The launcher and title rendered.
79.95 s, 3,152.4 MiB peak commit, 1,015,491,481 bytes sampled
workspace peak, 2,072,311 bytes child cache. Across this pair the
largest observed free VRAM reduction was 1,023 MiB.

A diagnostic run found the lobby held at one of two players. That
job took 79.45 s, 3,149.4 MiB peak commit, 1,022,857,834 bytes at
peak with a 2,061,271 byte companion cache. For the corrected launch,
use the Nightly MCC picker and the existing local test controls
`HALO_NETWORK_TEST=local:lockout`, `HALO_TEST_GAMEPADS=2`,
`HALO_NETWORK_TEST_LOCAL_PLAYERS=2`, `HALO_NETWORK_TEST_START=6`,
`HALO_TEST_INPUT=bot:7`. No change to player admission rules.

Nightly SHA-256
`7de2c23cd9fcaebd3f1d62dd6dd1fb948345ae59ca081c75ef91b694f1cc0cbe`.
Verified two players on one machine. Reviewed split-screen views
at frames 500 (SHA-256
`d62786346d6f73cb073da36b6d15274c3d20577c1b94fa911810fa2854395ab7`)
and 900. Two HUDs and weapon views were visible, then a respawn
countdown in the top half. At ticks 120 and 240, player 0 moved from
(-9.20, -2.63, -10.14) to (-9.25, -3.63, -9.14). Player 1 stayed at
(12.55, -6.70, -7.55). Of 806 Lockout samples, the final 150 averaged
30.00 FPS, 1% low 29.61, P95 / P99 / worst 33.44 / 33.62 / 33.77 ms.
Peak across all level-labelled intervals 1,885 ms. Job 62.53 s,
3,786.3 MiB peak commit, desktop VRAM delta 929 MiB, sampled workspace
1,021,947,176 bytes with 3,404,055 bytes in the child cache. One PC
with simulated pads. This does not qualify physical controls or an
online game.

**CE gameplay.** The comparison used the previous installed 01828e1851
(`2c9dff74e6d188725f0c8436801f344e19e2ea317957e5d1ea7dad7e7179a39f`,
base) and the grouped candidate (next). Stock Blood Gulch
`50fe52406f075d975e24100a65b26ff696458023dd3509878953052ab0ef858f`,
`tools/bench.py`, bot 7, seed 137, native 640×480, MSAA 2×, shader
preparation enabled, uncapped with VSync off. Each renderer confirmed
its requested backend. Fresh means an empty game cache. Reuse means
a second process with that build's game cache. OS and driver caches
were left intact. The reference input SHA-256 was
`c696278803d4467e4da73d96e6cbc8dc01f8c93bac4e12a7703084d12c3ba3d8`.
Every replay matched all 720 simulation ticks (hash file prefix
`f6bddbe1f2d4bbd2`). Steady play starts at tick 120. The 1% low
uses the mean interval of the slowest 1% of frames. Entry gives the
worst interval including startup in the replay frame log, at tick 1.
Cache is the logical size at process exit.

| Run | Frames | FPS | 1% low | P95 ms | P99 ms | Worst ms | Entry ms | Cache bytes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| base-gl | 7446 | 372.356 | 136.465 | 4.715 | 6.237 | 13.617 | 134.572 | 11155 |
| base-gl-reuse | 6151 | 307.596 | 129.831 | 5.033 | 6.491 | 11.964 | 124.764 | 11155 |
| next-gl | 6096 | 304.882 | 127.127 | 5.094 | 6.596 | 10.869 | 131.92 | 11155 |
| next-gl-reuse | 6063 | 303.194 | 118.218 | 5.088 | 7.137 | 12.053 | 128.546 | 11155 |
| next-vulkan | 8665 | 433.35 | 169.06 | 3.642 | 4.805 | 9.357 | 212.794 | 166367989 |
| next-vulkan-reuse | 8894 | 444.796 | 195.914 | 3.569 | 4.539 | 7.296 | 96.284 | 166368213 |
| base-vulkan | 9175 | 458.88 | 200.654 | 3.376 | 4.239 | 9.053 | 201.893 | 166367989 |
| base-vulkan-reuse | 9237 | 461.948 | 204.377 | 3.375 | 4.313 | 6.726 | 96.865 | 166368213 |
| base-d3d11 | 11578 | 579.07 | 220.189 | 2.774 | 3.728 | 8.893 | 105.241 | 494061 |
| base-d3d11-reuse | 11477 | 574.058 | 221.957 | 2.817 | 3.794 | 7.712 | 129.638 | 495679 |
| next-d3d11 | 11575 | 578.913 | 218.001 | 2.828 | 3.841 | 8.094 | 103.13 | 494061 |
| next-d3d11-reuse | 11633 | 581.8 | 217.887 | 2.732 | 3.788 | 8.404 | 128.995 | 495711 |

All steady samples stayed under 33 ms. Both fresh Vulkan processes
exceeded 33 ms twice across the whole replay. Each other replay did
so once. The fresh Vulkan run made 90 programs and the second made
148, zero failures. Programs continued into play on fresh runs.
The tick 1 interval does not measure total time to player control.
First logged frame to the first Blood Gulch frame was 7.105 / 7.050 s
(base / next) with fresh Vulkan and 6.997 / 7.076 s with reuse.
Per-frame CPU time was unavailable. Combined session 420.50 s,
peak job commit 2,641.1 MiB, minimum RAM / commit headroom
12,205 / 11,159 MiB, maximum observed free VRAM reduction 334 MiB.
The first batch retained run folders until group cleanup and sampled
10,733,380,697 logical bytes, over the 3 GiB estimate but within the
32 GiB managed limit. The following comparison disposed of each
recording workspace and replay immediately, retaining only its input
and measurements for the next run.

**Order check.** The first GL and Vulkan comparisons gave lower
average FPS in the candidate. Reversed build order for the two
affected backends and used a fresh game cache per process. The new
recording with the same map, seed, bot and duration had a different
input SHA-256, `b090afd1ae36d2ea721b7b5c7a806fbc2a723dfcb8546eb4d4b2eb45af3916b4`.
Compare builds within this table only. All four matched the recording
for 720 ticks (hash file prefix `10e56689ae7474bc`).

| Run | Frames | FPS | 1% low | P95 ms | P99 ms | Worst ms | Entry ms | Cache bytes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| next-gl | 6412 | 320.629 | 140.609 | 5.047 | 6.369 | 10.131 | 131.666 | 11155 |
| base-gl | 6502 | 325.173 | 138.665 | 4.717 | 6.177 | 9.904 | 122.155 | 11155 |
| base-vulkan | 9051 | 452.651 | 176.155 | 3.429 | 4.615 | 10.203 | 208.733 | 166367989 |
| next-vulkan | 9260 | 463.112 | 177.923 | 3.323 | 4.44 | 11.414 | 197.226 | 166367989 |

The Vulkan average reversed direction. The GL deficit narrowed from
18.1% to 1.4%, with a slightly higher 1% low on the second comparison.
No consistent throughput improvement established. The queue tests
verify that a requested program can pass pending background compiles
in FIFO order. They do not establish a lower worst-case wait during
gameplay. Cold entry still needs work. No steady interval above 33 ms.
This group took 164.27 s, 2,504.6 MiB peak job commit, minimum
RAM / commit headroom 12,461 / 11,034 MiB, largest observed free VRAM
reduction 331 MiB. Disposable workspace peak 963,658,514 logical
bytes with per-run disposal. The groups have different run counts.

**Grouped Windows release.** 24 distinct targeted checks across
launcher, shader preparation, queue, lighting, cache, contributor
attribution and native Spark discovery. One incremental Ninja link,
11 objects, 5.480 s to finish including 2.466 s linking. Owned tree
10.64 s, 11.72 s total, peak commit 238.2 MiB. Sampled compiler
temporary folder high water 177,698 bytes, Win64 tree 509,103,363
bytes. The existing guarded updater took 86.78 s including its
0.45 s incremental check. No second link. Observed updater staging
1,258,133,712 bytes and promotion workspace 161,285,529 bytes at
their respective peaks. Sampling can miss short-lived peaks.
Hidden rendered load and simulation checks passed on MegaWorld
`c0837526 / 3ebc17a6` and restored forest `941c55ae / 10ff8461`,
31.05 s each. Peak job commits 2,346.7 and 1,984.6 MiB. Maximum
observed free VRAM reduction 214 MiB. These are startup checks.
Earlier mission and multiplayer evidence remains separate.

Final `Latest/forerunner.exe` and `Latest/halo.exe` both match the
candidate SHA-256. Both installed binaries reported the same six
Ark renderer choices in Spark authoring and four compatible launch
entries with the expected default and Vulkan translation. Verified
the installed Ark package and the shipped contributor and license
notices. Compared SHA-256 for Latest configuration, Previous executable,
ODST runtime and notices. Compared paths, lengths and modification
times for 41 Previous files, 41 map assets, 995 save files, DLLs and
the remaining installed Ark files. No change to those checks.

Logical bytes from the existing storage guard. Nested rows overlap.
Managed build ceiling 34,359,738,368 bytes. No extra persistent
compiler cache, new QA folder or retained stage.

| Directory or subset | Before | After | Change |
| --- | ---: | ---: | ---: |
| Latest | 3,388,828,469 | 3,388,835,327 | 6,858 |
| Previous | 2,507,067,452 | 2,507,067,452 | 0 |
| playtest-data | 1,644,367,318 | 1,644,367,318 | 0 |
| Managed build total | 7,076,216,226 | 7,076,236,941 | 20,715 |
| build/windows64 | 469,439,828 | 469,460,543 | 20,715 |
| build/bgfx | 271,372,479 | 271,372,479 | 0 |
| build/downloads | 11,011,364 | 11,011,364 | 0 |
| build/.ninja-wsl | 1,382,727 | 1,382,727 | 0 |
| Win64 native objects (1,327) | 110,283,158 | 110,295,490 | 12,332 |
| Win32 native objects (287) | 18,260,567 | 18,260,567 | 0 |

### Offline ODST arena starts and attribution • 01828e1851 and 55bd00bd36

Used the installed CE catalog to select the seven unverified
`(scenario, start_insertion)` pairs. Launched disposable copies of
Latest/Ark/forerunner-odst.exe, SHA-256
`4b40a759b942c8e2203027d6708481a1b95de4fe1b2016b27a99121ce62a616b`,
with its own SDL and menu support file. The pinned ChupathingyCE
6bdc6f6648 component read the owner's MCC files. Direct mode
`--mode=halo3odst` and `HALO_PACK_MENUS=halo3odst` used the same
mission, insertion, seven spare lives and survival inputs as the launcher.
Networking, updates and audio were disabled. All seven runs returned 0.
This exercised the component directly. Reuse the previous launcher
checks for input and game selection.

**Renderer correction.** The test supplied CE's `vulkan` alias. Ark
reported `renderer=gl` in every run. Its own Vulkan selector on Windows
is `bgfx`. The following measurements are OpenGL at 640×480 and a 30 FPS
cap. Loading frames are excluded from the last 120 frame samples.
Captured nine window frames per arena. Hash prefixes identify frame
1936. Reviewed active gameplay views from Windward, Chasm Ten and Last
Exit. Last Exit's exterior looked very bright from the dark interior.
No photometric claim. The blank BSP entry below had no selected
structure number in the captured diagnostic.

| Arena | Level / insertion | BSP | Tick | Living by encounter | Total | FPS | 1% low | P95 / P99 / worst ms | Frame SHA-256 prefix |
| --- | --- | ---: | ---: | --- | ---: | ---: | ---: | --- | --- |
| Crater Night | h100 / 7 | 3 | 479 | 3+4+4+4+4 | 19 | 30 | 29.59 | 33.35 / 33.67 / 33.80 | fb28a0a771eb0f |
| Rally Night | h100 / 8 | 7 | 478 | 4+4+4+4+4 | 20 | 30 | 29.57 | 33.34 / 33.75 / 33.81 | c5141808b027d5 |
| Lost Platoon | sc110 / 4 | 4 | 465 | 4+4+4+4+4+4 | 24 | 30 | 29.58 | 33.37 / 33.74 / 33.80 | 2584c6dd4a3a50 |
| Rally Point | sc120 / 5 | 2 | 465 | 4+4+4+4+4 | 20 | 30 | 29.98 | 33.34 / 33.35 / 33.35 | a282513c339d02 |
| Windward | sc140 / 5 | | 467 | 4+4+4+4+4 | 20 | 30 | 29.34 | 33.80 / 33.98 / 34.09 | 24e4dfcb404bb2 |
| Chasm Ten | l200 / 6 | 6 | 469 | 1+1+1+1+1 | 5 | 30 | 29.65 | 33.36 / 33.71 / 33.72 | 300310b638db10 |
| Last Exit | l300 / 7 | 6 | 463 | 4+4+4+4+4 | 20 | 30 | 28.98 | 33.55 / 34.13 / 34.51 | 86ff15f3d231f5 |

Each of the 36 squad encounters had a positive living count. Within each
opening wave the encounter IDs were distinct and the counts summed to the
reported total. The two h100 starts selected separate BSPs and families
`sq_sur_a_initial` and `sq_sur_b_initial01`. The 128 enemies were spread
across seven sequential sessions. Existing evidence covers Crater (sc100/4,
19), Security Zone (sc130/4, 17) and Alpha Site (sc130/5, 13) on earlier
revisions. This closes opening-wave coverage across builds, not wave
clears, later spawns, boss behavior, native variant parsing or online play.

* No new compile. Game jobs total 527.02 s. Largest process tree commit
  2,855.5 MiB. Lowest available RAM and commit headroom 12,042 and
  10,970 MiB. Observed desktop VRAM delta 241 MiB. Sampled temporary
  peak 878,728,839 bytes. Largest cache including captures 11,066,490
  bytes. Sessions were isolated within one workspace and removed on exit.
* The additive credits change 55bd00bd36 records original Ark source work
  behind the offline patches. The offline test now requires a developer
  credit with a source pin for every patch. 269 distinct linked commits,
  161 PR links, 268 Git author matches and the previously verified
  OpenRemix documentation reference. The existing guarded notice updater
  staged only 413,759 bytes. The resulting THIRD-PARTY-NOTICES.txt SHA-256
  is `fdb38dcf4f6765c83bd9673cd659a4d7be76d1b3c0575a3e9d97a54ca4398cec`.
  Latest now occupies 3,388,828,469 logical bytes. Previous, playtest-data,
  build, companion notices, executable hashes and protected inventories
  are unchanged since the preceding update.

### Windows PC 01828e1851 • CE desktop picture and recovery

* Native adapted code sources and license families are in
  [Contributors](CONTRIBUTORS.md#upstream-implementation-credits).
  AndrewGDX authored ChupathingyCE `3348fee7aa` (#3065). Milenko carried
  it in #4059. The implementation retains Forerunner's existing bounds.
  Prior OpenCE co-op fallbacks now credit bnunu and both commits in #668.
  The offline test now reads renderer includes and generated tag tables.
  253 distinct commit links and 157 PR links in the two notices, with 252
  local author matches. Retained the previous manual verification of the
  OpenRemix documentation reference.
* Focused native and source checks passed for default and adjusted
  brightness, both menu styles, light attachments, browser ordering and
  pacing, post-download invites, 12 campaign return cases, Firefight
  completion, lost flight and resource limits. The initial layout assertion
  assumed equal row spacing and a test macro hid a campaign state variable.
  Both checks were corrected. The renderer pressure harness exercises
  static and pooled handles, 64 retirements, recent-use protection,
  oversized requests and an empty list. Delivery cases cover missing or
  dead outbound craft, occupied wrecks, arrival and unloading. These are
  isolated simulated conditions. No live Workshop transfer, hardware
  headset, entire campaign or multiplayer aircraft mission was exercised.

**Gameplay.** Seven sequential private Blood Gulch Slayer sessions used
seed 137, a 640×480 window, no audio, 30 FPS cap, fresh isolated caches
and the same stationary viewpoint (29.6, −76.4, 0.9). All reached the
tick 240 sample and exited cleanly. Captured 12 final window frames per
session. In each run's last four frames, compare the closest matching
pair to reduce HUD and idle animation differences. For input channels
in [8,240] sampled every seventh pixel, the share within three code values
of `255 × (input / 255)^(1 / 1.6)` was 99.56% Vulkan (17,722 samples),
99.41% D3D11 (17,720) and 99.30% GL (17,748). The previous installed
Vulkan picture and the new default matched within the same tolerance
on 98.79% of 17,738 samples. No claim of pixel identity.

Last 150 gameplay frames, times in milliseconds. Low is the reciprocal
of the slowest 1% mean, one frame here. The last column includes entry.

| Renderer | Gamma | FPS | Low | P95 | P99 | Worst | Map max |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Vulkan 8e61db5661 | default | 30.000 | 29.530 | 33.367 | 33.846 | 33.864 | 221.673 |
| Vulkan | default | 30.000 | 29.532 | 33.557 | 33.823 | 33.862 | 197.762 |
| Vulkan | 1.6 | 30.000 | 28.974 | 33.548 | 33.816 | 34.514 | 190.343 |
| D3D11 | default | 30.000 | 29.502 | 33.535 | 33.817 | 33.896 | 111.444 |
| D3D11 | 1.6 | 29.998 | 29.308 | 33.663 | 33.933 | 34.120 | 108.848 |
| OpenGL | default | 30.000 | 29.500 | 33.607 | 33.834 | 33.898 | 315.646 |
| OpenGL | 1.6 | 30.000 | 29.426 | 33.435 | 33.853 | 33.983 | 119.848 |

Peak game job commit 2,544.2 MiB, lowest free RAM 11,877 MiB, lowest
commit headroom 11,336 MiB and desktop VRAM delta 303 MiB. These are
short capped functional runs. They show entry spikes and do not measure a
sustained throughput improvement or establish cache saturation.

**Grouped release measurements.** Windows x64 source
`01828e1851ea878ce7c1ab9bc0e4c777ef7a6ef5`. SHA-256 of the candidate,
Latest/forerunner.exe and Latest/halo.exe
`2c9dff74e6d188725f0c8436801f344e19e2ea317957e5d1ea7dad7e7179a39f`.
Both installed names returned the new Spark catalog, prior host rules,
build identity and Ark pins. Installed notices contain both credit documents.

One four-worker incremental build for this batch. Job 17.47 s, wrapper
18.75 s, peak commit 977.4 MiB. One new link (2.151 s) after 36
Win64 object edges in the Ninja interval. No clean rebuild or installer.
The updater's incremental check took 0.38 s with no additional link.
Update total 72.77 s including separate rendered simulation checks for
MegaWorld `c0837526/3ebc17a6` (31.09 s) and original forest
`941c55ae/10ff8461` (31.05 s). Both advanced without failures.
No new mission or full wave acceptance inferred. The seven desktop
comparison jobs totalled 123.37 s. One batch does not establish the
longer-term reduction in package frequency.

| Directory or cache | Before bytes | After bytes |
| --- | ---: | ---: |
| Latest | 3,388,812,574 | 3,388,825,500 |
| Previous | 2,507,067,452 | 2,507,067,452 |
| playtest-data | 1,644,367,318 | 1,644,367,318 |
| build | 7,076,179,336 | 7,076,216,226 |
| build/windows64 | 469,402,938 | 469,439,828 |
| Win64 objects (1,327) | 110,266,973 | 110,283,158 |
| Win32 objects (287) | 18,260,567 | 18,260,567 |
| build/bgfx | 271,372,479 | 271,372,479 |
| build/downloads | 11,011,364 | 11,011,364 |
| .ninja_log | 597,404 | 601,135 |
| .ninja_deps | 1,969,532 | 1,980,036 |

These are logical file sizes, including nested rows. Do not sum them.
Build limit 34,359,738,368 bytes. D: free after cleanup 340,235,239,424
bytes. Retained build growth 36,890 bytes. Sampled high water in bytes
by phase (130–700 ms intervals, transient peaks may be greater):

* Compiler temporary directory 177,698 and build/windows64 586,670,915.
* Single-client workspace 1,007,647,688. Temporary cache including
  captures peaked at 136,711,546 for Vulkan, 15,196,521 for D3D11 and
  14,755,382 for GL. The next run began after the previous directory closed.
* Update staging 1,258,386,674 and promotion 161,270,170. Phases overlap.
  No temporary folders or test clients remained. Settings checksum,
  Previous inventory and executable checksum, 41 map-directory files,
  995 test save files, DLLs, Ark inventory, ODST binary and companion
  notice matched preflight. Inventory comparisons use path, size and
  modification time. No unrelated or historical project data was removed.

### Windows x64 8e61db5661, CE guest recovery and shipped attribution

* Local change 44bce0ec9f restored historical attribution. 8e61db5661
  includes the CE network adaptations and further credits. The [contributors
  register](CONTRIBUTORS.md) and [license supplements](THIRD_PARTY_NOTICES.md)
  use 240 distinct commit pins. The offline check in cb0682a333 matched
  the original Git author on the credit row or its shared byline for all
  239 pins available in this checkout. An in-memory switch to link-only
  attribution failed as intended. The remaining [OpenRemix reference](https://github.com/TheGreatHMMMM/OpenRemix/commit/13c3a1001be4d5eb40a8037c136ca6efca8461eb)
  was checked separately against the source repository. It identifies a
  documentation revision. This check cannot discover uncited code or
  establish the rights to redistribute assets.
* 49 distinct focused checks passed across the network gates, load and
  lobby timers, settings, HTTP rules, offline notices, original authors
  and native Spark discovery. Corrected a whitespace comparison in the
  notice test and reran it. The incremental Windows build took 20.33 s
  with four workers and 976.7 MiB peak build job commit. The updater's
  subsequent incremental job took 0.34 s.
* Windows System Link, D3D11, 640x480, Blood Gulch, Internet Play off.
  Closing a guest cleanly did not exercise a silent socket. For the
  timeout check we paused only the disposable map-ready guest while
  keeping its connection open. A host timeout of 4 s produced the
  network.lobby_timeout diagnostic at 4010 ms. A fresh halo.exe guest
  joined forerunner.exe from the same loopback address. Both saw two
  players, movement and combat through tick 570. Across 17 compared
  seconds the tick offset was zero, maximum position difference was
  0.08004 world units and the comparison reported no mismatches. The host
  logged an already-removed endpoint warning during controlled teardown
  after the last common sample. This is local slot recovery, without
  evidence of restored account state or public service interoperability.
* The session lasted 51.6 s. Minimum system RAM and commit available were
  9884 and 8743 MiB. Desktop VRAM availability fell at most 232 MiB from
  the initial reading. Both players yielded 14 captured frames. No human
  image review. The table excludes each client's first 500 frames from
  the steady sample. Full peak includes them. These are measurements of
  the scripted session only, with no comparative speedup claim.

| Client | Steady frames | FPS | 1% low FPS | P95 ms | P99 ms | Worst steady ms | Full peak ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Host | 1485 | 100.00 | 94.22 | 10.062 | 10.409 | 11.071 | 106.341 |
| Replacement guest | 1469 | 100.00 | 89.57 | 10.151 | 10.470 | 13.605 | 143.833 |

* Latest/forerunner.exe and Latest/halo.exe each match candidate SHA-256
  00d168ac85e695bd6d1ad75c631aed2e34dee33c20448e079125a74f9f42cd46.
  Both installed names reported 8e61db56 and returned the CE network
  preferences, custom mode file and pinned Ark Preview information.
  Latest/THIRD-PARTY-NOTICES.txt SHA-256
  b3e6faa102169e1da461fbc7d3ddb04b5025bcf3add816a7d59d07af456492ac
  contains both complete credit documents. The Ark package verified.
  MegaWorld c0837526 / 3ebc17a6 and forest 941c55ae / 10ff8461 passed
  map and mode identity, load and simulation advance on the candidate.
  Existing mission and Survival acceptance remain separate.
* The Previous executable and Latest config.toml hashes were unchanged.
  Names, sizes and timestamps matched for 41 Previous files, 995 save
  files and 41 installed map directory files. Companion and companion
  notice hashes were unchanged.

### Windows x64 9e700dabca and companion 6bdc6f6648

* Installed forerunner.exe and halo.exe SHA-256
  67374dcec510be8614daf32fcfa249f5b102e5bbdf705364779c3045dc26d72d.
  Companion 4b40a759b942c8e2203027d6708481a1b95de4fe1b2016b27a99121ce62a616b.
  Companion notices 8da19268d58c4a65679a61208541495ef0d50197dc2561ca9bc183029d145912.
  Rejected a stale source export and an unknown CE revision before installation.
  Verified 119 changed blobs, six patch reverse checks and the companion's
  revision string. FFmpeg 7.1 preparation 121.16 s. First companion link
  and compile 205.84 s. Corrected incremental companion build 37.42 s,
  peak tree commit 543.7 MiB. CE incremental 21.45 s and revision correction
  7.38 s (Ninja times). Four workers under the shared lease.
* 71 focused Forerunner checks, 20 upstream Windows cases on the patched
  companion source and 16 distinct discovery, transaction and license
  checks passed across the batch. Verified 217 distinct linked Git objects
  locally and the remaining OpenRemix pin against its GitHub record. See
  [credits](CONTRIBUTORS.md#upstream-implementation-credits) and
  [notices](THIRD_PARTY_NOTICES.md). No blanket compliance or parity claim.
* Private CE via halo.exe, Blood Gulch on Vulkan. The host read
  `file:RiDeRs` from `Riders.toml`, logged Team Ride, engine 2, score 37.
  The team screen showed the limit. Tick 30 enabled enemy vehicle entry
  and ticks 30 and 60 showed movement and playing to 37. Input TOML hash
  24e4bf95d9804d642f86b268c3dd151d8b8f1a329bea94caa0d3ea597b9355a9
  unchanged. No repeat of earlier two-peer seat checks.
* Private forerunner.exe, Select Game. Changed MCC Campaign Players from
  1 to 2 in each isolated profile. Injected stale four-player and Firefight
  overrides were cleared. Each child ran with the installed MCC files and a
  65-second exit timer. Captures showed both viewpoints and HUDs.
  Sierra 117 (010_jungle) bodies 2.3 units apart, checkpoint writes at ticks
  33, 183 and 335. Offline ONI Alpha Site (sc130) bodies 1.9 units apart,
  checkpoint at 42. No missing default variant list or virtual keyboard errors in
  the captured logs. Existing gray angular ODST horizon and missing script functions
  remain. Checkpoint restoration, mission completion, physical input and
  three or four players are unverified.
* Halo 2 Preview. Select Game > Halo 2 > MCC. Automated local Turf Slayer
  with three bots, 640×480 Vulkan. The native keyboard initialized 47/47
  keys. The engine created six swinging props with joints and loaded
  the truck's destroyed permutation. Saw a firefight, shield loss and a
  player death at tick 480. The test did not verify pushing a door,
  destroying a truck, online joins, companion services or remote authority.
  The final 449 frames over 15 s averaged 30.00 FPS, 1% low 26.11,
  P95 34.78 ms, P99 35.88 ms, worst 44.87 ms. Whole-process worst
  3215.57 ms. Peak job commit 2460.6 MiB, desktop VRAM delta 310 MiB.
* Vulkan 640×480. Final 15 s at a 30 FPS limit. P95/P99 use nearest rank.
  1% low is the reciprocal mean of the slowest 1% of frame intervals.
  Whole-process worst includes loading. These are functional runs with no
  equivalent performance baseline.

| Campaign | Frames | Mean FPS | 1% low | P95 ms | P99 ms | Worst ms | Whole-process worst ms | Peak job commit MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Sierra 117 | 449 | 30.00 | 27.68 | 34.54 | 34.94 | 37.98 | 1930.95 | 2990.6 |
| ONI Alpha Site | 450 | 30.00 | 27.76 | 34.73 | 35.39 | 37.02 | 1858.98 | 2727.5 |

The sequential CE and two campaign checks retained at least 10462 MiB of
free RAM and 13146 MiB of commit headroom. The measured desktop VRAM
delta peaked at 424 MiB, including other applications.

Installation used the shared update lease. The staged executable loaded
and advanced the existing MegaWorld Extraction package (c0837526 / 3ebc17a6)
for 31.03 s and original forest Survival (941c55ae / 10ff8461) for 30.97 s
with rendering. These checks cover load and simulation, not complete matches.
Both installed names returned the same Spark runtime and authoring fields.
Nightly 0b53ca8218 and the new companion passed package identity checks.
The installed notices included the credits and supplemental notice texts.
Previous's executable hash, config hash and the file inventories, sizes and
timestamps for Previous, saves and map directories stayed unchanged.
Removed the verified 1141.8 MiB temporary Ark build and private QA captures.

### Windows x64 e7b4d4a913 and private Ark Preview

Executable SHA-256 6f67f9624ad766ddab1fd04a1679a3144609ab630efe25cc971cc0ca8fc75e4d.
The incremental build resumed after a declaration-order error. Ninja
retained 298 object edges, completed 567 more and linked once in 1.741 s.
The three invocations took 23.578, 3.203 and 52.031 s. The largest measured
compiler tree used 976.7 MiB of commit. This is a build measurement.

* CE native checks covered profile probing without creation or truncation,
  waypoint metrics and modded sprites, saved vehicle options, local server
  overrides, connection reuse, next-round gating and managed transport
  admission. The Windows server control test needed bcrypt for its mbedTLS
  archive and a Windows-aware blocked_names.txt path.
* Private 640x480 Vulkan split-screen CTF on Sneak@ce through tick 180
  on 324ca78b8b and this candidate. Compared captures of the enemy flag
  distances above and below the split. The new distances use smaller
  digits while the ordinary HUD keeps its scale. Spawn positions varied.
* Blood Gulch, 640x480 D3D11 listen host and Vulkan guest on one PC.
  A mixed-case stem failed lookup. Host-only riders.toml set name Riders,
  base team_slayer, teams true, score_limit 37 and [vehicles]
  enemy_vehicle_entry true. Both logs showed a layout 45 offer and the
  activated rule at tick 30. The existing private chat seating fixture
  called native seat entry. At tick 240 both peers saw teams 0 and 1
  riding at (29.232, -90.648, 0.619) and playing to 37. Frames showed
  both players in a Warthog. This verifies seat admission and replication
  under automation. Manual interaction, internet play and other forks remain open.
* In the actual launcher enabled Preview, Halo 2 Rukus and Halo 3 Compact.
  Verified the three booleans persisted and the Nightly config was unchanged.
  Both title profiles had separate config, saves, cache and log folders.
  The same pinned 095e5b9676 companion rendered MCC Coagulation Slayer
  with bots through tick 720. The host logged Rukus hulls for Warthogs,
  Ghosts and other vehicles. The reopened launcher started MCC Sierra 117.
  Rendered gameplay and four checkpoint writes at 33, 217, 340 and 937.
  Both reported a missing localized default variant list. Halo 2 also logged
  missing virtual keyboard UI resources. Keyboard input, Compact layout, checkpoint reload, campaign completion
  and online play still need separate verification.
* The installed update smoke took 67.47 s including promotion. Both
  `megaworld_19_extraction_supply` (c0837526 / 3ebc17a6) and
  `zombie_apocalypse_restored` (941c55ae / 10ff8461) advanced simulation
  with rendering for 30.88 s each. The installed primary and compatibility
  names returned the same revision, file digest, authoring rule and Ark
  pins. No map edits, user profile writes or remote push by this update.

### Upstream credit and license checks for the same binaries

The [implementation credits](CONTRIBUTORS.md#upstream-implementation-credits)
link 78 unique commits checked against available Git objects and 48 pull
requests. Original authors, adaptations, comparison projects and independent
Spark work are listed separately. The Xenia notice comes from the Ark
source pin. The optional OpenRemix supplement applies only to remix.dll
d3cfd526259e727fd38b4b1277ab68aaa60e901a6b84de6d743ab52a57b53959.
The source revision identifies the component, not the author of every change.

The 36 focused notice, update recovery and installed-content checks passed
in 1.56 s. The guarded Python tree used 45.9 MiB peak commit. The updater
refuses to replace locally edited notices. Before any public distribution,
verify the matching source and FFmpeg relinking materials and review NRD
terms for the exact payload. No release redistribution was tested.

Private Latest readback after the additive documentation update

* LICENSE.txt SHA-256 e0eedba615d5cd1b986afb6c5b3a4b1ae33713e7e9dc74d19daec5e3221f9d2e.
* THIRD-PARTY-NOTICES.txt SHA-256 252f89b090fdfe3d87d8c0242c4f78e99dc1e489079317e678e6c4e2f1458d0d.
* Re-staging with the same source produced no writes. The primary and
  compatibility binaries matched the validated digest. The settings,
  Previous executable, companion executable and companion notices matched
  their original hashes. Names, sizes and timestamps matched for the
  41 Previous files, 995 saved profile files and 41 installed map files.

### CE replication and private ODST local campaign

* Baseline 7edad9884c. Development candidate 11a7c09351, SHA-256
  0ec4e52c08a7f4e3426498de65d59d021e6505572d81ba4209939070ad590f35.
  256 focused checks in 76.35 s, then 71 follow-ups in 12.44 s and the
  compiled Spark catalog test. Counts include overlapping tests after
  edits. Incremental Win64 build 57.28 s, 698 object edges, link 1.526 s,
  peak commit 234.1 MiB. No performance comparison to a clean build.
* Private D3D11 host and Vulkan guest at 640x480, 30 fps cap, separate
  loopback addresses. Xbox Blood Gulch Slayer initially had no grenades.
  Used the existing host pickup fixture with the real G input. Guest
  receive settings 50 ms latency and 3% packet loss. Both peers observed
  unit e2a30034 release plasma projectiles at ticks 289 and 378, with
  no premature release or duplicate. Both counted 2/2, 2/1, 2/0 and
  returned to 2/2 after the second pickup by tick 480. Reviewed the
  explosion in both captures. Peak per-process commit 2663.5 and 2591.2
  MiB, desktop VRAM delta 460 MiB. The trace cannot distinguish a recovered
  throw from a normally received button. Missed input, accepted AI throws,
  scripted/infected units, banking and stale visits have focused coverage.
* MCC c40 refused a missing matching sounds.map. Kept that validation.
  The local Xbox c40 accepted two players. Both voted to skip the
  opening movie. The guest's frag release was present on the host at
  tick 345 and guest at 346. Counts agreed through the throw. A distant
  inactive Banshee did not die in the sample. After moving fly_away_2
  to chief_walk_cheat, a native unit_kill at tick 344 produced five
  samples of host 0000 vs guest 0001 at ticks 360 through 480. The
  upstream-only replay inferred a damaged hull after a scripted death.
* Corrective source 324ca78b8b. 29 focused checks passed in 7.31 s,
  including explicit intact and partially broken vehicles and unmarked
  host state. The guarded incremental Windows build took 13.08 s with
  35 object edges, a 1.77 s link and 210.4 MiB peak job commit. This
  is a smaller change than the first build, so timings are not a speedup.
  Positive region replay has harness coverage. A combat-caused wreck,
  independent machines, internet play and mixed forks remain unverified.
* Same Xbox c40 test, D3D11 host and Vulkan guest on the same PC.
  The host killed fly_away_2 at tick 345. Both peers reported five
  wreck samples for e63e00d2. The recorded first two and final two
  samples showed 0000 on each peer at ticks 360, 390, 450 and 480.
  Inspected both 640x480 views. Wreck comparison uses network telemetry.
  The 33.36 s run peaked at 2672.0 and 2627.1 MiB per process, with
  509 MiB desktop VRAM delta. No general frame-time inference.
* ChupathingyCE 095e5b9676 with ordered patches through 0004, LF patch digest
  22fa5a7894df0d5788d6f3835dabf54733a4c02eb25fa63e3aeffa15cc95e63f.
  Same Win64 flags and package pins as the full-media component.
  FFmpeg 7.1 took 82.66 s, four-worker engine build 172.92 s,
  peak commit 889.2 MiB. Expat LNK4217 warnings remain.
  Private offline child SHA-256 250efc1deaa7b6c16bb05a067f0dc4a1924cb4e4cdf8d590f53eb239bd6489aa.
  Notices SHA-256 fbf6946a375e5860b59359cc90c2529537d61111bd7f9e30299d0973f4cf1122.
* ODST Campaign > ONI Alpha Site, original MCC sc130, Vulkan 640x480.
  Used normal title-menu navigation with the existing two-player QA count.
  Both views on the old component had a black sky. Disabling just frame
  atmosphere recovered the sky. Disabling the entire frame pass also
  washed out the bridge. The compiled split-only fallback, with no frame
  overrides, showed both skies, separate HUDs, bodies 1.9 units apart
  and the checkpoint notification in both views. 43.28 s bounded
  capture, peak commit 2737.7 MiB, desktop VRAM delta 184 MiB.
  The horizon still has angular joins and flat gray shapes. No claim
  for full atmospheric parity, physical controllers, three or four views,
  checkpoint reload, later campaign transitions or online ODST.
* Installed Windows x64 324ca78b8b. Both names SHA-256
  0d356523d7c7af9c8f3d9ce77377f0f0d86195f3cd0b1819eee719b2c72e3352.
  Update and smoke took 69.41 s. The candidate rendered and advanced
  MegaWorld c0837526 / 3ebc17a6 in 30.89 s and original Zombie
  Apocalypse 941c55ae / 10ff8461 in 30.83 s. These are startup checks.
  The installed executables returned commit 324ca78b, advertised network
  version 45 and native layout version 44. Checked the Spark catalogs
  for both host defaults, offline lobby, 10 distinct arena/insertion
  pairs and 9 ODST and 11 Halo 3 campaign entries. Listing a mission
  does not verify playing it. Verified the ODST child, notices and
  unchanged Ark package. The config hash, Previous executable hash and
  metadata for Previous, 995 save files, 41 map-related files, runtime
  DLLs and other Ark files were unchanged. Removed 833,587,117 bytes of
  temporary component staging and the paired captures. After cleanup
  the 32 GiB scratch budget held 7,075,961,515 bytes, including
  110,157,371 bytes of Win64 objects. The rolling Ninja log had 23
  links in 24 h. No build frequency reduction inferred from this count.

### Halo CE HUD and Ark sights • Windows 7edad9884c

`Latest/forerunner.exe` and `Latest/halo.exe` SHA-256
`18e16c1d41eef3c6365cf58c61b7d22ad959d9dbb0acc32831b8fdd4cdb7e9de`. The native game and
the experimental companion sessions below use separate binaries.

#### Native CE shields and playtest entry

* 803acb6bd2 passed 33 settings, HUD, shader, host policy, checkpoint
  and regional checks, then built incrementally in 16.047 s with 54
  object edges, 1.987 s link and 976.4 MiB peak commit. The compiled
  Spark catalog check passed. The first one-second solo attempt sent
  start before the player joined. The retry with four seconds reached
  tick 420 and showed the Vulkan arm flare. An ordinary shield assignment
  does not set the depleted flag. The Blood Gulch scenario has no script
  reference for the attempted damage tag. Only weapon hits below count
  as depleted-shield evidence.
* 2567d62247 added local roster acknowledgement and the split-screen
  host exemption. 33 checks passed including two repeated policy and
  co-op fixtures. Incremental build 6.797 s, six object edges, 0.981 s
  link and 209.6 MiB peak commit. One staging check refused an obsolete
  candidate hash before launch. On the pinned corrected candidate
  ea18f949510a, OpenGL local Slayer with a one-second delay started,
  rendered third-person recharge and reached tick 180 without retry.
  No host override. Two-controller D3D11 split-screen placed both players,
  preconditioned their shields at tick 149 and applied the current weapon's
  damage at 150. Both reached zero shields. Reviewed the split views and
  confirmed body sprite submission. This was simulated input.
* Blood Gulch Slayer, one PC, two local processes on loopback. D3D11
  third-person host allowed Enhanced, Vulkan first-person guest requested
  it with local host permission disabled. The first hit left 0.87 shield.
  On the depletion run a private script reduced both shields at tick 239.
  The host's test shot used the equipped weapon damage at tick 240.
  Both peers reported guest health 0.92, shield 0.00 at ticks 270–420
  and 0.25 / 0.50 at 450 / 480. Reviewed the hand arcs and body flare
  in captured frames. The host logged an endpoint already removed at
  test teardown. Both processes exited under guard. No public lobby,
  sustained performance or remote-computer result. At 640×480 and a
  30 FPS cap, peak commit 2,653.6 and 2,501.1 MiB, desktop VRAM delta
  382 MiB, minimum free RAM 13,067 MiB and commit headroom 17,264 MiB.

#### Local HUD controls and launcher

* 34 distinct focused controls, glyph, HUD and launcher cases passed.
  The first run exposed stale mock input state in the controls harness.
  Added the missing modifier, key and wheel fields and an Alt+wheel
  scenario. Rechecked the two affected launcher cases after separating
  the profiles. Win64 incremental build 10.828 s, 17 object edges,
  1.674 s link and 213.3 MiB peak commit. The executable passed the
  Spark catalog check.
* A disposable 640×480 launcher session with Ark settings sharing off
  showed both Original and Centered for Halo 3, then Flat + Center for
  ODST. Both independent booleans read back true at normal exit.
* Blood Gulch Team Slayer, four local views, Vulkan RTX 4070 Ti, 640×480
  capped at 30 FPS. Tick 420 in 27.81 s including setup. Scripted Alt+H
  toggled twice. Reviewed allied text present, hidden and restored with
  the green indicator and enemy label still visible. Some names were
  partially off the view edge. Body recharge drew on the stock volume.
  Peak commit 2,507.9 MiB, desktop VRAM delta 310 MiB. This is a bounded
  input and rendering check. No sustained FPS or WAN claim.

#### Companion sights

* Direct offline Ark runs in guarded disposable roots with the installed
  companion binaries and the owner's MCC maps. Empty kit roots initially
  prompted for a map. Repeated with the existing Blood Gulch kit and
  packed menus. Vulkan 640×480 at a 30 FPS cap. On Sierra 117
  (`010_jungle`), the two 47° vertical FOV views logged 5.56° and 0°
  over aim. Captures put the sight near row 294 and at 240 respectively.
* On ONI Alpha Site (`sc130`), zero pitch alone left the curved sight
  near row 275. Enabling the upstream flat visor as well put the sight at
  (320, 240) in two reviewed frames, including a checkpoint. The flat
  session ran 36.7 s, peak commit 2,674.9 MiB, desktop VRAM delta 154 MiB.
  Each session stopped under the guard after capture. Both titles used
  the engine font fallback. ODST logged kit falling damage and difficulty
  defaults. These are experimental offline results, separate from parent
  launcher verification. Xbox 360 output, online play, zoom and vehicles
  were outside this comparison.

#### Grouped update

* Guarded verification and installation took 67.64 s. The MegaWorld
  Extraction pair `c0837526 / 3ebc17a6` and original forest pair
  `941c55ae / 10ff8461` both loaded and advanced simulation with a
  renderer. These smoke checks do not establish mission completion.
* Both installed names answered discovery for commit `7edad988`,
  protocol 45 and layout 44, the same shield defaults, Alt+H and separate
  sight bindings. Campaign entries numbered 11 and 9 respectively.
  Ten distinct ODST arena / insertion pairs were advertised. Ark hashes
  verified (`7de2c23c` and `096e686c`). No new network claim.
* Config and Previous executable hashes matched. Paths, sizes and write
  times matched across 41 Previous files, 995 save-tree files, 41 map
  and support files and three runtime DLLs. Removed disposable frames
  and stages. Build scratch 7,075,925,921 bytes of 32 GiB, including
  110,137,792 bytes of Win64 objects. The retained 24-hour window
  contains 21 links. No matched baseline for a frequency reduction.

### Halo CE Win64 • 498f1e08ea • team lobby and optional kill feed

Installed `Latest/forerunner.exe` and `Latest/halo.exe` SHA-256
`2e425665768fbb03b2b4038aef07f44422853e6f283533dc390e5d6057bbb692`.
Both identify revision 498f1e08, advertised version 45 and native layout
44, and report the same HUD defaults in Spark discovery.

* 66 distinct focused checks passed. The first group passed 62 of 63.
  Repaired the checkpoint fixture's missing avatar cache, then checked
  its reset, local viewers and independent object lifetimes. Rechecked
  the policy after handling a permission change during recovery. The
  built executable passed the authoring catalog check. Roster and HUD
  stress inputs up to 128 entries are synthetic and give no player
  capacity guarantee.
* Disposable Team Slayer on Blood Gulch, one PC, loopback only. Headless
  host Robin and victim Hawk, Vulkan observer Echo at 640×480, 30 FPS
  cap, bots supplying input. A first staging attempt waited on the wrong
  host log text. Using the full level path reached the joining flow.
  Observed red Robin and Hawk grouped above blue Echo in the guest lobby
  despite slots Robin 0, Echo 1 and Hawk 2. Teams can balance at start.
  Lobby frame SHA-256
  `d1b5260c311b6e10c9b80320afa52d78b2400b6abaac8fd51c6598cb459b04a6`.
* The host used the existing seven-second scripted killing blow. At tick
  240, Echo saw the localized line “Hawk was killed by Robin”, score 1
  for Robin, 0 for Echo and 1 death for Hawk. Feed frame SHA-256
  `e06f142a888c335aec2dcd4229726d642781754bc95a2c92966b9fddd7c7751e`.
  The message faded and the match continued through tick 390. Forced
  suppression, malformed packets, reconnect delivery, split-screen and
  AI attribution used native code fixtures. No public server, independent
  PC, human control or prolonged frame-time claim.
* One four-worker incremental build took 19.125 s, 60 object edges,
  1.898 s link, 976.5 MiB peak job commit. The 34.7 s private run peaked
  at 2,548.2 MiB commit on the rendered process and a 353 MiB desktop
  VRAM delta. Minimum free RAM 12,659 MiB, commit headroom 16,358 MiB.
  Win64 object cache 110,017,788 bytes. Aggregate scratch 7,075,725,050
  of 34,359,738,368 bytes after cleanup. No clean rebuild or installer.
* The guarded updater took 67.52 s including rendering and simulation
  checks on MegaWorld supply (30.92 s) and the original forest (30.86 s).
  Retained exact map and mode pairs c0837526 / 3ebc17a6 and 941c55ae /
  10ff8461. Ark and the offline ODST component passed identity checks.
  Config and Previous executable hashes matched. Previous, save, map and
  DLL metadata inventories were unchanged. Temporary peers and captures
  were removed.

### Halo CE Win64 • fb089726a7 • dedicated voting and custom map art

`Latest/forerunner.exe` and `Latest/halo.exe` SHA-256
`c01979fa653bc28d2d85cacdccce30f5e93cfe7bc27f55541e0b50a9bc8c11e8`. Installer startup and simulation validation covered the preserved
MegaWorld supply and original forest packages. Verified both executable
names through `--spark-authoring 1` and `--spark-capabilities 1`.

* Disposable dedicated server and one rendered Windows guest, LAN loopback
  only, default Chupathingy menus, 640×480 Vulkan, web and public listing off.
  Blood Gulch Slayer, then `sv_end_game`, 2 choices, 14 s limit. The private
  CE609 Fissurefall copy matched
  `59be0cda8bc90d27bf0b2b66ca4fcedba81a0dcd91ea74f1270deac7341a6b77`.
  Only the guest had the local four-color BMP fixture. No art was transferred.
* `3ab320b66e` stayed on Enlisted Players across the poll and counted
  zero votes. `4cc90e2413` restored the lobby clock, trusted-host ballot
  receipt and dedicated guest screen. All four quadrants were visible,
  Blood Gulch displayed its own thumbnail, and switching back restored
  Fissurefall. One vote won and the guest's hash matched. Both reached
  tick 240 with zero position drift in that sample. The console still
  delayed completion until timeout.
* On fb089726a7, eligible votes are counted once per connected machine with a
  player. The same two-row poll closed after 7.83 s including scripted
  navigation (previously 14 s). Server recorded Fissurefall with 1 vote.
  Observed stock and custom gameplay, correct label, full local thumbnail,
  stock art on the alternate selection, winner and matching CE609 cache.
  Client and host reached tick 210 with zero reported drift in that sample.
  One client and dedicated process, 49.8 s private run. Separate job peak
  commits 2,510.6 and 1,621.2 MiB. Minimum available RAM 13,519 MiB,
  minimum available commit 18,146 MiB, desktop VRAM delta 359 MiB. Final
  incremental build 13.062 s with five objects and a 6.495 s link.
  Smoke and install took 67.23 s. The previous release, settings, test saves,
  installed map packages and DLL snapshots were unchanged. The prior Ark
  and offline ODST executable hashes matched. Managed scratch 6.59 GiB of
  32 GiB after cleanup, including 104.9 MiB of retained Win64 objects.
* Focused checks exercised the native legacy vote layout, deadlines,
  player roster, disposition of failed sends, ballot routing around
  checkpoint gates, thumbnail source rectangles, local lookup, empty search,
  async cache misses and final texture/palette release. No new public WAN,
  cross-fork, hardware or long-session claim.

### Windows ce86e2760f • Halo CE and experimental offline ODST

* Both Forerunner executable names SHA-256
  15ccb7476362bc4daac1ef1a55f9e39b8371cb8f25afe829d33773273fa4dafa.
  Official Ark 0b53ca82180a binary remains
  7de2c23cd9fcaebd3f1d62dd6dd1fb948345ae59ca081c75ef91b694f1cc0cbe.
  Dedicated offline ODST PE SHA-256
  096e686c570b9fbd7bbbd437fa9f7fbdc301def83a6657211ec8f5721dab4e38.
  Its notices SHA-256
  40c8046f33f93bc8e5f759ec1467521278eda81f7fee105db2fa2de8c2d4849f.
* Eight focused offline, package, placement and bridge tests passed.
  Native catalog matched the Spark contract. Windowed launcher
  aeef0b5aea with the final ODST binary, Play > Select Game > ODST
  Firefight > Alpha Site, eight spare lives. Reviewed launcher and
  Vulkan first-person HUD. Level ready in 28.219 s. Child kept the
  default Ark log untouched. Confirmed insertion 5, start 11, BSP 2,
  8 lives, set 1 at tick 471 and 13 enemies in 4 squads at tick 494.
  Timed clean exit. Guarded session 118.44 s, peak commit 2963.4 MiB,
  desktop VRAM delta 265 MiB. No full-wave or online ODST claim.
* The launcher metadata check rejected missing, short, wrong-level,
  incorrect version, disabled and same-zone controls. The native reader
  accepted the actual MCC sc130.mapinfo. The catalog test verified
  required_mapinfo and requires_offline_component. This is the only
  code change after the launcher session above.
* Final Win64 incremental build 10.281 s for five object edges and a
  1.711 s link, peak commit 203.1 MiB. One guarded update took 67.59 s.
  Non-null startup and simulation checks passed MegaWorld Extraction
  c0837526 / 3ebc17a6 in 30.92 s and the original Zombie Apocalypse
  941c55ae / 10ff8461 in 30.89 s. These checks do not certify full
  mission completion. Both installed names returned the same Spark
  catalog, 11 Halo 3 missions, 9 ODST missions and 10 arena pairs,
  network 45 with native layout 44. Ark and offline pins verified.
  Config and Previous executable hashes unchanged. Path, size and
  modification time sets matched for Previous, 995 save files, 41
  map files and three installed DLLs. Removed 833,585,879 bytes of
  disposable upstream sources and build outputs. Shared build scratch
  subsequently measured 7,075,609,978 bytes within 32 GiB, including
  109,966,393 bytes of Win64 objects. Thirteen Win64 links in the
  retained 24-hour sample. No comparable packaging baseline here.
* Separate session using exact copies of the installed primary EXE
  and companions in disposable storage. Play > Select Game > ODST
  MCC Campaign > Tayari Plaza entered sc100 at 128.47, -39.55, 7.56
  on BSP 1. Deliberately stale Firefight, BSP and insertion variables
  did not override the mission. The training script requested a
  checkpoint at tick 9. No save or restore confirmed for this mission.
  Reviewed the menu, first-person HUD, weapon, street and vehicle.
  A horizontal seam in the sky was visible in the captured view.
  Vulkan 640×480, 25.988 s to level ready, 84.34 s guarded run,
  peak commit 2857.1 MiB and 265 MiB desktop VRAM delta. Timed
  exit, isolated child log and test cleanup confirmed.

### ODST bridge and full-media component

* Base 095e5b9676b95f78f47444cd65c10ddfbf147ea9 plus the ordered
  0001, 0002 and 0003 source patches. Same upstream dependencies and
  Win64 flags as the private placement experiment below with FFmpeg
  enabled. FFmpeg 7.1 source SHA-256
  40973d44970dbc83ef302b0609f2e74982be2d85916dd2ee7472d30678a7abe6.
  Dependency 79.39 s, 210 MiB peak commit. Four-worker component
  build 174.70 s, 904.8 MiB peak commit. Expat LNK4217 warnings.
  XMA and Bink included. Dummy audio, no listening or movie acceptance.
* Official Ark at sc130 campaign start dropped an idle player into
  the water. A forced BSP moved the start and was rejected. Corrected
  component 096e686c57 restored 671 collision surfaces on oni_bridge.
  At 265.70, 1.03, 14.65 the player remained on the deck. Reviewed
  bridge, nearby character and HUD in Vulkan 640×480 frames. Level
  ready in 28.064 s. The enc_bridge checkpoint saved at tick 42 with
  scripts, zone set 0 and BSP 3. Peak commit 2687.5 MiB, desktop VRAM
  delta 163 MiB. Checkpoint reload, mission completion and other levels
  remain separate tests.

### CE desktop GL and campaign recovery • Windows 0f93d7f8e5

* Candidate SHA-256 7919c411334e458be50443124fce59ab179f03303fbca5506a9aae7d24490656.
  Incremental build 13.36 s, 29 object edges, one Win64 link of 1.702 s.
  Guarded tree peak commit 254.8 MiB. 21 focused cases passed across
  spectator resets, checkpoint recovery, GL key serialization and
  preparation, particle eligibility, ODST selection and native discovery.
  This covers the advancing-clock corpse reuse boundary in a harness.
  No new live campaign wipe or remote recovery result.
* Two loopback clients on MCC Blood Gulch, Slayer, same bot controls
  7 and 17, OpenGL 4.5 RTX 4070 Ti 621.40, 640×480 per client. First
  compared 313b4b9447 then candidate with window capture enabled. Both
  reached tick 660. Candidate post-entry maxima 40.55/44.64 ms vs
  baseline 10.69/10.45 ms. Reviewed both HUDs and moving particle
  effects in host frames. A simultaneous long frame did not reproduce
  in the reversed-order pair below. Cause unproven.
* Without screenshot capture, both reached tick 780. Configured max 60
  but observed an effective 100 fps cap in rendered test mode. Counted
  frame rows for bloodgulch. Excluded the first 100 only for sustained
  statistics. 1% low is 1000 divided by the mean of the slowest 1%.
  Full map maximum includes entry. Paths varied across sessions.

| Executable / peer | Mean fps | 1% low | P95 ms | P99 ms | Sustained worst ms | Full max ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 313b4b9447 host | 100.00 | 94.27 | 10.033 | 10.418 | 10.850 | 53.209 |
| 313b4b9447 guest | 100.00 | 94.69 | 10.025 | 10.386 | 10.821 | 68.701 |
| 0f93d7f8e5 host | 100.00 | 95.28 | 10.010 | 10.404 | 10.675 | 47.270 |
| 0f93d7f8e5 guest | 100.00 | 96.11 | 10.005 | 10.258 | 10.578 | 60.871 |

Both timed sessions observed a 298 MiB desktop VRAM delta. Host and
guest peak process commit 2055/2085 MiB before, 2059/2086 MiB after.
Native GL wrote one host and two guest eligible particle shader keys
(slot 126) vs zero on baseline. The fast path was exercised. These
short capped samples do not establish uncapped gains or eliminate
entry stalls. No Internet or second physical PC claim.

### ODST Alpha Site • private source and gameplay check

* Installed Ark 0b53ca82180a placed zero enemies in the initial wave of
  sc130 insertion 5. A private BSP 2 override alone still placed zero.
  The first valid player start belonged to the sibling arena. The active
  squad list was full at 120 before the opening squads were read.
* 0f93d7f8e5 carries `tools/ark-patches/0001-odst-firefight.patch` against
  ChupathingyCE 095e5b9676b95f78f47444cd65c10ddfbf147ea9. LF patch SHA-256
  94245dd9894b90101876d1a5cfb5a88a62f737f724e51ddc7eebeb23a5ca7f36.
  Applied to a disposable upstream export with git apply. Used upstream
  pinned bgfx, bx, bimg and SDL 3.4.16, configure.py --portable --lto=off
  --pgo=off --without-ffmpeg --halo2, ninja windows64, four guarded workers.
  173.23 s, peak process tree commit 892.3 MiB. Linker reported LNK4217
  for local Expat imports. Private PE SHA-256
  efdb1a705b88e8e25e6b5ef7802f2199e0b4667e5e3e111555f021912ec4ced3.
* Real MCC sc130 with HALO_H3_INSERTION=5 and no forced BSP selected
  start 11 in structure 2, position 386.34, -12.30, 16.75. Vulkan
  640×480 at a 30 fps cap, 116.89 s process tree, eight spare lives,
  level up in 28.734 s. First set at tick 471. At 494 the four requested
  sq_sur_b_initial squads used encounters 28, 44, 4 and 92 with 4, 4, 1
  and 4 living enemies. The two fours in the wave summary are squads
  placed and squads requested, not an enemy quota. Reviewed first-person
  HUD and arena frames. Peak commit 2742.6 MiB, observed desktop VRAM
  delta 202 MiB. Timed clean exit. Test export and frames removed.
* This comparison includes an upstream revision change. It establishes
  the combined result only. Ark retains placeholder drops and lives.
  Wave clear, scoring, co-op and movie/audio support remain unverified
  here. This first trial binary was never installed.

## Windows 313b4b9447 • CE co-op, weapon meters and ODST

Two local source commits, one guarded incremental Win64 link. Seven object
edges plus the executable. Build 10.281 s including 1.600 s link, peak tree
commit 243.5 MiB. Binary SHA-256
`b01d6e6bb5df1b436084d9a6e82ca5081cac7a796fd4c41f6f4c423132f7e7ff`.
Eight focused checks passed across the changed camera and meter paths,
Vulkan view ordering, recovery, launcher input, component settings, direct
join and arena selection. One test initially expected failure clearing
an already absent environment variable. Its corrected stale-value case
passed. Three compiled checks passed for Spark discovery, authoring and
catalog validation. No clean build or installer.

* All ten MCC arena labels matched the owner's ODST mapinfo insertion
  records. Indexed Firefight starts for sc130 were Alpha Site 5 (20),
  Security Zone 4 (18). The first one in the scenario is Alpha Site.
  h100 has Crater Night 7 (8) and Rally Night 8 (9). Read only.
* Experimental Windows component 0b53ca82180a, offline MCC. Running the
  component alone without the title pack selected CE and an initial
  short direct run with the correct pack reached loading. The grouped
  test used Forerunner's real setup screen, three right presses on ODST
  Firefight and Play. It deliberately inherited insertion 5 and an
  all-starts flag. The captured selection was Security Zone and the
  child loaded sc130. Set 1, 8 lives. Round 1 wave 1 placed 5 of 5
  squads from sq_sur_a_initial, 17 enemies. Loading reported 35.895 s.
  Frame 2970 showed level geometry, HUD and weapon. Bounded exit,
  115.44 s tree, 2574.9 MiB peak commit, 266 MiB desktop VRAM delta.
  The component logged unavailable localized variant and keyboard
  resources. This verifies opening placement, not attacks, later waves,
  every arena or network play. Alpha Site's previous zero placement
  count remains unresolved. Ark's native menu is unchanged.
* Vulkan BGFX System Link on one Windows PC, RTX 4070 Ti, 640x480 per
  window, stock Xbox b30. Both executable names exited 0 at tick 1470.
  Presented frames 1680 and 3720 showed two different player views and a
  readable assault rifle counter of 60 on each. No observed epoch change
  or numerical pixel-parity claim. Excluding the first 100 in-map frames
  on each side, host / guest frame logs averaged 100.00 / 100.00 fps,
  slowest 1% reciprocal mean 93.52 / 88.46 fps, P95 10.09 / 10.10 ms,
  P99 10.40 / 10.53 ms and maxima 14.03 / 15.90 ms. Maxima including
  entry 55.48 / 50.92 ms. Tree peak commit 2694.0 / 2722.1 MiB,
  combined desktop VRAM delta 922 MiB. This was a functional capture,
  not an uncapped benchmark or comparison against an earlier build.
* D3D11 BGFX, same two-process setup, stock Xbox a10. Both players
  voted to skip the opening cinematic. The host sent full snapshots at
  epochs 1 and 2 and reverted 52 ticks at clock 53. Presented frames
  2080 and 4960 showed separate host and guest views with HUDs, bridge
  objective and then the boarding prompt. The guest did not keep the
  cutscene shot. A later input logged an out-of-cinematic skip warning.
  Both reached tick 1470 with matching player positions and exited 0.
  With the same 100 in-map frame exclusion, host / guest 99.73 / 99.53
  fps, 1% lows 65.93 / 56.00 fps, P95 10.01 / 10.03 ms, P99 10.40 /
  10.47 ms, maxima 45.26 / 37.19 ms. Including entry 56.41 / 53.16 ms.
  Tree peak commit 2600.3 / 2617.3 MiB, desktop VRAM delta 363 MiB.
  Different levels and workloads preclude a backend speed comparison.
  No subsequent bridge cinematic, level transition, six PCs or internet test.
* Guarded update took 67.30 s. Both rendered admission sessions
  advanced simulation and exited 0. MegaWorld c0837526 / 3ebc17a6
  took 30.89 s, restored forest 941c55ae / 10ff8461 took 30.88 s.
  No additional mission or survival completion claim. Installed
  forerunner.exe and halo.exe match the tested bytes, advertise 45
  with layout 44 and return the same ten starts. Ark identity verified.
  Previous and settings hashes, save and map file metadata and DLL
  inventory matched before and after. Temporary captures removed.
  Scratch 7,075,580,719 / 34,359,738,368 bytes. Ten retained 24-hour
  Win64 links include this one. The cadence reduction target remains
  unproven without a comparable baseline.

### Windows 3f9c0fdc12, MCC package plus inherited resources

* Native resource selection and validation suite passed 43 cases,
  including threaded cache changes. After adding alternate-directory
  and conflicting companion checks the 38 affected cases passed.
  Separate checks covered Spark feature discovery, authoring and map
  validation. Incremental build 11.89 s, 36 objects, one 2.021 s
  link, peak commit 232.5 MiB.
* A disposable test package used the unchanged stock MCC Blood Gulch
  map 1b712ba7 and one local ADPCM water-entry member from the installed
  bank. Companion SHA-256
  `9ab82bcef699669fb4c5c274fd646699ac3d98a380d659b349be4360638d9082`.
  Both isolated D3D11 clients reported that MCC multiplayer sounds
  completed the local package. Both agreed on the content, converted
  951 permutations, rendered Classic map and HUD frames, logged 21
  position samples through tick 630 and exited normally. Each reported
  37 items. The guest counted one correction. No player hits. Automated
  input, dummy audio and same-PC loopback only. This was a local
  package fixture, not an online Workshop download or editor export.
* Host and guest respectively rendered 2131 and 2137 map frames at
  640 by 480 on RTX 4070 Ti. Worst including entry 27.66/29.38 ms.
  After the first 100 frames, mean 100.00/99.74 FPS, 1% low 66.94/51.53
  FPS by reciprocal mean, P95 10.01/10.02 ms, P99 12.30/14.44 ms
  and worst 16.15/29.38 ms. Peak process-tree commit 2485/2568 MiB,
  observed desktop VRAM delta 157 MiB. No improvement claim over
  the separate primary-only workload.
* After installation, forerunner.exe hosted and halo.exe joined the same
  stock map in a second disposable package. Only the first generic lens
  flare bitmap was local. The companion was
  `c143dec52a1b13308fcf802a50b84a44c5f83a0e29b0d3782ad16293b1fe36c5`.
  Both resolved the remaining textures from campaign bitmaps and the
  sounds from multiplayer. Both reached tick 630 and exited 0. The
  guest's last reported host tick was 629. Captures confirmed terrain,
  sky, bases, HUD, weapons and impacts, not a specific flare animation.
  On the same D3D11 settings, 2139/2144 map frames. Excluding the first
  100, mean 99.95/99.71 FPS, 1% low 51.78/50.18 FPS, P95 10.01/10.01 ms,
  P99 15.25/14.86 ms and maximum 20.27/28.34 ms. Including entry
  maxima were 26.15/28.34 ms. Peak commit 2525/2567 MiB, desktop
  VRAM delta 150 MiB. No performance or complete parity claim.
* Final guarded update took 67.38 s. MegaWorld c0837526 / 3ebc17a6
  and original forest 941c55ae / 10ff8461 loaded, advanced simulation
  and exited 0 with rendering enabled. Startup coverage only.
  Both installed names report 3f9c0fdc, protocol 45, native layout 44
  and SHA-256
  `f12cc4ff1e234fecd7ddd8c07b06f7853c6c28b4ee7b8cc48f29b1c396e1d3e8`.
  Both returned the new bank requirement and saved game type discovery.
  Ark 0b53ca82180a stayed pinned. The Previous binary and settings
  hashes and inventories described below remained unchanged. Only the
  two Latest executables changed among the tracked checks. No provider
  replacement or map installation.
* The two separate Windows links were needed to check the stock layout
  and then a newly identified host and guest identity discrepancy.
  No installer build. Nine links in the retained 24 hours, 209736 ms
  build to link, 12947 ms linking, 7075565699 of 34359738368 scratch
  bytes, 109940816 Win64 object bytes. No cadence improvement claimed.
  No disposable packages, profiles, captures or update stage retained.

### Installed Win64 32a6214e21, stock Halo CE MCC audio and Spark

The earlier stock Blood Gulch refusal on bfd30fef3c was a bank layout
mismatch. With the identical map and install, 950 of 951 level offsets
differed from the corresponding multiplayer bank offsets. 324 exceeded
the bank data region. A name-and-size-preserving lookup matched 951
external permutations on Blood Gulch, 948 on Beaver Creek and 951 on
Longest. No game files were rewritten.

* The first focused run passed 61 tests with the optional installed map
  unset. The final grouped-bank fixture covered 20 cases including two
  pitch ranges, three permutations, stale builder pointers, ambiguity,
  truncation, bounds and live readback. All 20 passed together with the
  previously skipped stock cache audit. The three Windows discovery,
  authoring and map-pair tests passed on the compiled candidate.
* Incremental Ninja ran 11.735 s, 24 objects and one 1.732 s link.
  Peak build commit 210.5 MiB. The retained 24-hour window shows
  eight Win64 links, 202624 ms build to link and 10926 ms linking.
  No 65 percent reduction claim. Managed build scratch 7075553159
  of 34359738368 bytes at installation. Win64 objects 109934005 bytes.
* A local D3D11 System Link Slayer match ran the candidate as
  forerunner.exe and halo.exe on one RTX 4070 Ti PC, 640 by 480.
  Both clients confirmed the original Blood Gulch map
  `1b712ba7e0f634716f55cd7c840737ab2aa9dd9ae17c1bb161a158e7c4e6b102`,
  passed local content matching, used campaign bitmaps and multiplayer
  sounds, and converted 951 permutations to 12997332 ADPCM bytes
  per peer. Resource and identity checks took 238/235 ms and audio
  took 81/79 ms. Each logged 21 samples through tick 630, two players,
  37 items, no hits and a normal exit. Window captures showed the map,
  HUD, weapons and impact effects. The final position samples differed
  slightly. No combat or lockstep accuracy claim.
* In 2133 host and 2141 guest map frames, maxima including initial
  frames were 32.27 and 32.19 ms. Excluding the first 100 frames,
  host/guest mean 99.90/99.90 FPS, slowest one percent reciprocal
  mean 60.89/82.87 FPS, P95 10.01/10.00 ms, P99 10.35/10.21 ms,
  maximum 20.08/20.50 ms. Job peak commit 2526/2563 MiB, system
  RAM minimum available 12788 MiB and observed desktop VRAM delta
  160 MiB. The failing baseline produced zero map frames, so this
  is a functional recovery, not a speed comparison.
* The updater's native checks ran both installed map and mode pairs
  before promotion. MegaWorld c0837526 / 3ebc17a6 and original forest
  941c55ae / 10ff8461 each loaded, advanced simulation and exited 0
  with rendering enabled. These startup checks took 30.89 and 30.91 s.
  The verification and installation phase took 67.19 s without relinking.
* Installed forerunner.exe and hidden halo.exe both report 32a6214e,
  Windows x64, protocol 45, native layout 44, SHA-256
  `02f9ba8967e2e3d9a9342f217569f5f4eb1eac0cc8a091b76eced76aaaca08a7`.
  Both expose the MCC grouped sound and custom game file contracts.
  Existing Ark 0b53ca82180a component hashes matched the pinned release.
  Previous executable and Latest config hashes matched before and after.
  Metadata inventories matched for 41 Previous files, 41 map files,
  three DLLs and 995 files in the external saves folder.
* Post-install local Slayer with automated input and separate data
  roots used the installed executables directly. Each reported 14
  samples through tick 420 and exited normally. Captures showed
  Classic surfaces, first-person weapons, the HUD and changing effects.
  Audio conversion ran with the SDL dummy device. No listening test.
  These are different maps at 640 by 480 with a 100 FPS cap. Do not
  use them to rank renderers. Timing below excludes the first 100
  frames except for the maximum including entry.
  * forerunner.exe, Vulkan, Beaver Creek
    `893ed257ae92bbd000406cebeba403d5adb258a558e45df47a6368227be0c46c`.
    948 permutations, 12880224 bytes. 1447 map frames. Mean 100.00 FPS,
    1% low 90.87 FPS, P95/P99 10.00/10.23 ms, max 18.88 ms, including
    entry 20.92 ms. Peak job commit 2584 MiB, desktop VRAM delta 334 MiB.
  * halo.exe, OpenGL, Longest
    `d239cc816f3a9307c0d341ec6ec0817ccbcd6328cf678d8201a9d92092cfbf87`.
    951 permutations, 13131144 bytes. 1446 map frames. Mean 100.00 FPS,
    1% low 98.57 FPS, P95/P99 10.00/10.04 ms, max 10.53 ms, including
    entry 41.67 ms. Peak job commit 2045 MiB, desktop VRAM delta 137 MiB.
* The same inventories and hashes matched again after play. Temporary
  maps, isolated profiles and window captures were removed. Spark's
  separate 6a872fc1 editor receipt for cached scenery c9e869ec and
  44178d92, and its named CE arena test, used the prior edd7a52e.
  They do not verify the new reader through the editor.

### CE Workshop recovery and private Windows runtime bfd30fef3c

Includes 4f6b46281d. SHA-256
`7aae0e5ac0bfe7a46bfb60fb0cb46524224174fcf51b9e68a32048eca735a2c7`.
Incremental build 9.187 s, 19 objects, one 2.082 s link, observed
peak commit 203 MiB. Both staged executable names returned bfd30fef,
network 45 and native layout 44. The native pair validator confirmed
the unchanged MegaWorld c0837526 / 3ebc17a6 and forest 941c55ae /
10ff8461. No installer or promotion.

* The first 22 focused checks covered real filesystem lookup with
  synthetic libraries, setup rows, button dispatch with stand-ins and
  refresh after the library count stayed fixed. The installed MCC
  path had campaign bitmaps and both multiplayer files, with no
  campaign sounds.map at the probed location. This led to a second
  change so a probe alone cannot show a missing-file prompt.
* After that change all 16 map selection cases passed. A partial
  recovery case caught a stale probe. Clearing recovered bits fixed
  it. The final eight cases passed across all four bank lookups,
  staged recovery and Windows registry discovery. A native resolver
  probe against the actual Steam library matched the three present
  files and the absent one. No false alert for the optional probe.
  No Steam account or live download used.
* On bfd30fef3c, the isolated D3D11 load of stock MCC Blood Gulch
  `1b712ba7e0f634716f55cd7c840737ab2aa9dd9ae17c1bb161a158e7c4e6b102`
  resolved the campaign bitmaps. No available sounds.map satisfied
  its references. It refused hosting before spawning or falling back.
  This remains an unsupported audio case on this install.
* The same isolated D3D11 path loaded the approved standalone MCC13
  Zombie Apocalypse forest pair. Native local Slayer with bot input
  showed the Zombie Apocalypse HUD and attackers, 13 samples to tick
  390, score and kills 0 to 2, health 0.83 and shields depleted.
  At 640×480 on RTX 4070 Ti, 1343 map frames, maximum 24.42 ms.
  After the first 100, mean 99.90 FPS, 1% low 54.03 FPS by reciprocal
  mean, P95 10.00 ms, P99 17.19 ms, worst 22.28 ms. Peak job commit
  2461 MiB, observed desktop VRAM rise 107 MiB. Short local run with
  automated input and window captures. No long-session or online claim.
* Shared guard released, staged data and captures removed. Retained
  Ninja 24-hour log showed seven Win64 links, 196244 ms cumulative
  build-to-link and 9194 ms linking. Managed scratch 7075535273 bytes
  of 34359738368, including 109924252 bytes of Win64 objects. No
  baseline-normalized build frequency reduction inferred.

Spark separately reported installed 535049e0 with Forerunner edd7a52e
on CE Blood Gulch. Vehicle-9 off then restored yielded one then two
MP Warthogs at tick 90, caches 23d49ccc and 4a77bedd. This result
belongs to that installed pair.

### Win64 scripted navigation and live checkpoint recovery

Private 096868da93, SHA-256
`0a15196c406cb3ef980615cddbb92dcadf036e71174874c3cabc149201b9c04c`.
Incremental Ninja rebuilt 696 objects and linked once in 56.83 s total
(1.62 s link). Observed peak job commit 232 MiB, minimum free RAM
15317 MiB and commit headroom 22141 MiB. Both executable names
reported 096868da, network 45, native layout 44, the 64-marker
capability and default-off score columns. Private pair validation
matched the installed MegaWorld and forest identities below.

* 164 focused tests passed across test_hud_nav_storage, test_coop_nav_points,
  test_mcc_checkpoint and test_cinematic_skip_checkpoint. The storage
  probe covered all 256 slots, the original 192-byte allocation, old
  image, short space, bad signature, length and CRC. Two simulated
  viewers replayed 128 bindings over 16 ticks. Seven more checks
  passed for the built Spark catalog, feature admission and medical
  guidance controls. These tests exercise capacity and recovery.
* Local B30 System Link on the RTX 4070 Ti, host halo.exe Vulkan,
  guest forerunner.exe OpenGL, two isolated 640×480 profiles. Host
  loopback console sent 15 native team flag activations in the opening
  insertion, first four default and remaining 11 default_red. Issued
  a private test checkpoint, deactivated the 11 red markers and reverted.
  The host logged a 342-tick rewind at clock 878. Captures on the
  beach showed more than four markers including red arrows and distance
  labels on both HUDs. Cutscene letterboxing hid the intervening removal
  phase. No claim that all 64 were visually separated or that a new
  client joined mid-session. No original map edited.
* Both exited normally after 52 samples through tick 1560 with 55
  items, two guest hits, two host damage credits, zero rejected hits
  and 1 / 203 corrections. Peak commit 2699 / 2228 MiB, desktop VRAM
  delta 623 MiB. First reported map frame 58.06 / 74.04 ms, worst
  including entry 58.06 / 200.67 ms. After the first 100 map frames,
  99.94 / 99.80 FPS, slowest 1% reciprocal mean 82.08 / 74.71 FPS,
  P95 10.01 / 10.03 ms, P99 10.42 / 10.43 ms, maximum 25.72 / 51.12 ms.
  Different scene from Blood Gulch. No speedup or online claim.

### Private PC OpenCE integration and rendered menu recovery

Local Win64 incremental builds in the shared guard, with no installer
or installed replacement. Times are seconds and peak job commit is MiB.

| Revision | Time | Objects | Peak | Result |
| --- | ---: | ---: | ---: | --- |
| dee5f9afac | 25.360 | 112 | 976.5 | New host stats, vehicle, lobby and GL changes. In-game capture exposed missing colored names. |
| d440039f66 | 8.109 | 6 | 203.6 | Restored scissoring for scaled names. Co-op capture below. |
| 41817d7e34 | 10.266 | 5 | 976.6 | Reduced HUD settings page height. Both help lines visible. |

The private 41817d7e34 image under both names reported 41817d7e,
network 45 and native layout 44. SHA-256
`7932907dffdad2bd5ec818d2ca0e823a73fa61246efff87274d4897d64575b72`.
Retained map and mode readback matched MegaWorld c0837526 / 3ebc17a6
and original forest 941c55ae / 10ff8461. No gameplay rerun of those pairs.
Video Setup → HUD & Scoreboard → Kills and Deaths went On, Defaults
restored Off, then On and Accept persisted `scoreboard_stats=true`.
The in-game page was checked in generated menus. Native harness coverage
included colored name clipping, co-op credit and restore, CE picker,
boost prediction, lobby recovery and GL resource rotation.

Local two-client rendered sessions at 640×480 on the RTX 4070 Ti.
Separate temporary profiles and game caches, existing driver cache.
Host then guest. Entry is reported separately. Remaining statistics
exclude the first 100 map frames. 1% low uses reciprocal mean time
of the slowest 1%. Gameplay ran near the 100 FPS cap.

| Map and revision | Entry ms | Mean FPS | 1% low FPS | P95 ms | P99 ms | Worst steady ms |
| --- | --- | --- | --- | --- | --- | --- |
| Blood Gulch dee5f9afac | 129.14 / 262.94 | 100 / 100 | 96.13 / 90.70 | 10.02 / 10.15 | 10.29 / 10.48 | 10.56 / 15.22 |
| Blood Gulch 41817d7e34 | 131.38 / 196.50 | 100 / 100 | 94.28 / 93.85 | 10.09 / 10.05 | 10.43 / 10.37 | 11.31 / 11.27 |
| The Library d440039f66 | 87.52 / 159.66 | 99.92 / 99.88 | 84.85 / 84.60 | 10.07 / 10.03 | 10.50 / 10.20 | 21.61 / 61.94 |

* Blood Gulch Vulkan host halo.exe and guest forerunner.exe, bots 7/17,
  same host-only Oddball rules playing to 60, different spawn locations.
  On 41817d7e34 both had 16 samples through tick 480, 36 items, zero
  corrections and 90 shader programs with no failures. Captures showed
  both names in color and K/D only on the host that selected it.
  Peak job commit 2549 / 2572 MiB. Desktop VRAM delta 675 MiB.
  The guest entry hitch remains open. No causal performance claim.
* C20 Vulkan host and OpenGL guest, native AI targeting, 56 samples per
  peer through tick 1680. Both final boards agreed on host 14 kills /
  1 death and guest 3 / 0. Guest logged 15 hits, host 15 dealt,
  zero rejected and 424 guest corrections. Peak commit 2631 / 2192 MiB,
  desktop VRAM delta 567 MiB. SHA-256
  `843758ce8c2e9f0cbcfcdfb4110185b9c2f7cf4e7902962ae94ffa33064d2b1b`.
  No public, second-machine, live checkpoint or AMD performance claim.

## Private Win64 8c39b10e7f

SHA-256 af870fa0cc0458a2c87bdeb5bd214ba15b69d0f9e606eac67755432ada3c390d.
Local build/windows64/halo.exe. Two-client verification staged this binary
as halo.exe for the host and forerunner.exe for the guest. The installed
Latest pair still hashes to 088bd276418848d56aafee5bfb4254e215f361affcfbadb18a33cca668724dbc.
No release file replacements.

* An isolated generated CE record made Frontier with score 50, health
  150 and a ten-minute time limit. Input remained byte-identical.
  The bad checksum copy was refused. frontier.toml had SHA-256
  99377c64afcfdf96130ae7bf32264e926673e0225f0e69c93ad61b006f72992a.
  Renamed only the generated file to localedit.toml before restart.
  The first script moved left again from a retained selection and
  opened Bomb. Repeating with the initial selector left on Slayer
  showed Frontier, Oddball and 50 in Edit Game Type. The next capture
  showed 60. Saving changed only localedit.toml, SHA-256
  c90ae44213659f486debccfa3015c46d6f775192063b08633c093c09f6ca9f19.
  Host launch used file:localedit. No second file appeared.
* Two local processes, same Blood Gulch Vulkan 640x480 workload,
  bot inputs 7 and 17, host start 5 s, exit 26 s. Each logged 17
  samples through tick 510, two players, 36 items, playing to 60,
  zero rejected hits and zero corrections. Host dealt three, guest
  reported three. The guest had no TOML. Both gameplay frames and
  the editor were visually checked. All four processes exited 0.
  Host/guest job peaks 2598.0/2628.1 MiB, minimum free RAM 14203 MiB,
  desktop VRAM delta 756 MiB. Not public network or full-match proof.

| Build and role | First map interval ms | Mean FPS | 1% low FPS | P95 / P99 ms | Worst after 100 frames ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| 4ebf38bae2 host | 130.843 | 100.00 | 95.74 | 10.009 / 10.252 | 11.219 |
| 8c39b10e7f host | 198.939 | 100.00 | 81.65 | 10.043 / 10.725 | 15.492 |
| 4ebf38bae2 guest | 244.528 | 100.00 | 91.97 | 10.164 / 10.458 | 15.437 |
| 8c39b10e7f guest | 196.216 | 100.00 | 94.16 | 10.004 / 10.213 | 12.672 |

Metrics after 100 map frames except first interval. 1% low is the
reciprocal of mean slowest 1% frame time. Menu target 30, gameplay
limited to 100. Entry spans the load. Same map, settings and scripted
inputs, different spawns and match paths. Fresh staged caches, no
system-wide driver cache reset. Mixed result, no demonstrated net
frame-time improvement. The native bind fixture reduced generation
queries from 300 to 3 and visited pages from 700 to 7 over 100 repeated
unchanged binds. Invalidation, wrap, stream constants and palette keys
passed targeted checks.

* Halo 2 on the isolated Win64 launcher at 640x480. Captures showed
  All, Unlocked, Basic shadows with Full materials, and reset to Ark
  Default for both graphics rows. The private config retained Full for
  both on restart. Select Game launched the exact 0b53ca82180a Ark
  executable with --mode=halo2_mcc. Vulkan Lockout logged player state
  through tick 90 and ended on 33.33 ms frame intervals. Ark reported
  no sun in this sky. No child screenshot recovered, no comparative
  shadow-quality, mission progression or multiplayer claim. Launcher
  and child job peak 2342.4 MiB. The graphics environment fixture
  and compiled Spark catalog passed.
* 16 legacy checks passed including player-name collisions, explicit
  delete, invalid names, concurrent edits and failed history writes.
  36 generated-object checks covered Windows clients and servers
  with three LTO variants. Native Ninja query matched all 692 true tag
  consumers and excluded all 634 other objects. Follow-up incremental
  build 9.516 s, 8 objects, 1.566 s link, 265.5 MiB peak job commit.
  Different change sets preclude a timing ratio. Retained Ninja log
  held two links after compaction. Managed scratch 7075432701 bytes
  of 32 GiB with 4 GiB reserved. Win64 objects 109875239 bytes.
  No compiler cache added. Removed all generated profiles, captures
  and temporary game data. The two grouped builds do not establish
  a long-run build-frequency reduction.

## Win64 4ebf38bae2, CE legacy import through rendered LAN

SHA-256 bc6f92a8dd68c3d1439000003f0863709356836c80bff053e06a2cc57545eec5.
Both private names returned protocol 45, native layout 44, the
legacy import path and launcher.halo2_all_levels default true. Native
discovery and authoring tests passed. The restored forest and
MegaWorld pairs below passed the same package checks.

* Private profile with an 8192-byte generated CE record and a second
  copy with a bad checksum. The original remained unchanged. The menu
  rejected the damaged copy, wrote only frontier.toml (SHA-256
  14a6ddf678b3bb98821a469837446c1cb8fdfde734ed3f92ca67cbe63a5e9328)
  and showed Game Type changing from Slayer to Frontier. Oddball,
  score 60, player health 150 in the generated rules.
* Restarted halo.exe as host with file:frontier and forerunner.exe
  as guest with no TOML. Local Blood Gulch, Vulkan 640x480, scripted
  input, 17 samples per peer through tick 510. Both reported two
  players, 36 items and playing to 60. Three hits on the guest and
  three dealt on the host, no rejected hits. All three processes
  exited 0. No claim about public servers, account saves or a user's
  historical file.
* Menu approximately 30 FPS. First labeled Blood Gulch interval
  130.843 / 244.528 ms (host / guest), spanning the handoff.
  After excluding the first 100 map frames, each averaged 100 FPS,
  slowest 1% means 10.445 / 10.873 ms, P95 10.009 / 10.164 ms, P99
  10.252 / 10.458 ms and max 11.219 / 15.437 ms. Desktop VRAM
  delta 737 MiB. Job commit peaks 2447.8 MiB menu, 2571.2 MiB host,
  2624.1 MiB guest. No free-running performance or hitch resolution claim.
* Four workers, 112.672 s elapsed, 996 ms link, 1008.2 MiB peak job
  commit. A new unicode_tint_run tag regenerated halo_msvc_tags.h
  and dirtied 1326 objects. Clang depfiles showed 692 consumers.
  The remaining 634 edges included 124 Jolt units and accounted for
  214.648 s of summed worker intervals. This is not wall time saved.
* Native checks include pregame retries, legacy decoding, campaign
  area damage and co-op reports, dropped weapon triggers, glow trail
  endpoints with mutation controls, camera seek fallback, name colors,
  and looping audio recovery. The x87 threshold case unexpectedly
  passed on this toolchain. Six generated flag checks covered native
  weak definitions and ordinary objects with full, thin or bare LTO.
  Actual Win64 links used LTO off.

## Candidate 0c08d0c0f0 on Win64

Runtime SHA-256 04817763537b188a6f08fdfa9abfdfc26523a198a6e19dd6ef1eeab98ca94810.
The first executable to include dff08c1ef2. Both private names returned
commit 0c08d0c0, protocol 45 with native layout 44, gametype_file,
menu cap 0, Workshop ask and 1024 MB. The primary name passed native
admission on these installed cache and mode pairs.

| Installed cache | Cache SHA-256 | Mode SHA-256 |
| --- | --- | --- |
| megaworld_19_extraction_supply | c0837526cf79f22fd590c6afde2f0e59b1fae4f4087bc84404d52613e27f5400 | 3ebc17a64c9e6f03452f1688ed9b8430cef43c3633c50b4542ea0bd9a027e707 |
| zombie_apocalypse_restored | 941c55ae6bee6bfd506c1b40bce25aee59b347e5b3e03f6214162d92f8d037ff | 10ff846165eddfdb0e2564c1fceb983817e27448d07bad6488df2315ae9aa043 |

This was package validation. Gameplay below used Blood Gulch. Both
Latest executables remain on edd7a52e7a. No installer or promotion.

The disk cleanup fixture and pipeline publication check passed. The
four-worker incremental build took 12.19 s including 1.914 s link,
13.532 s guarded. Five objects changed, peak job commit 204.1 MiB.
Retained 24-hour window at last_link_tick 8199868792432731 showed 12
links, 180.128 s building through link and 25.218 s linking. Four
incremental links across the current batch took 56.64 s in Ninja
including 7.698 s linking. These windows overlap and do not establish
a 65% reduction. Scratch after cleanup was 7076295444 bytes within
32 GiB, including 1326 Win64 objects totaling 110288817 bytes.

### Separate installed editor evidence

Spark 72efd3a8 on the previous private 156fb65145 reported Undo/Redo,
Save/reopen, Level editor → Two players on this PC → Play, then
Workshop 50 → 60, Play changes and Stop. Both revisions used CE Blood
Gulch b4eebe29. Both clients reported shotgun 0x415 and pistol 0x1d9
at tick 30. Host-only exported rules changed 5db3a440 → 43bd7612.
The first attempt on Spark 837a0b6c stopped before play on a single
client reservation. The corrected two-profile job took 277.6 seconds
and peaked at 7678 MiB commit according to Spark. Its scratch was
released. No equivalent installed Forerunner or internet claim.

## Vulkan Direct Link with retained application caches

Both Win64 clients used a separate profile and cache inside one
disposable QA folder. Blood Gulch, 640×480, hidden Vulkan windows,
V-Sync, no captures, menu cap 30 in config.toml, host-only saved
Private50 Oddball at 60, bots 7 and 17, four-second host start delay,
one second between launches. Each candidate began with empty application
caches. The second pair reused those paths after both processes exited.
System and driver caches were left alone.

Launch measures from the process start request to the first logged
Blood Gulch frame, including setup and waiting for the other client.
Entry is that frame's interval. For steady play discard the first 100
gameplay intervals. The 1% low is 1000 divided by the mean in ms of
the slowest floor(N/100) remaining samples. CPU seconds include the
whole client process. One pair per condition cannot establish general
latency gains.

| Build, cache, peer | Launch s | Entry ms | Samples | FPS / 1% low | P95 / P99 / worst ms | CPU s | Peak commit MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 156fb65145 fresh host | 9.867 | 136.091 | 1635 | 100 / 99.22 | 10.002 / 10.020 / 10.406 | 11.531 | 2519 |
| 156fb65145 fresh guest | 8.681 | 212.378 | 1646 | 100 / 98.56 | 10.002 / 10.042 / 10.528 | 13.078 | 2555 |
| 156fb65145 retained host | 8.209 | 82.457 | 1771 | 100 / 95.54 | 10.085 / 10.330 / 11.303 | 9.344 | 2519 |
| 156fb65145 retained guest | 7.099 | 152.234 | 1787 | 100 / 95.86 | 10.003 / 10.050 / 13.495 | 11.734 | 2550 |
| 0c08d0c0f0 fresh host | 10.068 | 125.790 | 1628 | 100 / 96.20 | 10.007 / 10.236 / 10.844 | 11.844 | 2522 |
| 0c08d0c0f0 fresh guest | 8.911 | 240.908 | 1634 | 99.66 / 71.60 | 10.108 / 10.388 / 65.437 | 13.234 | 2567 |
| 0c08d0c0f0 retained host | 8.073 | 88.846 | 1776 | 100 / 98.97 | 10.002 / 10.014 / 10.375 | 10.141 | 2464 |
| 0c08d0c0f0 retained guest | 6.966 | 151.736 | 1791 | 100 / 96.09 | 10.003 / 10.225 / 10.680 | 9.703 | 2575 |

0c08d0c0f0 also reached ticks 510 and 540. Both clients agreed on 60
after restart, with two guest corrections on the retained run and no
hits. All four processes exited 0. Minimum available RAM and commit
were 14079 and 17498 MiB. Desktop VRAM delta peaked at 717 MiB.

The fresh caches were 120067897 and 168545453 bytes. After restart
153/181 host and 150/202 guest entries retained digest and timestamp,
including all 121 host shaders, 119 guest shaders and 30 driver blobs
per peer. No old paths were missing. Cache growth during play reached
126404388 and 185462531 bytes. The 64 MiB cleanup applies at startup,
with shader_keys stored separately. The test profiles were removed.
The improved file retention did not eliminate slow entry frames.
The cold guest's 65.437 ms outlier also needs attribution. A single
pair does not isolate causes of latency or corrections.

156fb65145 reached ticks 510 and 540. The fresh guest also had a
79.452 ms third interval. Minimum available RAM and commit were
14016 and 17525 MiB. Peak desktop VRAM delta was 654 MiB. The first
pair left 120049026 and 124294262 bytes across both cache subfolders
per peer. Only 41 of 179 host entries and 44 of 183 guest entries
retained both digest and timestamp after restarting. The 64 MiB
BGFX startup cleanup selected files by age across all types. A large
pipeline could evict many smaller inputs. No change to driver caches.

For 156fb65145, the 24-hour Win64 window ending at last_link_tick
8199845596572021 retained 11 links, 174.086 seconds build-to-link and
23.304 seconds linking. The 1326 Win64 objects used 110286519 bytes.
Scratch was 7076292735 bytes against 34359738368, with a 4294967296
byte incremental reserve. Observations overlap earlier windows.

## Private Win64 156fb65145 and 54c486cbaa

| Source | Private halo.exe SHA-256 | Recompiled objects | Build / link | Peak job commit |
| --- | --- | ---: | ---: | ---: |
| 54c486cbaa | ed787bebfd0a20da3cb480720982e4d89b8c73a353d691546e344eded0ae7b18 | 8 | 11.28 / 1.911 s | 977.0 MiB |
| 156fb65145 | d7781c2cf61cd1fe09c2bcac97c7019c907ea2eada474082fa471a38ae538198 | 22 | 14.69 / 2.072 s | 976.5 MiB |

The guarded incremental calls took 12.531 and 15.891 seconds. Minimum
available RAM / commit were 15257 / 21830 and 15081 / 21664 MiB.
No installer or promotion. Both installed names still matched the
edd7a52e7a hash below.

### Create Game and client presentation

* In the private desktop UI at 54c486cbaa, scripted input opened Game
  Setup → Game Type → Edit Game Type. Private50 changed from 50 to
  60 minutes. Accept overwrote private50.toml in isolated saves with
  base oddball, score_limit 60 and players.health 150. The host in a
  fresh process loaded those exact saved rules. The guest had no TOML.
  Both reported playing to 60. Health was read back in the file only.
* That guest briefly showed Slayer before Oddball. The LAN test host
  had published its temporary selection. At 156fb65145, 29 focused
  readiness and rule cases passed. The first captured guest lobby
  frame (90) showed Blood Gulch, Private50 and Oddball. Frame 180
  showed both names in color without literal caret codes. The host
  machine rows were legible too. Window captures include the final
  prompt layer that the earlier renderer-only captures omitted.
  Both views showed active gameplay and HUD at frame 450.
* The 640×480 Vulkan comparison used the same scripted edit to 60 and
  Back. Both preserved the original 50-minute file. V-Sync off, game
  limit 120, HALO_MENU_MAX_FPS=60, measuring seconds 2.5–13.5.
  The older runtime drew 1319 frames at 119.89 FPS, the new one 660 at
  60.00. P95 / P99 / worst were 8.335 / 8.345 / 18.229 and 16.669 /
  16.679 / 17.057 ms. Peak commit 2405.9 / 2406.4 MiB. Desktop VRAM
  delta 287 / 288 MiB. This quantifies reduced menu draws only.
* Through Video Setup → Frame Rate, changing Menu Frame Rate from
  Refresh to 30 and accepting wrote menu_max_fps = 30 to the isolated
  config. With game limit 60 the final 70 frames averaged 30.00 FPS.
  Five targeted tests passed across settings generation, layout,
  pacing with VRR and OpenXR stubs, and network error selection.
* Private Vulkan Direct Link, V-Sync on, host halo.exe, guest
  forerunner.exe, both reached tick 90 with two players, no corrections
  or hits. The 156fb65145 menu sample was 30 FPS on both peers.
  Stats below exclude the first 100 gameplay frames. The builds used
  different screenshot schedules, so entry latency is observational.

| Build and peer | Entry ms | Frames | FPS | P95 / P99 / worst ms |
| --- | ---: | ---: | ---: | ---: |
| 54c486cbaa host | 154.124 | 243 | 100.00 | 10.006 / 10.272 / 11.447 |
| 54c486cbaa guest | 132.901 | 264 | 99.99 | 10.045 / 10.189 / 10.436 |
| 156fb65145 host | 133.992 | 229 | 100.00 | 10.168 / 10.239 / 10.408 |
| 156fb65145 guest | 215.486 | 245 | 99.99 | 10.036 / 11.724 / 12.555 |

### Workshop recovery and Spark handoff

In a private 54c486cbaa pause settings session, a synthetic managed
snapshot had five files, 914 bytes and a separate notes.txt. Remove
Selected required Confirm Removal, removed the five and left the note.
The empty list hid paging. Back restored the selected MCC Downloads
row and draft. Accept saved Always and 2048 MB in scratch config.toml.
Two native Windows recovery tests passed after either interruption
point during the directory swap. Existing playable copies and unrelated
files survived. Ambiguous backups were retained. The already-installed
matching pair resumed without a second chunk download.

Spark d7232164 reported local score limit 50 at tick 30, then rendered
System Link with 54c486cbaa. Fresh Invader CE Blood Gulch SHA-256
b4eebe29a4bc75f52d561651ee6a2794485a13b97c2c7217df69c82c1988a624.
Host-only Workshop rules gs_private50.toml SHA-256
2dbace8ad1f6b61e93d079b727bd90e603e0fb31d13da0bf4e4b8ee00352c07b.
Both peers moved, 21 samples per peer, host tick 630, guest 631,
playing to 50. Spark's separate offline parser accepted 132 exports
across seven CE families and 37 controls. Only the identified ruleset
has this paired gameplay evidence.

## Private CE Win64 ce3a89c29a

SHA-256 41ab34951a04076934b5e9397a84e96360ad56e0a8ed3a9ed6388a990e3d33b1.
The private executable was separate from Latest edd7a52e7a. Both
installed names still hashed to
088bd276418848d56aafee5bfb4254e215f361affcfbadb18a33cca668724dbc.

* Local CE used isolated saves, Vulkan 640×480 and the Blood Gulch
  private50.toml fixture. Frame 90 showed Blood Gulch, Oddball, Free for
  All, 50 Minutes. Frame 450 showed play with the pistol HUD. Tick 270
  reached. At the 30 FPS cap, first gameplay interval 127.115 ms, then
  30.00 FPS over the 186 samples after dropping the first 100. P95,
  P99 and worst were 33.338, 33.449 and 33.467 ms. Peak commit 2495 MiB.
* Direct Link paired halo.exe at 127.0.0.215:5150 with forerunner.exe
  at .216. The guest had no rules file and broadcast to unused .217.
  Logs showed direct target matched and join initiated. Host and guest
  reached tick 480 with two players, 16 samples each, the 50 limit,
  zero corrections and zero hits. Both showed play and HUD and exited 0.
  This exercised the join path, without public networking, combat or an
  independent PC. Guest frame 225 showed Unknown Level before settings.
  The f8fbfea7d6 panel test and Win64 syntax check passed after that run.
* Vulkan 640×480 pair with fresh application caches and VSync. Each
  row excludes the first 100 gameplay frames from steady-state metrics.
  The 1% low uses 1000 divided by the mean of the slowest 15 intervals.
  Entry is the first gameplay interval, not total launch time.

| Peer | Frames | Entry ms | FPS | 1% low | P95 ms | P99 ms | Worst ms | Peak commit MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Host | 1546 | 166.941 | 100.00 | 96.36 | 10.005 | 10.319 | 10.600 | 2568 |
| Guest | 1560 | 163.850 | 100.00 | 92.33 | 10.006 | 10.204 | 15.640 | 2573 |

Guest interval three was 86.181 ms. Lowest available physical and
commit headroom were 14086 and 17661 MiB. Desktop free VRAM fell by at
most 693 MiB across both clients. The previous LAN run used a different
join method. No improvement in entry latency has been established.

The 640×480 Vulkan pause settings test entered Network Setup directly.
Scripted controller input opened Map Sharing, displayed Ask and 1024 MB
and opened MCC Downloads. An empty list still offered paging and Back
lost the selected submenu. This exposed two follow-up defects.

Win64 probes and test fixtures at their respective commits verified
stock map rejection, startup errors, offline server and peer handling,
Workshop prompt routing, managed partial-file removal, and CE scoreboard
and carnage colors. The text fixture kept 5120 submitted draws while atlas
updates fell from 2560 to 80 for 80 glyphs over 32 frames, at 32 KiB
additional capacity. This measures atlas work only.

The Steam tests used synthetic Workshop data and loopback HTTP. The
Windows downloader recovered from forced process exit, changed and bad
chunks, temporary server failure, and a simulated interruption between
directory renames. A refused update left the installed copy intact.
Restarting a killed 24-chunk update fetched fewer than 24 chunks.
Repair after recovering the old directory fetched one damaged chunk.
No authenticated Steam session or live subscription was used.

One incremental Win64 build used four workers and compiled 58 objects.
Ninja 18.48 s including a 1.801 s link, guarded call 19.641 s, peak job
commit 977 MiB, minimum RAM and commit available 15228 and 21657 MiB.
Scratch went from 7076042597 to 7076239112 bytes after cleanup, including
1326 Win64 objects occupying 110264276 bytes within the 32 GiB budget.
At last_link_tick 8199822508328497 the retained 24-hour window had nine
links, 156517 ms build-to-link and 19321 ms linking. This overlaps the
earlier six-link window. No installer or promotion. The 65% reduction
remains a target.

## CE local lobby selection after 56a3a96e65

The local launcher previously opened split-screen widgets before the
one-second delayed map selection. The host game read by the widgets had
no selected variant yet. The local path now selects before widget load.
Win64 syntax and 22 readiness tests passed. The rules harness compiles
the production selector and rotation parser with simulated game and menu
boundaries. It verifies Slayer to saved Oddball rotation, options and
score transfer, separate MCC and classic co-op adapters, application of
co-op settings, and exit 2 on map, co-op, file and variant failures.
The widget ordering test checks source order. The later ce3a89c29a
local capture above verified the pregame text at frame 90.

## Private Win64 56a3a96e65 CE saved rules

SHA-256 31af690c83c83618b0b5be44cbbd37871fbc18fe7289efe10a71f3c51e762cbe.
Four-worker incremental build 14.22 s, peak job commit 276.2 MiB,
minimum available RAM/commit 13902/20706 MiB. Rolling Ninja window
eight links and 142.756 s build-to-link time overlaps the six-link
baseline. Two additional links do not establish a 65% reduction.

Native folder and compiled catalog tests passed. A scratch Clang harness
used production save functions, Windows files, server parser and a
counted profile stub. My Game vs My-Game and malformed existing text
preserved old bytes without profile writes. Case-only rename with
profile allocation failure returned file-only status.

Local Blood Gulch reached tick 270 with private50.toml, Oddball
Private 50, score_limit 50 and players.health 150. Log engine 3,
score 50. Lobby frame 300 showed Unknown and zero frags during setup.
System Link loopback with only host TOML, halo.exe host, forerunner.exe
guest, bots 7 and 17, both logged two players and playing to 50 at
tick 480, 16 samples each. Host frame 2700 showed gameplay and HUD.
Guest frame 2700 showed host shutdown. Both exited 0. No hits, health
scaling, victory or independent online acceptance inferred.

Hidden 640x480 Vulkan, Blood Gulch logs only. Entry frames 157.642
and 166.694 ms. Excluding first 100 frames per peer, host 1546 frames,
guest 1564, both 100.00 FPS despite requested 30. P95/P99/max ms
10.094/10.319/18.308 and 10.097/10.413/11.701 respectively.
Peak commit per peer 2579.2/2538.8 MiB. Desktop VRAM delta 671 MiB,
minimum free RAM/commit 12684/16187 MiB. Private copies removed.

## CE Windows replacement checks after 649a79a3b4

The native gametype folder test ran against win32_files.c. A reader
denying deletion prevented replacement, preserved existing rules and a
legacy .new file, and allowed retry after close. The pin helper reloaded
the original host on failure. The desktop configuration test preserved
tunnel port 2310 on a blocked save and then accepted 2330.

A temporary Windows harness compiled the actual delta_cache_write,
index_cache_write and game_save bodies against win32_files.c. Each
retained the old bytes while the target was held, reported failure,
accepted replacement after close and left no staging file. Win64 syntax
checks passed for the six affected translation units. No power-loss or
live service test. Full integration awaits the next grouped build.

For ODST 0b53ca82180a, h3_campaign.c counts squad_living immediately
after ai_act. Placement can be deferred for a nonresident BSP or occur
without a usable encounter. The first wave log alone cannot distinguish
these cases or prove delayed recovery. Check per-squad placement and
resident BSP in the next changed Alpha Site run.

## Private Windows x64 grouped build 3cd8a16dda

SHA-256 49b98b61183c7123a500f620c5464c6a3a89fcfe94b19f753a26c9273f70ab92.
One incremental Ninja invocation grouped browser, settings, launcher and
catalog changes. Wall 13.84 s, tree peak commit 290.8 MiB, minimum available
RAM 13971 MiB. Ninja through link 7.631 s including 2.086 s link. Seven
links in the trailing 24h ending at 8199782714197557, including the six
baseline links. No installer rebuild or Latest replacement. No claim of
a sustained cadence reduction. Compiled Spark authoring catalog test passed.

* CE Vulkan 640x480. The loopback game list supplied two Blood Gulch
  hosts and rotated Alpha's token across three responses. The isolated
  profile started on Pinned with only Alpha's host prefix saved.
  Presented window frame 1530 showed Private Alpha alone, gold star,
  player count 1/8, Blood Gulch preview, P / R3 unpin hint. Frame 300
  had caught the main menu. No public join or physical input claim.
  Exit 0, 18.39 s, tree peak commit 2419.5 MiB, desktop VRAM delta 290 MiB.
* Select Game changed ODST Firefight lives from 7 to 8 and the private
  config stored 8. The verified Ark child opened Alpha Site on sc130
  insertion 5. Frame 2700 showed playable geometry, weapon and HUD.
  Set 1 started with 8 lives. Round 1 wave 1 requested four squads
  from sq_sur_b_initial but counted zero live enemies at placement.
  No combat, later population or wave completion claim. Timed exit,
  110.52 s, tree peak commit 2797.2 MiB, desktop VRAM delta 268 MiB.
  Launcher header, help and prompt corrections followed these captures.
  Win64 syntax and a focused prompt regression passed on the edits.


## ODST Firefight adapter in source

All ten scenario, insertion and title triples matched the pinned Ark
basic_odst_arenas. The eight installed MCC scenario headers plus campaign
and shared caches had MCC13 signatures, matching lengths and final footers.
A temporary Clang harness used the launcher value check and pinned Ark
h3_survival_begin and h3_survival_death with simulated environment and
respawn callbacks. All 0 through 10 choices yielded the selected number
of respawns before game over. Five invalid inputs fell back to seven.
Campaign had no survival state. Launcher, config and discovery passed
Win64 syntax checks. Compiled discovery and in-game override still pending.

## Win64 browser pins in source

Four focused Online Games tests passed. The native Windows helper test
covered invitation rotation, disk reload, filtering, empty listings,
capacity, removal and preservation of a truncated file. The capacity
fixture uses two slots. No game connection or full runtime link was
performed for this change.

## Windows build and gameplay measurements for edd7a52e7a

The 24 hours ending at this build in the local Ninja log contained six
windows64/halo.exe links. Time from each Ninja start to link completion
totalled 125.017 s, median 6.360 s. Link steps took 13.590 s combined.
The read-only --link-stats check reproduced this at tick 8199761800516487.
Its focused window, duplicate and truncated record test passed. The last run reached the link at
13.521 s and finished at 15.831 s. These are link events. Clean build
and installer counts cannot be inferred. The updater reused the output.

Single-worker calibration used the Windows64 Ninja commands with outputs
redirected into temporary scratch. Windows job peak committed memory
includes compiler descendants. Timings in seconds and peaks in MiB.

| Phase | Time | Peak commit |
| --- | ---: | ---: |
| HUD assets | 3.33 | 917.71 |
| Fonts | 0.77 | 163.07 |
| glslang parser | 4.08 | 144.22 |
| Menu functions | 2.72 | 85.21 |
| Jolt integration | 2.36 | 122.23 |
| Executable link against existing objects | 2.47 | 145.26 |

The updater ran rendered simulation sequentially. Sampled Windows process
high-water counters, rounded up in MiB, were 811 working set and 2356 pagefile
usage for MegaWorld (30.95 s), 331 and 1986 for restored Zombie (30.94 s).
Peak sampled desktop VRAM delta 153 MiB. Both exited 0. These short checks
do not measure multiplayer peaks. Previous, installed map metadata, config
hash and playtest save metadata matched. Both executable names returned
the same build and eleven campaign entries.

The guard tests exercised physical RAM and commit independently, a simulated
low-memory Ninja plan, actual Windows job CPU limit and release, emergency
tree cleanup and updater lease ownership. No clean build or physical
low-memory stress run was performed.

## Sierra 117 through Select Game

Private copy of edd7a52e7a, Ark 0b53ca82180a, Vulkan 640x480, 30 FPS cap.
Automated launcher navigation selected Halo 3 MCC Campaign then Sierra 117.
Ark logged 010_jungle and checkpoint saves at ticks 55, 173, 340 and 537.
Frame 900 showed firing, shell casings and checkpoint notification.
Frame 1800 showed the forest, rifle, radar and shields. Peak desktop VRAM
delta 297 MiB. Clean timed exit. No checkpoint restore, mission completion,
online session or sustained performance claim.

## Optional component readback

Latest 59d0ac706d reported matching executable and SDL pins for Ark
0b53ca82180a with both notices present. The isolated package test covered
absent, unsupported, valid and changed files and conflicting mode pins.

## CE Direct Link checks for edd7a52e7a

ChupathingyCE search_answer_test and join_password_test passed against
Forerunner network_rules.c. A temporary Windows C harness exercised the
actual clipboard and target functions with simulated browser slots.
Default and explicit ports, changed responders, expired entries, timeout,
invalid destinations and invite fallback passed. With a controlled DNS
stub, the real threaded worker accepted only the newest response,
converted IPv4 bytes correctly, and discarded failures and cancelled
results. A bare invite code never reached DNS. Clang syntax checks passed
for the edited client units and server networking sources. No dedicated
link, public match or download-through-join claim.

## Installed PC payload

Windows x64 edd7a52e7a. Both executable names report edd7a52e.
The guarded update loaded both installed pairs and advanced rendered
simulation for 30 seconds each. Previous, settings, maps and saves matched
the pre-update preservation snapshot. SHA-256 readback under Latest follows.

| File | SHA-256 |
| --- | --- |
| forerunner.exe and halo.exe | `088bd276418848d56aafee5bfb4254e215f361affcfbadb18a33cca668724dbc` |
| mcc_maps/megaworld_19_extraction_supply.map | `c0837526cf79f22fd590c6afde2f0e59b1fae4f4087bc84404d52613e27f5400` |
| mcc_maps/megaworld_19_extraction_supply.spark-mode.json | `3ebc17a64c9e6f03452f1688ed9b8430cef43c3633c50b4542ea0bd9a027e707` |
| mcc_maps/zombie_apocalypse_restored.map | `941c55ae6bee6bfd506c1b40bce25aee59b347e5b3e03f6214162d92f8d037ff` |
| mcc_maps/zombie_apocalypse_restored.spark-mode.json | `10ff846165eddfdb0e2564c1fceb983817e27448d07bad6488df2315ae9aa043` |

Only these two pairs were installed under mcc_maps. The priced trial,
earlier preview and Enhanced variant are separate historical evidence.

## Direct IP launcher checks after dddd72b1b6

Compiled the launcher address validation test on Windows. Valid IPv4
and host with port passed. Invalid ports, URLs, extra arguments, bare
words, native IPv6 and overflow failed. A private SDL3 child probe
received only the intended loopback endpoint on explicit join. Ordinary
launch received no inherited join or return requests. Parent environment
remained unchanged. No desktop clipboard access or network session in
this check. Actual lobby and match acceptance remains open.

## Windows launcher cache selection (source checks after 554605e824)

Compiled the actual launcher cache helpers with the Windows SDL3 DLL
against Steam MCC build 19905945. All 11 Halo 3 campaign selections
passed header and dependency checks. ODST detection passed. Reach and
Halo 4 shared caches passed the old version and length tests but failed
the new family check. Swapped Halo 3 and ODST level lists failed.
Temporary synthetic headers verified Steam fallback for a lone shared
cache and an unrelated title. Missing campaign data and a truncated
mission in a nested local set failed without borrowing Steam files.
These are selection results only. Installed gameplay evidence follows.

## Halo 3 and ODST via Select Game (59d0ac706d)

Private copies of Latest and component 0b53ca82180a, Vulkan 640x480,
30 FPS cap, automated menu input and local bot control. Steam completed
installation before gameplay. No game files copied from the staging area.
The Essentials Disc 1 image had no maps directory.

* Halo 3 > MCC > Host Game > Slayer, bots set to 2, Start Game.
  Valhalla (riverworld.map, SHA-256
  10702fb90541d77d32918e1860e3433c82f2ad11422b65155fb3e719fbbd3ab3)
  rendered the first-person rifle, terrain, water and score at frame
  1800. The generic local:guardian:slayer test instead reported
  bloodgulch frames and an empty background. Guardian remains unverified.
  The component also logged a dynamic vertex lock warning.
* Halo 3 ODST > Firefight > Crater (sc100.map, SHA-256
  284caa64ac538634fa298b9abb89abeb8f7d0f582b0150a2c9548954e2abd263).
  Nine campaign entries and ten arenas enumerated. The short capture
  still showed the Tayari Plaza loading screen. A 100-second session
  showed the city, weapon and ODST HUD at frame 2400. Insertion 4
  woke the scenario script, set 1 began at tick 440 and the first
  wave placed 19 enemies. Seven lives are a substitute until the
  variant reader is implemented. The resurrection squad setter was
  logged as unimplemented. No full wave or online acceptance.

Both used the engine font fallback. Temporary copies and captures removed.
The sessions establish neither independent online play nor Xbox 360 support.

## PC gyro and expanded Ark menu (59d0ac706d)

The upstream synthetic sensor suite passed during the a36a477915 Win64
build. Both menu styles have the generated Gyro page. Physical controller
acceptance remains open. Native Spark discovery passed and both installed
names reported launcher.halo2_extended_menu. Rendered CE updater checks
passed for MegaWorld (31.28 s) and restored forest (31.12 s).

The pinned Halo 2 MCC component, launched through the selector from
0d80891331 on two loopback addresses, rendered Lockout on both peers to
tick 870. Both reported two moving players and one death apiece under
scripted damage. This does not establish public or cross-engine play.

The generic network-test co-op route rejected Cairo Station. Switching on
the expanded menu in 59d0ac706d and selecting Campaign > Cooperative >
Cairo Station requested two players and rendered the opening cinematic
of 01b_spacestation through script tick 1234. A 40 FPS session override
gave 25 ms frame intervals at the end with the saved Ark value still 20.
An earlier 25 FPS menu trial showed 20 ms intervals, so sub-30 caps are
unverified. Some props were misplaced and the log recorded cinematic
anchor fallback. Separate player control and checkpoint progression remain
unverified. One temporary cache handle delayed deletion until process
exit. The staged folder and captures were removed.

## Explicit file sets (0d80891331)

Guarded private Win64 Vulkan launcher trial, 640x480 capped at 30.
Down, Right twice and A picked Xbox. The original disc image supplied
only mainmenu, shared and lockout in a temporary maps_halo2_xbox folder.
Ark logged "xbox, asked for" with MCC also present. Local bot Slayer
reached tick 630 with changing positions and shields falling to 0.39
and recovering to 1.00. Frame log identified lockout, with captures
through frame 900. Desktop VRAM free dropped by 266 MiB from baseline
at its lowest. The session and temporary assets were cleaned up.
This checks file selection and gameplay. It does not exercise the disc
import dialog, network peers or Halo 3. Spark discovery passed and both
installed names exposed the two console IDs. Rendered updater checks
passed for MegaWorld (31.14 s) and restored forest (31.09 s).

## Select Game and Ark (a8276de645)

Guarded Win64 selector trial in separate runtime data. Started --setup,
waited one second, Down then A selected Halo 2. The child used installed
MCC files and a private copy of Xbox Blood Gulch. Local Lockout Slayer
with scripted player input reached tick 660. Vulkan 640x480 frame log
ended on lockout. Parent exited 0 and child ended at debug.exit_after.
This exercises the handoff, not ordinary manual navigation within Halo
2, native System Link, campaign, online or other titles.

Latest/Ark matches all six files from the pinned Windows x64 package,
including its notices. SHA-256 for chupathingy.exe is
7de2c23cd9fcaebd3f1d62dd6dd1fb948345ae59ca081c75ef91b694f1cc0cbe.
Both installed CE executables reported the four external choices with
matching executable and SDL hashes. The installer refusal tests and
Spark discovery test passed. MegaWorld and restored Zombie Apocalypse
advanced 31.11 s and 31.06 s respectively in the guarded update.

## Traced material finish (2c2a3168b2)

Previous local build SHA-256
04e2c87bd298fe230249847fcaf2717bd94c76aea992546cb0acd67381f100d4.

Win64 Vulkan, Blood Gulch, local Slayer with five bots, 640x480, path
tracing. With installed remix.dll d3cfd526 the isolated 42-second run
reached tick 990, exited normally and reported 35/35 native irradiance
sections, 15 reflection masks, five bump textures, three terrain textures
with relief and the armor model draw. The gameplay frame showed terrain
and HUD. No close-up armor judgment or dynamic model tracing claim.
The development DLL ea19599d reported zero masks and was excluded.
Three focused shader key checks passed. Both installed map pairs advanced
with rendering for 31 seconds each. Spark discovery reported 2c2a3168 on
both executables. Prior build e3d88eb0fc was
70abaafabbe0f0678fb93db92b7fbbd54efc72df9d4b8f8255aedf2d0b707015.

## Windows executable update recovery

Latest/Update Latest.bat calls the checkout tools directly. After interruption
of a normal executable-only replacement, close the game and run the same
batch file. Under its shared lease it verifies the sealed rollback, file IDs
and SHA-256 values before compiling. A split pair reverts to the original
pair. A complete pair stays installed. Settings are never restored from the
backup. Existing storage locks, unmarked jobs, maps, provider updates and
unrecognized changes require inspection. Preserve build/playtest-promotion
if the updater refuses recovery.

Nine private Windows cases terminated the updater process without unwinding
before, between and after replacements, exercised a sharing violation and
retry, and checked refusal for a running game, an unknown file, changed
backup, changed payload and same-content file substitution. These used
temporary test files. Running-game and sharing errors were injected.
The installed game payload above remains unchanged.

## Forge orientation and Live Link edits (e3d88eb0fc)

The Battle Creek harness used Spark's forgeHmv.ts exporter with two
rolled overshields near opposite vertical poles. The previous orientation
round trip failed. Restored forward and up components now match within
0.00001. The native object-record check accepted the Fixed and Phased
zero-respawn rows and refused a 30-second respawn. Spark reread the native
HMV output. A simulated edit counter verified stale detection after move
and undo at the same pose. No live simultaneous editing or campaign claim.
Both installed checks advanced rendered simulation and exited normally.

## Public recording delay (19c9057083)

Test binary SHA-256 was `121dfc16a255b255ee603b17cd72e9941c97239804f8eaefcff7d72b464289b1`.

The previous native queue wrote early at age 899 of 900 ticks when full.
13 focused harness checks passed with the corrected writer, including a
negative control restoring early release, ring and byte pressure, drain,
failed writes and overlapping redaction of mixed records. Tests used two
blocks and 64 bytes to exercise limits with simulated file operations.
Production keeps 512 blocks and 16 MiB. Overflow stops only the public
stream. Live dedicated-server saturation has not been measured.
Installed checks advanced MegaWorld for 30.88 seconds and original Zombie
Apocalypse for 30.89 seconds.

## Co-op checkpoint membership (8e86aa0681)

Test binary SHA-256 was `eb60dbaf7296e8bc59abda9bb8f695a9c50d1384f5c474ef4f936b6c341094e2`.

The previous restore routine failed two independent native harness checks.
It reordered split-screen players by controller number and gave a new guest
the previous occupant's unit when the slot, machine and controller matched.
The updated host checked full live datum handles, retained both local units
in machine list order, removed the stale unit and spawned the replacement
once. A second restore of the repaired state caused no further changes.
The harness uses the native restore and validation functions with simulated
machine tables and spawn/delete calls. Live mid-session replacement remains
unverified. The installed rendered checks above ran for 30.88 seconds on
MegaWorld and 30.84 seconds on original Zombie Apocalypse.

## MCC texture preload (34b09ab5dc)

Test binary SHA-256 was `31bd7dbba88c18231dad7d8561fa1199f728774d63343aab1188ed031a28b912`.

Video Settings > Frame Rate > MCC Texture Preload exposes the existing
desktop budget. Off remains the default. Generated menu and layout checks
passed. The native menu harness kept a custom 96 MiB value, wrote and
reselected 64 MiB and restored zero through the test config writer.
Both installed maps advanced rendered simulation for 30.89 seconds each
with no errors. No new speedup claimed. The earlier 64 MiB experiment
measured longer entry despite a shorter worst warm host frame.

## Vulkan allocation recovery (fdff6ff3bf)

Test binary SHA-256 was `d553347ca3ef47d944a537a8a7cf2b6d4dc3781817a8812184dba256ace9105b`.

Pinned bgfx 4608478e1196, Forerunner patch 0021. The isolated C++ test
ran the applied allocator with simulated driver failures. A compatible
retired second-type block previously went unused after two failed requests.
It now satisfies the request after one driver call. Also exercised cache
hit, eviction of retired blocks and one retry, exhausted retry, empty cache,
device loss, and the existing out-of-order texture retirement test. No
intentional system memory exhaustion. No cache or buffer limit change.

MegaWorld c0837526, local Slayer, bot input 7, fresh application caches
in each run, driver cache unchanged. Radeon 1002:164e Vulkan 26.3.1,
1280x720 windowed, 60 FPS cap. A is installed 1c90529523 and B is the
private incremental build with patch 0021, SHA-256
`6294a3b27f6bb904e2ea5d3ce5ba01d1c98a19c29b10d13337b3dfc0c352c2cb`.
Entry maximum includes the first map interval through five seconds.
Other frame metrics cover seconds [5,25). RSS is sampled peak working set.

| Run | Entry max ms | FPS | 1% low | P95 ms | P99 ms | Max ms | RSS MiB | Last tick |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| A | 119.381 | 59.945 | 53.346 | 16.670 | 16.682 | 35.121 | 1611.0 | 870 |
| B | 191.603 | 59.950 | 54.680 | 16.671 | 16.689 | 33.498 | 1651.1 | 900 |
| B | 80.710 | 59.852 | 47.056 | 16.671 | 16.688 | 46.506 | 1440.4 | 900 |
| A | 79.771 | 60.000 | 59.679 | 16.670 | 16.676 | 17.011 | 1432.1 | 900 |

All exited normally. Upload bursts varied, including 70 driver allocations
of 82.71 MiB in 61.7 ms on the first B run. No consistent speedup or
resolution of entry hitches. Desktop VRAM counters do not isolate the
integrated GPU. Installed checks advanced both approved maps.

## Same-round Survival account credit (1c90529523)

Test binary SHA-256 was `9c53c3a3b3855716f5f3aae8363b1ce44290033b7a062e17c9f994abd14fcda4`.

On 5315312ada a third private dedicated forest run disconnected the player
holding four points and four kills at tick 600. Both peers still saw four
during the absence. Reopening the same local profile returned to the same
slot at tick 1309 and ended with zero on all peers at tick 1890. The
server recorded one round. The client logged 40 ms delay and 1% receive
loss. This anonymous connection cannot establish account ownership.

1c90529523 retains the fresh anonymous slot policy. A native harness with
simulated Delta identity and machine membership ran production AI credit
and recovery. It moved four verified points once after delayed proof,
including same-slot reuse with a fresh datum, refused unbound, wrong
account, stale machine and concurrent claimant cases, preserved team
totals and reset on the next map. Two targeted cases passed. Both installed
names returned the recovery rule in --spark-authoring 1. The installed
checks advanced MegaWorld and the original forest for 30.84 and 30.76 s.
Live bound account reconnect is unverified. This does not restore other
Slayer points, deaths, inventory or persistent progression.

## Dedicated original forest under delay, loss and reconnect (5315312ada)

Test binary SHA-256 was `f9782ccb27897b52609615801aaa22c6fcdb8977cb12fc34db4478be07caa85c`.

Windows loopback, installed 941c55ae / 10ff8461, dedicated Slayer with
web off and LAN listing only. Isolated copies used the original pair and
automated bot input. Clients requested Vulkan at 640x480 capped at 30 FPS.
Client 2 used halo.exe with 40 ms receive delay and 1% datagram loss,
others used forerunner.exe. These are configured impairments. The second
run confirmed the settings in the client log. Actual loss was not counted.

- Score target 5, two clients. The server ended by score after 13 s.
  Both reported 6–0 in kills and points at tick 510. All 41 sampled
  actor IDs, 32 with changes in live position, and 16 observed dead IDs
  matched across the two clients. Native Slayer checks >= target on
  update. The samples cannot distinguish the final individual hits.
- Score target 50, one minute, three clients. Stopped client 3 at tick
  330 and relaunched after 12 s with the same private saves. Its first
  return sample was tick 1049. The server logged one start and ended by
  time after 60 s. All three reported scores and kills of 9, 0, 7 and
  deaths of 0, 1, 0 at tick 1890. The continuous clients each saw 68
  actors and 22 deaths over the full window. The returning client saw
  67 actors and 20 deaths after reentry. It had no points before exit.
  This does not prove recovery of a nonzero score or equality of actor
  state with the server, which emitted no actor samples.

Peak desktop VRAM deltas were 736 and 1,135 MiB. Both temporary stages
were removed. These sessions do not qualify WAN or sustained scale.

## Installed dedicated Infection through next round (5315312ada)

One Windows PC, private loopback, dedicated forerunner.exe and two clients
(forerunner.exe and halo.exe), separate temporary data and saves. Public
listing, map sharing and web administration were off. The clients requested
Vulkan at 640x480, capped at 30 FPS, with bot input seeds 1 and 2.

Rotation used
`wizard:infection+infection_countdown=0+infection_zombie_speed=175+time=1,prisoner:slayer`.
The host entered active Infection with two players and one zombie, then
reported result and winner 0 with one human and one zombie at timeout.
It loaded Prisoner and started Slayer with two players. Both clients
prepared 73 Prisoner programs with no failures and reached tick 180 in
the second round before managed shutdown. Peak desktop VRAM delta was
807 MiB. Temporary files were removed. This verifies local round completion
and rotation. It does not measure the speed multiplier or establish
conversion by melee, public internet play or independent-machine results.

## Co-op AI events and region handoff (5315312ada)

Two native harness cases failed before the fix and passed afterward.
Event wrap now skips the last ID on the same unit and channel. A full
client table can reuse released regional entries while retaining active
controls. Packet sizes and actor limits are unchanged.

Installed B30 co-op on loopback, Vulkan 640x480 at a 30 FPS cap, reached
tick 840 on both peers. All 274 position samples per peer paired by tick,
salted unit and definition across 53 units through tick 750. Positions
changed on both peers for 33 units. Median, P95 and maximum separation
were 0.00147, 0.03665 and 0.05379 world units. The two edge cases above
were forced in the harness only. Public online acceptance remains separate.

## PC settings preservation (3dae230c56)

Test binary SHA-256 was `e8238de523f450c0494fec081c6bffa624ac51fdc45e98ac0a6890beb051455b`.

Private Windows server startup on 401aac4e7b consumed a pre-existing
config.toml.new when migrating a valid configuration. Windows prevented
a replacement on a locked file, but the runtime attempted to save defaults.
The read and publish changes in 72223e5c88 preserved the separate pending
file, the locked file and a file containing a zero byte. First launch wrote
defaults and valid migration retained the custom rotation and owner comment.
A separate failure with an accented HALO_CONFIG_FILE directory was corrected
and verified in 3dae230c56 using the same migration criteria. Probes used
isolated folders with no maps, exiting as expected with code 2 before hosting.
Native config tests also verified save refusal on read failure or concurrent
first creation and successful retry. These tests do not establish merging
of concurrent edits to an existing file.

## Historical projectile poses (401aac4e7b)

Test binary SHA-256 was `336f1f604f2ecb747e55153dbc53bf182fef368b7751d6f281deb339420fd2f7`.

Private Windows Blood Gulch CTF, 24 local bots, Vulkan requested,
640x480 at a 30 FPS cap, dummy audio. The first 19-second review
ended before export. With a fresh capture and longer review, bots off,
Alt+P opened 506 camera samples at 30 Hz, 170 actor snapshots and 505
audio packets. Playback, End, Home and clicking Export take worked.
Independent HREC decoding compared all 506 record 25 payloads, including
44 nonempty samples. They matched byte for byte. Both processes exited
normally, peak sampled desktop VRAM delta 333 MiB. Temporary files retired.

- Capture SHA-256 9bc70f4fcb0fbb0c9995439919be683797895a4b7bbc54600b85d31209b9490f
- Export SHA-256 65326b2f71e9f819bf87f2f1c7a2fa20c76f755448a759be53583b0b554cc7d0

Native harness checks covered track typing, duplicates, legacy behavior
and public filtering including a negative control. Spark discovery reported
record 25. No pixel comparison, particle replay or online match claim.

## Dedicated team starts and mode rules (cb211e0337)

Test binary SHA-256 was `05edebff9cc7c1b8d59ba2d900b14f3141832c3be6200074b803d6924ca152ff`.

The installed Win64 server parsed seven Blood Gulch entries in private QA.
Team King with forced team starts, TOML Infection with rotation overrides
and random Gun Game with melee demotion off passed. The server rejected
Infection rules on Slayer, a teams-off override of the Infection file,
forced starts in solo King and teams enabled in Gun Game. An intentionally
invalid web port stopped the process after validation and before listening.
No dedicated match or online claim. The parser, simulator, server admin
form and installed Spark capability catalog passed focused checks.
A temporary C check ran the native spawn rule and rating functions with
stubbed starts and distance weights. Each team selected only its own
regional start, with normal rules restored for missing sides or opt-out.

Separate retained Spark CREATOR_HANDOFF.md results on earlier runtimes
cover two local peers with stationary input. Red on dccb5842 / 86645dbc
(rendered) unlocked hill 1 at tick 210 and earned one award at 211.
Blue on 65761e09 / f1ea6f16 (rendering off) unlocked at 150 and earned
one award at 151. Both peers agreed on 100 to 94 in favor of the owning
side by tick 571, including ordinary ticket drain. These runs did not
test the new dedicated override or a complete round.

## Conquest locked territories and match end (051f3f9ac1)

Test binary SHA-256 was `225be2051564458abdaa66b7fc741ae1f7984e3f9860d0bf938eb6ecb6e80a18`.

The native Conquest harness drove the scoring update with simulated
occupants and device inputs. It checked the host and initial guest HUD
while locked, invalid lock mask rejection, a contest, enemy progress
decay, exclusion of a dead occupant, Blue capture and ticket bleed until
one end-game call. The final network read restored Blue ownership and
the depleted Red tickets. The ordinary King writer retained its timer.
This does not prove a live Blue Breach match or rendered HUD. The two
installed map checks above cover different modes.

## Campaign checkpoint audio (3383eb3ee9)

Test binary SHA-256 was `deae32363f3db31ccdc9c78e1ef742687b78b9b4e632fbeba0606df993a345e3`.

Six focused native harness cases cover host and guest recovery. The host
music case runs game_sound_restore on test sound data and collects the
outgoing co-op refresh. It restores one music loop at the original object
and gain, ignores a fading instance and excludes one-shot dialogue. The
guest stops obsolete scripted loops and clears playback timing without
stopping environmental sound. Both guest checkpoint paths invoke the
reset. These checks do not establish audible playback on a remote PC.

## Private campaign scenery moves (ddf1fae3fc)

Test binary SHA-256 was `0a02ded0b24859aca8a09a583d40746b8abbac98404f3205bbea16e038029bbb`.

Installed Win64, two rendered same-PC LAN peers, stock Silent Cartographer
SHA-256 a6e2ae628f96b666922d6429541068c3e117e8aa5031d00d187b3c853630be0f.
The private profile included ui.map and carousel.map for lobby startup.
Both logs reached tick 1920. The guard observed an 869 MiB peak drop
in available desktop VRAM. Spark forgeHmv.ts
(6e8a82ff702ba381226fbd9828377662b31bf7395e597e1e648afeffc74590ba)
read Spark Live 3 from the host and wrote a -0.003 X edit for shaft_box_7.
The host returned Spark Live 4 with X 29.49085617 -> 29.48785591,
unchanged Y and Z. The old host minimum displacement was 0.01.

The campaign-scene-edit harness checked first scan, ordinary motion
suppression, one outgoing transform for a small edit, scene refresh and
slot replacement. Guest display and Spark viewport interaction were
not observed. A failed readback write now retries publication without
applying the request twice. No disk failure was induced.

## Regional packet ordering (5a46f13681)

Test binary SHA-256 was `81cb9b7300b36611d0c3888bf0896bdc4664c052fb53e887f89f2ef12325d299`.

The native receive harness reproduced a tick 99 full player update reaching
the unit handler after a tick 100 distant position. The corrected loop skips
that entry, keeps the other player in the packet, and admits ticks 100 and
101 on reunion. The scene boundary case rejects hit reactions before loading
and from before the host handoff, then accepts destination reactions.
These are controlled packet sequences. The two installed map checks above
exercise rendered simulation separately. Live WAN loss remains unverified.

## Camera Review in a large recording library (15714494eb)

Test binary SHA-256 was `e3ae11b5a189cda0dc9ce54ed6dbc6b3fdab8c78572c6ffec2952d12afde69d3`.

The previous directory scan missed adjacent recordings past its entry
limit. Native harness cases covered forward and reverse directory orders,
opening, older and newer navigation, active files and exports. Each folder
still contributes at most 1,024 candidate names, now selected by proximity
instead of directory order. The 128 MiB decode budget remains in effect.

Installed Windows x64, Blood Gulch CTF, Vulkan requested, 640x480 at a
30 FPS cap, five bots. Capture reached tick 540 and wrote 2,393,502 bytes,
SHA-256 `55a859779148856156305e56d180fcc66f826407785a6f697a4b9b15aede8572`.
The isolated folder included 1,030 header-only files and a copy missing
its last byte. The complete recording was entry 1,032. A fresh launch
without bots opened 566 frames, 190 actor snapshots and 565 game audio
packets. Alt+PageUp recovered 563 frames, 189 snapshots and 562 packets.
Playback, End and Home worked for both films. Alt+PageDown reopened the
complete film. Both files remained identical to their pre-review bytes.
Both processes exited 0. Peak desktop VRAM delta 252 MiB. Dummy audio
device. The updater rendered both installed map packages for 30.84 s each.

## Forge layout load and copy undo (24aecbeb0f)

Test binary SHA-256 was `f1585229198bc0ff12d885da162c029c0eb965ca7be30c7d2a4d9cff30fd0350`.

Installed Windows x64, Battle Creek, Forge > Create Session. A separate
Local Forge run exercised the host only. The loopback LAN run used two
hidden 640x480 clients capped at 30 FPS and the normal host menu. Both
reached tick 2730. The host saved a health pack, removed it, selected
rifle ammo without placing it and confirmed Load Saved. The preview
cleared, Undo Last Copy refused to delete the loaded object, and clicking
on clear ground did not place ammo. After a fresh palette selection,
placement and Undo Last Copy removed only the new ammo.

Both clients reported the health pack at (31.90, 17.32) on ticks 660–930
and 1350–2730, sampled every 30 ticks. Both reported the new ammo at
(32.41, 17.32) on ticks 2100–2400. Initial Z was 0.02 host and -0.01
guest, then -0.22 on both at tick 2130. This verifies the item lifecycle
on loopback, not frame-perfect synchronization or WAN behavior. Peak
desktop VRAM delta was 636 MiB. Temporary sessions were removed.
HMV 172 bytes, SHA-256
`c6ff435ad0ebc912275c3391f45e7af6318e19c18a3a1c263ca871f86f7eb7d9`.

The shared text and HMV restoration path previously allowed Undo Last Copy
to remove the final loaded placement and kept a pending palette placement
armed. Both failures reproduced in the native function harness. Five focused
checks passed after the change. A new duplicate can still be undone and
failure on the second allocation rolls back the first without discarding the
pending selection. Tests used simulated objects and did not drive a live
multiplayer menu.

The updater rendered MegaWorld for 30.83 seconds and the original forest
for 30.81 seconds. Both simulations advanced and exited cleanly.

## Firefight dispatch across BSP changes (5394bb9a1a)

Test binary SHA-256 was `a0cb087ec6c8844328aeaba047fcd8746c555a865f08824b4b32538391e0279f`.

Before the change, switching BSPs consumed a queued Flood retry and
dispatched a reinforcement while a flight was unloading in the harness.
The production director now holds the queue, preserves the selected start,
reports how to resume and dispatches once on return. Five focused cases
passed including respawn recovery, regular dispatch and terminal status.
Flight and placement calls were simulated. Live aircraft transfers across
regions remain unverified.

The updater ran rendered MegaWorld and forest checks for 31.19 and 30.81
seconds respectively. These checks cover package loading and simulation.

## Campaign lobby continuity (d31ffbe735)

Test binary SHA-256 was `af69d7b21881eb264e1fbabfd241f99dbe7fdd39f4dc5c0904a155fce954009c`.

Before the change, a multiplayer stage replaced the campaign player limits
and a missing playlist prevented the next lobby from opening. The pregame
harness now drives the production co-op win, end-round and lobby handlers.
A10 to A30 with either playlist condition and a same-map restart each sent
one completion broadcast and switched three simulated peers including a
late joiner. The host kept 1–6 players, Legendary difficulty and friendly
fire off. Ordinary multiplayer still selected its playlist stage.

The updater ran rendered MegaWorld and forest checks for 30.91 and 30.86
seconds respectively. Neither exercises live multi-PC chapter travel.

## Private multiplayer recording rollover (4bf015b463)

Previous test binary SHA-256 was `ba66074f0a886ba7acb90996fd903a0c9a1fff80d2dffdfc6cbcf6ead0632d46`.

Blood Gulch CTF, one Windows instance with 64 local bots, Vulkan at
640x480 capped at 30 FPS, private camera, actor and game audio tracks.
Development executable SHA-256
`ddffcaeeb9bd97e2757aa971890750f9e0027a560857069bd5ce3977d1d532aa`.
Independent block decoding found two complete HREC files. Each had its
own map, tag table, walls, 65 players and end record.

| Camera tick range | Decoded bytes | Camera frames | Actor samples | Audio packets |
| --- | ---: | ---: | ---: | ---: |
| 1–6609 | 133345336 | 6606 | 2203 | 6605 |
| 6610–9628 | 64526005 | 3019 | 1007 | 3018 |

Native review reopened the continuation at 30 Hz with matching counts
after restarting with bots off. Both processes returned zero. Peak desktop
VRAM delta was 503 MiB. No claim of native seek into the older file,
uninterrupted playback between files, audio quality or network scale.
Temporary captures removed. Private host and guest boundary logic, solo
rollover and flush failure passed the harness. The installed authoring
catalog exposed private_segments. Prior Windows payload 0ce5e85dcf had
SHA-256 `a85b8f4535a72c71f70f4edef9e10bb48e5752562cd7aeabd118045c9384622c`.

## Active independent-region admission (0ce5e85dcf)

Three Windows clients on loopback, MegaWorld c0837526, Slayer without the
mode sidecar, independent BSP requested on all copies, Vulkan windowed
640x480 with a 30 FPS cap. Automated inputs and scripted damage enabled.
Installed d060cc1173 (SHA-256
`c7f0d0b208abcf83a7b652cc4404641dc25be2e7f88dc75433a13bf2bcf7daf2`)
kept the returning guest in discovery while the other two played.

Private build SHA-256
`981877b4ad8b1b1706b0f7866e236c554e23662009e5af8134842fd9507f96f3`
checked against each launcher target. Guest stopped at tick 630 and
relaunched after host tick 990 using the same isolated saves and address.
First returning sample at 1422 had no live units. All 16 common tick
samples agreed on scores, kills and deaths for three players. At tick 1920
the returned player in slot 1 had a live unit on all three peers. Host and
resident logged 64 samples each. No claim of pre-disconnect personal score
retention, authenticated inventory, distant combat or WAN recovery.

Delta sessions test with 150 random iterations covered pending HELLO,
rejection of shared-only support for independent play and ordinary lobby
fallback. The installed rebuild passed both mandatory rendered map checks.
Temporary clients, saves and logs were removed.

## Forge layout protection (d060cc1173)

The Battle Creek Spark palette round trip detected a same-length edit,
a simulated deletion and a changed text slot. Six native removal harness cases
passed, including deliberate emptying, subsequent placement and expiration.
These checks cover the version comparison and removal logic. They do not
exercise competing desktop writers or a live multiplayer reconnect.
The preceding Windows payload 2c6624f66d had SHA-256
`4667c6c12d3703e9cc73555552629f71da908cc2b5578737826d0ab5621ea53b`.

## Solo campaign recording and review on 2c6624f66d

Isolated Windows x64 Latest, 640x480 window, Vulkan requested, 30 FPS cap.
Fresh solo be_native@ce reported spark-playtest-ready-v1 with SHA-256
bce7a0a352338c9e34b94cfae0cf84bcd950b4d5052dff33887369f8a41f4d90.
No hosted game. Network test mode was passive logging only.
Enabled Record My Games, Player View, Actor Poses and Game Audio via
their environment equivalents. Alt+P opened 329 frames at 30 Hz with
111 actor snapshots and 327 game sound packets. Alt+K played and paused
at frame 58. Alt+End and Alt+Home sought to 329 and 1. Alt+P resumed
the mission and recording. Gameplay reached tick 630. Exit 0. Peak
desktop VRAM delta 446 MiB.

Independent HREC framing and gzip readback counted 329 and 308 camera
samples, 111 and 103 actor and loose weapon snapshot pairs, and 327 and
307 audio packets. Both files ended with record 8. The temporary stage
was disposed. SDL dummy sound does not establish audible quality.
Mission BSP separation, mismatched region rejection, opt-out, checkpoint
rewind and file rollover have harness coverage. Live multi-BSP campaign
playback remains unverified. Installed Spark discovery and generated
settings checks passed.

## Regional join ordering on 01697f097e

The independent-object-lifetimes harness withheld guest 8's BSP acknowledgment
while guest 7 received the object and inventory snapshot and scoreboard value
42. The stale acknowledgment released nothing. The correct acknowledgment
released value 43 after the sync marker without resending to guest 7. The
harness exercised the native regional sender and statistics serialization.
Policy, game state, objective and Firefight callbacks were counted at their
call boundaries. The normal statistics refresh still uses datagrams.

Guarded installed Win64 pair, same-PC LAN Slayer, isolated profiles,
640x480 window and 30 FPS requested, independent regional BSP requested
on both peers, automated input seeds 1 and 2. Both loaded 11,825 tags
on MegaWorld c0837526 without a mode sidecar. At tick 780 the host and
guest reported player 0 at (-85.268,153.426,-16.575) and
(-85.294,153.418,-16.575), with full vitals and a one-round clip
difference. Peak desktop VRAM delta 837 MiB. The runner stopped both
clients at the sample limit and disposed of their temporary folders.
This checks normal admission and live play. The logs do not prove a
delayed acknowledgment, negotiated layout, mid-match reconnect or
cross-region combat.

## MCC campaign journal recovery

The completion journal harness linked the native Windows file backend.
An exclusive lock refused a second writer. A locked staging file prevented
replacement and preserved a 71-byte partial record. A different mission
or difficulty could not repair it. Replaying the matching win restored
the original 76 bytes and a later win persisted alongside it. Earlier
valid records remained readable behind an unrelated damaged tail.
This does not establish live checkpoint recovery or account persistence.

## The Library, native runtime Firefight and desktop test pacing

Windows Latest be7437e9c1, forerunner.exe SHA-256
d75a4274ec22f74bc2967f35ce7935e63c806983070325b91b9acd04e30f130b.
Stock Xbox c20.map SHA-256
6560cd88af4c5b4e2f02f14017085a7b47e9a9622198c30f36b03d3d3943d6b8.
Two guarded 90-second local runs on Vulkan, RTX 4070 Ti, 640x480,
local:levels\c20\c20:coop, bot 7 with automated AI aim and native weapon fire.
Host settings selected characters\floodcombat elite\floodcombat elite unarmed,
enc0, two waves, two initial enemies, growth one, two active slots,
one-second intervals and two shared lives. Both reached victory at 500 points
and restarted. First match credited four player kills and five team deaths
of enemies before the pacing change. The capped match credited all five
kills to the player. First one-second samples of each new actor were
4.824–11.237 and 7.028–8.153 world units from the player respectively.
These samples do not establish exact spawn-frame positions or a blocked
start. The separate flood-retry harness covers authoring order, invalid
locations, wraparound and quota. No remote player or live failover claim.

C20 frame rows after five seconds from first C20 frame, including subsequent
C20 gameplay after restart, excluding menu rows. Before and after refer to
the QA environment only. Ordinary V-Sync previously ignored the 30 FPS request.

| QA settings | Frames | Mean FPS | 1% low FPS | P95 ms | P99 ms | Worst ms | Peak desktop VRAM delta MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| V-Sync default | 7106 | 99.92 | 91.39 | 10.004 | 10.024 | 53.621 | 508 |
| Requested 30 FPS with V-Sync off | 2139 | 30.00 | 29.08 | 33.339 | 33.349 | 53.651 | 535 |

Both sessions exited normally and disposable files were removed.
The cap controls QA workload. No engine speedup or VRAM savings inferred.

## Blood Gulch weapon drop, seek and private export on Windows cb2440b411

Latest forerunner.exe and halo.exe SHA-256 d0bae28b90551a706b5c82b32908af8d30a65086c51d9ba8ddc5e0b13cba1d43.
Local Slayer with five bots produced private HREC cbe00fbc87517263a9a30f546ca7fe852b067031bc9d005d53e1742abb5d9d82.
The first capture inherited OpenXR from the installed settings. Desktop review
requires VR off. The original 478-frame film reopened and played at 1x.

A disposable 160-frame fixed-camera cut used the final 54 pairs of original
actor and loose-weapon snapshots. Weapon e2ba004b was held at tick 371 and
loose at 374. Vulkan 640x480 with zero live bots showed empty ground at
the start and the dropped weapon at the end. Home reproduced the first
frame exactly, and playback reproduced the last frame exactly (BMP SHA-256
prefixes 3d936e1c3e6a and 8c79e4f73b98). On the installed executable a
scripted pointer click on Export take produced HREC
414da328fd740229a482a58da15649c3d0715cd2e94e222cf4b1759a093b9359.
Decoded records 22 and 24 matched the original snapshot bytes and record
20 matched the edited camera throughout. No match or player records were
exported beyond game, map and model identification. Temporary media retired.
This verifies a drop, not the reverse pickup or regional handoff.

Earlier direct QA shared the executable settings despite redirected saves.
The installed config hash changed between checkpoints. Its prior contents
were unavailable for comparison. After the managed launcher isolated the
hidden test configuration, the export run created a private config and the
installed config remained byte-identical during that run.


## Ordered MCC co-op travel from a fresh install

Forerunner 48dacc3585 retains returning co-op players during bounded MCC verification. The pregame harness passed, but the guest still missed the next match. f06af41847 routes reliable lobby validation replies before the previous match's message handling. Existing identity and generation checks remain in force. No packet format change.

Spark c4640b02 regenerated two campaigns from blank projects, saved and reopened revised encounters, compiled with H1A, exported one ordered ZIP and installed it into isolated game folders after recipient import. Both Windows clients used fresh profiles, downloads off, loopback D3D11 at 640×480 capped at 24 fps. Desktop free VRAM dropped by at most 378 MiB in the samples. The harness launched chapter one. Both peers reached postgame at 19:27:48, loaded chapter two at 19:27:52 and reached postgame at 19:27:58. The lobby repeated chapter two. This covers manifest order on one PC. Explicit destinations, separate PCs, manual menus and automatic campaign exit remain outside this result.

- Pre-install Win64 SHA-256 `8610754fcf49f9575112ccfb6036750feb3666887c44baa68689792e60d07cd4`
- night_shift/spawner_review SHA-256 `67ce1edc1dc225168e579b241f5e20e45acc069dff020128e910ca980076849f`. Shared deaths e27b0007 e2780002 e286000b e289000e e2830005.
- night_shift/second_watch SHA-256 `417afc3015f3cd0a19adbade364d1176893e3546250c528cc611a236dc7bc1a9`. Shared deaths e27b0007 e2780002 e28a000f e287000c e2840008.
- Disposable host and guest runtime.log SHA-256 respectively `c0f085af3353247d2cf7ea9d662a373d2d3b1fa085ed8b46d50485e1eaf233d2` and `c04395d2afc35a6849b99aef4653862893f1c6206c743072b3bdebae6f0ee422`.

Build Latest rebuilt f06af41847. Both installed executables matched SHA-256 `979c3337273ec1c08add3b8fa708a71a7ac313bdb14448d54987b48049f14bf0`. MegaWorld 19 Extraction Supply and Zombie Apocalypse Restored passed rendered startup and simulation on that binary.

The rebuilt Windows Latest executables (`979c3337273ec1c08add3b8fa708a71a7ac313bdb14448d54987b48049f14bf0`) passed the same two-client workflow on fresh maps `656b9cf0508f0d7bfc8f62c6dd63f118b6b5154884eab85372a47a69cc574b61` and `142c0b1581f87f0e78d2315c58f431295ef046e7aeb5d703c68eb0744848fa25`. Five matched deaths each, both postgames at 19:43:36 and 19:43:47. Peak desktop VRAM delta 480 MiB. Original inputs unchanged.

## Regional passenger egress and West Ridge flight

Windows x64 e4e6cbd2b9. Latest forerunner.exe and halo.exe both
2345d63bfbd5c3eacb13df3cd4a71dc229760080426a3a710aaa45608267ffc1.
Rendered MegaWorld and restored forest startup simulations advanced
and exited normally in 30.83 and 30.84 s respectively. These are
bounded update checks, not gameplay performance numbers.

Private local MegaWorld c0837526, copy of mode with fares 312520ac,
640x480 at a 30 FPS cap. On a39aee1b4f a passenger left the Pelican
near (-20,44) after initial contact, before the West Ridge stop. The
booking was released without charge. Native egress permits that exit.
Six focused transport tests passed on the change, including Pelican
and Spirit off-pad warnings, normal home prompt, landing checks and
return retries. Warning verified by native fixture, not by screenshot.

On e4e6cbd2b9 Squad 01 boarded seat 4 via ordinary terminal and Field Kit
inputs. At tick 2700 the hull reported landed near (-20.22,44.28),
then took off again. Staying aboard to West Ridge instead produced one
37 credit charge (v5 generation 63 to 64, balance 50 to 13 at tick
4530). Exit readiness briefly changed from LANDED to WAIT then LANDED.
A second Action allowed exit. Death in combat returned the profile
to phase 0 at 13 credits. Peak desktop VRAM delta 218 MiB. Temporary
profile and priced copy removed. Successful UNSC return, rewards and
authenticated recovery remain unverified in this session.

## Native Machinima recording to Spark regional timeline

Installed Windows x64 a39aee1b4f, both executable names SHA-256
1dea7933253ad9b04c22a4f7bc087bc3bd4bf648f5e5da9fcfbd29680b4388de.
Isolated Vulkan local Slayer, 640x480 capped at 30 FPS, installed MCC
MegaWorld c0837526, ordinary Alt+M, Alt+N and W. A bare map name was
rejected by the stock test path. Use local:mcc_maps\megaworld_19_extraction_supply:slayer.
Recalling x=45 produced no seam. Starting at (25,36.53,-20.13) facing
+X recorded BSP 0 to 12 to 0. Session exited normally. Desktop VRAM
peak delta 557 MiB. Private HREC 1,465,234 bytes, SHA-256
f115c611214768e519c1eb4d61059a10fec796c432c9834aca46e9d7961c5746
removed with its isolated stage after import.

Spark read 639 operator samples (107-745), retained 62 keys and both
cuts. Encode, reopen, seek to the cut, back 1 ms and forward matched
both eye positions at ticks 236/237 and 249/250 (4333 and 4767 ms).
Two-key trims preserved both cuts separately. Earlier e6de4709 regression
recording now cuts at 47667 ms instead of 47786 ms after timestamp
correction. These checks exercise editor source, not installed desktop UI.
Camera regions do not prove player or vehicle transfer.

## Forge layout capacity and shared match allowance

Latest Windows x64 a39aee1b4f, both executable names and private final
test binary SHA-256 1dea7933253ad9b04c22a4f7bc087bc3bd4bf648f5e5da9fcfbd29680b4388de.
Rendered MegaWorld and restored forest simulations advanced. Previous
halo.exe, settings and remix.dll unchanged. Native budget fixture passed
default, legacy peer cap, unlimited creation setting, 128 active slots,
deletion, dead copies and match accounting.

Two isolated Battle Creek peers with one creation permitted. Initial
candidate f98bd9bd: guest selected the same plasma rifle as in the failed
placement from (11.282,8.581,-0.217) with the same input sequence.
This time placement succeeded. Host panel went from 0/128 with 1 left
to 1/128 with 0 left. Both roles got a limit notice, host saved and guest
removed copy. Panel then 0/128 with 0 left. Reload gave a misleading
map error. Corrected final build: placed a health pack, saved layout,
removed copy and tried Load Saved. HUD reported the layout exceeded
the match budget by 1 object. Both logs contained 12 samples of three
health packs and 41 of two, with only stock packs remaining. Peak
desktop VRAM delta 362 MiB. HMV 172 bytes before cleanup, SHA-256
8e1bd8f87fc79857a2e979aa632a2e95e84dfe1758c9af339b686c31ba3adf58.
The 128-object boundary was tested in the native fixture, not live.

## Installed guest plasma rifle regression

Windows x64 Latest 6fc19f9f20, both executable names SHA-256
42a567423692f988083f1d73c6888484f68c1d7633ca66110e26e104d2a16702.
MegaWorld and restored forest rendered update checks advanced. Previous
halo.exe, config.toml and remix.dll unchanged. Two isolated local peers
on Battle Creek. Guest selected a stock plasma rifle and placed a copy
at the red base. Both logged item 38 (20.18,18.28,-0.20) tick 2640.
Host saved HMV, guest removed copy, stock weapon remained visible.
Host loaded saved layout and guest saw the copy restored. Both logged
38 (20.16,18.28,-0.20) tick 3480. These are settled item coordinates,
not bit-identical save/load transforms. Peak desktop VRAM delta 423 MiB.
Private HMV 185 bytes 704bb6b84ef8306eef304cb0c991b813fe120ed4ec9e56d255c6466bc78cf878.
Stage cleaned. This covers the item type refused before the fix on
the opposite side of the map. Independent-machine acceptance remains open.

## Battle Creek cooperative Forge guest editing

Windows x64 private build 33df68854e761578bae06a6f890eff3599cd89c432a37df5ee90ec1f22621a7b.
Base 0b4e4fe3 refused guest copies of a stock plasma rifle. Private diagnostics
identified two paths: overlapping object bounds and the unsupported scale check.
Multiplayer uses the native loose-item tag scale on each peer. Treat that exact
size as implicit on copy/save. Confirm scenery contact via the native physics
test before treating broad bounds as occupied. 31 clone/placement cases passed.

Two loopback clients, 640x480, 30 FPS cap, host permitted guest edits. Guest
selected a stock Needler, placed a copy, selected it and set it to Fixed.
Both logs showed 38 at (0.90,20.37,-0.19) tick 5610 then moved to
(2.34,19.60,0.10) tick 6270. Host saved. Guest rotated the raised copy
and removed it (host acknowledgments and visible removal). Host loaded
the saved layout and both saw 39 at (2.34,19.60,0.10) tick 7620.
Guest cycled restored Fixed to Phased, accepted by the host's observed-mode
check. Both logged (2.35,19.60,-0.19) at 8130. 275 samples per client
through tick 8250. Peak desktop VRAM delta 327 MiB. HMV 175 bytes SHA-256
070c6992250643617f3e07efd44190480da70f9388fee49e053294ec8e0795eb.
No WAN claim or post-fix plasma rifle run. Isolated session cleaned up.

## Forge pause menu on installed 0b4e4fe308

Windows x64 Latest forerunner.exe and halo.exe SHA-256
0c49e6666fbcf1e31e85c6bef7e5c16128d102c3df21df50363148376cacc2ee.
Rendered update checks advanced MegaWorld and restored forest. Previous
halo.exe, Latest config.toml and remix.dll hashes unchanged.

Two isolated local clients on Battle Creek with guest editing enabled.
Pause > Object Browser clicked independently in each window. Host opened
Objects (3 vehicles, 10 weapons, 14 equipment, 0 scenery). Guest opened
Properties (select, copy, move, rotate, physics, remove). Neither log
reported the missing handler. Guest reached tick 1260. Peak desktop
VRAM delta 370 MiB. This verifies access, not all six guest operations.

## Battle Creek Forge, two local Windows peers

Installed 0a7c2e0cc7, LAN host and loopback guest. Both saw health pack
45 placed at (3.55,18.74,-0.83) at tick 960. Host moved it to A, B and C,
then used Undo twice and Redo twice. Both logs agreed at ticks 2850,
3270, 3390, 3750, 3840, 4320 and 4410 on A B C B A B C respectively.
A (3.58,16.12,1.80), B (3.29,15.45,1.80), C (3.26,16.67,1.80).
A transient difference at 4290 settled by 4320. Host confirmed Fixed,
Phased and history counts, but guest physics flags were not sampled.
Save Layout, Undo Last Copy, Load Saved: neither saw the pack at 6330.
Both saw replacement 46 at C from 6720 through 8760. History reset.
HMV 172 bytes f087bbe59b513eac1837b34d8a110fce7b81b629e54e39f956e7b50e318cdc6c.
Peak desktop VRAM delta 329 MiB. Private stage removed. No WAN claim.

## Forge multi-step host history on Battle Creek

Windows x64 0a7c2e0cc7. Installed forerunner.exe and halo.exe SHA-256
88e0fee4278425634677afc5ce4257bd920d7fadbe1d07546d730005a516cad0.
Update Latest advanced rendered simulation on c0837526 / 3ebc17a6 and
941c55ae / 10ff8461. Config, Previous/halo.exe and remix.dll unchanged.

Private 640x480 session on the installed binary copy, one player.
Forge menu, Battle Creek, Start Game, Start Now, F7, F5, Equipment,
Health Pack, pointer placement on roof. Selected the pickup and moved
it three times. Options Undo Edit / Redo Edit showed 3/0 then 1/2 after
two undos. Two redos returned the pickup to the crosshair. Save Layout,
Undo Last Copy, Load Saved with confirmation restored that position.
Counts reset to 0/0. HMV 172 bytes before cleanup, SHA-256
25786b16a66c3d972bac193deaff12f217f0e01cd690400b1a24fb58572bd79a.

On the restored pickup, changed physics to Fixed, moved and changed
to Phased. Three undos restored the earlier position and displayed
0/3. Three redos restored the moved position and displayed 3/0.
Next change reported Normal. Peak desktop VRAM delta 264 MiB.
QA stopped its own client after readback (process code 1). Temporary
layout and frames removed. The 47 focused Forge cases include 32-step
rollover, branching, removed copies and host permission checks.

This verifies host editing. No claim of multiplayer delivery of the
new sequence, restoration of deleted objects by Undo Edit, or saved
history across sessions. Turning the health pack was refused.

## Extraction air and ground evacuation in one operation

Win64 638277216f. Latest/forerunner.exe and Latest/halo.exe both
6bd018698557b8b894615255781fe47ea6acec8f1deed03396eef7f733a18ec8.
The updater advanced rendered simulation on MegaWorld c0837526 /
3ebc17a6 and forest 941c55ae / 10ff8461. Config, Previous/halo.exe
and remix.dll checksums unchanged. The gameplay runs below use a
disposable copy of the same MegaWorld map with the private priced
mode 312520ac1b8c22bce101d4cd19f5c2da2efb6d65ea343e88d00a5d996d75b30f.
No installed fare change. One local player, 640x480, 30 FPS cap,
normal UI, movement, seat and combat inputs on a copied test profile.

Before the fix on c402e1c487, Blue Squad 02 cleared both Marines
and activated air evacuation. The empty Spirit stayed near
(1325.4,569.3,-13.5) while headed home to (1324.6,575.4,-12.8).
The live Field Kit rejected the overlapping ground route with
"Call already active." The pilot's underlying stall remains unresolved.

Eight focused native cases passed, including two new ones switching
from air via Field Kit or Crouch + Action. They exercise refusal
while seated or out of zone, a new 300-tick hold, no settlement in
the wrong BSP and a single equipped-item deposit at friendly HQ.
On a rendered loss run, saved generations 63/64/65 showed 50 credits
at deployment, 35 on arrival and 35 on death. Reserved weapon count
went 1/1/0 and extraction and operation totals both stayed at one.

Rendered successful run. Create Game, Blue, use Covenant wall console,
accept Squad 02, stash starter, deploy, Field Kit > Transport, book
Spirit to East Ridge, board seat 2, ride and disembark. At tick 1260
the v5 record had 50 credits and a reserved pistol. At tick 2610
arrival had charged 15. Pistol trigger taps cleared both authored
Marines. The HUD announced objective completion. Action held the air
zone, then Field Kit > Transport > Request ground evacuation began a
second hold. Ground ready, walk back. The empty Spirit reached home
this run. The HQ report opened directly on Action at (1321.27,578.65)
and showed 2 eliminations, 0 deaths, 1 weapon, 94 percent battery,
1 plasma grenade and +50 credits. Report frame SHA-256 before cleanup
e38236010ac49e32846e53ee102da2bb7b368a7d029e3964dca06a2d9b958a9d.

At tick 5190 generation 66 had bank/reserved/escrow 1/0/0, 85 credits
and both counters advanced from 1 to 2. Deploy with selected gear
reissued the plasma pistol and grenade. At ticks 6780 and 7620 the
record stayed at generation 68, 0/1/0, 85 credits, 2 extractions and
2 objectives. Field Kit offered another Spirit ride for 15. Guard
peak desktop VRAM delta 263 MiB. Private session ended by the QA
driver after readback. No occupied home flight, authenticated remote
settlement or UNSC mission claim from this run.

Occupied return on the same installed build and private priced mode,
starting from a separate copy of the same single test profile. Squad
02 deployed with 50 credits, flew in Spirit e8160002 seat 2 and paid
15 at East Ridge (generation 64, tick 2790). Two pistol kills cleared
the mission. After the empty craft returned home, Action called it
back to pickup. Native boarding offered action 8 at distance 0.957.
Occupied seat 1 at tick 5310. Still deployed at tick 6570 with the
full reserve and 35 credits. At tick 7740 the Spirit was landed at
(1323.573,576.267,-13.034) with the player still in seat 1 and the
record had already committed one banked weapon, 85 credits and 2/2
totals at generation 66. The player exited using Action and walked
to (1321.17,578.64). The terminal opened on Report, showing +50,
2 eliminations, 0 deaths, 90 percent pistol and 1 plasma grenade.
Report frame SHA-256 before cleanup
9461574c254f9f29cbf221541629ae4ff5742507e14dfa6219c6fed78311f3d5.
Deploy with selected gear restored both with the same charge at 85
credits, generation 68, without another award. Session ended after
tick 9180. Guard peak desktop VRAM delta 88 MiB. The boarding frame
showed obstructing cabin geometry. The craft spent about 40 seconds
near its climb point before clearing it. These remain quality issues.
Neither local run establishes authenticated remote recovery or Pelican
acceptance on this map.

UNSC West Ridge on 638277216f and the same private priced mode.
Red Squad 01 deployed via the wall console. Walk out east via
(-17,49), (-10,50), then south to (-10,43) and west to the ramp.
The direct west approach inside HQ hits the wall around (-19,57).
Action 8 from (-22.59,35.45,-15.41) boarded Pelican e7420001 seat 4.
At tick 3690 the passenger was airborne. Generation 63 kept all 50
credits through booking. The field arrival at tick 6150 charged 37
once, leaving 13 in generation 64. After disembarking the player
died in combat. Generation 65 at tick 7500 cleared the reservation
and escrow, preserved 13 credits and kept both completion counts at
one. The game offered redeployment. No successful UNSC evacuation
or authenticated session claim. Guard peak desktop VRAM delta 286 MiB.

## Empty trigger hand and tracked arms

Windows x64 c402e1c487 installed. Both executable names match SHA-256
57906669e270399fd86d2d0a9e9a7ecae7e35cc7413d96cf86d7eddc346d8e59.
The rendered checks advanced simulation on c0837526 / 3ebc17a6 in
30.88 s and 941c55ae / 10ff8461 in 30.78 s, both exit 0. Peak
desktop VRAM delta was 248 MiB. Configuration, Previous executable,
remix.dll and approved map pairs matched.

The OpenXR harness checked stow, draw and grip loss for each dominant
hand. Rolling the wrist also turned the forearm. Folded, bent and
extended arms preserved handedness and shoulder travel bounds.
The independent support poses and paired insertion checks passed.
These are input and transform checks. Actual sleeve fit and optical
alignment still need a headset. The co-op rig uses the same arm solver
but these cases did not measure another machine's rendered movements.

## VR barrel effects in co-op

Installed Windows x64 c89bedea21. Both executable names match SHA-256
c11ff019880efcd577c5840c436f0fc74206e2ec187093d7b1438c2eb2afc33f.
The rendered updater checks advanced simulation and exited cleanly on
c0837526 / 3ebc17a6 (30.89 s) and 941c55ae / 10ff8461 (30.78 s).
Peak desktop VRAM change was 200 MiB. Config, Previous executable and
remix.dll hashes matched. The updater checks are separate from the LAN run.

A temporary instrumented build from the same source used native A30 co-op
on loopback, OpenGL 640x480, 30 fps cap, seeds 7 and 13. Scripted guest
poses and held grip replaced physical input. Both peers reached tick 750.
Host fired eight paired pistol shots. The guest received eight confirmations
and generated 32 flash emitters, with sprite placement and muzzle lights
on all eight shots. The first host flash was culled by native visibility.
The other seven emitted at the projectile origin to logged precision.
All eight host lights followed the gun. The measured intervals include
player movement between emission and rendering. Peak VRAM change was
300 MiB. The diagnostic executable and simulated input are not installed.

Focused input and regional effects checks covered both hands, ownership,
stowing and filtering out damage, object creation and deterministic
effects from client replay. The prior reticle distance checks below still
apply. Physical stereo alignment and two-headset play remain unverified.

## Tracked primary muzzle and binocular distance checks

Win64 b73809af63 installed. Both executable names have SHA-256
da434a6cc8a524be29a43fea9bde414346e90d8f7f55363e3a49c03c95b47166.
Rendered updater sessions advanced simulation on c0837526 / 3ebc17a6
(30.84 s) and 941c55ae / 10ff8461 (30.83 s). Peak desktop VRAM change
was 121 MiB. Config, Previous executable and remix.dll hashes matched.

The co-op primary path now negotiates VRM1 through HOST_RULES. Delta
wire and session checks and the focused OpenXR input checks passed.
The harness passed both hands through the actual pose receiver and
reconstructed a moving, scaled guest's muzzle within 0.002 world units.
A stale, repeated, malformed, wrong-owner or cross-region sample could
not redirect a native shot. Cover, equipment, stow and legacy cases
retained the fallback. Desktop and competitive guests keep native aim.

With a 4 m presentation cap, synthetic impacts at 20 m and 1 m, then
a miss, exercised the actual targeting and stereo projection logic.
The near hit enlarged the reticle, the miss shrank it and the two eyes
shared the hit and scale. Friendly, enemy and cloaked target colors
passed. These are software checks using supplied collision results.
Live headset flash alignment and two-headset co-op remain unverified.

## Tracked pistol and rifle alignment on Windows

Installed Win64 fa09197d3a. Both executable names share SHA-256
4a7895e47ca5d116d1c2e01dbbc032720c1cbf4d37db5a05a57e76d127d13fb6.
Updater checks on c0837526 / 3ebc17a6 and 941c55ae / 10ff8461 loaded
and advanced simulation, rendered 30.84 s each, exit 0. Guard peak
desktop VRAM delta 209 MiB. Config, Previous executable and remix.dll
hashes unchanged. These checks do not measure VR frame times.

Read back the installed Xbox Blood Gulch map in
memory. All nine firearm first-person models had a single primary trigger.
The world pistol marker was on node zero, at (0.056321, 0, 0.024508)
world units. The primary uses the reflected viewmodel socket in local
controller play. The paired sidearm uses the world model in the grip frame,
including the host path for a negotiated co-op guest. No network fields
added. This does not change a guest's primary weapon firing protocol.

The native OpenXR input harness exercised both dominant hands, wrist
roll, a nonidentity bind root, marker ambiguity, reach, barrel-only
obstruction, grip release, manual reload and losing tracking. Remote
pistol cup and stabilized rifle directions were checked through the pose
encoder. The mount and muzzle negative controls both failed as expected
when deliberately replaced. These are software checks. Updated headset
appearance, comfort and end-to-end two-headset shooting remain open.

## Paid Spirit outbound trip through the native terminal

Private Win64 trial on 88ba673a40, MegaWorld c0837526 / paid 312520ac,
using the isolated QA profile. Team Blue selected Squad 02, deployed and
booked East Ridge via Field Kit. After walking from HQ to the pad the
player rode e8160002 in seat 2 from the airborne sample at tick 1890
through landing at tick 2610 (1331.511, 557.747, -13.579). One arrival
notice charged 15 credits from 50. Action disembarked to field guidance.
The v5 gear record retained 35 in deployed phase 1. Exit 0. Guard peak
desktop VRAM delta 485 MiB. A separate Red trip retained the West Ridge
hold while walking from HQ but did not board. Neither run proves an
occupied return, banking the mission reward, or authenticated recovery.
The installed mode remains 3ebc17a6.

## Rendered Pelican and Spirit booking, cancellation and rebooking

Windows x64 2acb32e5f3, both executable names
9adf0659779fd5c29c75ba6395d5a0bb9317d42c8041fa96cb01077ec359ec50.
Private c0837526 / 312520ac trial described below. No changes to the
installed mode. Two loopback host sessions used the existing menu input
driver with isolated copies of the same 50-credit QA profile, 640x480,
30 FPS cap. Standard menu through Play Solo, Start Game, optionally Switch
Team, Start Now. No teleports, forced seats, granted credits or scripted
objective completion. Walk, face console, E, Missions, accept, Stash,
deposit all, Deploy selected, confirm, face away, R+E, Q to Transport.
Clicked the same row three times, inspecting a frame after each click.

* Red Squad 01 from (-16.352,64.283) used the console from
  (-15.915,64.017). Pelican West Ridge showed 13 CR AVAILABLE / 37 HELD,
  then 50 CREDITS and no charge, then 13 / 37. Saved deployed v5
  balance remained 50. Guard-reported peak desktop VRAM delta 182 MiB.
* Blue Squad 02 from (1324.25,584.25) walked via (1322.36,579.01)
  toward the console from the east. Spirit East Ridge showed 35 / 15,
  then 50 CREDITS and no charge, then 35 / 15. Walking straight south
  from another Blue start (1324.246,583.251) stalled near (1324.263,583.338).
  The cause of that obstruction is unconfirmed.

Booking only. Actual occupied flights, fare on arrival, combat, return
and authenticated peer settlement remain unverified on the priced pair.
Temporary PNG digests in book, cancel, rebook order before cleanup:

Pelican 153b206cc5a9ad10, fdd3c04e67a31f03, 25ae9845fd0c6c22.
Spirit 200bc9a2bd0d63fc, 7deeec387c47275a, e7fc4fd1c8a82814.


## MegaWorld paid route, native profile and Field Kit

Installed Win64 f0dd27142a, cache c0837526cf79f22fd590c6afde2f0e59b1fae4f4087bc84404d52613e27f5400.
An isolated copy of 3ebc17a6 with the two contract fare examples and
required feature only produced 312520ac1b8c22bce101d4cd19f5c2da2efb6d65ea343e88d00a5d996d75b30f.
The approved installed mode stays free. A map_name launch alone ran
simulation without proving Extraction. Main menu > Extraction > Play Solo >
Server Setup > Start Game > Start Now loaded 11825 tags and the native
hub. The runtime logged Pelican to West Ridge (37) and Spirit to East
Ridge (15). These are example labels for the existing authored stops.

A copy of the existing 50-credit test profile walked from (-17.366,63.139)
to (-15.372,63.337), used the terminal, selected Squad 01, banked the
starter equipment and deployed. R+E facing away from the panel then Q
opened Transport. Clicking the Pelican quote changed the available
balance to 13 and offered Cancel. The isolated deployed FRNG v5 still
held 50. No passenger boarding, charge, return or online claim. The
unlabelled difference led to the separate held fare readout. Six
targeted harness cases passed including Spirit guest cancel and rebook.


## Extraction aircraft ownership at release

Both faction cases previously let a seated passenger with a changed
owner release the departure. The Windows host harness now rejects that
departure, rejects pickup after loss of identity or objective clearance,
and accepts the restored crew. Each paid case runs two missions with
37-credit insertions, free occupied returns, two 50-credit settlements,
one reissued weapon and final balance 76 from 50. Supply release used to
place cargo and charge the old owner on an account change or proof loss.
Both cases now consume the release without placement, debit or replay.

110 focused cases passed in test_extraction.py (supply-release or
supply_release or native_transport_settlement or gear-faction-terminal or
account-host-role or gear-hud-guest). These use fixture accounts, scripted
positions and device group signals. MegaWorld c0837526 / 3ebc17a6 has
no fare table. This is not live paid-flight or online account evidence.


## Extraction interrupted redeployment

The new native Windows restart case failed before the fix on the first
read after refund. A cancelled preparation used to overwrite the prior
successful settlement with a loss. The refund now preserves both outcome
and settled run ID. An issued deployment still settles as lost on exit.
Five Windows file cases passed (redeploy or actual_record_process_death).
The redeployment case opens the same synthetic account in separate processes
through objective escrow, settlement, ammo banking, reservation, recovery,
refill, issue and loss. Repeated recovery produced byte-identical files.
Thirty targeted gear and Extraction harness cases passed across refunds,
failed grants, squad reconnects and reservation recovery. No live account
authentication or network gameplay is inferred from these checks.


## Extraction HQ loose ammunition

30 focused PC harness cases passed (test_gear.py and test_extraction.py,
filter 'test_transactions or gear-bank or gear-hud or gear-deposit-one or gear-faction-terminal').
HQ recovery, failed save, bank, stale refill rejection, refill and native
reissue kept 7 loaded and 63 spare. Guest and split-screen Use navigation
banked and retrieved 63 without touching host generation or guest credits.
Two-channel storage survived codec and fixture reopen, weapon sale and
partial refill. This covers host code in a bounded world with fixture
storage, not live account, rendered UI or network transport acceptance.


## Toggle grip loss during guest slide release

Win64 A30 loopback, two rendered clients, simulated controller poses with
the guest free grip lost at ticks 444-446 after the slide reached full
travel. Before the fix, a missing or nonfinite grip exposed the rifle.
Holstering alone still allowed the next squeeze to draw it at 448.
With bounded toggle recovery the primary stayed stowed through tick 452,
one slide release requested the pistol reload and both peers agreed on
12/58 then 11/58 after firing. Longer loss, stow and invalid squeeze
cancelled in the focused harness. 46 input/reload checks passed.

The guest visor also showed 7/64 again on the host completion stamp 513
before snapshot 516 delivered 12/59. Both HUD hand cases now require a
strictly newer snapshot or the original timeout. The subsequent rendered
run had different packet timing (completion 512, inventory 513), both
peers reached tick 750, one host reload at 447, guest RELOADING at 450,
12/59 at 514 and 11/59 at 594 with no stale count. The exact equal-tick
case is covered by the harness. No physical headset or WAN claim.

## Guest sidearm manual reload through empty and next shot

Two local rendered Win64 A30 peers with synthetic OpenXR inputs and stock
pistol model joints, Toggle grip, manual reload, charging and host dual
wield enabled. Both recorded 25 playing samples through tick 750. With
primary stowed the guest exhausted 12 shots. Host deferred automatic
refill while the well was tracked. Guest ticks 467/472/478 ejected,
grasped and released the spent magazine, 484/488 grabbed and inserted
its replacement, 496/500/506 gripped, pulled and released the slide.
One reload edge (host 505). Host 0/64 at 570, 12/52 at 580, 11/52 at
600 after the next shot. Guest visor 12/52 at 575 and 11/52 at 594.
13 acknowledged shots. No parser errors. Focused controls cover expired
samples, legacy host, occupied hands and denied sidearms. No network
format changes. This verifies simulated input over loopback only.

## OpenXR sidearm reload with Grip to Equip

84 targeted input and pose cases passed. The paired pistol tests use the
world-model draw path with synthetic grip and joint samples. They cover
both dominant hands, a short button tap and a manual reload through spent
magazine removal, insertion and slide release in Hold and Toggle. The
primary stayed stowed and the reload was consumed once. Physical controller
feel and a live two-headset reload are outside this evidence.

## Free primary palm and sidearm-only reload in co-op

Seven failing checks on 51e448f0 covered stowed primary input, local
and remote palm admission, hand-role changes and both handed layouts.
All 48 focused OpenXR harness checks passed after the changes. Tests
reject invalid sidearm ownership, occupied palms and stale sweeps.

Guarded Win64 A30 rendered local co-op with two players at 640x480
and synthetic controller frames. Toggle, Grip to Equip, World Grip and
host dual permission enabled. Right secondary was the shared Reload.
The guest reported 0x22 (stowed rifle, open right palm) while holding
e4bb024c in the left hand. Five host acknowledgements at 320-357.
At 402 the reload edge addressed the pistol alone. The instrumented
visor callback changed from 7/64 to RELOADING at 404 and 12/59 at 469.
Both players reached 750, 25 two-player samples each, no logged errors.
Open-palm collision was checked in the harness. No physical headset,
binocular visibility or internet play claim.

## Independent sidearm holstering with Grip to Equip

38 targeted OpenXR checks passed including Hold, Toggle, left-handed
draw, immediate redraw, Switch to holster and grenade suppression.
With Grip to Equip off the existing Switch chord stays in control.

Two local rendered A30 Win64 clients, host dual permission enabled,
synthetic guest controller samples with Grip to Equip and Toggle on.
Injected grip, trigger and Switch input, no direct sidearm pose override.
Guest draw/stow/redraw/stow at 106/211/256/356, host 104/209/254/354.
The same e4bb024c sidearm left and returned while e4ba024b remained
primary. Releasing at 170 and 335 did not stow. Squeezing again at
210 and 355 did. Trigger held from 320 through 364. Four host shot
acknowledgements, guest magazine 12 to 8, none after stow. Both peers
reached 750 with 25 two-player samples each and no logged errors.
Physical grip feel, binocular visibility and WAN still require acceptance.

## Delayed loose item motion in local co-op

Reused the stock item gravity step and regional collision sweep for at
most MAXIMUM_OBJECT_PERIOD_TICKS. A blocked extrapolation leaves the
received position and speed unchanged. A nearby moving guest copy can
continue past contact until a fresh host update. Rest remains authoritative.
No wire change. Native motion harness passed 23 cases and controls.

Recorded A30 guest inputs replayed with and without catch-up, one sample
at a time, same starting pose and momentum, clear collision stub. Seven
one-tick-late samples (119-125) peaked at 300.12 mm before and 3.86 mm
after. Four two-tick-late samples (120, 129-131) peaked at 313.34 mm
before and 5.51 mm after. These are isolated free-flight comparisons.

Rendered Win64 A30 co-op, 640x480 capped at 30, two local players, both
reached tick 750. Temporary QA held back two rifle samples during ticks
118-137 and supplied synthetic guest hand input. Host pushed e4ba024b
once at 118, no duplicate guest push, five stale approach updates skipped.
Both had the rifle again by 150. Across all 31 shared end ticks 115-145
mean distance was 33 mm, peak 153 mm at impact, 2 mm at 145. Dynamic
collision divergence remains. This is neither WAN nor physical VR evidence.

## Loose weapon contact on the guest

The A30 co-op guest received the host rifle's exact end position but
blended it halfway. Replaying the tick 118 X sample (31.69530 to
31.80788) now takes the whole correction. The native motion harness
checks impulse without displacement, contact below the old tolerance,
late packets, rest and attachment exclusions. 17 cases passed including
negative controls. Presentation still uses render interpolation.

Two instrumented local Win64 clients with synthetic hand input reached
tick 750. Rifle e4ba024b was dropped at host 114 / guest 115 and back in
the same inventory slot on both at 150. Eight on-time samples (132 and
134 through 140) differed by at most 2 mm at tick
end. Delayed moving snapshots retained the existing catch-up behavior
and differed by up to 300 mm. No contact impulse in this drop sequence,
so the previous palm push is not a matched performance comparison.
Runs missing the drop input were excluded. No WAN or headset claim.

## World Grip contact continuity and co-op rifle movement

Changing the selected weapon, stowing it or changing dominant hand
reproduced three unwanted local impulses with adjacent synthetic palms.
The local sweep now checks the same inventory and hand-role boundaries
as remote contact. All three change cases rejected the stale segment
and accepted the following reverse sweep. The 28 other contact cases
passed, including mass response, blocked reach and non-authority.

Two rendered Win64 A30 peers on one PC, seeds 7/13, 640x480 capped at
30 FPS. The temporary link requested the native guest drop at 115
and supplied synthetic palm positions. No loose object repositioning.
Host accepted rifle e4ba024b at 113 and applied one impulse at 116
(0.0330, -0.0217, 0.0065). Guest applied none. Both world X positions
reversed direction at 120. Same-number simulation ticks 116 through 129
differed by 0.072 to 0.203 m in 3D using logged positions to four
decimals. Both peers had slot zero empty at 130 and the original rifle
back in that slot at 150 and 180. Both reached tick 750 with 25 two-player
samples, no logged errors, desktop VRAM peak delta 351 MiB. This measures
simulation positions, not synchronized display time or headset tracking.

At a different drop (guest tick 445), native weapon_handle_potential_inventory_item
took 120 rounds and deleted the depleted rifle. The client followed via
distributed_client_delete. A temporary diagnostic run before guarding
the logger's unit lookup exited 0xc0000005. Guarded traces completed
without that exit. No diagnosis of unrelated historical crashes.

## Independent VR reloads through the co-op input queue

Runtime source 98482b7cd3. Two Win64 A30 peers on one PC, seeds 7/13,
640x480 windowed, 30 FPS cap. A temporary QA link supplied tracked
controller frames and primary fire before the guest stored its normal
distributed input history. It used the native pairing, button mapping,
reload, pose publication and authority paths. The test did not write
reload bits into outbound messages or change magazine counts. Earlier
injection after input history was captured failed to exercise the rifle
reload and is excluded.

Host Co-op Dual and guest Dual Wield enabled. Right hand dominant.
Left Secondary mapped to Switch. Left Primary and Right Secondary
mapped to Reload. Grip plus Switch drew the sidearm. Each reload was
held for two ticks and produced just one edge for the intended hand.

- Right at 408. Host rifle reloading at 51 rounds through samples
  410 to 490, full at 60 by 500. Pistol dropped from 10 to 7 during
  the reload, with trigger samples at 430, 454 and 476.
- Left at 525. Host pistol reloading at 6 rounds through samples
  530 to 590, full at 12 by 600. Rifle dropped from 60 to 51
  during the reload. Guest HUD draws changed from 6/64 to RELOADING
  at 527 and 12/58 at 592.
- Both peers reached tick 750 with 25 two-player samples each and zero
  logged errors. Guard desktop VRAM peak delta 343 MiB.

This covers controller-button reloading in local network play with
synthetic tracking. It does not verify physical controller feel,
headset optics, manual magazine insertion or a WAN session.

## Paired pistol projectile origin

Win64 A30 co-op on one PC, rendered at 640x480, 30 FPS cap, seeds
7/13 with temporary synthetic VR input and host measurements. Four
pre-spread rays aligned with the replicated hand (dot 1.0000). The
native camera was 0.4482 to 0.5887 m away. A second run measured
object positions after object_new. At ticks 392 and 412 normal shots
were 0.0000 m from the grip. Extended test grips 1.5637 and 1.5217 m
from the camera yielded shots 0.0000 m from the camera at 431 and
445. Both clients reached tick 750 with 25 two-player samples, zero
logged errors and guest reload 8/64 to 12/60. Seven paired harness
cases passed, including simulated obstruction and both handednesses.
Physical alignment and live wall contact remain headset checks.

## Host-confirmed guest visor reload

Two Win64 A30 co-op peers on one PC, seeds 7/13, 640x480 windowed
30 FPS cap. Temporary synthetic controller and eye inputs with native
simulation, LAN relay and HUD draw logging. Timer-only expiry briefly
showed 9/64 at tick 513 before 12/61 at 514. With inventory handoff,
four confirmations lowered the guest from 12/64 to 8/64 by tick 448.
The next two draw changes were RELOADING at 452 and 12/60 at 517.
No extra shot acknowledgement. Each peer recorded 25 two-player samples
through tick 750 with no logged errors. Four focused harness cases passed,
including display expiry after a missing inventory and wrong-unit rejection.
Headset optics, physical haptics and independent-computer WAN remain untested.

## Paired pistol visor readout

Two Win64 A30 co-op peers on one PC, seeds 7/13, windowed 640x480
with a 30 FPS cap. A temporary QA link supplied synthetic controller and
eye state and logged the native HUD draw calls. Guest LEFT progressed
12/64, 11/64, 10/64, 9/64 and 12/61 after reload. Confirmations changed
loaded counts at ticks 414, 433 and 447. Both peers had 25 two-player
play samples through tick 750 or later, no reported errors. Two focused
native harness cases checked both hands and eyes, inactive and hidden
paths, empty, reload, heat and battery text. Nine related checks passed.
This verifies HUD submission, not headset readability or WAN behavior.

## Owner-side VR pistol count on confirmation

Two Win64 headless A30 peers on one PC, seeds 7/13. Before the change,
host shots 433 and 447 were confirmed at guest ticks 433 and 447. Guest
samples kept the prior count until 435 and 450. A temporary link with
synthetic pairing inputs and pose triggers then confirmed four actual
shots from five trigger requests. The guest applied 11, 10, 9 and 8 on
the confirmation ticks (394, 414, 433 and 447). Native inventory at 435
and 447 agreed. The reload after the last shot finished at 12/60.

With left dominance configured, 50 ms receive delay and 2 percent loss,
the test sent each confirmation twice and zeroed the first sample to
exercise the legacy format. Four unique confirmations reached the guest,
the first haptic-only and three applying counts. Both peers reached 750
with 25 two-player samples each and the same final 12/60 pistol. Five
paired input/pose cases passed. No WAN, physical headset, pixel-level UI
or separate older executable claim.

## Co-op rifle convergence and VR melee

A30 Win64 headless LAN, one PC, seeds 7/13. Temporary native traces on
the f8b7a17e67 source showed the remote rifle getting the host's 55-round
post-shot count before simulating its fifth shot. It fell to 54 until the
next refresh at local tick 485. Comparing clocks alone failed when both
were at 462 but replay was still one tick behind. Applying unchanged
remote loadouts at the next local post-simulation step left 55 on both
peers, and the later refresh applied 55 to 55. No change to wire data.

Injected guest melee and VR trigger/reload inputs in the same sequence.
Before, a shot with 19 melee ticks remaining spent a fourth pistol round.
After, only the three pre-melee shots spent ammunition. Reload input with
14 melee ticks remaining completed once, 9/64 to 12/61 on both peers.
Also checked with guest receive latency set to 50 ms and loss to 2 percent.
Both runs reached 750 with 25 two-player samples per peer. The unimpaired
guest still showed 10 instead of 9 pistol rounds at 435, converging by
450. No claim of identical intermediate frames, WAN or physical tracking.
49 inventory, ownership, prediction and recovery harness cases passed.

## Host-authoritative guest pistol reload

Win64 f8b7a17e67 with temporary pose injection and direct magazine traces
on both peers. A30 local headless co-op, seeds 7/13, 25 two-player samples
on each peer to tick 750. The guest sent second-hand trigger pressure at
394, 414 and 433, then VR_RELOAD at 465. The paired hp pistol e4bb024c
matched on all 17 direct readings at 15-tick intervals from 390 through
630. Loaded/reserve went 12/64, 11/64, 10/64, 9/64, then 12/61 at 540.
The native host spent three rounds and moved three from reserve once.
The pose injector supplied the inputs after controller mapping. This does
not establish physical reload gestures, WAN or general inventory parity.
The other player's rifle differed by one round at 480 and agreed at 510.

## OpenXR interaction priority

With Grip to Equip and world interactions enabled together, the native
input harness reproduced a draw on the same squeeze as a vehicle seat
(Hold) or device (Toggle). It also reproduced a 0.72 weapon reach becoming
an action on a different weapon or device at full pressure. The four
regressions now pass, including fresh grips after release. 91 focused
input cases passed using synthetic poses. These exercise the emitted
native action flags, not headset comfort or actual seat entry.

## OpenXR toggle grip near a holster

The native input harness reproduced an unintended weapon cycle at both the
left hip and right shoulder. After drawing and releasing, squeezing to 0.72
stowed the weapon but continuing to 1.0 also drew the spare. Stowing or
dropping now disarms the holster draw until release. Both cases now require
a new squeeze and verify that it draws once. All 66 focused holster, grab,
toggle, grip and drop cases passed with synthetic input. Physical controller
feel remains unverified.

## Guest sidearm shot feedback

Win64 A30 co-op, two headless clients on one PC, seeds 7/13. A temporary
link supplied synthetic tracking, sent each host shot confirmation twice
and recorded calls instead of driving a controller. The guest retained
the pair for the first two confirmations and had released it before
the third arrived. Three native shots, six received messages, three
distinct ticks, two local pulse requests and no host pulses. Right
dominant used hand 0 at ticks 402 and 452. Left dominant with 50 ms
configured receive delay and 2 percent loss used hand 1 at 405 and 455.
Both peers had 19 two-player samples through 570 in both runs. Six
focused controller tests passed. No physical vibration or WAN claim.

## Dual pistol placement and left-handed draw

A temporary Win64 A30 two-client link gave the guest the map's plasma
pistol (07ba) and human pistol (0731) with zero conventional rounds on
the plasma weapon. At 0.700 avatar size the guest posed the primary
stowed and the second pistol drawn. On the host all 272 distinct pose
samples at the draw point contained both mounts. Across 554 submissions
the second root matched the offhand to six decimals, and the holstered
root stayed 0.244267 to 0.394742 world units from that hand. Both peers
had 19 two-player samples through tick 570, agreeing on pistol ammo at
480. Synthetic tracking, local PC, no pixel or WAN claim.

The first-person reflection harness failed on inherited primary culling
before the change. It exercises the draw block with a turned, translated
model root and child using native matrix math. Negative controls removed
the culling reset and the inverse root separately. Both were detected.
Physical through-lens visibility remains unverified.

## Co-op tracked sidearm model size

Two Win64 A30 clients on one PC with synthetic pose and avatar sizes,
seeds 7/13, 640x480, 30 FPS cap. On 25ceda81d4 the host trace sampled
34 guest pistol transforms at the stowed weapon draw path and showed a
0.700 body with a 1.000 weapon. After the change all 35 sampled transforms
had 0.700 for both. Reversing roles with a larger host produced 17/17
guest samples with body and weapon at 1.200. Both peers had 19 two-player
samples through at least tick 570 per run. The pose harness failed on
the smaller avatar before the change. 33 pairing and holster cases passed
afterward. These are model transforms, not through-lens or pixel checks.
Two simultaneously carried pistols still need visual acceptance.

## Co-op reload recovery with missing poses

Win64 A30, seeds 7/13, two headless clients on one PC. The temporary
link supplied magazine tracking at input, emptied the guest rifle at
host sample 280 and requested reload at 400-403. Against f706f41b36,
with 50 ms receive delay per peer and 2 percent configured datagram
loss, skipping guest poses at host ticks 313 and 314 started a host
reload by 315. The guest was still idle at 390. The new eject check
also failed at age two before the fix.

With local and remote magazine grace aligned, the same two missing
receives left both idle through 390 and reloading at 450. The receive
trace logged at least 26 host and one guest datagram drops. With firing
inhibited from 550 on the QA rifle, the peers went from 59 vs 58 loaded
at 510 to 55 each at 540, 570, 600, 660 and 720. Both reported reserve
60 at 660 and 180 at 720. All 26 samples per peer through 780 had both
players. The same transient one-round prediction difference and recovery
also occurred on unimpaired LAN. 39 focused harness cases passed,
including automatic fallback at age four. No physical headset or WAN.

## Co-op manual magazine timing

Two Win64 A30 LAN clients on one PC, seeds 7/13, 21 two-player
samples per peer through tick 630. Temporary QA link provided tracked
well state at player input, emptied the guest rifle on the host at
tick 280 and requested the normal reload at 400-403. With Manual Reload
off, both had 60 loaded and 60 spare by 390. With it on, both had
0/120 idle at 390 and 0/120 reloading at 450. Active fire showed 59
vs 58 loaded at 510, both with 60 spare. A separate isolated test
inhibited firing for this weapon in the temporary link. Both reached
60/60 by 510 and 120 total at 600. A pose-only fixture without local
input tracking allowed client prediction to reload early.

34 tracked reload cases and Delta session/random-input and C89 wire
checks passed. No physical headset, WAN or rendered animation claim.

## Remote trigger loss and Toggle Grip reach

Two headless Win64 A30 clients on one PC, seeds 7/13, primary slot 0.
A temporary link supplied the guest pistol trigger at ticks 402, 452 and
502 with no tracking samples for ticks 403-416 and 453-466. Both runs
reported two players in all 23 samples through tick 690. Before the fix
the host weapon update received positive pressure for 15 ticks (401-407,
451-457 and 501). Afterward it received three (402, 452 and 502). This
was repeated input, not 15 shots. Both peers reported the same pistol
totals of 76 at tick 360, 74 at 480 and 73 at 600. Primary totals differed
by one round at tick 600 in the second run, so this is not proof of
frame-identical inventories. No headset or WAN was involved.

New controller regressions first reproduced reaching past the pouch,
the foregrip and empty grip behavior in Toggle mode. The final harness
also exercised missing a slide then taking a full deliberate stroke,
and distinguished a fresh remote trigger from a stale reload. Hold
retains continuous reach. No change to the VRP1 packet layout.

## Co-op controller orientation and tracking loss

The independent support-hand cases failed for both dominant hands when
the aim and grip directions disagreed. On the shared axes path, both
matched the local controller pose including a 30-degree twist, fell back
to grip when aim was missing, and stopped sending sidearm trigger and
reload on lost aim. The original packet fields and hand positions remain.

Two Win64 A30 LAN clients (seeds 7/13, AMD Radeon integrated Vulkan,
640x480, cap 30) ran with synthetic tracked input in a temporary link.
Both had 24/24 two-player samples through tick 720. With grip direction
opposite aim and twist reversing every 60 ticks, 129 sampled left-hand
draws on the host and 50 on the guest had packed forward X 127 and up Y
+63 or -63. Removing the model rest rotation from the final hand matrix
gave forward and up dot products of 1.00000 with the decoded axes in all
samples. Includes local passes. The host saw slot 0 at tick 12 and the
guest saw slot 1 at tick 398. This verifies render matrices on one PC,
not physical controller fit, finger replication or WAN behavior.

## VR Toggle Grip and cooperative palm contact

Hold and Toggle controller cases passed on Windows. Toggle released the
physical squeeze before Switch, kept a level weapon, dropped once when
pointing down and did not redraw on the held button. The earlier 29
focused pose/contact checks included blocked, disabled and competitive
cases. They use controller input fixtures, not physical headsets.

A headless two-client Win64 A30 LAN session with World Grip enabled,
bots 7/13 and synthetic hand motion reported both players in all 26
samples per peer through tick 780. The guest requested a drop at tick
115. The host attached e4ba024b to the world. The temporary QA link
positioned that loose gun in the palm path once at tick 119. Native
item_accelerate changed X velocity by +0.039715 and +0.038043 at ticks
121 and 123, matching both requested impulses. The guest applied none.
Both peers showed one weapon at 120 and two by 240. This checks native
inventory and host contact, not guest visual interpolation or WAN play.

An earlier instrumented run forcing weapon slot zero exited with
0xc0000005 on the host after sample 660. No causal attribution from
that exit alone. One other attempt stopped at the commit safety limit.
With normal weapon selection and no item repositioning, a guest drop
at tick 445 succeeded. Both peers reported 31/31 two-player samples
through tick 930, with matching inventory at 480, 600 and 720. Open
palm checks continued to tick 930. No unexpected impulse occurred.

## VR grip and co-op tracking

The Windows OpenXR harness exercised hold and toggle, including a magazine
carried from pouch to well, latching the slide through a complete stroke,
the second squeeze to release, and keeping level Switch separate from
muzzle-down Drop. Grip to Equip, Grip Mode, Full Arms and Host Co-op Dual
saved, reopened and reset in an isolated native configuration. Menu bounds,
registered controls, compiled Spark catalog and Delta hello tests passed.

Two isolated Win64 clients ran stock levels\a30\a30 on one PC, AMD Radeon
integrated Vulkan at 640x480, cap 30, bots 7 and 13. QA substituted moving
controller and headset samples in a temporary link. The actual Delta hello,
player streams, host checks and render matrices ran on both peers. Both
reported two players in 30 of 30 samples through tick 900. The host drew
the guest in 44 sampled body passes and the guest drew the host in 20.
Native nodes 12, 17 and 18 were head, left hand and right hand. At host
sample tick 16 the guest hands reached 0.5869 and 0.5576 world units above
the feet. On the guest at tick 398 the host hands reached 0.5781 and
0.5303. All four matched the transmitted targets. One scripted guest drop
at tick 325 returned host success for e4ba024b, connected to the world.
The guest had e4bb024c selected by tick 360.

After five seconds of gameplay, host 726 frames averaged 29.90 FPS,
P95/P99 33.36/33.76 ms, worst 76.72 ms. Guest 752 frames averaged
30.00 FPS, P95/P99 33.35/33.60 ms, worst 34.50 ms. These are bounded
LAN checks with synthetic poses. Two physical headsets, grip comfort,
view alignment and Internet play remain unverified.

A later graphical check stopped automatically on Windows commit pressure.
Both clients exited. For the starting-weapon fix, a subsequent isolated
two-player headless a30 session kept primary slot 0 selected and supplied
the guest offhand trigger and reload via the negotiated pose message.
Host item e4cd0011 (hp) received 13 pressure samples at ticks 400-412.
The magazine held 10 at ticks 420 and 480, then 12 at tick 540 following
the reload request. Both peers reported two players 25/25 through tick
750. This checks host weapon simulation, not physical hand calibration.

## Mixed-height co-op, wearable equipment and touch

Two stock levels\a30\a30 LAN clients rendered with Vulkan on AMD Radeon
integrated graphics, 640x480 capped at 30, bot seeds 7 and 13. An isolated
instrumented Win64 link substituted settled floor references (host 1.68 m,
guest 1.04 m) for hardware and sampled the renderer's biped matrices.
The ordinary input, server ownership, state and pose paths ran unmodified.
Both peers reported two players in all 30 samples through tick 900.
Host local scale 0.8890 and guest local 0.5503 reached the other machine
as 0.90 and 0.55 respectively. Both remote matrix ratios matched. Samples
retained each native foot pivot. The instrumented files were disposable.

After the first five seconds on a30, host 724 frames averaged 29.94 FPS,
slowest 1% 22.63 FPS, P95/P99 33.459/33.762 ms, worst 68.543 ms.
Guest 756 frames averaged 30.00 FPS, slowest 1% 29.51 FPS,
P95/P99 33.384/33.809 ms, worst 34.116 ms. These are capped functional
measurements on a single PC, not a VR latency or internet play result.

Native harness checks exercised visor continuity during calibration, both
hips and shoulder spacing, authored and stock holster reach, short-player
reload through native magazine state, and independent loose-item sweeps.
A held weapon, rack gesture, lost grip or network client cannot push an
item with that hand. The compiled runtime and Spark settings checks passed.
The remaining hardware check is simultaneous headset fit and physical reach.

## PC VR head camera, co-op stature and readouts

Win64 incremental build on main. Native harness coverage includes 1.04 m
and 1.68 m steady eye samples, planted foot and visor positions, socket scaling, fixed
stature during a crouch, unchanged vehicle height, and controller and eye
floor endpoints at offsets from -20 through +60 cm. Native packet writer
and reader exercised all 16 size codes with the original three unit flag
bits, camouflage and deck data. Asymmetric binocular projections preserve
the marker anchor and match angular scale. The corner checks cover ammo,
health, center and desktop fallbacks. VR settings, layout, native catalog
and MCC marker regression checks passed.

Guarded Windows co-op on stock levels\a30\a30 used local system link,
bot inputs 7 and 13, and two null renderers after the graphical admission
guard reported contention. Both peers recorded 30 playing samples with two
players through tick 900, no parse errors. The earlier short name selected
levels\test\a30\a30 and yielded no samples. These are desktop compatibility
and simulated pose/packet checks. No headset, live mixed-size avatar pair,
online session or rendered performance result is claimed by this check.

## Win64 OpenXR input, visor and HUD

MSVC OpenXR harness on Windows, 229 cases plus two targeted holster
cases. Covers invalid samples and menu height, crouching while looking
down, jump edge and repeat suppression, STAGE floor for eyes and hands,
ejected magazine base, hold and release on charging handles, flick/throw,
wall and floor response, grip gating, reticle distance, asymmetric eyes,
waypoint anchor and scale, registered defaults and menu reachability.
Collision normals and tracking are simulated. Physical Index controller fit,
body and visor appearance, magazine mesh and in-headset legibility need
headset confirmation. The loose magazine is one visual per current weapon,
expires in five seconds and does not modify inventory or replication.

Installed 0ee247c6 verification before VR changes: AMD 1002:164e Wizard,
fresh application cache, same local eight-bot settings, 68/68 bundled
states submitted at load. Interval overlapping load 174.85 ms, subsequent
five-second maximum 18.26 ms. 590 intervals from second five to end of
sample, 60.00 FPS, low 1% 58.20, p95/p99 16.70/17.10 ms. Not VR timing.

## Win64 Wizard Vulkan entry and local armor

Installed e752e78d50, both executable names SHA-256
c04d70ba0379a99c8cbc181731d92a9116022485cd0af36a7a10410292e0bdce.
MegaWorld c0837526 / 3ebc17a6 and restored forest 941c55ae / 10ff8461
advanced in rendered installation checks. Eight bots, local Slayer, Recon,
AMD Radeon 1002:164e Vulkan 1280x720 capped at 60, tick 1080. Seconds
5-30 averaged 59.95 FPS, 48.61 low 1%, p95/p99/worst 16.82/17.61/27.61 ms.

Separate comparison on the same executable and match settings. Two fresh
application caches. Second supplied only Wizard's learned text keys. The
native loader submitted all 68 pipeline states before play. First interval
overlapping load 645.37 / 167.54 ms, then worst interval within five seconds
183.58 / 17.21 ms. Seconds 5-15 averaged 60.00 / 59.81 FPS, 47.07 / 42.49
low 1%, p99 17.43 / 17.14 ms, worst 26.55 / 48.60 ms. Driver caches left
intact. Different encounters, no sustained or total load-time gain claimed.
The stock list adds those measured keys only, with no driver binaries.

## Win64 local armor and OpenXR floor recovery

The normal-camera D3D11 Blood Gulch run at 1280x720 loaded 18 multiplayer
kills from a disposable copy of the test profile. Recon showed on the
animated cyborg head (node 12). OpenGL fitting exposed the original stock
armor channel C and the shield modifier. The temporary inspection angle
was removed before the normal-camera check. Gameplay settings at 1280x720
showed all four selectors, Defaults, OK and Cancel. The profile binding
is opt-in for offline QA with HALO_NETWORK_TEST_PROFILE and a separate
save root. No public play, account credit or remote cosmetics claimed.

20 focused OpenXR cases passed, including recovery after low STAGE startup,
interrupted tracking, floor alignment, manual recenter, crouch and swept
item contact. Nine service-record tests, the C match-view harness and two
Spark discovery checks passed. Custom geometry, live campaign credit,
complete body IK and physical headset acceptance remain open.

Before stock helmet geometry, Wizard local Slayer with eight bots on AMD
Radeon 1002:164e Vulkan, 1280x720, 60 cap, fresh application caches,
tick 1020 on both. Seconds 5-30, FPS / 1% low, p95 / p99 / worst ms.
7c44848f 54.86 / 33.41, 22.09 / 24.39 / 71.58. Profile-enabled development
58.48 / 32.96, 19.35 / 21.78 / 81.52. First frame intervals 586 / 681 ms,
subsequent entry maxima 197 / 135 ms. Encounters differed. This is not a
speedup claim, a deterministic comparison or final armor performance.

### Win64 game selection and runtime boundaries

Original Xbox Halo 2 build 02.09.27.09809, 4,659,544,064-byte XISO.
Select Game reported 15 campaign and 12 multiplayer headers. Full CLI
inspection read all 27 scenarios and 77 BSPs, rejected a truncated image
with exit 3, and retained independent MCC Zanzibar inspection. No disc
program was executed.

Guarded GL setup selected Halo 2 and supplied MCC Zanzibar through the
picker callback. Read 23,131 tags and one BSP. Back and Quit completed.
Offline reader checked Zanzibar 1/1 and Cairo Station 6/6 BSPs (10,132
tags). CE Blood Gulch, --mode=halo2 and --mode ARK returned exit 3.
Discovery catalog and both map report tests passed. No independent Halo 2
simulation, Stubbs gameplay or live lobby switch acceptance.

45 VR harness checks passed across crouch, legs, holster and grip.
Physical headset and item contact acceptance remain open. Earlier Wizard
take export stripped private events, retained 494 camera frames, 199 actor
snapshots and 493 PCM blocks, and replayed 494/494 frames. Spark's existing
reader parsed two tracks and 33 shots. No Spark audio import claim.


## Private HREC game audio, native record and playout

Development Win64 88c1d00753127efee57ad2fed0640499fab7084086eb9d54d3286e9110d14ba9,
Wizard, local Slayer, eight bots, OpenGL 640x480 capped at 30, SDL dummy
device with the real game mixer. Tick 840 reached. The 4,115,700-byte
private film contained 862 camera samples, 289 actor snapshots and 861
stereo packets (28.796 seconds of PCM). A fresh session with bots and
recording off loaded those same counts, played at 1x, paused at 147,
sought Home, resumed and closed review. Film SHA-256 stayed identical.
The existing audio probe captured final 48 kHz float stereo output.
Independent decoding and 2x interpolation of non-silent PCM windows in
the first 100 ticks found 94 exact 62-frame matches on BOTH plays.
Both clients exited normally. Peak desktop VRAM delta 168 MiB.

The mixer fixture exercised split callbacks, speed, pause, resumption
and a synthetic chat marker audible on the live bus but absent from the
private tap. Reader tests checked malformed and duplicate packets, and
the public filter mutation test caught leaked sound. Settings generation
and compiled Spark capability discovery passed. This is software audio
evidence, not physical listening, voice hardware or a Spark import claim.


## Regional HREC timeline and free-camera recall

Win64 Vulkan, 640x480, physical renderer, hidden local Slayer on installed
MegaWorld c0837526 / 3ebc17a6. This used a private camera bookmark and
ordinary Alt+M, Alt+N and forward input, leaving the live player in BSP 0.
At 30 FPS on 98eadfb9, the recording reopened with 608 camera samples,
204 actor snapshots and rendered BSP 12 on End, BSP 0 on Home.

At a 20 FPS capture limit the first timeline build recorded four apparent
position cuts during a single recall. After forcing zero observer transition
time on recall only, development executable
00fb00ce9fba94fb4d4201749b7e49caad8c273b5e45de614a9c5bca2c6e30f9
recorded the destination (45, 36.53, -20.13) immediately at tick 178.
The 502 camera samples contained 250 tick gaps but only two cuts, the
bookmark at frame 119 and entry to BSP 12 at frame 191. The fresh session
opened 251 snapshots. Forward and backward cut jumps followed by single
steps logged frames 192 and 120. A midpoint click selected the expected
frame 252, Home reached 1 and closing review returned to the live session.
Both processes exited normally. The HREC hash was unchanged. Desktop
VRAM peak delta was 389 MiB. Three native timing, cut and pose checks
passed. The tunnel had 156 empty snapshots, so this establishes camera
continuity and region filtering, not occupied vehicle or NPC transfer.


## Camera Review timing below simulation rate

Windows x64 790e00b61354828431d848f6392bf5cf291f75519559671578e8eb0d38e9ddda
on stock Blood Gulch, Vulkan 640x480, eight bots, capture cap 20 FPS.
The local match produced 494 camera samples spanning ticks 1–742 at 30 Hz.
At one frame per tick the old playback would cover 16.43 s instead of 24.70 s.
Independent HREC decoding found poses at all 247 gaps and 248 snapshots
containing 2,769 biped, 496 vehicle and 1,821 weapon samples.
At a 30 FPS cap with bots disabled, the same private file opened with 494
frames and 248 snapshots. The camera advanced from frame 1 to 21 at 1x in
one second and to 62 at 2x in the next. Playback at 4x paused at 299,
jumped to 494 and 1, resumed and returned to live gameplay. Sampled frames
showed moving players. Both processes exited normally and the file hash
was unchanged. Peak desktop VRAM delta was 333 MiB. The focused timing
harness covered fractional steps and explicit camera stops. This did not
exercise travel between regions or establish occupied vehicle fidelity.


## Private actor poses in Camera Review

Win64 development build 9aec40b57c4bfc7687c438b69d93201b7f55d42c242b712c646baab68216e9d8
on Wizard e782ad19071efa1c73f30be44feb6b7e073e15f00337e23d877a8e9776f2f3ad,
OpenGL 640x480 capped at 30. Local Slayer with eight bots reached tick 720
with player damage. The 1,030,426-byte private recording contained 249
snapshots, 2,941 biped and 1,770 held-weapon samples. Independent decoding
found changing node payloads for 36 distinct handle/model pairs.
Removing one byte from the disposable copy and reopening with bots disabled
recovered 724 camera frames and 243 snapshots at 30 Hz. Alt+P, playback,
2x and 4x, pause at 450, End, Home, resume and exit returned to live play
without modifying the interrupted copy. Captures showed recorded players
without the paused plasma weapon flares. Both sessions exited normally.
Earlier clean Wizard replay loaded 743 frames and all 249 snapshots.
The subsequent cut-gap change was tested in the native actor harness.
This covers local skeletal playback. It does not verify vehicle or NPC
playback across regions, historical audio, effects or dynamic shadows.


## Interrupted personal camera recording on stock Longest

Windows x64 candidate 528e6fa53af1bef73ca166e89d025ef2ba6fdb42954ce60b1aa94fb885de0b76
from a1581da3 plus this change. Stock Longest SHA-256
12977a4042ecb960cbe48ef936046a35c6754c18829ad2d17206b66ddd03864e.
Two sequential local Slayer launches, hidden OpenGL 640x480 capped at
30 FPS, dummy audio, guarded temporary stage. The prior custom-map lookup
failed to identify this stock cache. Using the stock cache resolver,
Record My Games plus Player View produced a 48,473-byte five-block HREC
from bot 7 through tick 660. Removed the last byte from this disposable
take. On the second launch, recording off, Alt+P recovered 598 poses
at 30 Hz. Alt+K played and paused at frame 61. Alt+End reached 598,
Alt+Home returned to 1 and Alt+K resumed. Alt+P exited review and
gameplay reached tick 420. Both processes exited 0. The interrupted
file had identical SHA-256 before and after review. Peak desktop VRAM
delta 161 MiB. Temporary files disposed.

The framing harness checks every truncation of the final raw end block,
clean completion, incomplete first block, trailing bytes, invalid end tick,
bad compression, unknown codec, read error, missing regional metadata and
wrong map hash. No claim of historical actors, audio, live regional replay
or recovery of missing data from the interrupted block.

## Packaged OpenRemix startup on a worker

Windows x64 candidate ebee5e50f9d83f2907833c991f9c12b77884d0f2816e1dc128967885217e8456
from 14c69462 plus this change. OpenRemix d3cfd526. Matched the 56-second
Blood Gulch runs below with separate disposable copies of the original
provider cache. The driver cache was left intact. Timing covers 1,800
frames between 10 and 40 seconds after first map frame, with entry and
first traced handoff reported separately.

| Mode | First map frame s | Entry ms | Handoff ms | FPS / 1% low | P95 / P99 / max ms | Peak RSS MiB | CPU s |
|---|---:|---:|---:|---:|---:|---:|---:|
| Path | 10.17 | 143.7 | 70.2 | 60 / 58.2 | 16.68 / 17.10 / 17.28 | 1525 | 28.4 |
| Direct rays | 10.05 | 147.4 | 73.2 | 60 / 58.0 | 16.74 / 17.16 / 17.51 | 1483 | 26.9 |

Both submitted the traced world before HUD with all 35 native lightmapped
sections and 15 masked materials. Desktop VRAM headroom dropped at most
936 MiB across both runs. Worst entry was previously 202.9 / 207.4 ms.
The largest frame is now the first map frame. Further hitches of 111.9 /
98.7 ms accompanied first scene submission. First traced command recording
took 54.6 / 59.5 ms. No claim of hitch-free entry or cold driver speedup.
The simulated startup lifetime check covers pending, success, failure,
thread allocation fallback, direct diagnostic startup and shutdown.

## Installed 55d7ce04 and direct ray tracing

Windows x64 Latest. Both program names matched SHA-256
b937a8f7079845efaabf1e4e23212e1c9f366d87084b46d02496e3fe705f8650.
The installer verified the staged runtime against c0837526 / 3ebc17a6 and
941c55ae / 10ff8461 through 30-second rendered load and simulation checks.
The installed provider matched d3cfd526 below. Previous and config hashes
were unchanged. Installed packages and their sidecars passed readback.

Direct ray tracing used isolated copies of the exact build and provider
above. Same Blood Gulch workload and sampling window as the path run below.
Both runs composited the traced BSP before HUD, applied 15 reflection masks
and kept native irradiance for 35/35 sections. The first run spent 19.78 s
preparing pipelines with Classic visible, so the 30-second window includes
both rendering paths. The second run had all 30 hits and no cache rewrite.
Peak desktop VRAM headroom reduction over the pair was 933 MiB.

| Cache | First map frame s | Entry ms | Handoff ms | FPS / 1% low | P95 / P99 / max ms | Peak RSS MiB | CPU s |
|---|---:|---:|---:|---:|---:|---:|---:|
| Prior provider cache | 10.35 | 207.4 | 67.9 | 59.90 / 47.2 | 16.68 / 17.11 / 67.87 | 4936 | 211.5 |
| Repeat | 10.10 | 206.5 | 38.8 | 59.95 / 52.9 | 16.67 / 17.00 / 41.46 | 1252 | 24.6 |

Repeat preparation took 488 ms. The first-use CPU and RAM cost, initial
provider startup, command recording at handoff and a later 41.5 ms frame
remain unresolved. Temporary runs were retired after measurement.

## Vulkan pipeline cache and environment gloss

Windows x64 5c2fc20d, Blood Gulch local Slayer bot 7, Vulkan path tracing at
640x480 native, two samples per pixel, 60 FPS cap. Matched 56-second runs
with temporary copies of Latest's 161,064,389-byte provider cache. The
repeat reused the first candidate's updated cache. These are application
cache observations only. OS and GPU driver caches were left intact.
Metrics cover seconds 10–40 after the first map frame, 1,800 frames per row.
Entry is the worst frame during the first four seconds. The separate
handoff column captures the frame that first composited the traced BSP.

| Provider | First map frame s | Entry ms | Handoff ms | FPS / 1% low | P95 / P99 / max ms | Peak RSS MiB | CPU s |
|---|---:|---:|---:|---:|---:|---:|---:|
| Prior 08ae81ce | 10.25 | 511.2 | 42.3 | 60 / 57.9 | 16.68 / 17.13 / 17.65 | 1407 | 27.3 |
| d3cfd526 first | 10.34 | 202.9 | 44.5 | 60 / 58.0 | 16.68 / 17.13 / 17.61 | 1540 | 29.1 |
| d3cfd526 repeat | 10.26 | 200.3 | 36.5 | 60 / 56.4 | 16.67 / 16.94 / 28.89 | 1288 | 23.4 |

OpenRemix 13c3a100 plus local patches through 0011, provider SHA-256
d3cfd526259e727fd38b4b1277ab68aaa60e901a6b84de6d743ab52a57b53959.
The trace composited before HUD with 15 masked materials and native irradiance
on 35/35 opaque sections. First preparation took 2921 ms with four cache
hits, repeat 537 ms with 39 hits and no rewrite of the 195,032,798-byte
cache. Combined desktop VRAM headroom dropped by at most 981 MiB.
The earlier 29dde1ba layered provider took 4939 ms on repeat with 26 hits
and a 588 ms entry frame. Provider preparation runs while Classic is visible.
Entry, first traced recording and one 28.9 ms gameplay frame remain open.
The OpenRemix tests/runtime/pipelines.cpp CPU Vulkan test passed against
the rebuilt pipeline library including cache validation and shutdown.

## Standing calibration, Firefight passenger retention and HREC errors — d8839a80e3

Windows x64 SHA-256 4110be759255c9ec015878325e8434ddcc77fdfa23c21ac1bd7fd2b4b4ed4a3e.
Paired private loopback host, Blood Gulch Slayer, bot 7, OpenXR/Vulkan,
audio off, recording local view, 5 s scheduled start, separate app caches.
Driver caches were not purged. One sample each. Both sessions saw STAGE
but neither logged first stereo submission. No headset performance claim.
Raw data in playtest-data/hrec-visor-1797723478. Use CSV frame rows and
4–20 s from the first Blood Gulch frame. The JSON summary uses the earlier
loaded marker. Neither marker proves when input became playable.

| Runtime | Launch to first map frame | Entry worst ms | FPS / low 1% | P95 / P99 / worst ms | Peak RSS MiB |
| --- | --- | --- | --- | --- | --- |
| 623cf181 | 10.384 s | 159.126 | 89.55 / 77.92 | 11.629 / 12.025 / 19.848 | 808.4 |
| d8839a80 | 10.381 s | 183.344 | 89.50 / 80.12 | 11.721 / 12.138 / 13.434 | 819.8 |

Desktop VRAM headroom fell by up to 1048 MiB across both runs. This is
system-wide. The entry spike remains open.

The bundled viewer's parse and sampleIndex functions read the candidate's
815 frames, 45 object tracks and 815 poses. Seek indices were 0, 569, 162,
814. Dropping the last three bytes in memory retained 601 frames without
an end record. No visual or historical audio acceptance. Fault injection
covered failed header and final block flush and idempotent public close.
A full Firefight roster kept the dead passenger when a carrier produced
a new child and allowed reuse after detachment. Removing this guard failed
the test. A live authored aircraft route remains unverified.
Set Height was exercised with synthetic paired eye poses, including held
input and a rejected floor sample. Physical standing and crouch remain open.


## Firefight arrivals, recorded vehicle controls and Vulkan textures — cc8e716af3

Latest Win64 primary and compatibility files both SHA-256
8a9b57eb944e12f750c4a37a01a422b4c399026c854d2f6fa5860c15a8bec059.
Updater passed rendered load and advancing simulation on pinned MegaWorld
Extraction and both Zombie packages. Config and Previous executable hashes
unchanged. Local bot sessions used a headless host and AMD integrated
Vulkan guest at 1280x720 capped 60, seeds 7/9, audio disabled.

* B40 0a7b26d6, playtest-data/airlift-b40-strict-1797702275 on 821a911643.
  Required with Grunts reported Spirit route unavailable and suggested
  Auto or another map before spawning. No authored aircraft flight tested.
* airlift-b40-auto-1797702541 on cc8e716af3. Auto, Grunts, initial 2,
  growth 1, active limit 2, 1 second interval, 50 points per kill.
  Host won at 250 after two waves and restarted. Both peers had 2 and 3
  kills at tick 2460. The checker rejected duplicate ticks across restart.
  Comparing the first match up to the second actors tick zero passed
  105 snapshots / 1004 comparisons, 5 shared deaths, maximum 0.352 world
  units. Guest map seconds 45–77, 1920 frames, 60 FPS, 59.74 slowest 1%
  reciprocal mean, P95/P99/worst 16.671/16.679/17.503 ms. Host options set
  through config overrides. Generated controls and help tested separately.
* OpenCE bnunu b05758da89 recorded vehicle controls and release tests
  passed including a repeated BSP reset. No visual rotor or WAN claim.
  Native simulated tests covered occupied craft, missing recordings, dead
  passengers, empty drop cleanup and mounted player avoidance. Hostile UNSC
  selection requires hostile human actors on the map.
* Restored forest tail-match-zombie_apocalypse_restored-1797701613
  (f0b8afb7c3) vs prior ec17de968e motion-check run ending 1797701046.
  Same QA settings, fresh game folders, no driver cache purge. Entry batch
  106 textures / 33 allocations / 16.9 ms to 107 / 32 / 9.3 ms.
  First map frame from logged start 10.624 to 10.477 s. First 40 seconds
  including postmatch 59.92 to 59.96 FPS, 1% low 51.58 to 55.91,
  P99 16.709 to 16.681 ms, worst 40.301 to 30.888 ms. Both peers ended
  15–6 at tick 780, 2648 actor comparisons passed. Different match length
  and driver variability preclude a general speedup claim.

## Forest end-of-match and MCC audio loading — ec17de968e

Latest Win64 forerunner.exe and halo.exe both match the tested binary
73f40fed3aee851e8f5d664efa4b73940d66a374b4b086481b61c015afb6f8af.
Two local bots (7,9), restored 941c55ae / 10ff8461, Slayer to 15,
null host, AMD Radeon integrated Vulkan guest 1280x720 capped 60, dummy
audio, private fresh profiles, both recording, no driver cache purge.
Runs in playtest-data/motion-check-zombie_apocalypse_restored-*
ending 1797700566 (4e6a51af58) and 1797701046 (ec17de968e).

| Build | First map frame from initial log (s) | First 40 s FPS | Slowest 1% FPS | P95/P99 ms | Worst ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| Before audio change | 10.557 | 59.96 | 54.63 | 16.671/16.701 | 30.102 |
| Installed | 10.624 | 59.92 | 51.58 | 16.672/16.709 | 40.301 |

Slowest 1% uses reciprocal mean frame time. These windows include
post-match frames. Both active 1–30 s slices averaged 60 FPS. No measured
speedup. The installed guest converted 852 permutations (39,912,660 ADPCM
bytes). No count of external passthrough hits or audible playback claim.
OpenCE chestahh d16b99f1c7 supplied the byte-weighted progress algorithm.

Both peers reached the limit at tick 1050 and reported 15–12 at tick
1200. 81 paired snapshots, 3281 unit comparisons, 32 common movers, 29
common damaged and dead, maximum distance 0.278 world units. No attachment
mismatches. Corpse health compared by death status. Native motion and
BSP boundary tests cover the timestamp rule independently of random
blasts. No WAN, live region crossing or all-variant completion claim.
Updater verified the three pinned packages through rendered load and
simulation. Previous binary and current config hashes were unchanged.

## Guest HREC through Solo Camera Review and Spark — 5dd9e94c90

Win64 SHA-256 29009b2d371dfa6a8a1012b5f336880acc1083c4158458467be6a3a44b8d9ac8.
Host and client bots on one Windows PC, seeds 7/9, original forest 941c55ae /
10ff8461. Headless host and AMD integrated Radeon Vulkan guest 1280x720,
60 FPS cap, dummy audio. Fresh QA folders, no driver cache purge.
Both had Record My Games and Player View enabled via config environment.
Menu generation, update control, private camera filter, cut navigation,
native authoring discovery and raw versus framed identity checks passed.
No manual settings save/reset or Internet session claim.

Baseline bd00b5b09c (run suffix 1797699270) and updated 5dd9e94c90
(1797699748), measured from the first forest-labelled frame for 10 s.
Guest average 57.79 to 59.69 FPS, slowest 1% converted to 12.55 to
38.07 FPS. P95 16.67 both, P99 16.90 to 17.17, P99.9/max 340.17 to
44.92 ms. The 340.3 ms loop spent 334.9 ms in simulation. The loaded
map now reuses the existing MCC fingerprint pass to prepare the raw HREC
identity. Guest map start to first view 388.6 to 72.6 ms. First logged
frame to first forest interval 10.396 to 10.872 s. Resource/identity
154 to 1197 ms, geometry 846 to 81 ms and audio 1736 to 1808 ms.
These are individual observations, not a total launch speedup.

Before, actor e3750102 exceeded the position threshold at ticks 420–450.
After, 31 paired snapshots, 1233 comparisons, max difference 0.326,
34 common movers, ten damaged and six dead. No sustained drift in the
second run. This does not close intermittent motion drift.
The first timed exit omitted HREC end. The corrected client exited 0
and emitted 452 increasing poses with matching SHA-256 and end record.
Across launches Solo loaded all 452 frames at 30 Hz via Alt+P, Alt+K
played then paused at frame 60, Alt+P returned to play through tick 240
(review run 1797699792). Spark src/hrecTake.ts read 452 poses and
produced 58 shots from this exact file. No historical actor/audio replay.

## PC local recording and Delta refresh — ebb3572cde

Latest Windows x64 forerunner.exe and halo.exe SHA-256
4319d15caf6be30ee85e23b2606010dae44f98d4bc7e17b37df5aa145738b993.
Latest/Update Latest.bat succeeded from that folder. Rendered startup and
simulation advanced on MegaWorld c0837526/3ebc17a6 and both Zombie pairs.
Post-install discovery confirmed all three. Previous/halo.exe and
Latest/config.toml hashes unchanged. No authenticated or public session.

- Four native Delta cases cover duplicate refresh, critical repeats,
  rotation and full packets. Eight flight checks cover native playback
  admission and simulated transfer phases. No live aircraft claim.
- Network Setup > Recordings exposes personal HREC and retention (2048 MB
  default). Menu generation and update wiring passed. Capture used config
  overrides, not interactive menu save or testing deletion of old files.
- 920bc6412a restored forest 941c55ae/10ff8461, local bot pair, match
  ended 15–9 on both at tick 1350. Actor comparator passed 104 snapshots,
  4690 comparisons, 63 common movers, 41 damaged, 37 deaths. Host stopped
  advancing at postgame and the harness used its bounded timeout.
- Same revision, AMD Radeon integrated Vulkan 1280x720 guest, 60 cap,
  headless host. Forest seconds 5–40 from first map-labelled interval,
  2098 frames, 59.94 FPS, slowest 1% mean converted to 53.78 FPS,
  P95/P99/P99.9/max 16.67/16.68/16.77/49.31 ms. Entry 337.02 ms.
  Paired entry diagnostics on same seeds, first 10 map-labelled seconds,
  fresh then reused app cache (no driver purge), 57.93/58.04 FPS,
  12.81/13.14 slowest 1%, P95 16.67 both, P99 16.73/19.74 ms,
  P99.9 and max 351.73/334.54 ms. View ready tick 3 at 394.1/377.4 ms,
  host wait 28.5/23.8 ms. Unresolved. No optimization claim.
- Enhanced kit 4f916e2b/710d7ada requires a multiplayer lobby map in
  isolated staging. Included stock Carousel and verified actual kit load.
  920bc6412a crashed in recording_score at the team score callback.
  ebb3572cde same co-op pair reached tick 1080 on both, 74 common
  snapshots, 3 common damaged and dead, host 1 mover vs guest 2,
  max position delta 0.12445. HREC files 50321 and 49679 bytes.
  Regression test covers absent engine, absent callback and competitive
  scores. Complete playback, longer movement and online acceptance open.

## PC video controls and AMD Vulkan replay — 6089b3bedd

Windows x64 SHA-256 81743f3c813e6bed808897d56a17b2b9880c1c043185f5f2b8fbfddd809f66a4.
Video Settings → Frame Rate exposes Frames in Flight, Prepare Shaders and
OpenGL Cache. Restart after changing those controls. Menus & Display exposes
Network Latency, Skip Intro and CRT Filter. Both menu layouts use the same
setting keys. The configuration harness exercises edits and restoration of
all six defaults using the native writer in memory. Menu generation, page
bounds, independent VR row spacing and latency-meter tests passed. No
interactive click-through or physical headset claim.

Guarded tools/bench.py replay on AMD Radeon Graphics 1002:164e (26.3.1),
1280x720 Vulkan, MSAA 2x, native scale, uncapped, hidden, audio off.
Blood Gulch, same 1800 ticks, 150 excluded for timing. Each used fresh
game caches with the system driver cache untouched. All tick hashes matched.
Private frame logs retained under playtest-data/pc-frame-c1a1/.

| Run | FPS | 1% low | P95 ms | P99 ms | Max ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| c1a1cd1f37 base1 | 300.69 | 160.70 | 4.32 | 5.61 | 13.48 |
| eeb35cc46d candidate1 | 298.25 | 154.58 | 4.33 | 5.71 | 16.96 |
| eeb35cc46d candidate2 | 299.44 | 163.43 | 4.33 | 5.57 | 8.25 |
| c1a1cd1f37 base2 | 301.07 | 162.74 | 4.31 | 5.61 | 8.21 |
| 6089b3bedd final | 301.02 | 163.82 | 4.29 | 5.59 | 7.77 |

Removed the renderer cache experiment after the reversed pair. No demonstrated
speedup. This workload does not establish cold BSP, network, VR or LT2 performance.

## SteamVR Blood Gulch and paired reload — ccc6634c0a

Windows x64 Latest/forerunner.exe and halo.exe SHA-256
b48363c2ea66245da64f0560a177812b2f96c0e65a3fe0f3c46cfab18bb6659b.
230 OpenXR input/render checks including both dominant hands, one reload
edge per local weapon, grip reservation and settings reachability. Two
Windows discovery checks passed. Installed MegaWorld, restored forest and
Enhanced each advanced simulation in the guarded updater.

Private timed local Blood Gulch Slayer, SteamVR, RTX 4070 Ti Vulkan,
1852×2056 per eye, STAGE, Valve Index profiles on both hands. Menu and
stereo layers submitted. No bot input. 178 samples through tick 5340,
50 distinct positions. Weapon 1dc ammunition 60 to 41 and 494 from 12
to 7. Grenade count fell from four to zero. Clean exit. Logs in
playtest-data/vive-ccc6634c-1797675754. The log cannot identify individual
gestures, confirm simultaneous fire, or establish visual comfort.

15,964 application frames over 179.01 s at 89.17 FPS including entry
(242.75 ms worst). From second five, 89.34 FPS, P95 11.742 ms, P99
12.224 ms, worst 55.351 ms at 129.66 s. Two frames exceeded 33 ms
in this window. No compositor timing or cause attribution. Networked dual
fire remains unsupported. No Quest or mixed peer claim.

## Survival carrier scoring and host target — 1397706601

Windows x64 SHA-256
9e0f50cbadf56d12afcab530a23894db09a74cf2c6fa1c2ba693fbb3a4fb0121.
Restored forest 941c55ae / 10ff8461. Host setup reuses Slayer's Kills to Win
row in Survival Player Options. The compiled option handler round-tripped
all eleven choices and protected the hidden value outside Survival. Focused
native credit and drop checks covered the original rules, Evolved and both
Alpha variants, including overlapping script credit. No carrier or emitter
behavior change.

Guarded same-PC LAN, headless host and Vulkan AMD Radeon 1002:164e guest,
1280x720, 60 FPS cap, automated aim/fire, audio off. The network harness set
25 directly. Both continued past 15 and ended 22–25 with matching kills.
185 paired snapshots, 8,686 actor comparisons, 97 common live actors, 91
moving, 65 damaged and 64 deaths. Each peer observed 56 Standard, one
Evolved, one Alpha Shot and six Alpha deaths. Deaths include non-player
damage. The trace does not attribute each death to its attacker. No attachment
mismatches. Transient position differences peaked at 1.549 units. No sustained
divergence under the existing three-sample check.

Guest 5,532 frames over 92.19 s. Worst 34.605 ms at 0.11 s. After five
seconds 60.0 FPS, 59.34 FPS 1% low, P95 16.671 ms, P99 16.685 ms,
worst 19.016 ms. Host and guest peak working sets 406.5 and 1,045.5 MiB.
Evidence in playtest-data/za-variants-9e0f50cb-1797674387.
No interactive menu, public network, reconnect, audio or full Enhanced
gameplay claim from this run.

## Extraction overland arrival and debrief — 402d47fe9d

Windows x64 Latest/forerunner.exe and Latest/halo.exe SHA-256
576a1939595f7a829d59ed895f07aa2d3ac561afb9e01d12ae0a3f16eed3df31.
Native admission and simulation passed for c0837526 / 3ebc17a6 and both
installed Zombie Apocalypse pairs. No map or mode replacement.

Focused C cases covered both factions reaching field volumes without a
flight, overlapping BSP rejection, returning without activation, scoped
mission cues, resupply priority, objective revocation, guest Field Kit,
and report presentation. The two paid hover cases each ran two operations.
The UNSC host read the first report and selected one weapon through the
terminal. The Covenant guest opened the HUD report before redeployment.
First and second balances were 63 and 76, with one recovered weapon ID,
63 rounds at reissue and no repeated settlement after 60 ticks.

Seat, movement and objective inputs were controlled. These are native
logic results. The installed sidecar omits passenger fares and the cache
lacks gs_pelican_hover_home and gs_spirit_hover_home. No ordinary two-faction
flight completion or authenticated service restart was established here.

## Windows x64 d9b5387e1a — MegaWorld guest entry and local recovery checks

SHA-256 83bbbee998fbf7f136b9d04f49397050caf82abed3b70364a92af89deffceba0.
Integrated c0837526 / 3ebc17a6 available, automated Slayer on this cache,
headless host and rendered AMD 1002:164e guest, both on one PC. Same Vulkan
720p 60 FPS configuration as the forest runs. No Extraction, independent
residency, crossing, or sustained regional combat claim. Fresh game caches,
no driver cache manipulation. The candidate loaded 37 bundled programs and
submitted all 42 pipelines in both runs. No slow new pipeline logs in either.

The first frame interval began before the loaded marker in every run and
ended 5–6 ms after it. Show it separately. Entry uses intervals fully
within the first five seconds, >33 counts above 33.33 ms. Combat-window
columns use [5,30) even when the view is quiet. All four averaged 60.00 FPS
in that window. Folders in playtest-data. Times in ms, working set in MiB.

| Folder | First interval | Entry P99 | Entry max | >33 | 1% low FPS | P95 | P99 | Max | Peak guest |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| mw-guest-01739f45-1797672078 | 81.01 | 47.70 | 196.26 | 4 | 58.54 | 16.67 | 16.96 | 17.48 | 1399.6 |
| mw-capture-01739f45-1797672220 | 88.41 | 24.24 | 53.20 | 3 | 58.44 | 16.67 | 16.94 | 17.19 | 1399.1 |
| mw-prepared-83bbbee9-1797672331 | 83.92 | 16.93 | 119.11 | 2 | 58.09 | 16.67 | 17.09 | 17.50 | 1425.0 |
| mw-prepared-83bbbee9-1797672816 | 184.85 | 18.53 | 54.82 | 1 | 58.35 | 16.68 | 16.97 | 17.54 | 1444.7 |

Baseline 196.26 ms included 174.6 ms bgfx submit. Candidate 119.11 and
54.82 ms included 2.9 and 1.5 ms submit respectively. In both, 76 Vulkan
allocations requested 90.25 MiB in 77.0 and 20.6 ms respectively. Two
staging spill pages contributed 32 MiB. Entry and load latency remain
variable. No claim of faster time to first playable frame.

07dbcf681a extends the occupied aircraft fault case to Spirit. One failed
publish followed by recovery produced one banked item, one extraction and
one passenger completion. eb433447aa drives both Conquest zones through
capture, unlock, one held award and initial plus repeated network reads.
Both focused harness cases passed. The second uses simulated script writes.
No live Blue Breach, aircraft flight or authenticated restart inference.

## Windows x64 8a3deb36b6 — first-use forest pipelines and tracked holsters

Latest/forerunner.exe and Latest/halo.exe SHA-256
01739f45e7605c997ba06f2a044979015ae3c8965fc3980cf50afcee5e6907d7.
Updater checks loaded the three pinned packages and advanced simulation for
each. Previous/halo.exe and Latest/config.toml hashes were unchanged.

Same restored forest map, hardware, loopback topology, 60 FPS cap, inputs
and timing windows as below. Both guests started with empty game caches.
Match events varied and driver caches were left alone. Folders in playtest-data.

| Folder | Map s | Entry ms | FPS | 1% low | P95 ms | P99 ms | Worst ms | Peak guest MiB | Score |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| za-recipes-839f3971-1797671196 | 55.51 | 35.97 | 60.00 | 56.77 | 16.68 | 17.12 | 20.78 | 1052.9 | 11–15 |
| za-bundled-01739f45-1797671834 | 56.36 | 35.01 | 60.00 | 56.84 | 16.68 | 16.98 | 23.49 | 1030.0 | 14–15 |

The first run supplied 55 programs and 83 graphics states. The canonical
stock.keys writer renumbered the shared pixel table. All existing map sets
compared equal after decoding. The new guest made all 55 programs in 0.2 s
and submitted all 83 listed pipelines at load with zero local keys. Entry
still included 25.2 ms present. From 5 s to end, P99 was 17.04 ms, max
38.71 ms at 55.08 s (32.8 ms outside tick/render/throttle/present).
No driver-cold speedup or general stall resolution established.

Before, actor comparison failed on moving bodies e36000ed and e3760103
after blast deaths, peak difference 3.225 units. The motion regression
models a batch two ticks ahead and verifies normal resume and late arrival.
The exact incoming packet timing was not captured. After, required-damage
comparison passed 5,193 units across 115 snapshots, maximum 0.798 units,
43 shared deaths. One match cannot establish rare drift is eliminated.

25 OpenXR holster cases passed with checks for both eye passes, disabled
desktop path, tracked side, authored sockets and paired suppression.
Two Windows discovery checks passed. No physical fit or networked dual
wielding claim.

## Rendered Radeon forest combat on 0eb0b5fae3

The build copy matched Latest/forerunner.exe (839f3971, full SHA below).
Restored 941c55ae / 10ff8461, one headless host and one rendered guest
on loopback. Automated aim and fire, audio output disabled, hidden
1280x720 window, 60 FPS limit, vsync off. Each guest log confirmed
Vulkan on AMD Radeon(TM) Graphics 1002:164e, driver 26.3.1. No system
or driver cache changes. Driver caches may warm across launches.

Guest map frames only. Entry maximum covers [0,5) seconds. FPS, slowest
1% mean frame duration inverted, percentiles and worst cover [5,30)
seconds as in the older Radeon forest profile. All medians were 16.67 ms.
Including later frames through match end did not raise any combat maximum.
Peak guest working set is in MiB. Output folders are under playtest-data.

| Folder | Map s | Entry ms | FPS | 1% low | P95 ms | P99 ms | Worst ms | Peak MiB | Score | Actor comparisons |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- | ---: |
| za-radeon-839f3971-1797670753 | 57.76 | 35.47 | 59.65 | 35.55 | 16.70 | 17.10 | 119.98 | 1073.2 | 14–15 | 5345 |
| za-radeon-839f3971-1797670845 | 55.44 | 38.38 | 60.00 | 57.24 | 16.69 | 17.11 | 21.03 | 1028.0 | 13–15 | 5102 |
| za-cache-1797670948-empty | 64.45 | 46.93 | 60.00 | 58.07 | 16.68 | 17.10 | 17.58 | 1002.7 | 15–12 | 5990 |
| za-cache-1797670948-reuse | 51.21 | 27.96 | 60.00 | 57.56 | 16.72 | 17.12 | 18.82 | 1036.1 | 14–15 | 4634 |

The first three guest game caches started empty. The last inherited 178
files (2,417,757 bytes) from the third and submitted 70/70 listed forest
pipelines, with 58/58 learned shader programs prepared. No controlled
driver-cold or code speedup claim. Combat and visible effects varied.

The first match had two combat frames over 33.33 ms. At 15.4 s the
119.98 ms frame included 116.5 ms Vulkan command recording, with
new graphics pipeline times of 69.9, 22.6 and 19.9 ms. At 25.9 s
the 60.4 ms hitch included 55.3 ms recording. No other match had a
combat frame over 33.33 ms. The separate MCC loading stage around
mcc_audio_prepare took 1679, 1691, 1700 and 1700 ms respectively.
Desktop NVIDIA headroom is not a Radeon allocation measurement.

Host and guest agreed on final scores in every match. Actor checker
with required damage passed all four runs at existing tolerances.
Maximum position differences were 1.504, 1.449, 0.713 and 0.685 units.
The first two had transient deviations above one unit, without meeting
the three-sample persistence criterion. No public or WAN test.


## Survival, Firefight and Forge on Windows x64 0eb0b5fae3

Executable SHA-256 839f39718158257d325a435b538ce2a51709653eb00ab97f455769539b2fa823.
All combat runs here used a headless host and guest on one PC with automated
aim and fire. No WAN, visual frame pacing or headset result is implied.

* Original forest 941c55ae / 10ff8461. Before the timing fix,
  playtest-data/za-credit-4fc168c1-1797659753 ended 15–11. One dead AI
  exceeded the unchanged position tolerance for three samples.
  za-credit-d1fb7729-1797660475 traced host tick 495 arriving at guest
  tick 494 for e36300f0. The guest advanced the end pose again from
  Y -157.3420 to -158.7924. The focused C regression applies the native
  admission and motion guard to this sample and checks late packets,
  handle reuse, removal and player exclusion.
* After the fix, za-credit-839f3971-1797660726 finished 15–9, passing
  75 snapshots and 3,038 unit comparisons, with no high-speed case.
  za-fast-839f3971-1797661138 sampled every three ticks and finished
  15–9 on both peers. The unchanged checker with required damage passed
  522 snapshots and 23,719 unit comparisons. Of 67 shared live actors,
  61 moved, 38 took damage and 34 died. Worst position delta 0.803.
  All 16 dead-body samples moving over one unit per tick averaged over
  three ticks matched exactly at logged precision. Peak working sets
  310.7 MiB host and 307.6 MiB guest. AI deaths include nonplayer causes.
* B40 0a7b26d6, ff-queued-839f3971-1797660975, including stock Carousel
  for the lobby. Two waves with one then two enemies, one active at a
  time and five seconds between spawns. The host logged one active and
  one incoming, ammunition resupply, three kills at 75 points, and
  victory at 225. Both peers shared three deaths. The actor checker
  passed 690 comparisons over 88 snapshots. Peak working sets 190.0
  and 178.6 MiB. The guest's displayed message was not visually checked.
* The Forge editor harness ran the Spark palette round trip and checked
  one roster query per scenery search, including a newly joined guest.
  A 64-actor Survival fixture verified one variant lookup per identical
  run and all 64 pursuit calls. These are operation counts. Rendered
  performance and interactive multiplayer Forge still need measurement.

Latest smoke used native simulation without rendering at 100% GPU load.
All three installed pairs below passed on this executable as well.

## Installed Windows x64 e46704bfcf

Latest/forerunner.exe and Latest/halo.exe both read back as
faaf468384e6c9acc2094f8b562b4f8a62249873f741de71ffda7d791ebdf37e.
The primary reported e46704bf. Native admission after installation matched
the approved pairs below. The identical staged binary rendered in a hidden
window, advanced simulation and exited zero on each. Elapsed seconds are
whole check durations, including the 30-second test interval.

| Installed package | Cache SHA-256 | Mode SHA-256 | Native family | Seconds |
| --- | --- | --- | --- | ---: |
| megaworld_19_extraction_supply | c0837526cf79f22fd590c6afde2f0e59b1fae4f4087bc84404d52613e27f5400 | 3ebc17a64c9e6f03452f1688ed9b8430cef43c3633c50b4542ea0bd9a027e707 | extraction | 30.94 |
| zombie_apocalypse_restored | 941c55ae6bee6bfd506c1b40bce25aee59b347e5b3e03f6214162d92f8d037ff | 10ff846165eddfdb0e2564c1fceb983817e27448d07bad6488df2315ae9aa043 | zombieSurvival | 30.92 |
| zombie_apocalypse_enhanced_kit | 4f916e2bb1b63189ac8d063f3cb31a6a6ea9426159de66dc36bca730a26f56bf | 710d7ada82655b1e1c418c2d7bce9d347167b6e2c8887459b0b2ad323d561398 | firefight | 30.97 |

Desktop free VRAM fell by at most 604 MiB during these checks. No frame
profile or mission completion was inferred. Latest/config.toml and
Previous/halo.exe hashes remained unchanged. No managed game process,
promotion folder or shared lock remained. Five Windows process tests
covered tree cleanup, failed assignment, timeout and pressure. Two
replacement tests covered recovery and both executable names. Seven
discovery and staged content checks passed. Executable-only rollback
now avoids two hash passes over 3,068,161,166 bytes of unaffected maps.
That build required manual rollback inspection after hard interruption.
See the later Windows executable recovery checks above.

Spark 5621f9a7 reported Blue breach cache 923df251 / mode e0d932fa on
older runtime 792f7326. Both local peers reached tick 570 with 19 samples
each. Individual hill times cannot establish objective awards. The new
native Conquest harness verified one Blue award and red/blue tickets
99/100 on a held signal. Use the host lock and award trace plus both
peers' ticket counts on the next changed export. Live ownership change,
unlock and ticket agreement remain open.

## Forge palette, editor layout interchange and regional camera review

The test in tools/harness/tests/test_forge_editor.py imports the actual
Spark src/forgeHmv.ts exporter and sourceZip.ts checksum code. The HMV
module SHA-256 was 6e8a82ff702ba381226fbd9828377662b31bf7395e597e1e648afeffc74590ba.
The stock Battle Creek header supplies the base identity. Spark created
an overshield, duplicated it, rotated the copy and set Fixed and Phased.
The production C layout codec decoded and rewrote the result. Spark
reopened both records and compared their properties. The same test
loaded the retained B30 Spark Live 13 readback, moved shaft_box_7 by
-0.125 on X through the editor writer, checked the position-only delta
and round-tripped the request. Both passed. This verifies editor code
and file exchange, without exercising the viewport or a new live session.

Native harness checks covered a 300-entry catalog with the only eligible
match at index 299, guest denial, separator matching, signed grid snapping
and fine yaw with undo and redo. Vehicle collision checks remain active.
Mouse placement, preview alignment and cooperative editing in the new
client still need interactive verification.

The retained regional-camera-review-verified HREC had 2020 camera
poses with corresponding region bindings across BSPs 0 and 12. The
boundary at zero-based index 1430 supplied the forward and backward
cut navigation regression. The 184 object blocks and 2750 player pose
blocks matched the published record widths. Camera-only review still
lacks historical scene reconstruction and synchronized recorded audio.

## OpenXR sidearm and grip driving

Windows x64 client SHA-256
792f73264025c25b83bd8924b96c636188ce4b29f290dc55a4fb448d1becbe70.

Settings > Virtual Reality > Hands > Dual Wield (Local) defaults on.
With a supported second sidearm in inventory, hold the free grip away
from the foregrip and press Switch with the trigger released. Repeat
to stow. The support trigger fires the second weapon in local play.
Multiplayer keeps native single-weapon input.

Settings > Virtual Reality > Tracking > Grip Steering and Push / Pull
Throttle both default off. Enable both, take the jeep or scout driver
seat, release and squeeze both grips to center. Push forward or pull
back together, starting beyond 3 cm and reaching full travel at 15 cm.
Release either grip to reset. Stick movement takes priority. Seated
look adjustments are under Hands > Controller Fit.

The input and rendering harnesses passed 229 cases. The added menu
check found all 88 registered VR settings reachable with load handlers
and defaults. The extended steering case passed room rotation, tracking
loss and option changes while holding both grips. These are software
checks. Physical fit, controller feedback, headset legibility and
independent machine interoperability still require live testing.

## Windows dedicated play, reconnect and AI scheduling

Private Windows x64 client and built-in --server SHA-256
`24db183e21aed8a04a6cf9cd3a90df1328d676f6079cc2fed146f426979ab599`.
Blood Gulch Slayer, stock cache
`50fe52406f075d975e24100a65b26ff696458023dd3509878953052ab0ef858f`.
Headless loopback, public listing and internet play disabled. Two automated
clients, four virtual controllers each, one computer. No visual viewport,
physical audio or independent network acceptance.

* Before the name fix, `playtest-data/dedicated-19ce80db-1797654729`
  reported eight players but omitted slot 6 from join and leave events.
* In `playtest-data/dedicated-24db183e-1797655188`, four players started
  the game. Slots 4 through 7 joined during play, the second client was
  stopped, then the same profile and address returned after the configured
  timeout interval. The server logged all four leaves and all four rejoins
  at the same slots on machine 2. One match, tick 1410 on the first
  client, clean server quit. Same-tick samples with eight living players
  had maximum positional differences 0.113 before disconnect (6 pairs)
  and 0.159 after returning (9 pairs), in world units. Peak server
  working set sampled at phase boundaries was 156.2 MiB.
* Standalone server `7fccc2fcdaeaa175b4efc3092f54ab5ea88a97134b4ec2b3c458cba7134707b2`
  used HALO_DEDICATED with a one-line playlist (`bloodgulch slayer`),
  HALO_DEDICATED_PUBLIC=false and HALO_NET_ONLINE=false. The default
  minimum of one with a 65-second start deadline reached gameplay. The
  earlier four-player minimum run hit its 30-second deadline in the lobby.
  `playtest-data/dedicated-7fccc2fc-1797655301/server-debug.txt` logs
  machine 2 joining at ticks 245 and 1126 with a full object snapshot
  both times, advertised version 45, client HELLO 44 and Delta capability
  exchange. Both clients used this same Windows build. Six paired samples
  before departure and nine on return contained eight living players with
  maximum differences 0.0982 and 0.1069 units respectively. Server peak
  working set 163.9 MiB. QA stopped this server after the return.
* Production send-period calculation isolated in a 32-bit Windows native
  test, Clang -O1, 128 actor positions by 600 ticks, one origin per
  simulated machine, sparse shuffled IDs. For 8, 32, 128 machine entries,
  elapsed ms went from 4/29/385 to 1/7/28. Period sums stayed
  1912800/7075800/26470800. Single runs measure the lookup workload
  only. The 128-entry name and lookup checks are synthetic. Live capacity
  above eight slots is unverified here.
* Focused tests covered stale private retries, remapped machines, roster
  names, voice routing, text filters, kick voting, late joins, bans,
  rotation-independent teardown, download trust and resume, squad
  reconnect and gear recovery. Live voice, public matchmaking, online
  voting and moderation, durable authenticated progression across separate
  computers and regional combat during reconnect remain open.
* Rechecked actor scheduling in `playtest-data/six-b30-24db183e-1797655726`
  using the Silent Cartographer setup below with the AMD Vulkan guest.
  141 pairs, 12,769 unit comparisons, 46 damaged units, 29 deaths on both
  peers, zero observed attachment mismatches and no persistent divergence
  under the existing comparator. Maximum position delta 1.3265 at host
  tick 1350 versus guest 1351. Across the 140 identical-tick pairs the
  largest raw position delta was 0.299. This does not rule out transient
  seat disagreements on other runs.

## Six campaign players and in-session checkpoint recovery

Stock Silent Cartographer, Xbox b30.map SHA-256
`a6e2ae628f96b666922d6429541068c3e117e8aa5031d00d187b3c853630be0f`.
Two automated system-link processes on one PC, three local players each.
Native opening holds four bodies until the insertion advances. Both logs
show six living players at tick 3150 in the rendered run.

* Headless baseline `playtest-data/six-b30-901ae657-1797652992` passed
  142 snapshot pairs, 54 damaged units and 32 deaths in common.
* Checkpoint patch `playtest-data/six-b30-16b18861-1797653536`, Win64
  `16b18861ac8588356ae38d4818d8f9fe0c506942c81b8909e6bed7ed99f1af85`,
  enabled revive and rendered the guest on AMD Radeon Graphics 1002:164e
  Vulkan at 1280x720. Headless host, audio off. Actor comparison with
  required damage passed 140 pairs and 12,936 unit observations.
  Both recorded 54 damaged units and 36 deaths. At ticks 1155 and 1185
  the guest still had a Marine in seat 4 after host dismount. Raw maximum
  difference 75.9634 mixed vehicle and world coordinates. Same-parent
  maximum 0.18984. Both transient disagreements remain in the comparison.
  Peak guest working set 1330.3 MiB. These runs differ in rendering and
  encounters and do not establish a performance delta.

Final private Windows build after adding guest objective clearing and Spark
catalog metadata `8bbce73ace6cedc7707371edeedcaceca8897a211cb1cb84e915d3ae83281037`.
Focused tests cover queue pressure, private READY replies, clearing stale
objectives, matching checkpoint rescue use, critical-body death and discovery.
Outstanding live checks include forced checkpoint recovery during treatment,
six independent peers, dialogue playback, full level handoff and Black Echo
settlement. No release change.

## PC objective bindings and system-link gameplay

Win64 development SHA-256 `901ae65705bf0cd2e82233c63fb48a3a16af9234e3103e69c5ba0fd19d07b9d4`.
Two processes on one Windows machine, private copies, automated native aim
and firing, no online service. No release or map content was replaced.

* Restored forest 941c55ae / 10ff8461, `playtest-data/za-credit-901ae657-1797651753`.
  Both headless peers at tick 1140 reported game over to 15 with scores
  and kills 15 and 11, no player deaths. Damage-required actor check passed
  84 snapshots and 3473 comparisons, 32 common damaged and 29 common dead.
  All 56 e56803f4 units moved horizontally over 0.1 world unit on each peer.
  29 common handles ended over one unit below their sampled peak.
  At ticks 330 and 510 one guest score or kill count trailed by one.
  Both matched by the next 30-tick sample. Player statistics and Slayer
  state have separate send schedules and delivery guarantees. This test
  did not isolate the cause or verify rendered canopy effects.
* Stock B40 0a7b26d6, `playtest-data/ff-signals-901ae657-1797652072`.
  Private staging required maps/carousel.map for the lobby. Two headless
  co-op peers reached round two. Runtime Waves spawned 1 then 2 with an
  active limit of 1. Host logged a resupply, kills split 1 and 2, score
  75 then 225 and victory. Damage-required actor check passed 96 snapshots,
  740 comparisons and 3 common deaths. No guest result-screen claim.
* Both installed Zombie pairs passed native receipt checks. Retain earlier
  Enhanced kit movement, defeat and victory evidence separately. Its
  scripted Firefight wave ownership is unchanged.
* Native C logic tests covered generator loss, wave gating and phase
  outputs, script ownership, carrier handling, special AI credit,
  Infection rescue and Conquest edge awards. Catalog and mode checks
  covered custom identities and feature scopes. These runs did not load
  a new compiled map with these groups or prove independent-PC online
  play, reconnect, live skull behavior or a two-peer Conquest match.

### Radeon iGPU forest profile

Same 901ae657 runtime, restored forest map and mode as above. Windows
AMD Radeon(TM) Graphics PCI 1002:164e, driver 32.0.21043.5001, Vulkan
26.3.1, 1280x720 windowed, 60 FPS cap, vsync off. Headless host and
one rendered guest with automated AI aim and firing. For comparable
private runs select the guest with net_compare window mode, not SDL
dummy. Read the installed AMD adapter's VulkanDriverName and set
VK_DRIVER_FILES and VK_ICD_FILENAMES to that 64-bit JSON path in the
guest environment only. Require the active bgfx Vulkan line to match
both IDs. Discard renderer fallback. Leave the system driver settings
unchanged. Desktop VRAM guard counters do not measure Radeon usage.

The table uses the guest map frame stream, excluding UI, and bench.summarize
for frames at 5 through under 30 seconds. Entry is the maximum in the
first five seconds. Both processes used fresh private folders per run.
System driver caches were untouched. These are repeat samples, not a
controlled cold/warm comparison or a measured code speedup.

| playtest-data folder | FPS | 1% low | P50 ms | P95 ms | P99 ms | Worst ms | Entry ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| za-radeon-901ae657-1797652397 | 59.83 | 42.33 | 16.67 | 16.68 | 17.16 | 86.45 | 349.70 |
| za-radeon-901ae657-1797652712 | 60.00 | 52.48 | 16.67 | 16.70 | 17.18 | 31.91 | 124.06 |

First run 6-15 on both peers. Vulkan recording took 339.0 ms at entry
and 81.4 ms at 8.5 seconds. The unchanged actor checker failed position
for e3750102 (definition e6ff058b) at tick 450. Maximum observed offset
1.947. Guest host_tick was 451 at local 450. Do not relax tolerances.
Repeat 10-15 on both peers. Actor check passed 103 snapshots and 4610
comparisons with maximum offset 0.258. The 8.6-second hitch included
20.1 ms pipeline cache lookup and creation. Guest process peak working
sets were 1040.3 and 1038.6 MiB. Varying gameplay and differing scores
preclude a causal comparison. No visual canopy acceptance from logs.

## Timerless Extraction passenger fares

Win64 development executable SHA-256 `e64dd618ecdbc39039f9ac241a1629004d5110c202842bb3e10826463c36fb41`.
Native `--spark-check-map` accepted a private copy of MCC13 MegaWorld
`c0837526cf79f22fd590c6afde2f0e59b1fae4f4087bc84404d52613e27f5400`
with the fare example from the contract added to mode 3ebc17a6
(temporary mode SHA-256 `312520ac1b8c22bce101d4cd19f5c2da2efb6d65ea343e88d00a5d996d75b30f`).
Two discovery checks passed for catalog and pair validation. Installed content unchanged.

38 focused native logic cases passed covering transport, squad recovery,
equipment and supply. Both fare cases passed again after changing the second
Spirit booking to use guest Field Kit input and the host's private quote.
Each faction ran twice with 50 initial credits, 37 per outbound flight and
50 per completed objective. First bank 63, final bank 76. The same weapon ID
and 63 rounds survived reissue. Checked stale generation, destroyed craft,
dead passenger, cancellation, insufficient funds and repeated settlement.
Eight separate file tests passed for process death, damaged escrow, bank
transfer and progression restart.

Harness positions, seat occupancy and objective signals are controlled inputs.
Live combat, physical flight paths, independent clients and authenticated
restart remain unverified. The installed mode has no fare table and its
landing scripts do not establish airborne clearance.


## Win64 traced BSP and native lighting checks

Development executable SHA-256
09ee928e9112f05945b79c92f77dd2d4be7c3b523e9c8d11d57680cb4c9d376e.
The Vulkan provider selects baked lighting from BSP data in both trace modes.
Native irradiance uploads retain their texels. The existing reduced sky
contribution for baked outdoor lighting now also applies outside the forest.
A missing required chart, base or cutout mask keeps this BSP on raster until
scene invalidation. A new BSP can still trace. Live local lights are queued
only after geometry is ready. Tests cover replaced and retained light handles,
two chart pages, missing UVs, failed uploads and bounded native mip selection.
No new texture budget or Classic shader change.

Focused checks passed for native chart binding, material planning, MCC combiner
and bitmap roles, moving lights, private provider staging, receipt parsing,
black screenshots, BGFX texture handling, presentation and HUD corrections.
One Xbox label test skipped. The tests model provider calls and do not compare
presented traced frames.

The guard stopped a private 640x480 Vulkan launch of Spark Longest
9772a16daf3c on an earlier development binary 5c71ff4d9363 before a gameplay
tick. GPU utilization reached 99 percent. Its only screenshot was black at
frame zero. No performance or visual acceptance for the new executable.

Rechecked retained D3D11 and Vulkan captures on 0b44639617d7 with the same
cache. Each reached player tick 1680 with nine material references to
e4c50351-0, decoded RGBA8 SHA-256
320b7e9688e9fbc50d241f2c9a311577155c5954db1562b4d1698f99e7313290.
Both had a black frame zero and seven nonblack screenshots. Frame 900 shows
the weapon, radar, reticle, ammo, shields and wall decals in each backend.
The cameras differ. Do not use those images as a pixel comparison.

## Win64 entry, menu and local network timing

Compared installed aebf61be (f0c5a6271e) and development 13a23abc, same
restored forest 941c55ae / 10ff8461, automated fire and AI aim. Fresh isolated
profile then second process with the same profile. OS caches were not flushed.
Headless timings in ms from process log creation to the first recorded frame
after map start and loading frames, including the same scripted pre-game delay.
These do not measure visible pixels, GPU cold caches or Internet latency.

| Launch | Fresh before | Fresh after | Repeat before | Repeat after |
| --- | ---: | ---: | ---: | ---: |
| Solo | 11863 | 10845 | 10600 | 9654 |
| Local LAN host | 17332 | 16090 | 16020 | 14977 |
| Local LAN guest | 16260 | 15026 | 14962 | 13997 |

Private logs under playtest-data/pc-dec-entry-headless-restored- with suffixes
aebf61be-1797641212 and 13a23abc-1797641247 (solo), aebf61be-1797641291 and
13a23abc-1797641392 (pairs). One observation per cell. Guest cold map tag
construction went from 182 to 12 ms. Post-load time to the guest view itself
went from 92 to 134 ms fresh and 99 to 140 ms repeat. Entry still needs work.
In the matched isolated menu probes 36d4d118-1797640973 and 81a8087f-1797641093,
bitmap setup dropped from 124/205 to 3/1 ms (UI/game). First 2,435 widget rows
matched hash prefix 455559fcbeff. Win64 clears committed one-page allocations
directly and groups contiguous page protection calls. Larger mappings retain
their original lazy initialization.

Position check with damage failed on the old fresh run (one unit) and the new
repeat (two dead units). Old repeat passed 2,420 samples and new fresh passed
2,379. The new repeat agreed on 31 damaged and 28 dead. No tolerance changes.
A subsequent 105 s timed pair 7dd8cbd5-1797641711 passed 5,355 samples and
37 deaths. This does not clear the intermittent fast body divergence.

40 focused Windows checks passed, including configuration writes, both menu
families, OpenXR mapping, contiguous memory, first browser queries and MCC
loading pulses. The first-probe fixture models 2 ms per map. Only two ordinary
probes plus a priority invite ran on the opening call. POSIX signal shutdown
tests require a different target.

Follow-up 0c899a1a, pc-dec-entry-headless-restored-0c899a1a-1797642134.
The existing actor motion rule now also controls moving non-player dead
bipeds in the object stream. Unchanged regional filters, resting schedule,
packet format and comparison thresholds. 31 additional actor and body checks
passed. Fresh/repeat LAN host reached first view in 16255/14975 ms and
guest in 15119/13911 ms. Both passed 2379/2502 samples with 23/21 shared
deaths, peak position differences 0.258/0.670. The earlier specific impulse
is not deterministic. This does not prove Internet or high-latency recovery.

Rendered Vulkan solo on 941c55ae / 10ff8461, same settings and scripted
input. 640x480, 30 FPS cap, high effects, per-pixel lighting, no audio,
isolated saves. Suffixes aebf61be-1797642402 and 0c899a1a-1797642348 under
playtest-data/pc-dec-entry-vulkan-restored-. Fresh means an empty private
shader directory. The repeat kept its predecessor's learned keys. Driver
caches left intact. One sample per condition, candidate run first. GPU and
simulation load vary. Earlier busy attempts stopped with the guard intact.

| Revision / profile | Launch to first view ms | Worst first 60 ms/frame | FPS | 1% low FPS | P95 / P99 / worst ms |
| --- | ---: | ---: | ---: | ---: | --- |
| aebf61be fresh | 13648 | 154.113 | 29.76 | 14.91 | 34.008 / 34.930 / 115.005 |
| 0c899a1a fresh | 12169 | 97.600 | 30.00 | 27.66 | 33.796 / 34.451 / 38.296 |
| aebf61be repeat | 11955 | 35.290 | 30.00 | 27.94 | 33.799 / 34.916 / 36.574 |
| 0c899a1a repeat | 11265 | 33.995 | 30.00 | 28.86 | 33.704 / 34.023 / 35.069 |

FPS and percentiles cover gameplay frames 61–360. The low uses the mean
duration of the slowest three. System-wide VRAM free-space deltas peaked at
428 and 566 MiB respectively, including other processes. No memory reduction
claim. The repeat submitted 71/71 learned recipes. Fresh still logged 63.8 ms
recording and 10.7 ms pipeline lookup/creation. Launch-to-view is distinct
from time after map-loaded, which was 191 vs 219 ms fresh, 109 vs 108 repeat.
No D3D11, GL, LT2, physical VR, cold BSP crossing or WAN parity inference.

## Win64 Vulkan texture bursts and menu tag lookup reuse

Restored forest 941c55ae / 10ff8461, 640x480, high effects, per-pixel lighting,
automated player input, same per-role shader key seeds and isolated saves.
Durations below are milliseconds. Counts vary with the active scene.

- Single-client Vulkan, 30 FPS limit, forest-page-solo-vulkan-restored-
  38bfd4bf-1797637535 and 7d1c885f-1797637839. The entry command batch fell
  from 11.6 to 8.9. Texture creation took 7.9 then 3.9 for 109 then 112 textures.
  vkAllocateMemory fell from 108 calls / 7.4 to 35 / 3.5 at a cost of 19.83
  then 21.04 MiB in that batch. Frames 61–360 held 30 FPS. Slowest 1% mean
  converted to FPS 28.25 to 29.46, P95/P99/worst 33.715/34.029/36.902 to
  33.641/33.885/33.981. The interval spanning load increased 52.538 to
  64.386. These runs predate the menu lookup fix below.
- Local Vulkan LAN, 60 FPS limit, forest-combiner-vulkan-restored-
  d7bcfd09-1797634404 and 7d1c885f-1797637912. Guest allocation 125 / 9.3 to
  26 / 3.3, with 126 then 92 texture creates. Host 104 / 7.3 to 35 / 3.5.
  Initial guest interval 54.037 to 71.030 including map load. First guest view
  33.752 to 12.593. Across 960 frames starting two seconds into play both
  peers averaged 60 FPS. Guest P99/worst 17.086/17.763 to 16.934/17.522,
  host 17.176/17.666 to 18.691/25.883. The host's worst frame included
  13.2 outside tick/render/throttle/present. No post-entry pipeline events.
  Actor comparison with damage passed 2,256 unit samples on the revised pair.
  These are different live fights and desktop loads. No overall speedup claimed.
- Menu construction accounted for 41 ms during the 71.030 ms guest interval.
  The new per-table lookup cache on 79fde394 avoided 1,471 game-map scans.
  forest-combiner-headless-restored-79fde394-1797638909 ran a local host
  against installed 38bfd4bf. Actor comparison with damage passed 2,256
  unit samples. Both clients' first 2,435 menu widget dump rows matched
  (SHA-256 prefix d060105a8232). Single-client
  forest-page-solo-vulkan-restored-79fde394-1797638833 held 30 FPS, 29.04
  slowest 1%, P95/P99/worst 33.714/34.089/34.604, load interval 54.498.
- Rendered LAN follow-up with the lookup fix, then with synchronous per-thread
  file reuse during diagnostic dumps. Same 45 s test, menu dumps and 0.5 s
  actor sampling, forest-combiner-vulkan-restored-79fde394-1797639238 vs
  bea605f0-1797639415. GPU utilization at admission 49% and 50%. Host
  slow loops immediately following network test lines 18 to 1. For the
  960-frame windows (FPS / slowest 1% FPS / P95 / P99 / worst in ms):

  | Peer | Before batching | After batching |
  | --- | --- | --- |
  | Host | 59.92 / 41.10 / 16.896 / 21.142 / 38.605 | 60 / 57.69 / 16.780 / 17.209 / 17.629 |
  | Guest | 60 / 55.00 / 16.805 / 17.454 / 19.815 | 60 / 58.00 / 16.701 / 17.057 / 17.538 |

  Final actor comparison with damage passed 2,271 samples, same widget hash,
  110 host and 108 guest shader recipes submitted, no post-entry pipeline
  events. Desktop VRAM peak delta 715 MiB. File batching affects diagnostic
  workloads only. Entry is still open. Host/guest load-spanning intervals
  76.377/69.873 and first views 38.360/14.248. Guest menu construction
  37 ms, despite 1,471 fewer scans. Test environment and live fights vary.
  No independent PC, WAN or cold BSP claim.
- Regression checks cover 128 mixed image allocations, alignment, out-of-order
  returns, page failure fallback, missing paths, table changes, live glyph
  selection and all 256 combinations of pressed and assigned D-pad directions.

## Scripted wave ownership and Zombie Apocalypse LAN

On Enhanced Kit 4f916e2b / 710d7ada, default co-op scaling created a
second Standard actor at tick 75 in za-enhanced_kit-040d976f-1797617097
despite the authored director correctly owning the level. Scripted Extras
now defaults off for the three existing Firefight controller signatures.
It can explicitly opt into the host's normal co-op multiplier.

Vulkan 640x480 LAN with default co-op settings on the same pair.
za-enhanced_kit-75578f2b-1797617812 reached wave two then defeat.
za-enhanced_kit-75578f2b-1797617963 used walking, test aim, pistol and
melee inputs. The two HUDs showed Victory. One then two enemies, all
three moved, took damage and died on both peers. Damage-required actor
comparison passed 92 snapshots / 62 paired units, max offset 0.184.
After the first 600 map frames, host/guest P99 were 16.95/16.75 ms
and worst frames 17.36/17.16 ms. Peak desktop VRAM delta 609 MiB.

Separate restored forest 941c55ae / 10ff8461, two installed clients,
za-restored-040d976f-1797617045, 3150 ticks. 212 snapshots, 12273
comparisons, 33 common deaths, no persistent divergence. Of 83 tracked
Standard actors, 81 moved horizontally over 0.1 unit, 46 sampled drops
over one unit on each peer. Both players died four times. The native
Slayer score remained zero. No full round, AI kill-credit, canopy effect,
late join, remote network or visual animation acceptance from this run.
Frames 601–3600 at 640x480 Vulkan, capped 60. Mean 60.00/59.97 FPS,
slowest 1% reciprocal mean 45.65/54.63 FPS, P95 16.86/16.68, P99
19.48/17.06 and worst 29.66/38.12 ms. Desktop VRAM delta 770 MiB.

## Firefight host rules and reinforcement dispatch

Win64 Vulkan private menu capture ff-menu-1a147a04-1797615568 used normal
Firefight > Wave Settings and OK. Saved two waves of three in an isolated
config. ff-pair-1a147a04-1797615850 used it on B40 with two clients, two
active slots, a two-second spawn interval and no spare lives. Defeat after
both deaths. In ff-pair-468c618c-1797616463 the same saved count and wave
limit plus Grunt selection, growth 1, resupply, 3 lives and 50 points per
kill produced 3 then 4 host spawns. Test aim drove ordinary weapon shots.
Both peers reported 3 and 4 kills at tick 2640. Host victory at 350 and a
new level start. Counted the first match up to the second tick zero.
forerunner_actor_check with damage required passed 117 snapshots / 1153
comparisons, seven common deaths, peak position difference 0.419 units.

640x480, capped 60, 2520 B40 frames per peer after the first 2400 B40
frames. Host / guest mean 60.0 / 60.0 FPS, slowest 1% reciprocal mean
56.94 / 58.72 FPS, P95 16.88 / 16.67, P99 17.27 / 16.87, worst 18.05 /
18.60 ms. Wider trace including restart reached 87.01 / 87.37 ms and
system VRAM delta peaked at 806 MiB. No before/after improvement claim.
82 focused checks. This is local LAN, not independent PC or Internet
acceptance. No gameplay claim for every faction, carrier or leader combination.

## PC Create Game picker fc9a9cebc8

Isolated Win64 Vulkan, 640x480 capped at 60, normal keyboard input to
Multiplayer → Create Game → LAN. Copied the installed stock multiplayer
set including carousel, CE files and MCC pairs into each temporary root.
Opening frame 448.6 ms on pc-picker-a5ccf664-1797614364 and 115.3 ms
on pc-picker-89ad176a-1797614952. In the latter, switching through Show
to MCC, focusing MegaWorld and restored Zombies and backing out produced
no additional frames above 30 ms. Screenshots and frame logs remain under
playtest-data. A reduced install without carousel followed another lobby
fallback path (955.6 ms before, 667 ms intermediate), not qualified.
Filtered modes still verify full cache hashes. 19 focused checks passed,
one legacy test skipped. Latest Vulkan smoke passed the three installed
Spark pairs. Both executable names matched SHA256
b0ad167e1aae02e10b9793210a06883ba0b378dfb03ae67049dec6643251db2d.

## Win64 traced BSP preparation c64d150b8f

Latest/Build Latest.bat installed forerunner.exe and halo.exe with SHA256
a5ccf6649dcd910e890174fc9ac4e8d8a0049628e28f0e14b45a84b7804c1fe7.
Both returned identical --spark-capabilities 1 and --spark-authoring 1 JSON.
The updater checked two existing Previous/config files and four saves.
Vulkan load and simulation passed for c0837526/3ebc17a6 Extraction,
941c55ae/10ff8461 restored and 4f916e2b/710d7ada enhanced Zombies.
Focused material and shader tests had 9 passes and 4 skips.

Private playtest-data/pc-trace-* runs, 640x480 Vulkan path tracing,
60 cap, isolated caches, bot 0, same map hashes and installed provider
08ae81ce. Frame log interval [5,17) seconds from the first map row.
Each launch ran for 32 seconds including menus. Spawns, camera paths and
driver caches can vary. No claim of repeatable speedup or prolonged play.

| Map and receipt | FPS | 1% low | median ms | P95 | P99 | worst |
|---|---:|---:|---:|---:|---:|---:|
| Battle Creek a590f4db-1797602163 |59.679|38.606|16.667|16.669|16.674|80.919|
| Battle Creek a5ccf664-1797603402 |60.000|58.740|16.666|16.673|16.682|18.413|
| MegaWorld a590f4db-1797602472 |59.759|42.157|16.667|16.670|16.675|64.948|
| MegaWorld a5ccf664-1797603438 |60.000|59.438|16.667|16.669|16.674|17.337|

Installed forerunner.exe submitted 67/67 Battle Creek recipes while loading,
39/39 textured sections. Installed halo.exe retained baked irradiance on
152/152 MegaWorld BSP 0 sections with 33,554,428 texture bytes. Both
composited traced frames before HUD and exited normally. Peak desktop VRAM
deltas were 901 and 967 MiB respectively. The first two seconds still
included 214.7 and 157.8 ms frames respectively. First traced record
times were 37.4 and 56.5 ms. No cold-start or crossing clearance.
Development fbc4e1ee failed at debug_memory_remove_pointer. Restoring
matched engine allocation and free fixed it before installation.
No untextured section in these scenes. The no-albedo branch has fixture
coverage only. MegaWorld was local Slayer on the integrated cache,
not a mission or settlement test.

## PC grip steering b501bfd647

Latest/Build Latest.bat produced matching forerunner.exe and halo.exe
SHA256 a590f4db5e2dea3a51ef213ea7a3ca18cd351d5c979e836ffd9a264ca4e3951b.
Both report b501bfd6 via --spark-capabilities 1 and expose regional positions
via --spark-authoring 1. Both embed the steering setting and label. The
updater verified config, Previous executable and four save files unchanged.
Extraction and both Zombie Apocalypse packages passed Vulkan simulation checks.

Settings → Virtual Reality → Tracking → Grip Steering. Off by default.
Use a native driver seat with human jeep or alien scout physics. No map
flag or custom marker needed. Keep both grips clear of push-to-talk.
Release and squeeze both at a comfortable center. Tilt as a wheel or rotate
as handlebars. Stick yaw overrides, Vehicle Turn controls sensitivity.
Regrip after tracking interruptions. No aircraft or passenger steering.

230 OpenXR and settings checks passed. The subsequent steering fixture passed
with production seat selection, including non-driver and aircraft rejection.
Physical headset and vehicle fit remain unverified.

Installed Death Island 504a21e4 pc-chain-a590f4db-1797601710, same two
Vulkan clients and [5,30) window as below. Guest walked. Five transfers,
17 remote samples, local bodies again at ticks 450 and 750. No guest dead or
no-unit samples. Host/guest 60 FPS, 1% lows 58.171/58.334, median 16.667 ms,
P95 16.787/16.672, P99 17.121/17.027 and worst 17.384/17.442 ms. Desktop
VRAM delta 820 MiB. Earlier guest walk 47611462-1797599719 P99 17.373
and worst 17.623 ms. No sustained speedup claim.


## Regional positions 92986d2dce

Windows x64, private Death Island 504a21e4, two loopback Vulkan clients.
Same W/S walk at heading 294, 1280x720, cap 60, audio off. Each session
ran the native game for about 48 seconds. Frame stats use seconds [5,30)
after map start. No same-machine run establishes physical LAN conditions.
Receipts in playtest-data/pc-chain- with pins.json, logs and frame data.

- 47611462-1797599719, moving guest. Five transfers, 17 sampled remote
  positions for the BSP 0 host. Guest saw the host locally at ticks 450
  and 750 after returning at 382 and 701.
- 47611462-1797599835, new host with 4c3d708db5 client. Five transfers,
  old behavior while split, no unknown message complaint. Host worst 29.897 ms.
- 6ba7286f-1797600437, moving host. Guest observed the moving BSP 3
  coordinates and both reunions. A gap after tick 807 motivated immediate
  send on region change. Sampled absence alone can no longer claim death.
- f187b12f-1797600728, revised host. Five transfers, 17 distant guest-log
  samples, no missing unit or dead labels. Host P99 17.451, max 17.954 ms.
- 98ca1c1e-1797600947, installed forerunner.exe host, halo.exe guest.
  Host entered BSP 3 at ticks 248, 529 and 811, returned at 385 and 704.
  Guest logged 17 distant samples, no dead or missing player sample.
  Both 60 FPS, 16.667 ms median. Host / guest 1% lows 58.206 / 57.497,
  P95 16.669 / 16.680, P99 16.823 / 17.210 and worst 19.069 / 17.554 ms.
  Desktop VRAM delta 850 MiB. Prior 4c3d708db5 moving host in
  15855bb2-1797587008 had P99 17.154 and worst 20.203 ms. One run per
  binary cannot establish a frame pacing win.

Installed Latest forerunner.exe and halo.exe SHA256 98ca1c1e3d0f15cff86697290c3d2e4c4f3848dbbf97413659c5b822e74a9946.
Build Latest.bat verified map and mode pairs for Extraction and both
Zombie Apocalypse packages, with Vulkan simulation checks. Previous
executable, configuration and four files in the user save tree unchanged.

Focused checks passed for 33 Delta, checkpoint, network and vote cases
(500 deterministic parser iterations, libFuzzer excluded), 117 cooperative
recovery cases, one isolated ownership case, seven HUD cases and 34 Spark
discovery cases. The HUD fixture uses a synthetic adjacent viewport. This
is no claim of team HUD visual acceptance on a physical display. No new
upstream code imported. Existing protocol 44, Delta room revision 1 and
host hit validation retained.


## PC Vulkan pipeline cache and OpenXR 4c3d708db5

Latest/Build Latest.bat passed on Windows64. Latest/forerunner.exe,
Latest/halo.exe and build/windows64/halo.exe all SHA256
15855bb2543e24291c25318d7aadadd837427e3c211072afcc4892a844208c0c.
Previous/halo.exe and Latest/config.toml retained their hashes. Vulkan
load and simulation advanced for c0837526/3ebc17a6 Extraction and both
Zombie Apocalypse packages (941c55ae and 4f916e2b). No new mission claims.

Two loopback clients, Death Island driver 504a21e4, Vulkan 1280x720,
60 cap, no sound, same 294 degree walk alternating W/S. Gameplay seconds
[5,30), median 16.667 ms and 60 FPS rounded throughout. The table samples
the walking client. Transfers are full run host counts. Private receipts
under playtest-data/pc-chain-. Cold means empty application cache only.

| Run | Walker | Transfers | 1% low | P95 ms | P99 ms | worst ms | desktop VRAM delta MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 08dd713d-1797584903 prior | host | 5 | 55.481 | 16.843 | 17.139 | 27.572 | 809 |
| 6c6c55f8-1797586796 private | host | 6 | 56.970 | 16.669 | 16.903 | 24.916 | 806 |
| 15855bb2-1797587008 installed | host | 5 | 57.176 | 17.114 | 17.154 | 20.203 | 825 |
| 08dd713d-1797586299 prior | guest | 6 | 57.034 | 17.088 | 17.368 | 17.987 | 775 |
| 6c6c55f8-1797586634 private | guest | 5 | 58.757 | 16.669 | 16.912 | 17.116 | 816 |

Installed host forerunner.exe crossed 0 to 3 at ticks 246, 527, 809 and
returned at 383 and 702. Guest halo.exe stayed in 0 and again saw player
0 at ticks 450 and 720. Its absent unit reads as dead while separated,
as described below. No continuous distant pose or combat claim. Installed
guest P99 17.054 ms, worst 17.664 ms. A separate 137.2 ms UI loop outside
the window is excluded. The cold spike persists and percentile improvements
are inconsistent. This short run cannot establish long-session stability.

Same seed cache copied separately to 08dd713d-1797586684 and
6c6c55f8-1797586734. Both had five transfers with zero remaining temporary
cache files. Different walkers preclude a paired warm timing claim.
Isolated clang -O2 comparison of equal 2 MiB blobs, median of 50 trials
after warmup, 3.171 ms two FNV passes vs 0.099 ms snapshot and memcmp.
Both detected final-byte divergence. 23 renderer checks and 225 OpenXR
checks passed. No headset, cross-machine or credential acceptance inferred.


## Discrete Vulkan transfer staging 6ae2ede8e0

Private Death Island driver, same two Windows Vulkan clients, 1280x720
60 FPS, independent regions and [5,30) gameplay window as below.
RTX 4070 Ti. Host walked from the west spawn at heading 294. Five
transfers per run. Private receipts under playtest-data/pc-chain-.

| Suffix | Host | FPS | 1% low | P95 ms | P99 ms | worst ms | peak desktop VRAM delta MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 55aeae71-1797584173 | before | 60 | 53.829 | 16.916 | 16.994 | 25.690 | 1037 |
| 04408521-1797584407 | patched | 60 | 56.799 | 16.669 | 16.919 | 24.427 | 837 |
| 08dd713d-1797584903 | installed | 60 | 55.481 | 16.843 | 17.139 | 27.572 | 809 |

Same 736 staging copies (23.20 MiB) at load: 8.5 / 2.0 / 1.6 ms.
The new path prefers coherent cached host RAM for shared transfer
scratch. Device-local and visible-memory fallbacks retained. System RAM
can take more of the load. No claim of reduced total memory or resolved
cold hitch. At tick 246 the installed trace shows command processing
0.4 ms, Vulkan recording 18.8 ms, kick 0.1 ms and flip 4.1 ms.
Stationary guest worst 17.749 ms. No other GPU or VR timing claim.

The first incremental build missed patch 0018 and served as the
unpatched control. configure.py now tracks the patch directory and files.
Verified applied patch SHA256 70f2b8d43072690a597d897ee18eed53830671d30972b283be42e631cd3c55a8.
10 patch and Vulkan startup tests plus 32 isolated allocation selection
cases passed. Latest/Build Latest.bat passed three package checks.
Installed forerunner.exe host and halo.exe guest SHA256
08dd713d10177ebc56b0ac2c08e6e8db329786eca4411be7040dbfe47c08b585.
Previous/halo.exe and Latest/config.toml hashes unchanged.

## PC vertex conversion 53d4281236

Resolved vertex streams once per range and specialized float copy sizes.
Compared extracted d10ded991d and candidate C functions with Win64 clang
-O2, same vertex element field widths, 11 declaration variants including
duplicates, absent and zero-stride streams. Byte-identical results at
44,680 vertices. Median of five alternating samples per function with
float3, packed normal, two float2 inputs and D3DCOLOR, nanoseconds/vertex
at 4 / 698 / 44,680 vertices respectively: 29.351 / 19.974 / 19.167
before, 19.788 / 12.717 / 13.195 after. Synthetic CPU measurement only.
10 test_bgfx_present checks passed, including constant and stream defaults.

Same 60 FPS Vulkan loopback and [5,30) Death Island route below, moving
guest in all three comparisons. Private playtest-data/pc-chain- receipts.

| Run | FPS | 1% low | median ms | P95 | P99 | worst |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| d84f565d-1797582663 prior instrumented guest | 60 | 57.740 | 16.667 | 16.803 | 16.956 | 19.133 |
| 466ea592-1797583444 private guest | 60 | 56.501 | 16.667 | 16.690 | 17.182 | 19.878 |
| 1ba32dbc-1797583735 installed guest | 60 | 57.122 | 16.667 | 16.671 | 16.969 | 20.155 |

No demonstrated gameplay frame-time improvement. Prior installed walker
was host, so its cold 26.114 ms frame remains open. Five transfers in
each new session. Installed stationary host P99 16.992 ms, worst 17.457 ms.
Peak system VRAM delta 1071 MiB. Latest/Build Latest.bat package checks
passed. Previous/halo.exe and Latest/config.toml unchanged. Installed
forerunner.exe and halo.exe SHA256
1ba32dbc43a18bd5049a91ed7b44bd06793f40da0d1c50f33ca63d85ad189dad.

## Vertex input cache d10ded991d

Same two-client Vulkan traversal, map and [5,30) gameplay window as
87e946f242 below. The earlier moving host is the comparison for this
installed moving host. The earlier installed guest walk is a separate role.
Private receipts in playtest-data/pc-chain-<suffix>.

| Suffix | Walker | FPS | 1% low | median ms | P95 | P99 | worst | stationary peer worst |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 07dd83ea-1797581601 | prior host | 59.805 | 40.724 | 16.667 | 16.919 | 18.136 | 33.913 | 17.423 |
| e8785e33-1797582518 | counters only host | 59.892 | 44.277 | 16.667 | 16.833 | 18.041 | 30.927 | 17.705 |
| d84f565d-1797582663 | trial guest | 60.000 | 57.740 | 16.667 | 16.803 | 16.956 | 19.133 | 17.393 |
| 56aac6af-1797583132 | installed host | 60.000 | 53.094 | 16.667 | 16.720 | 17.116 | 26.114 | 18.200 |

On frame 1436, 84,299 vertices in 112 buffers were reuploaded solely
for attribute changes, repeated on 1438 and 1440. The inherited Chupathingy
83a8c5e5f3 comparison checked even registers the NV2A program cannot access.
Retain actual uploaded values for subsequent shader switches. Remove
trial counters before packaging. No such 112-buffer burst logged on
installed replay. Cold staging still took 6.1 ms. Five transfers, peak desktop
VRAM delta 1078 MiB. Limited loopback sample, no physical LAN or VR timing claim.

Prior apparent death at tick 300 explained by network_distributed.c
skipping other-region poses and network_test.c printing dead for any
absent unit. Host deaths remained zero. No replication changes.

28 checks passed in test_bgfx_present.py and test_fixed_function_shader.py.
Latest/Build Latest.bat passed three Vulkan simulation checks. Latest
forerunner.exe host and halo.exe guest SHA256
56aac6af0ac4a1a16531ba6fbd43277ac0d4a30fe2869ed6591fc1067ceb1caf.
Previous/halo.exe and Latest/config.toml hashes unchanged.

## Overlapping BSP visibility 87e946f242

Private Death Island driver 504a21e49adbc95d222a0f607b6fd6b0fb2643ec5c42e38e2abcea5cbf05d181,
no sidecar. Two loopback Windows clients, independent regional BSP debug flag
enabled, hidden Vulkan 1280x720 at 60 FPS, no audio or vsync. From tick 90
aim 294:0, wait, alternate five seconds W/S three times. First 0 to 3 at
tick 245 in all three runs. Measure [5,30) seconds from first gameplay frame
with tools/bench.py summarize. Private logs, frame CSVs and hashes under
playtest-data/pc-chain-<suffix>. Each sample includes five transfers.

| Suffix | Walker | FPS | 1% low | median ms | P95 | P99 | worst | stationary peer worst |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1f08c7f1-1797581007 | prior host | 58.637 | 18.791 | 16.667 | 16.937 | 24.636 | 92.710 | 18.282 |
| 07dd83ea-1797581601 | candidate host | 59.805 | 40.724 | 16.667 | 16.919 | 18.136 | 33.913 | 17.423 |
| f920a0ba-1797582035 | installed guest | 59.803 | 40.148 | 16.667 | 16.888 | 18.316 | 31.533 | 18.465 |

Matched host first outbound command batch dropped from 46.7 to 13.2 ms.
Texture creations fell from 292 to 28, vkAllocateMemory from 303 calls
(125.27 MiB) to 31 (12.46 MiB). The outgoing BSP previously lost its
visibility set at transfer even when the eye was still inside it. Native
leaf lookup now drives both surfaces and objects. Outside the neighbor
the original frustum fallback remains. tools/test_regional_visibility.py
passed. Longer 10 s legs with capture (07dd83ea-1797581793) peaked at
38.535 ms in the same window. Frame 1210 shows road, weapon and HUD.
Partial mip upload batching was discarded after a 102.79 ms cold frame.

Latest/Build Latest.bat passed three Vulkan package checks. Installed
forerunner.exe host and halo.exe guest both SHA256
f920a0bafbddc221a7cc5b80ea0ef0dd7471fba2e75652ff32da923e8016ce1f.
Host shows both alive at tick 300, guest reports remote player 0 dead
while separated, both agree alive at tick 450 after reunion. Remote status
during separation needs separate verification. No claim of sustained
60 FPS, hardware LAN, VR or other backend acceptance.

## Vulkan fragment lookup c1243ee2eb

RTX 4070 Ti, Blood Gulch Slayer, seed 1, 1280×720 native MSAA 2x,
hidden uncapped Vulkan, audio and vsync off. tools/bench.py replay
with pc-sustained-998a/inputs.bin ea652f10 and map 50fe5240.
Pooled ticks 900–1799 of two independent 1,800-tick sessions per
variant. 1% low is reciprocal mean time of the slowest 1%.

| Win64 SHA prefix | Frames | FPS | 1% low | P50 ms | P95 ms | P99 ms | Worst ms |
|---|---:|---:|---:|---:|---:|---:|---:|
| 049d737b baseline | 53654 | 894.63 | 518.12 | 1.078 | 1.509 | 1.725 | 7.182 |
| d70e590e recent entries plus word hash, discarded | 54114 | 902.29 | 507.07 | 1.064 | 1.512 | 1.749 | 7.247 |
| 02ebc27e word hash only | 54506 | 908.85 | 521.43 | 1.057 | 1.515 | 1.727 | 6.371 |

The smaller variant reuses d3d8_gl.c hash_words for the in-memory
bgfx lookup. No change to persisted hashes, shader source or flags.
Average throughput improved 1.6%. No established tail latency gain.
Desktop peak VRAM deltas in execution order 416/430/471/387/462/428
MiB, not per-process figures. CPU timing unavailable. No VR or
regional crossing claim.

Private playtest-data/pc-frame- receipts in run order
049d737b-1797578998, d70e590e-1797579169, d70e590e-1797579305,
049d737b-1797579373, 02ebc27e-1797579529 and 02ebc27e-1797579598.
All six had identical simulation SHA-256
dfc2886b3a348c7be8aa56b76aa6de0414f77dc64907688ca6f9aa99d426581b.
All 114 Blood Gulch k/s records matched after resolving each file's
local pixel IDs. Four focused bgfx checks passed including forced
bucket collisions, late readiness and flags. Fixed a fault injection
that previously tripped the unused function warning before execution.

Installed c1243ee2eb Win64, Latest/forerunner.exe and Latest/halo.exe
1f08c7f12163d73c4c060e49f51da2779e394488d5b7ae89cf961a51607d141a.
Same replay pc-frame-1f08c7f1-1797580275 confirmed simulation hash,
27197 measured frames, 906.97 FPS, 526.75 low, median 1.061 ms,
P95 1.506 ms, P99 1.707 ms, worst 6.392 ms. Desktop VRAM delta 460 MiB.
Vulkan startup and simulation passed c0837526 (31.11 s), 941c55ae
(30.99 s), 4f916e2b (31.09 s). Previous/halo.exe and Latest/config.toml
hashes unchanged.

## Direction scope and stereo layout a1ed8659fa

Latest forerunner.exe, halo.exe and Win64 SHA-256
049d737b15659a8637400a942d545a08b494a678abe69c888791d033dfbb9a35.
Previous/halo.exe and Latest/config.toml hashes unchanged. Vulkan
startup and advancing simulation passed c0837526 (31.11 s),
941c55ae (31.05 s) and 4f916e2b (31.02 s). Observed system VRAM
delta peaked at 428 MiB during desktop checks.

16 selected input and render tests passed. Direction mode with
Zoom Window on keeps the aim projection even when weapon placement
is requested. Two eye rectangles shared one size read. Normal hand
mode retained lens placement. Disabled and unzoomed layout checks
passed. No physical headset alignment or FPS claim.

## Hand direction aiming d9ddbd9483

Latest forerunner.exe, halo.exe and Win64 SHA-256
80d43f942dea7cce8cbada108a9cf824887165277d5dd8e3481311c4239019db.
HAND 3DOF and controller_3dof present. Previous/halo.exe and
Latest/config.toml hashes unchanged. Vulkan startup and advancing
simulation passed c0837526 (31.12 s), 941c55ae (31.06 s) and
4f916e2b (31.02 s). Peak observed system VRAM delta 433 MiB.

206 input and settings tests passed. Simulated connection modes
0–2 kept hand translation out of direction aim. Controller rotation
changed facing, tracking loss released aim, and the convergence
query counter stayed at zero until switching to ordinary controller
aim (one query). No live network, FPS or headset result inferred.
Verify native zoom and sight alignment in a physical headset.

## OpenXR rotation-only view and cinema fit b4d270d17f

Latest forerunner.exe, halo.exe and Win64 SHA-256
bb3c91a1ba96598a4f5cef7cf59d721d76a5d041b525f97165e4da6cfd7c2396.
Installed PAD 3DOF label confirmed. Previous/halo.exe and
Latest/config.toml hashes unchanged. Vulkan startup and advancing
simulation passed c0837526 (31.11 s), 941c55ae (31.03 s) and
4f916e2b (31.02 s). Peak observed system VRAM delta 463 MiB.

227 checks passed across test_openxr_input, test_openxr_render
and test_settings_sections. The new case checks paired eye separation
on three axes, hand offsets, missing-eye handling, reference changes
and one aim setting read per ordinary idle input poll in controller
and rotation-only modes. No measured frame-rate claim. Physical
comfort, cinema subtitle framing and headset readability remain open.

## Visor readouts and desktop mirror 1069caa074

Latest forerunner.exe, halo.exe and Win64 SHA-256
757c46655cbd3407d2ee1c4510d9d04e1d52024935e480b183c99e69520b0774.
Previous/halo.exe and Latest/config.toml hashes unchanged. Menus Only
label and mirror key present. Vulkan startup and advancing simulation
passed c0837526 (31.09 s), 941c55ae (31.03 s), 4f916e2b (31.01 s).
Peak observed system VRAM delta 433 MiB.

32 focused checks passed across OpenXR, MCC anchors, presentation and
settings. The mirror harness confirms no stereo desktop blit or target
lookup when disabled and both eyes released after submission. Separate
temporary Clang test compiled production weapon HUD loops and readout
gates with simulated tags and draw callbacks. Ordinary statics, meters,
numbers and overlays reached both eyes. Zoom statics and zoom numbers
reached the inset. Full fallback and hidden states passed. No measured
FPS claim or physical headset verification.

## PC loading fallback and OpenXR curvature 621ac45827

Latest forerunner.exe, halo.exe and Win64 binary SHA-256
54aa1538db0b0ddde13c8bff1d432e416a543abfc7db294c9a601f9b16a4af37.
Previous/halo.exe and Latest/config.toml hashes unchanged. Installed
curve label and key confirmed. Vulkan startup and simulation passed
c0837526 (31.06 s), 941c55ae (31.03 s) and 4f916e2b (30.97 s).
Peak observed system VRAM delta 454 MiB.

Clang -O2 -ffp-contract=off on Windows. Alternating direct calls to
5300fddf4f and the new CPU draw routine, same deterministic textures
and output copy, three runs of 40 frames. Mean ms per run 7.364/5.781,
7.385/5.805, 7.437/5.909. All RGBA outputs and same-step repeats
matched. No GPU upload, map I/O or sustained gameplay benchmark.
Six focused tests passed including the saved-byte regression, binocular
readouts and settings. All four settings tests passed again with the
new full canvas check after correcting the one-pixel footer overflow.
Physical headset verification remains open.

## OpenXR panel and visor calibration 5300fddf4f

Latest forerunner.exe, halo.exe and Windows64 SHA-256
5a628fd0d9f5f8323017e0e8fb549896acf43032ae7b4c6cc7615884b116283a.
Previous/halo.exe and Latest/config.toml hashes unchanged. Both new
labels and keys present. 226 OpenXR render, input and settings checks
passed including synthetic 72 mm separation on two axes, near and
ordinary flat and curved panels, two-hand simultaneous light activation,
right hand feedback and grip reacquisition. Headset fit remains open.

Vulkan startup and advancing simulation passed on c0837526 (31.05 s),
941c55ae (31.03 s) and 4f916e2b (31.02 s). Peak observed system VRAM
delta 429 MiB. These are startup checks only.

## OpenXR brace reach and stereo projection 56e6d31267

Latest forerunner.exe, halo.exe and Windows64 SHA-256
1f085e7dd6cc7b0a483a98224df263716f541e2baab58e6c9ee3678359fde7dd.
Previous/halo.exe and Latest/config.toml unchanged. Installed primary
contains BRACE REACH and vr.brace_reach. 204 OpenXR and layout checks
passed. Extended binocular fit test then passed with actual reticle
begin, simulated hit and eye projection callbacks. One ray and two
settings reads total for offsets -12/+12, no ray or projection when
hidden. No actual headset or measured throughput claim.

Vulkan startup and advancing simulation passed on c0837526 (31.11 s),
941c55ae (31.02 s) and 4f916e2b (31.03 s). Peak system VRAM delta
432 MiB during these checks.

## PC team assignment and OpenXR calibration 5d90ea241a

Latest forerunner.exe, halo.exe and Windows64 build SHA-256
db36e48575590a24065aa211706c0a49b9225da83ba152edd9745e616d868be7.
Previous/halo.exe and Latest/config.toml hashes unchanged.
241 checks passed across test_lobby_countdown, test_openxr_input and
test_settings_sections. Includes second player on red then blue, Forge
and Infection exceptions, hand walking offset and projected reticle
pivot. Both new labels and configuration keys present in the binary.

Guarded desktop Vulkan load and simulation checks passed on c0837526
(31.25 s), 941c55ae (31.05 s) and 4f916e2b (30.98 s). Peak observed
system VRAM delta 424 MiB. These measurements cover bounded startup
and simulation only. Real cross-client lobby timing, sustained frame
pacing and physical headset fit remain unverified.

## Local host fallback and OpenXR gesture settings 5843ed63fe

Latest forerunner.exe, halo.exe and Windows64 build SHA-256
ccfa5e7612ce4c4c8e4d244e4070290740ff1b19dc209fc88ec0c12016e88629.
Previous/halo.exe and Latest/config.toml unchanged. Guarded Vulkan
desktop simulation passed c0837526, 941c55ae and 4f916e2b (~31 s each).
Peak observed system VRAM delta 427 MiB. All ten Gesture Tuning settings
and matching configuration keys found in the installed primary binary.

201 input and layout checks plus three focused cases after separating the
adjusted and unadjusted authored marker tests passed (203 distinct).
No physical headset or FPS claim. A temporary Windows x64 test compiled
the actual server port selector and used a Windows loopback UDP socket
callback in place of network_connection_new. Default 5150, collision
on 5150 and 5170, delivery on 5171, refusal to move a public host,
exhaustion after 16 fallback attempts and return to 5150 passed.
The client call site was inspected. Full split-screen gameplay with a
separate dedicated server occupying the port remains unverified.

## Windows64 Aim and Sights 36ac6edffc

Latest forerunner.exe, halo.exe and the development build matched SHA-256
660c33715345e5879a5b4998a1f71e4f81d182dd98bc12176f068abf07998c3c.
Verified the new page title, 12 XML bindings and environment keys in the
installed primary binary. Previous/halo.exe and Latest/config.toml hashes
unchanged. Guarded desktop Vulkan checks on c0837526, 941c55ae and
4f916e2b loaded and advanced simulation for about 31 s each. Peak system
VRAM delta 432 MiB. These checks did not use a headset.

194 OpenXR input and settings tests and 8 configuration tests passed.
Tests cover mirrored lens offsets, weapon isolation, invalid settings,
hand-swap distance, independent zoom smoothing and reused key buffers.
No live headset alignment, multiplayer or sustained frame-time claim.

Windows x64 clang -O2, below normal priority, 750 distinct configuration
names extracted from the source table. Paired replay of 137 literal lookups
(94 distinct) from vr_render, xinput_sdl, win32_openxr and d3d8_gl in source
order. Alternating order, one warmup, median of nine 1000-batch samples.
6678972687 lookup vs new lookup in the same executable, microseconds per
batch. Mixed 47.342 to 1.831. One name repeated 137 times 1.079 to 1.368.
All 750 returned their expected index and an unknown key returned −1.
The new thread-local cache uses about 3 KiB per thread for this table.
This synthetic replay measures string lookup only.

## Windows64 curved panels and crouch threshold 6678972687

Latest forerunner.exe, halo.exe and Windows64 development binary match SHA-256
37e76c2b8e5fbc8a21ac9c2982c001c7998b4872d4ffe65b4f21940a2dcb6b9d.
Previous/halo.exe and Latest/config.toml hashes unchanged. Guarded Vulkan
launch and simulation checks passed c0837526, 941c55ae and 4f916e2b
(~31 seconds each, observed system VRAM delta up to 613 MiB).

226 focused input, render, settings and texture tests passed after restoring
four existing row specializations caught by a negative control during edits.
Synthetic narrow-eye corner checks include the HUD bend and cylinder edge
projection. Input checks cover 15 cm, invalid setting fallback and release
hysteresis. No headset visibility, physical crouch or sustained FPS claim.

Same 1024² x64 clang paired method below. Median milliseconds per conversion
with matching output bytes. Two slower YUV trials excluded from the build.

| Format | Scalar reference | Specialized |
| --- | ---: | ---: |
| R6G5B5 | 2.030 | 0.320 |
| R5G5B5A1 | 3.872 | 0.822 |
| R4G4B4A4 | 3.756 | 0.869 |
| D24S8 | 3.817 | 0.494 |
| D16 | 3.410 | 0.351 |

## Windows64 menu focus and PC channel conversion 4f653e5411

Latest forerunner.exe and halo.exe matched build/windows64/halo.exe SHA-256
8cd18d17a8eb9aa0bbc22c6767a6b30e0e525c504c075b014267a5e332626502.
Previous/halo.exe and Latest/config.toml unchanged. Guarded Vulkan desktop
launch and simulation passed c0837526, 941c55ae and 4f916e2b for 31 seconds
each, peak observed VRAM delta 432 MiB. No headset fit or sustained FPS claim.

75 passes across the OpenXR render, settings, texture and platform checks.
One Xbox-only check failed on existing pc_menu_pause_row_restarts and
pc_menu_solo_extraction_confirm calls present at 527a91391c. Separate x64
harness checked ten marquee timings, focus and selection changes. Cursor
tests cover small jitter versus accumulated horizontal and vertical travel.
In-headset comfort, visibility and tracking remain unverified.

Same alternating x64 clang -O2 procedure as below. Median ms per 1024²
base level over nine measured pairs, equivalent pixels after every pair.

| Format | Scalar reference | Specialized |
| --- | ---: | ---: |
| G8B8 | 3.391 | 0.716 |
| R8B8 | 3.363 | 0.632 |
| V16U16 | 3.706 | 0.730 |
| A8B8G8R8 | 2.672 | 0.297 |
| B8G8R8A8 | 2.742 | 0.449 |
| R8G8B8A8 | 3.120 | 0.517 |
| L16 | 3.119 | 0.527 |

## Windows64 menu pointer and linear texture rows cd091433cd

Latest forerunner.exe, halo.exe and the Windows64 build matched SHA-256
cdbb6b639ca07fcbb45f0db861ae952e54025605ccf3b07abee7628e5ba4b311.
Previous/halo.exe and Latest/config.toml hashes unchanged. Guarded Vulkan
desktop startup and simulation advanced with no reported failures on
c0837526, 941c55ae and 4f916e2b. Peak VRAM delta 437 MiB.

224 checks passed in the combined OpenXR input/render, settings and
texture run. One settings check found a three-pixel overlap. Moved the row
and buttons, then all four settings tests passed. Synthetic tests exercise
offset controller rays at three depths, cylinder and quad hit coordinates,
off-panel rejection, held-trigger suppression and left-handed trigger
ownership. No live headset, visual fit or sustained FPS claim.

Same Windows x64 clang -O2 paired scalar/reference method as below, median
milliseconds per 1024² base-level conversion. Bytes matched after each pair.

| Format | Scalar reference | Specialized |
| --- | ---: | ---: |
| A1R5G5B5 | 2.158 | 0.361 |
| X1R5G5B5 | 2.135 | 0.318 |
| A4R4G4B4 | 2.500 | 0.534 |
| L8 | 1.387 | 0.143 |
| AL8 | 2.309 | 0.134 |
| A8 (second batch) | 1.976 | 0.108 |

## PC linear rows and tracked scope 765482367b

Windows64 build and both installed Latest executable names matched SHA-256
`ec0ade28b702a1be7a49eee7d904e8815af24adf1dc6f98a82c9037139540d09`.
Previous/halo.exe and Latest/config.toml hashes preserved. Zoom Position
and its configuration key were present in the installed binary.
Guarded Vulkan desktop simulation advanced on c0837526, 941c55ae and
4f916e2b. Peak observed VRAM delta 432 MiB.

216 OpenXR input, render and settings checks and 8 texture checks passed.
Synthetic lens checks cover depth scaling, horizontal disparity, matched
vertical position, launcher mirroring and near rejection. Hardware fit,
occlusion and perceived sharpness remain unverified.

Windows x64 clang -O2, 1024×1024 PC linear base level, volatile function
pointer dispatch, four conversions per timed sample, alternating order,
one warmup and nine measured pairs, byte comparison after each pair.
Median milliseconds per conversion, excluding IO and GPU work.

| Format | Reference | Row dispatch |
| --- | ---: | ---: |
| A8R8G8B8 | 1.388 | 0.066 |
| X8R8G8B8 | 1.948 | 0.065 |
| P8 with palette | 1.383 | 0.227 |
| A8L8 | 1.773 | 0.539 |
| RGB565 | 2.508 | 0.310 |

No sustained frame rate comparison in this check.

## Windows OpenGL upload reuse and stick clicks 8e483e6581

Windows64 build, Latest/forerunner.exe and Latest/halo.exe matched SHA-256
`68e8bf14cff6ca5f477466c3ec712554309653e50dcbb2919cdf1106ac07b4c4`.
Both click labels and keys were present. Previous/halo.exe and Latest/config.toml
hashes unchanged. Guarded OpenGL load and simulation checks advanced on
c0837526, 941c55ae and 4f916e2b with explicit device evidence. Observed
desktop VRAM delta peaked at 136 MiB. No equivalent FPS comparison.

194 input and settings tests, 14 texture tests and 14 renderer admission
tests passed. Synthetic checks exercised click assignment, automatic stick
roles, voice and pause priority, 256 smaller scratch requests reusing one
buffer, growth, oversize allocation and repeated cleanup. This does not
establish physical headset comfort, tracking or remote gameplay acceptance.

## OpenCE texture conversion and curved HUD a49fe4070a

Windows64 build, Latest/forerunner.exe and Latest/halo.exe SHA-256
`d3a3f60821ea9cdc4cfb1eef024bd4cdde5252b2826daa7c4ff670eef317954a`.
Previous executable and Latest config hashes unchanged. Both setting and
label found in installed executable. Vulkan desktop simulation advanced
on c0837526, 941c55ae and 4f916e2b. Observed peak VRAM delta 426 MiB.

198 affected tests passed across texture_decode_rows, openxr_input and
settings_sections. Synthetic HUD widths 640, 1280 and 2560, closest depth
edge fit, stereo vertical agreement and drawing-state isolation checked.
Physical readability, aiming and comfort remain open.

Windows x64 clang -O2 CPU microbenchmark, 1024×1024 swizzled input,
four conversions per sample, alternating order, one warmup pair, nine
measured pairs. Median ms per conversion, original scalar vs integrated
decoder, identical output checked after each pair.

| Format | Scalar | Integrated |
| --- | ---: | ---: |
| A8R8G8B8 | 2.641 | 0.225 |
| X8R8G8B8 | 2.508 | 0.222 |
| P8 with palette | 2.460 | 0.556 |
| A8L8 | 2.873 | 0.564 |

Excludes IO and GPU upload. No frame rate or end-to-end load time claim.

## Optional OpenXR curved menus efc32e7edc

Windows64 build and both installed executable names match SHA-256
`c24e8249cfc2777694f52f8c2d3a438b736db03417a64b5061f250da6cc6ecde`.
Latest/config.toml and Previous/halo.exe hashes preserved. 26 affected
rendering and settings tests passed, including panel aspect, image, radius
and angular width at 1, 2 and 3 metres. Vulkan desktop startup and simulation
passed on c0837526, 941c55ae and 4f916e2b, peak observed VRAM delta 438 MiB.
Check visual comfort, curved menu selection, quad fallback and frame pacing
on hardware. No physical runtime submission or FPS claim.

## Shared eye projection and mirror a98ada28d9

Latest forerunner.exe, halo.exe and Windows64 build matched SHA-256
`37f3519b39e34f17a18895aed33529739a9a06b7b400db197b731a886da95de6`.
Previous/halo.exe and Latest/config.toml were unchanged. Vulkan desktop
load and simulation checks passed on c0837526, 941c55ae and 4f916e2b
with 441 MiB peak observed desktop VRAM delta across the checks.

215 checks passed across test_openxr_input, test_openxr_render and
test_settings_sections. Synthetic asymmetric views used 64 mm separation
at 1 m and maximum requested HUD width. Left and right mirror cases
made zero desktop surface dimension queries and fallback made one.
No physical headset, sustained gameplay or FPS comparison in this run.

## OpenXR modal UI 52c4c31ff3

Windows64 Latest forerunner.exe and halo.exe matched build SHA-256
`545eb08ae1e721300dfed96434a991ae89ad05c7d31e423f7df0de7cd716e200`.
Previous/halo.exe and Latest/config.toml hashes were unchanged. Guarded
Vulkan desktop load and simulation checks passed on MegaWorld supply
(c0837526), restored Zombie Apocalypse (941c55ae) and enhanced kit
(4f916e2b). Peak observed desktop VRAM delta was 438 MiB.

214 tests passed across test_openxr_input, test_openxr_render and
test_settings_sections. The simulated overlay case exercised 12 transitions
to the menu layer and back to stereo with two retained MSAA textures.
Removing the Guide condition fails this regression. This checks routing.
Verify actual panel contents, pointer focus, HUD visibility and comfort in
the headset. No headset timing or FPS gain measured.

## PC imports, VR scope and network throw direction 5e2dd95239

Latest Windows64 forerunner.exe and halo.exe matched build SHA-256
`582a3ef736f5f833a3567694747ad0d7b8b996f50c54ccd6d582ca96896831e3`.
Previous executable and Latest configuration hashes were preserved.
The guarded Vulkan desktop checks loaded MegaWorld supply, restored Zombie
Apocalypse and enhanced kit and advanced simulation. 212 tests across
test_openxr_input, test_openxr_render and test_settings_sections passed.
Host and client role fixtures checked wind-up, in-hand, release and blocked
or busy hand fallback. Verify actual remote trajectories against a second
player and inspect the zoom window, HUD and free hand in a headset.

A temporary native Windows harness compared the cabinet match copy to a
bytewise reference across 286,720 combinations of ring position, offset and
length. All outputs and positions matched. For the old and new disc readers
a simulated 16,385-byte file, 1,024-byte chunks, 211-byte reads, 113-byte writes
and partition above 4 GiB gave identical output. Both rejected a one-byte
truncation. The importer made one seek instead of 17 in both cases.
This does not measure frame time or end-to-end install speed.

## PC custom weapons, packed text and VR controls 59a0bbe6e9

Windows64 Latest `forerunner.exe` and `halo.exe` matched the development build
`0669a000390e852c06eb13017799494087598c5bac3d6d3b94e05bd1a971e8cf`.
Previous executable and Latest configuration hashes stayed unchanged.
213 distinct checks across test_ce_weapon_list_slots, test_unicode_line_breaks,
test_keyboard_glyphs, test_openxr_input and test_settings_sections passed.
The compiled fixtures cover authored and restricted weapon slots, packed glyph
boundaries, four extra face actions, and horizontal scope disparity with no
vertical offset. On Vulkan, MegaWorld supply, restored Zombie Apocalypse and
enhanced kit loaded and advanced simulation in bounded desktop checks.
No headset comfort, live network, Japanese screenshot or FPS result is implied.

## PC pipeline preparation and OpenXR UI d46372d241

Both Latest executables matched the Windows64 build SHA-256
`65a53c153a598b2020ac303901f17cb3c434c528be1de45ae4fd57cca85a6fca`.
Previous executable and Latest config hashes stayed unchanged. All 230 checks passed
across test_bgfx_model_effects, test_openxr_render, test_openxr_input and
test_settings_sections. Guarded Vulkan desktop sessions loaded and advanced
MegaWorld supply, restored Zombie Apocalypse and enhanced kit. No physical headset
was tested. Check the outer edges of the menu, objective text, ammo, shields,
chat and world markers with both eyes and confirm a comfortable convergence.

Extracted prep_pipelines_frame from 75188af2b4 and d46372d241 into one Win64
clang -O2 comparison. Fixed clock, 101 batches, 1,200 keys, first key pending
through batch 100. Both submitted all 1,200. Timer calls fell from 62,000 to
1,303 and pipeline attempts from 1,300 to 1,202. This measures scheduling work
only. Actual driver time and sustained VR frame pacing remain unmeasured.

## OpenXR aim and feedback, 62ec197b46

Windows64 Latest SHA-256 `37f78cd2d8e495073245778b091b7bc98ceb338ce62274f8defcd90966d51337`
matched both executable names. Previous executable and Latest config hashes stayed unchanged.
208 checks passed across test_openxr_input, test_openxr_render and test_settings_sections.
Simulated controls covered zoom filtering in both input and rendering, fast turn bypass,
brace release, vibration overlap and disabling feedback during an active pulse.
Vulkan desktop launch and simulation passed on MegaWorld supply and restored and
enhanced kit Zombie Apocalypse. Physical headset checks below remain open, including
scope steadiness and vibration during live combat.

## PC upstream integration d993ad426b

Windows x64 built and installed via `Latest/Build Latest.bat --no-pause`
with `FORERUNNER_SMOKE_RENDERER=d3d11`. Both `Latest/forerunner.exe`
and `Latest/halo.exe` matched `build/windows64/halo.exe` at SHA-256
`047af4dcb8c64b9022b1724d13cc6aacd890fbac76bfa1e0efe91ebc623bab80`.
The hashes of `Latest/config.toml` and `Previous/halo.exe` were unchanged.

The guarded map checks confirmed Direct3D 11 on a GeForce RTX 4070 Ti,
640 × 480, hidden, 30 FPS cap. All three reached the simulation check and
exited normally. Times include the requested observation interval.

| Installed map | Map / mode SHA-256 prefixes | Elapsed |
| --- | --- | ---: |
| megaworld_19_extraction_supply | c0837526 / 3ebc17a6 | 31.01 s |
| zombie_apocalypse_restored | 941c55ae / 10ff8461 | 30.91 s |
| zombie_apocalypse_enhanced_kit | 4f916e2b / 710d7ada | 30.86 s |

66 focused checks passed across `test_cache_copy_header`, `test_online_games_list`,
`test_input_stall_latched`, `test_mcc_bgfx_textures`, `test_queue_reset`,
`test_water_mips`, `test_mcc_native_smoke`, `test_map_approval` and
`test_join_reasons`. Coverage includes interrupted copy recovery, a 64-name
browser rotation and trigger release after relay silence with one-shot controls
preserved. These checks cover local behavior. Live network loss, in-headset
rendering, sustained frame pacing and visual comparisons remain separate.

Compared the allocation and packing blocks of `mcc_texture_prepare` in
`fd4c10f2d8` and `d993ad426b` with the real `mcc_bitmap_pack` in a temporary
Win64 clang -O2 harness. For each format, a 1024 × 1024 2D in-memory chain
with 11 levels matched byte for byte through the final 128-byte alignment.
Measured source copy, materialization and free with QueryPerformanceCounter.
After two warmup batches per path, the harness alternated order for 19 batches
per path, four chains per batch. Times below are microseconds per chain.

| Format | Old median | New median | Old slowest batch per chain | New slowest batch per chain |
| --- | ---: | ---: | ---: | ---: |
| DXT1 | 25.60 | 10.50 | 58.10 | 14.60 |
| DXT3 | 335.35 | 163.85 | 398.65 | 177.60 |
| DXT5 | 340.80 | 170.20 | 387.77 | 221.72 |

Eligible textures now need one allocation instead of two. This isolated CPU
measurement excludes disk reads, GPU uploads and gameplay frame time.

## PC texture binding and Guide performance, cfa90ebdc

Windows x64. Compared the previously installed SHA-256
`ba9cf4a95e7c565945bc5fb2066097e5b90ecf2ff4bc407d07257d4c6328fe81`
with `010e6a826fedcf44854268d8336f3599f614147557369c131ae93a96a41241f1`.
Adapted Milenko's ChupathingyCE 9405047b47 and 64242cf701 under GPLv3.
Standard bgfx binds only hash the stage palette for P8. MCC and GL
already did this. The Guide caches row membership for its compiled
platform while keeping values live and checking Steam and Workshop offers.
Thirteen focused texture, Guide and settings tests passed. The renderer
thread mode and GPU memory limits are unchanged.

One run per binary per backend on RTX 4070 Ti. Used tools/bench.py
run and summarize with stock Blood Gulch Slayer, seed 1, hidden 1280×720,
native MSAA 2x, audio and vsync off, uncapped. Recorded inputs from
pc-sustained-998a/inputs.bin (ea652f10), map 50fe5240. Measured ticks
900–1799. Each complete 1,800-tick file matched the reference with
no warnings, SHA-256 dfc2886b3a348c7be8aa56b76aa6de0414f77dc64907688ca6f9aa99d426581b.
Checked actual renderer in each out.log. The 1% low uses the mean of
the slowest 1% of frames. CPU timing was unavailable.

| Backend and binary | FPS | 1% low | Median ms | P95 ms | P99 ms | Worst ms |
|---|---:|---:|---:|---:|---:|---:|
| Vulkan ba9cf4a9 | 633.83 | 370.62 | 1.479 | 2.127 | 2.481 | 6.826 |
| Vulkan 010e6a82 | 849.32 | 489.82 | 1.128 | 1.594 | 1.831 | 6.341 |
| D3D11 ba9cf4a9 | 906.41 | 386.44 | 1.049 | 1.502 | 2.179 | 5.181 |
| D3D11 010e6a82 | 1224.01 | 472.71 | 0.773 | 1.140 | 1.771 | 3.855 |

Private playtest-data receipts in table order are pc-palette-ba9cf4a9-1797164568,
pc-palette-010e6a82-1797164715, pc-d3d-palette-ba9cf4a9-1797164824 and
pc-d3d-palette-010e6a82-1797164893. Peak desktop free VRAM deltas
were 439, 406, 104 and 107 MiB. These are desktop samples, not process allocations.

OpenGL 640×480 uncapped, F3 then Q, seconds [10,16). Guide Settings
median fell from 0.795 to 0.616 ms and P99 from 1.124 to 0.819 ms.
Both captures showed the same eight rows and values. Private receipts
pc-guide-nyepv2r1 and pc-guide-xq_4tqyn. These are menu timings only.


Two local LAN clients, Vulkan at 1280×720 capped at 60 FPS. Death Island
driver fixture 504a21e49adbc95d222a0f607b6fd6b0fb2643ec5c42e38e2abcea5cbf05d181
without a sidecar. The host walked between BSPs 0 and 3. Seconds [5,77)
from the first map frame, one session per build.

| Role and binary | Transfers | FPS | 1% low | P95 ms | P99 ms | Worst ms | Worst from 15 s, ms |
|---|---:|---:|---:|---:|---:|---:|---:|
| Host ba9cf4a9 | 18 | 59.22 | 28.99 | 17.017 | 24.719 | 108.159 | 41.779 |
| Host 010e6a82 | 17 | 59.49 | 31.99 | 16.895 | 22.531 | 103.969 | 35.499 |
| Guest ba9cf4a9 | 0 | 60.00 | 57.85 | 16.751 | 17.068 | 17.881 | 17.881 |
| Guest 010e6a82 | 0 | 60.00 | 58.26 | 16.670 | 16.963 | 17.641 | 17.641 |

Private receipts pc-seam-ba9cf4a9-1797166262 and pc-seam-cfa90ebd-1797165510.
Desktop free VRAM fell by up to 1096 and 1114 MiB respectively. Excluded
pc-seam-ba9cf4a9-1797165919 because the guest moved instead of the host.
Candidate guest samples showed remote absence in 34 one-second samples and
reappearance after all eight returns at ticks 420, 660, 930, 1170, 1440,
1710, 1920 and 2190. Distant visibility remains unverified. The initial
crossing still hit 103.969 and 83.982 ms frames at 8.54 and 8.63 s. The
MCC path already skipped redundant palette hashing. Crossing counts differ
and no regional performance improvement is attributed to these changes.

Guarded Windows64 update passed rendered startup, simulation advance and
clean exit for MegaWorld c0837526/3ebc17a6, restored 941c55ae/10ff8461
and enhanced 4f916e2b/710d7ada (30.84, 30.77 and 30.80 seconds). Latest
forerunner.exe and halo.exe both matched the candidate digest above.
Installed discovery returned 38 features and all three pairs. Previous/halo.exe
and Latest/config.toml hashes were unchanged.

## PC Latest 2fececc3

Windows x64 0.9.1-dev, runtime source 2fececc37. Both installed names
match SHA-256 0b44639617d7bddc8a1573fb0da711e802503d28405213b43dbbd20224faa4ec.
Native discovery returned 38 features including mode.conquest_locks.v1.
The guarded updater rendered each map to its 150-tick check and exited
normally. All three map and mode hashes were checked again after installation.

| Map | Cache / mode SHA-256 prefixes | Seconds |
|---|---|---:|
| megaworld_19_extraction_supply | c0837526 / 3ebc17a6 | 30.84 |
| zombie_apocalypse_restored | 941c55ae / 10ff8461 | 30.76 |
| zombie_apocalypse_enhanced_kit | 4f916e2b / 710d7ada | 30.70 |

Previous/halo.exe and Latest/config.toml hashes were unchanged. Installed
smoke used isolated saves. This does not qualify a 1.0 feature freeze.

Spark multi-page evidence on earlier 84d7afae only. Receipt
GuiltySpark-QA-d49eb02588bf/prisoner-light-edca1b/acceptance.json,
SHA-256 1fca89f0836536b6774c1ecb1a4566e1c59d5e62a5d2dde61d7859b33542efdd,
records CE609 cache b7ae2158284af0eff2c3f9467ec803209d9c92d0ef820dcb70510784aa070c86.
Two edited 256×256 pages e5c50451-0 and e5c50451-1 read back with zero
errors on D3D11, Vulkan and GL. Keep this separate from the current
single-page run and multi-region visual acceptance.

## PC regional guest traversal 2fececc3

Private playtest-data/pc-seam-2fececc3-1797161032. Both staged peers matched
0b44639617d7bddc8a1573fb0da711e802503d28405213b43dbbd20224faa4ec
and loaded megaworld_death_island_driver on Vulkan, exact private map
504a21e49adbc95d222a0f607b6fd6b0fb2643ec5c42e38e2abcea5cbf05d181.
Same PC, 1280×720, 60 FPS cap, hidden clients. Native scripted mouse and
movement keys drove the guest from (-207.783,496.712) at yaw -69.
The first attempt used the other spawn, missed the path and is excluded.

Through tick 2400 the host recorded 17 transfers, 0 to 3 and back eight
times then outbound again. The host held masks 1 and 9, the guest 1 and 8.
On the guest the remote host body was absent in 34 samples during separation
and present by the first logged sample after all eight returns (ticks 420,
660, 930, 1110, 1380, 1650, 1890, 2160). This is one-second sampling.
The host never reported the stationary player dead. Over 80 paired local
tick labels the moving guest's maximum XY difference was 0.2251 at 1500.
This comparison includes prediction and sample timing. It does not verify
immediate replication, combat, occupied vehicles or independent computers.

| Seconds [5,77) | FPS | 1% low | P95 ms | P99 ms | Worst ms |
|---|---:|---:|---:|---:|---:|
| Stationary host | 60.00 | 58.05 | 16.743 | 17.036 | 17.843 |
| Moving guest | 59.97 | 53.31 | 16.690 | 17.058 | 37.267 |

Peak desktop VRAM delta 1045 MiB. Guest worst from second 15 was 25.411 ms.
This reversed the driving role from the 998a0448 host baseline. It does
not establish a fix for the earlier 92.43 ms cold crossing.

## PC creator candidate 2fececc3

Native Conquest fixture passed locked and unlocked scoring, absence of
a binding, contest updates, snapshot and replay. Seven compiled-discovery
and launcher checks passed including custom mode admission and rejection
outside multiplayer. A campaign fixture cannot require Conquest locks.
Live Team King on a corresponding authored scenario remains open.

Spark 8b21e2c9 Longest CE609 cache SHA-256
9772a16daf3c426b6c3946e30aeec9de27520a10ac5017972ec7b34359e4bda5
ran through the standalone launcher with a local scripted player. All
three runs reached tick 1680. BSP 0 page e4c50351-0, 256×256, nine
material ranges matched the earlier decoded RGBA8 digest
320b7e9688e9fbc50d241f2c9a311577155c5954db1562b4d1698f99e7313290.
Each candidate's six sampled periodic frames after frame zero contained
nonblack pixels. Sampling does not rule out shorter visual faults.

Desktop 640×480, 30 FPS cap, first five map seconds excluded. Frame
statistics use the existing bench summarizer. The moving bot followed
different paths. These are functional timings, not throughput comparisons.

| Runtime and backend | Frames | FPS | 1% low | P95 ms | P99 ms | Worst ms |
|---|---:|---:|---:|---:|---:|---:|
| 84d7afae Vulkan | 1550 | 30.00 | 29.31 | 33.336 | 33.340 | 43.989 |
| 2fececc3 Vulkan | 1549 | 30.00 | 29.98 | 33.337 | 33.340 | 33.423 |
| 2fececc3 D3D11 | 1546 | 30.00 | 29.96 | 33.337 | 33.351 | 33.462 |

Retained private receipts under playtest-data/private-spark in the
9772a16daf3c-standalone-0b44639617d7 directory, private-spark-5vttzkqv
and private-spark-4h2vflxb. Peak desktop free VRAM deltas were 447 and
145 MiB respectively. This is single-page native gameplay evidence.
The 370 MiB Vulkan burst supersedes 353 MiB for the conservative QA
estimate. Two concurrent budgets cover the 1241 MiB delta plus 455 MiB
burst observed in the alternate spawn control.

## PC Latest 84d7afae

Windows x64 0.9.1-dev, build 84d7afae3b. Installed discovery and map checks
passed. Latest/forerunner.exe and Latest/halo.exe both have SHA-256
f5619c4d0424113d742ed28eb1654dc444703e8d6a633ca926e6bc8666faae95.
Previous/halo.exe and Latest/config.toml hashes were unchanged.
MegaWorld supply, restored Zombie and enhanced kit reached 150 ticks and
exited successfully with graphics enabled in 30.81, 30.75 and 30.81 seconds.
This confirms rendered startup and simulation, excluding visual review,
sustained pacing, multiplayer and full mission completion.

## Windows graphical QA calibration

Local measurements, 12,282 MiB NVIDIA adapter, Win64 1ce51ec9c. Hidden
640×480, capped 30 FPS. NVIDIA SMI sampled desktop-wide free memory
approximately every 1.5 seconds. These changes include other applications,
can miss short peaks and are neither process allocations nor minimum PC
specifications. Disposable data and profiles, one client at a time.

| Check | Starting free MiB | Lowest free MiB | Peak delta MiB | Largest interval drop MiB |
|---|---:|---:|---:|---:|
| Default updater, three sequential installed maps | 11001 | 10861 | 140 | 75 |
| Subsequent 84d7afae updater, same maps | 10919 | 10615 | 304 | 144 |
| MegaWorld D3D11 scene and textures | 11004 | 10692 | 312 | 181 |
| MegaWorld Vulkan scene and textures | 11004 | 10513 | 491 | 353 |

All eight runs reached the delayed 150-tick marker and exited normally.
MegaWorld c0837526 / 3ebc17a6 BSP 0 returned 22 pages on both requested
backends, 114089 vertices and 59434 triangles. These are native capture
measurements. They do not validate a new Spark GPU bake, visual quality,
LT2, long gameplay or large crossings.

Updater calibration uses the higher of the two observed batches (304 + 144 MiB).
Admission reserves observed peak plus one measured burst per concurrent
rendered client. The conservative fallback for unmeasured single-client
checks is the largest capture above. Graphical peer comparisons reserve
two such clients. Functional capture and peer runs use 640×480 at 30 FPS
under constrained headroom. Explicit peer settings and benchmark sizes
stay intact. These estimates are local QA inputs. Recalibrate with fresh
watchdog logs when workloads change. Reduced headroom was tested with
synthetic telemetry without intentionally exhausting the desktop GPU.

## PC multi-page capture and interrupted settlement

Four focused tests passed under the shared CPU guard on Windows. A
synthetic two-page capture retained page 0 and identified missing and
truncated page 1 by bitmap and index. Restoring page 1 preserved both
distinct hashes and its two material references. The existing scene and
renderer validation test also passed. Spark fc992d0d reported independent
Prisoner compiler readback with deterministic input. A GPU-baked gameplay
cache for that test has not been delivered.

The native Windows gear backend rejected both truncated and checksum-damaged
escrow records without changing their bytes in disposable storage. After
the test restored the original file, a fresh process settled two items,
both powerups, one extraction and one objective reward. Another fresh
process confirmed the same balance and byte-identical settlement. This
tests local recovery with a fixture identity. Automatic repair, live account
authentication and network reconnection were outside these checks.

## PC installed peer comparison 1ce51ec9c

Installed catalog, custom receipt admission, settings preservation and
no unsolicited server passed four compiled checks. Windows peer staging
previously reused an old executable or map directory. Both negative
cases reproduced before the fix. Fifteen targeted staging and workload
checks passed after the change. Plain dummy-video, null-renderer
comparisons retain the shared lock, CPU and memory guard, deadline and
child cleanup. The --window switch, wrappers and custom environment overrides retain
graphical admission.

Same-PC Blood Gulch 50fe52406f075d975e24100a65b26ff696458023dd3509878953052ab0ef858f,
both peers from Latest/forerunner.exe below. Private logs retained under
playtest-data/pc-lan-1ce51ec9/runs/bloodgulch.AB.1. Scripted events, 62
matched seconds, zero tick offset, 110 position pairs, mean 0.045 and max
0.09647 world units, maximum aim difference one degree, six corrections.
Grenade counts differed by one at ticks 600, 1230 and 1650 and matched
at 630, 1260 and 1680. Final kills/deaths were 3/2 and 2/3.

Prediction drift compares displacement per tick, separately from position
samples. The unmodified verdict passed with 318 of 1549 ticks apart, mean
0.132047, peak 102.644890. Both large intervals ending at 960 and 1200
(102.644890 and 101.653984) contain the explicit network_test_gather
host move of player 1. Other intervals peaked at 0.021376. Six targeted
comparator checks passed. Reanalysis keeps all intervals and thresholds.
This establishes timing overlap, not exact sub-tick attribution, nor the
cause of any earlier run without its logs. No change to network gameplay.
No graphics, distant residency, dedicated scale or Internet claims.

## PC Latest 1ce51ec9c

Win64 0.9.1-dev, 2026-12-13. The installed executable and its compatibility
copy both match the tested SHA-256
44347b21937f7716597a8a04f6f9b8545169c7e671a74a119746505c71411170.
The guarded two-worker build and installed native discovery passed with
37 features. Installed map and mode hashes match the three PC baseline
pairs below. The updater ran headless with 2378 MiB VRAM free. MegaWorld
supply, restored Zombie and enhanced kit loaded, completed their 150-tick
markers and exited cleanly in 30.55, 30.52 and 30.55 seconds respectively.
Configuration and Previous executable hashes matched before and after.
This leaves graphics, sustained frame pacing and ordinary mission play open.

The previous code reproduced the missing marker at the activation-to-ready
transition in regional-air-action. After fixing guidance, 95 native transport
cases passed. After adding Field Kit route diagnostics, 13 targeted cases
passed including stale selection, guest use, squad objective negative
control and debrief. Counts overlap. These use native logic in fixture worlds.

The private launcher test reproduced acceptance of a lighting page from
the wrong scene. Two focused tests passed after binding the scene to the
selected cache, checking both logs and requiring a complete native BMP.
Read-only review found 5/5 structurally complete Vulkan and 4/4 D3D11
frames on the older 8b21e2c9 Longest receipts and 1/1 on private-spark-lxzb2yi9.
File structure alone does not prove image fidelity.

## PC Latest dd0104adc

2026-12-13. Two-worker Windows64 incremental build under the shared
Spark lease after the desktop job released it. CPU admission reported
13,293 MiB RAM, 17,156 MiB commit, 511,310 MiB minimum free disk and
6 ms scheduling delay. The native updater selected headless simulation
at 70% GPU, 2,739 MiB free VRAM. No changes to Windows or user applications.
All three installed map and sidecar hashes matched the PC baseline table.
Each loaded in isolation, completed the 150-tick marker and returned 0
without detected errors. Elapsed times were 30.62 s for MegaWorld supply,
30.49 s for restored Zombie and 30.53 s for the enhanced kit.

Post-install discovery reported Windows x64 0.9.1-dev dd0104ad, 37 features
and all three pairs. Latest/forerunner.exe and Latest/halo.exe both matched
the tested binary SHA-256
ec1c4a775a43435d1bb9c1265f486ccfd677618d699d68dfe91bf666163f740d.
Latest/config.toml and Previous/halo.exe matched their pre-update hashes.
Focused updater and smoke tests passed 21/21. The earlier focused cleanup
and guard set passed 16/16 with overlap. Keep graphics, pacing and full
multiplayer gameplay open. Do not attribute earlier timings to this binary.

## PC candidate and retained regional reunion, 2026-12-13

Guarded incremental Win64 build with two workers, source 73786afdee,
SHA-256 c58aaf5489f534ee3a948ad31d6d68967d9ec9fcffb3b6cbd2abe05c1d01b1a8.
Native discovery reported 37 features. The candidate admitted all three
installed pairs from the PC baseline table as Extraction, zombieSurvival
and firefight respectively. These are preflight results.

Reanalysed existing same-PC LAN host and guest logs for Death Island
driver 504a21e49adbc95d222a0f607b6fd6b0fb2643ec5c42e38e2abcea5cbf05d181,
no mode. For each host switch 5 transfer from BSP 3 back to 0, compare
net_compare paired samples before the next departure. First shared tick
means both bodies present on both peers. Distances are in world units.

| Private run | Walker | Return ticks | First shared ticks | Both present | Max difference |
|---|---|---|---|---:|---:|
| pc-seam-998a | host | 365 676 985 1294 1606 | 390 690 990 1320 1620 | 21/21 | 0.104 |
| pc-seam-998a-prep64 | guest | 374 688 999 1309 1621 | 390 720 1021 1320 1650 | 18/19 | 0.150 |
| pc-seam-bgfx-prep64 | host | 367 676 987 1298 1608 | 390 690 990 1320 1620 | 21/21 | 0.103 |

All 15 pedestrian returns eventually reunited. At tick 690 after the guest
returned at 688, the guest lacked the host body. It was present at 720.
An absent unit index alone cannot establish death. All 60 samples with
both bodies agreed on teams, health, shields, scores, deaths, weapons,
rounds, grenades and riding state. Equipment and damage stayed constant.
Roughly one-second sampling cannot establish immediate visibility. These
older binaries and this route leave current-build combat, vehicle transfers,
independent computers and scale open.

The log comparator previously reported a three-second absence at tick
150 for separate misses at seconds 5, 9 and 13. A later continuous absence
at 13–15 was dated to the first miss as well. Both regression cases failed
before the correction. Seven focused checks passed after clearing streaks
for fields absent from the next comparison. The same three log pairs
retained identical metrics and six divergence reports each with three
seconds skipped. The generic comparator still counts nonresident units
as alive-state differences. No tolerance was changed.

Admission at 38% GPU with 9363 MiB VRAM free held the graphical pass.
No new timing result or installation. Both Latest hashes, config and the
Previous executable matched the pre-build values.

## PC Conquest snapshot boundary

The focused tools/test_conquest_outputs.py harness first reproduced a
partial King result when only the base state fit. The outer writer still
returned a postgame prefix after King rejected an undersized buffer.
Both cases now return zero. Full state, first join, repeat, wrong hill ID
and truncation checks passed with extracted production functions and stub
device groups. No change to ticket, capture or wire format. This does
not establish live Conquest or remote-region reunion.

## PC baseline verification, 2026-12-13

Installed Win64 0.9.1-dev from 998a0448f7. Both Latest executables SHA-256
8d3a6805295d5412be8a7668d725fdf19d6e6c3644953f835bf11561dc844ae9.
SDL3.dll 1f98969319302a100931f4385e5918a0bd53ab07773040682d22e7edb54858c0.
The installed native validator returned these MCC13 pairs. Each row
lists the full map and sidecar SHA-256 in that order.

| Installed basename | Map | Mode |
|---|---|---|
| megaworld_19_extraction_supply | c0837526cf79f22fd590c6afde2f0e59b1fae4f4087bc84404d52613e27f5400 | 3ebc17a64c9e6f03452f1688ed9b8430cef43c3633c50b4542ea0bd9a027e707 |
| zombie_apocalypse_restored | 941c55ae6bee6bfd506c1b40bce25aee59b347e5b3e03f6214162d92f8d037ff | 10ff846165eddfdb0e2564c1fceb983817e27448d07bad6488df2315ae9aa043 |
| zombie_apocalypse_enhanced_kit | 4f916e2bb1b63189ac8d063f3cb31a6a6ea9426159de66dc36bca730a26f56bf | 710d7ada82655b1e1c418c2d7bce9d347167b6e2c8887459b0b2ad323d561398 |

`python tools/forerunner_playtest.py --check-installed` returned the installed
revision, 37 feature declarations and the three native receipts. Authoring
discovery reported 373 map functions, 562 settings and 25 requirements.
The launcher resolved all three pairs with Latest/forerunner.exe and both
optional library sets. The dry run intercepted run_private_pair before staging.
The installed legacy MegaWorld preview is still preserved. These checks
establish admission and selection by the tools, not the ordinary menu result.

31 distinct Spark discovery and playtest tests passed across focused runs.
They cover custom mode validation without a rebuild, rejection of changed
and incomplete inputs, config preservation, no unsolicited server, rollback,
busy installation refusal and update selection drift. Four shared join-message
checks passed including standalone C89 compilation. The client text changes
remain source-only. A 70% busy GPU with 3033 MiB VRAM free failed admission.
No build, graphical session, release update or playtest promotion followed.

## PC QA interruption and coordination, 2026-12-13

Resume from 2b4bcd6621 and retain installed 998a0448f7. Windows logged
Kernel-Power 41 at 00:08:47 local, bugcheck code 0. The event confirms
an unclean shutdown. It does not identify the cause of the freeze.
All four private pc-wave clients logged debug.exit_after by 23:57:13
on Dec 12. The monitors timed out, so their resource data is incomplete.
The later pc-candidate-bench summary has zero completed runs. Keep the
validated control and candidate replay identities below. No abandoned
Forerunner clients, QA Python workers or managed scratch lock were found.
The active Spark compiler tree had a live parent and Spark stopped its
own batch. Remaining Node processes belonged to the desktop tools.

Run `python tools/forerunner_build.py --check-resources` before intensive
work. Exit 2 means defer and inspect the reason. Never force entry or
remove a foreign lock. The managed build, benchmark, native smoke,
render check and LAN comparison now reserve one Windows per-user slot
at %LOCALAPPDATA%\Spark-Forerunner-intensive-v1.lock. Spark's
withIntensiveLease and Forerunner's intensive_lease excluded one another
in both directions using an isolated directory. Existing scratch byte,
reservation and link checks still apply. For custom PC QA use
net_compare.qa_batch before staging and net_compare.start/stop for every
client, or run_owned with a timeout. Raw commands outside these wrappers
do not participate. Interactive user sessions are never cleanup targets.

| Metric | Admit | Stop managed QA |
|---|---:|---:|
| Physical RAM and commit available, each | ≥8 GiB | <5 GiB |
| VRAM free, graphics | [Measured workload estimate](#windows-graphical-qa-calibration) | Exhaustion, imminent depletion below burst allowance, or three pressured samples |
| Free space on project, destination and temporary volumes | ≥12 GiB | <8 GiB |
| CPU busy | Pause on three readings ≥90% | ≥90% for three readings |
| GPU busy, graphical jobs only | Pause on three readings ≥95% | ≥95% for three readings |
| Scheduler wake delay | Pause on three readings ≥500 ms late | ≥500 ms late for three readings |

Updated by dd0104adc. CPU builds skip GPU telemetry and the VRAM floor.
Graphical QA checks both. If only GPU headroom prevents startup, the
updater explicitly selects the native null renderer before launching.
It still checks the cache and sidecar, startup, 150 ticks of simulation,
diagnostics and clean exit. That result excludes graphics acceptance.
Renderer tests and stress jobs cannot select this fallback.
A low physical memory, commit or disk reading stops the applicable job
immediately. Graphics jobs watch for allocation and device failures in
managed logs, including short jobs that exit before the next sample. For utilization and scheduling, three successive busy
samples block a launch or stop the job. Admission takes extra samples
one second apart only on contention. Wake delay measures oversleep
on the 400 ms CPU sample as a proxy for responsiveness.
The watchdog waits one second between graphical samples and four seconds
otherwise. Missing GPU telemetry
fails closed for graphical QA. This PC uses NVIDIA SMI. Managed runs use below-normal
Windows job priority, up to four compiler workers and 15 minutes for
builds or 10 minutes for gameplay batches, with shorter client limits.
Pressure ends owned jobs and prevents new launches. Retain incomplete
results separately and resume manually in a fresh work folder after
admission. No automatic retry, system tuning or owner process closure.

Lightweight tests only. Network and build suite 66 passed, five skipped.
Follow-up focused suite 22 passed including expired batch refusal, early
wrapper exit, forced supervisor exit, failure, timeout and simulated
low-memory termination of both clients and descendants. These are
overlapping suites. Actual preflight returned 2 at CPU 43%, GPU 77%,
10195 MiB RAM, 8551 MiB commit, 3034 MiB VRAM and minimum 511313 MiB disk
free. No intensive workload was admitted. Loaded game and build behavior
under the new guard remains unmeasured.

## PC integrated pacing and stability, 2026-12-13

Latest 998a0448f7, both executable names SHA-256
8d3a6805295d5412be8a7668d725fdf19d6e6c3644953f835bf11561dc844ae9.
Private Win64 test built from 21758f2c9a plus the renderer changes in 4ffbdad2c,
SHA-256 35f752820118d58d978720d621ae78def4308498b9e35f4dda342dab80b8b8bc.
No promotion. All folders below are private under playtest-data.

### Matched stock replay

RTX 4070 Ti driver 621.40, 16 logical CPUs. pc-sustained-998a, seed 1,
Blood Gulch Slayer, moving and firing solo, hidden window, audio off,
1280×720 native MSAA 2x uncapped. All five replays matched 1,800 ticks.
Compare ticks 900 through 1799 to exclude scene preparation. The 1% low
uses the mean time of the slowest 1% of frames. CPU is sampled process
share of machine capacity over the last 30 samples at 1 Hz. Memory is peak
sampled working set and private bytes in MiB including launch.

| Renderer | Avg FPS | 1% low | P95 ms | P99 ms | Worst ms | CPU % | WS/private |
|---|---:|---:|---:|---:|---:|---:|---:|
| Vulkan Classic |625.06|329.64|2.15|2.63|7.18|6.5|448/2496|
| D3D11 Classic |865.38|369.01|1.62|2.35|5.05|9.3|999/2692|
| OpenGL Classic |624.36|392.04|2.00|2.35|3.67|5.6|552/2284|
| Vulkan OpenRemix ray |140.57|60.89|10.75|12.10|50.92|23.5|4120/6997|
| Vulkan OpenRemix path |69.65|13.73|19.16|46.39|123.71|2.7|2588/5564|

Classic first map frames arrived at 6.87/7.04/6.89 s respectively.
Whole desktop GPU usage averaged about 31/26/42% over 52/55/55 samples.
OpenRemix traced BSP before HUD at two samples per pixel with zero or two
indirect bounces. Scene preparation took 26.04 s on the ray run and 0.66 s
on the later path run. Different cache conditions preclude a speed comparison.
At path tick 1765, present took 121.1 ms including 50.2 ms bgfx and 70.1 ms
swap and pacing. Simulation reported 0.0 ms. LT2 parity remains open.

The updated PC benchmark rejected a GL log labeled Vulkan and accepted
all three matching Classic logs. The later pc-candidate-verified and
pc-control-verified Vulkan runs both produced hashes.txt SHA-256
dfc2886b3a348c7be8aa56b76aa6de0414f77dc64907688ca6f9aa99d426581b.
Exclude their timings due to concurrent application load.

### Populated and regional LAN runs

Same machine two clients at 60 FPS cap, seconds [5,77) from first map
frame. Vulkan megaworld_death_island_driver without mode, SHA-256
504a21e49adbc95d222a0f607b6fd6b0fb2643ec5c42e38e2abcea5cbf05d181.
Both hosts walked five 0–3–0 round trips and one more outbound crossing
with the guest resident in BSP 0. Held masks included 9 then 1. Exclude
pc-seam-998a-prep64 because the guest walked instead. D3D11 restored
Zombie Apocalypse 941c55ae / 10ff8461 had 98 vs 92 peak actors with
matching input schedules, so these are workload observations only.

| Folder and player | Avg FPS | 1% low | P95 ms | P99 ms | Worst ms |
|---|---:|---:|---:|---:|---:|
| pc-seam-998a host |59.61|31.85|16.68|19.04|92.43|
| guest |59.99|55.32|16.74|17.08|33.91|
| pc-seam-bgfx-prep64 host |59.58|32.57|16.81|18.27|109.39|
| guest |60.00|58.10|16.73|17.07|17.62|
| pc-wave-998a-prep64 host |60.00|50.83|16.72|16.98|26.59|
| guest |60.00|57.33|16.74|17.11|18.64|
| pc-wave-bgfx-prep64 host |59.97|46.21|16.73|17.17|38.58|
| guest |59.99|55.58|16.69|17.07|33.63|

First regional frame including lobby took 16.93 vs 18.41 s. Peak host
WS/private reached 1259/3367 vs 1256/3333 MiB. At ticks 245 vs 247
Vulkan device allocation went from 304 calls, 128.27 MiB, 20.4 ms to
294 calls, 98.59 MiB, 28.5 ms. Texture creation went from 292 calls,
21.0 ms to 284 calls, 29.6 ms. Timings overlap. Both private clients
prepared 49 textures totaling 65530 KiB via the existing bgfx draw cache.
The worst warm host frame in seconds [15,77) fell from 43.73 to 29.09 ms
but cold latency increased. Keep display.mcc_texture_prepare_mb at zero
by default. Five focused texture tests passed including reuse, retry
and cleanup. Zombie clients logged timed exit at tick 2610 despite outer
monitor timeouts. Resource records for those runs are incomplete.

These windows cannot certify prolonged leak or crash freedom, visual
continuity, full MegaWorld combat, occupied vehicles, projectile and
physics reunion, dedicated scale and recovery, co-op, Firefight, Forge
or headset pacing. See the Spark contract for the 8b21e2c9 lighting check.

## Win64 custom mode identity and managed install

522de775b39ee2326cb474cd5d15c5cf6d346163, SHA-256
2a63ea88a5453399509bdedfb1e0a4290201a29a1117e458e88496a00a506f99.
21 discovery and pair tests on the development build. The rebuilt
commit passed managed startup and simulation on megaworld_19_playtest
and zombie_apocalypse_restored (30.83 and 30.81 seconds). Latest
received the executable. Its config remained ab6d613d2ab7b6780c2a577f172c6431bbc54f2d4472349da65f9a177ff18104.
Installed and private authoring and discovery JSON matched.

On an isolated copy of c0837526, added mode.identity.v1, selected
Pat.Squad-Operations / extraction and required sleep_until, vehicle_hover
and volume_test_objects. Mode 3dc081bc2ad6e4afcc0c67c43a18c01db14b096650dfe3c2c3716cea6e34e10f.
The private menu selected the intended map, admitted the native hub and
resolved Pelican 7 and Spirit 9. Receipt private-spark-p1b5bsyf.
Win64 Vulkan, 640x480, audio off, 45 seconds from launch. After skipping
120 map frames, 1747 frames had nearest-rank p50/p95/p99/max
10.000/10.546/12.718/30.939 ms. Including startup the worst frame
was 1007.21 ms. No new scenario code was compiled. This checks custom
identity and native dispatch, not new rules or peer synchronization.

## Remote aircraft BSP preparation during private Extraction startup

Win64 Vulkan, hidden 640x480, audio off, identical menu input, 45 s from
launch. Private receipts in playtest-data/private-spark/c0837526cf79-3ebc17a64c9e-<exe prefix>/.
Nearest rank from frames.csv map rows after 120 startup frames, ms.

| EXE prefix / session suffix | frames | p50 | p95 | p99 | max | max including startup |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 769b314ef3e3 / d909w9x5 | 1592 | 10.001 | 13.134 | 19.734 | 164.715 | 954.415 |
| fdc35dc756c1 / ephp6f8c | 1649 | 10.000 | 10.959 | 15.419 | 44.634 | 1012.296 |
| 1a2d94b1c11c / _wo8t8zy | 1698 | 10.000 | 10.342 | 14.346 | 30.991 | 1062.972 |

The baseline predates camera and input imports. After those imports,
temporary probes reproduced 163 ms in HaloScript object_create (0f544335b68e),
156 ms preparing Spirit BSP 11 (ab18cd2962be), 143 ms geometry and
7 ms validation (3e9f55f63981). In ef7e4fa37472 buffer setup took
140 ms for 553 materials versus 3 ms reading and 3 ms compressing.
Probes removed. Skipping occupied pages under the arena lock retained
identical first-fit results in 250,000 generated comparisons with holes,
alignment and fixed addresses. The 153 ms tick in diagnostic fotzatvr
fell to 18.5 and 17.9 ms. Present took 36.6 ms in the first optimized
44.7 ms loop. Initial loading remains slow. This isolates scripted
regional creation at spawn. Combat, crossings, network, VR and Vulkan
driver allocations require separate acceptance.

The private owner build at fd395d7288d9be98d0c5a663e0d5a9550ee91d6b
uses build/private-fd395d728/Play Extraction.bat and adjacent play.json.
SHA-256 0b30145da6bd5b909bbfcdcbe6c23a7e2f6e77814532da91eb5e2755986d2073.
The same private manifest launcher with automated menu input reached
megaworld_19_extraction_supply (11,825 tags) in bgfx-vulkan. Receipt
playtest-data/private-extraction/c0837526cf79-3ebc17a64c9e-0b30145da6bd/private-extraction-u4ryqdc2.
Across 1,732 post-startup frames p50/p95/p99/max were
10.000/10.438/15.917/29.844 ms, with a 17.1 ms simulation tick.
Maximum including startup was 1046.586 ms. Desktop trial only.

Pre-commit development SHA-256
1a2d94b1c11c6a8a11979888bc34c671dfa8be581a3e47a5d52a3fc94b5fcdc8
was built on 7ed29009 with the allocator change pending. The legacy
map has supply flights only. Custom stores have focused native checks,
with a matching authored multiplayer map still needed.

## Private Spark export selection

Win64 receipt checks accepted Be Native (609), Relay Sweep, Enhanced
and restored Zombie Apocalypse, compact clearance and shared landings,
and two-terminal MegaWorld (13). Seventeen discovery tests passed
including changed bytes, missing sidecar, invalid settings and a
mode-incompatible requirement. Binary 828e6f57 staged Relay Sweep from
its sidecar and MegaWorld from its map through the main menu.

After the concurrent AI rebuild, the launcher and ordinary menu clicks
on Win64 OpenGL 640x480, executable
`e91f4131ea9baca69880089bc5be43c45c93a6bb3a3d3367878edaf12ac42918`,
selected c0837526 / 3ebc17a6. The loader reported 11825 tags, native
hub admission, Pelican 7, Spirit 9 and UNSC terminal guidance. At tick
150 health and shield were full and collision allocation failures zero.
Normal exit removed the stage. Receipt and log are in
`playtest-data/private-spark/c0837526cf79-3ebc17a64c9e-e91f4131ea9b/private-spark-pq6brusl`.
This covers menu to spawn only.

## Restored Zombie Apocalypse | standard actors on foot

Private Windows two-client LAN with automated players, restored map SHA-256
`941c55ae6bee6bfd506c1b40bce25aee59b347e5b3e03f6214162d92f8d037ff`,
mode `10ff846165eddfdb0e2564c1fceb983817e27448d07bad6488df2315ae9aa043`,
development executable `e91f4131ea9baca69880089bc5be43c45c93a6bb3a3d3367878edaf12ac42918`.
The prior 180s host trace had 27 long-lived seated Standard zombies.
With recovered Standard seats interpreted as ground spawns and Faber
pursuit refreshed after player spawn, through tick 2280 both peers observed
56 unique 03f4 actors, all moving over 0.5 horizontal units while alive,
zero seated, eight shared deaths and zero seat disagreements across 3,095
matched samples. Player 0 recorded four deaths. This does not establish
direct hit response for every actor, visual canopy FX or a full survival run.
Original creation effects remain on their emitters. No map or mode edits.

## Silent Cartographer geometry pressure

Private Win64, stock B30 opening through beach combat, 1280x540, highest
detail, far clip 10000, tracing off, seed 381. Logs and captures under
`build/geometry-contact`. Counts sum reported 60-frame windows. With
`HALO_BGFX_TRANSIENT_MB=2`, the D3D11 opening control lost the island
and water at frame 270 (181537 dropped draws in 24 seconds). Dynamic
pages restored both but the longer 83-second replay still dropped 67760
draws. The first failed allocation was 52 vertices / 78 indices with
only 13468 bytes in the fallback. Reserving half the linked bgfx handles
for non-cache use brought that replay to zero drops (3149653 recovered).
Vulkan at 67 seconds recovered 1990952 with zero drops. Both used SHA256
`11b8ecbe8a7504c10b1c2901a36a7bc29eb2377763740560514a51dbb575ebfe`.
Normal-budget D3D11 at 67 seconds needed no overflow and dropped zero
on `203b29c9daa8dec488a99d0b53fdb619de63581c4d9c88bac778883787086b5b`
after a concurrent AI rebuild. HUD and terrain visible during combat.
26 bgfx tests passed. The specific community match, full effect-table
saturation and multiplayer HUD loss remain unverified.

## Extraction mission cues and HQ arrival

Readback of c0837526 / 3ebc17a6 found the aircraft call controls and ground
waypoints at different coordinates. The current runtime uses the
matching native aircraft activation volume and its hidden control for
pickup guidance when the existing scoped mission gate completes. The
focused fixture verifies that an out-of-volume control is refused and
that only the correct owner receives the scoped guidance.

An exact Windows D01E9F8E same-computer session entered from the ordinary
Extraction menu using Delta-capable LAN. Both peers matched the cache.
UNSC host and Covenant guest used their respective controls 378 and
379 and began squad operations 1 and 2. The host held BSP 0 and BSP 11
concurrently. The host reached Pelican seat 4. The Covenant guest
deployed, but remained on foot when the capture ended. This does not
verify the objective-complete waypoint during live combat or settlement
for either faction. An earlier legacy-only lobby correctly refused the
regional launch. Logs are under `build/extraction-opening-flow/mission-lan`.

Spark's transport authoring fixture compiled recorded and zero-recording
AI hover routes for Pelican and Spirit through Invader and read back the
native script bindings. Windows64 2EA66BB0 compiled and advertised the native HQ arrival and
hover capabilities through Spark discovery. Fourteen focused checks
covered hover exit, scripted infantry egress and the initial HQ
guidance gate while staged, seated, airborne or in the wrong BSP. The exact compact
cache with first-join airlift and one-way infantry drops is still pending.

## Exact private Extraction launch

The Windows private launcher staged the tested AC015A67 executable and
c0837526 / 3ebc17a6 cache and mode. Existing scripted ordinary menu
inputs selected Extraction, matched the cache SHA-256 and loaded
11,825 tags. The native hub admitted with the UNSC HQ prompt. The
runtime exited normally, the temporary stage was removed, and the
private launch receipt and logs remained. Separate negative checks
rejected a changed executable pin and a validly hashed sidecar that
identified a different map. This verifies launch provenance and
admission only. See the [owner workflow](SPARK_INTEGRATION_CONTRACT.md#current-19-map-owner-playtest-handoff).

## Batched OpenGL lens flare visibility

Windows64 baseline AC015A67 and candidate 6C14348F started the stock
Library (c20) with the same native scene start and no input, RTX 4070 Ti
driver 621.40, OpenGL 4.5, 1024x768, 4x MSAA, native scale and VSync off.
Candidate log recorded 79 rectangles in the first batched draw and no
visibility fallback. The 7–22 second window after map load contained
25,119 baseline frames and 26,323 candidate frames.

| Frame time | Median | p95 | p99 | Maximum |
| --- | --- | --- | --- | --- |
| Baseline | 0.522 ms | 0.989 ms | 1.891 ms | 4.426 ms |
| Batched | 0.535 ms | 0.774 ms | 1.178 ms | 6.352 ms |

This single fixed scene shows lower p95 and p99, with a slightly higher
median and worse single-frame maximum. It does not establish a general
speedup, parity across drivers, or a fix for Vulkan BSP crossings. Logs
are under `build/extraction-opening-flow/flare`. The incremental Windows64
build and 39 visibility/readback checks passed. The upstream author and
source are retained in the feature inventory.

## Integrated 19-map Extraction opening

Windows64 AC015A67, OpenGL, local LAN host for each faction. Both normal
Extraction launches selected `megaworld_19_extraction_supply` and loaded
the SHA-256-matched private `c0837526` / `3ebc17a6` pair. The installed
Latest still contains `megaworld_19_playtest` (`0b07627d` /
`0e360646`). These are different matched map/mode pairs.

The first corrected `a9777278` replay opened the UNSC panel but hit a
solid approach on the Covenant side at about (1320.752, 578.573,
-15.650). Spark moved Covenant row 1 and its waypoint to the sheltered
court wall. The `c0837526` replay verified the powered native Action
offer and unified terminal at control 379 from (1320.896, 577.880,
-15.650) and at UNSC control 378 from (-15.303, 63.221, -17.752).
Both tested spawns held full vitals before the terminal interaction.
The native inspection listed exactly two usable visible controls and
ten script-only anchors. In each faction the player accepted the
assigned mission, banked the starting kit, and selected and confirmed
Deploy unarmed. Both native setup scripts woke. The host recorded zero
carried grenades and no equipped weapon after each launch.
Covenant boarded Spirit seat 1 through ordinary Action and reached the
native disembark prompt at the grounded Ice Fields field stop.
Disembarkation was outside the capture window. The UNSC direct path
toward the Pelican stopped against a bunker wall at y=49.333.
See `build/extraction-opening-flow` for the matching debug logs and
panel captures.

Six focused Extraction cases passed, including the owned base console
waypoint, handoff to the native Action prompt, the legacy briefing,
regional guidance and the host/guest Field Kit checks. Full local and
cooperative mission loops, paid rides and sustained rendering acceptance
are still open on this exact pair.

## Native home hover transfer

Windows64 build c595501a advertises extraction.home_hover_transfer.v1.
Ten focused checks passed. The new Pelican and Spirit cases require an
authored home volume and native hovering without ground contact for
boarding, reject banking during playback, and bank the occupied return
in hover before allowing the standard clearance-checked passenger exit.
The field-only controls still require grounded home return. Native
repeatability and visual hull clearance await authored hover holds.

## Mounted console Use and Covenant patrol ownership

Win64 a8a3df1b on ccae47c0 / dcac99c3 showed mounted UNSC control
378 in BSP 0 passing nearby, region, aim and power checks. Stock
`device_frontfacing` returned false at tick 1050 and no Use offer was
published. Original e7d1e447 / bbf3f4f0 used the same B40 holo-control
tag and gave action 10 at object 378 after all five gates passed.
The baseline also started a native UNSC deployment. This isolates
the mounted front marker from the runtime dispatch path.

Win64 9977d058 on the mounted cache observed Covenant encounter 8
units e812000b and e80f0008 with actor and body team 1 during native
patrol, matching the ordinary Blue player. The UNSC encounter 7
patrol retained actor and body team 0. See build/terminal-native-offer
for both the offer probes and the native allegiance samples.

## MegaWorld UNSC hub allegiance and terminal approach

Spark's exact ccae47c0 / dcac99c3 pair admitted through ordinary Extraction
menus. Spark identified the red-indicator actors as the two native
Spartans from encounter 7, `extraction_squad_01_bots`. The reserved
vacant encounter's runtime campaign team was different from the owning
native multiplayer team. The fix calls the existing AI team setter
before placing the reserved vacant squad. Six focused checks passed for
both team mappings, placement order and neighboring squad behaviors.

Baseline Win64 feda6734 and corrected Win64 3b664c6e used the same cache
but selected different native UNSC starts. The baseline run did not
reproduce the original death and yielded no damage instigator.
The corrected run showed friendly indicators and stayed at 1.00/1.00
through tick 4050. It rendered the wall-mounted control but produced no
native interaction offer on the tested approach. See
build/predeploy-attribution for retained logs and captures.

## Extraction reserve weapons

Windows64 build 22e89d4c and 33 focused harness checks passed. Explicit
three- and four-weapon kits issue native reserve slots only with enough
compatible banked gear. Both cases verify exact item identity, stored
magazine count, Field Kit switching and return settlement without
duplication. The two extra options leave prior deploy configurations
available. Native host/guest weapon-switch and both-faction acceptance
still require the playable integrated pair.

## Guest Extraction Field Kit

The guest uses the same host-owned field actions through player-specific
HUD notices and existing Action inputs. Seven focused harness checks
passed. The new guest case verifies private prompts, one advancement per
press, native ammunition and weapon selection, native interaction priority,
and close. Windows64 linked as 8eadc07c in build/extraction-guest-field-kit
because a live game held the normal build output. The live game was left
running. Native LAN walk-up acceptance remains open.

## Extraction Field Kit

Windows64 build 59a52ead compiled the local field version of the
Extraction panel. Eight focused harness checks passed. The new
case covers opening once per press, carried-only inventory, native
weapon selection, a carried consumable, rejection of field banking
and loss of access on death. Existing checks cover opted-in field
calls and cargo settlement on the active wallet. Controller/UI play
and both-faction mission acceptance await Spark's exact compiled pair.

## In-zone native evacuation actions

Windows64 build 8d9bf5dc and seven focused harness checks passed.
Ground and aircraft actions dispatch the same native switches as
walk-up controls. The tests cover authored opt-in readback, native
target priority, same-BSP qualification, one call per Action press,
ground preference on Crouch + Action in a shared zone and normal
ground return and banking. A compiled Spark candidate with field flags
still needs host and guest gameplay acceptance for both factions.

## Menu-only Extraction hub bindings

Native device flag bit 4 keeps the exact authored Deploy and squad
controls alive but removes them from player Use targeting. The
authorized separate-hub multiplayer terminal retains the native power
and one-use locks when acting through those bindings. Windows64 build
7eb7dc8a and nine focused harness checks passed, including direct-use
rejection, solo preservation, binding authorization, power and one-use
lock enforcement. A compiled map with the opt-in set still needs native
UNSC and Covenant walk-up tests.

## Unified faction terminal

Separate-hub multiplayer now routes the existing UNSC and Covenant
faction anchors to the Extraction interface while keeping the legacy
controls. The local panel and host-owned HUD offer join and leave
actions for the native squads at that player's hub. The authored squad
control supplies faction eligibility, and membership changes reuse native
squad authority without toggling the selector device.

Windows64 build 935a139a and 12 focused harness checks passed. They cover
faction anchor routing, a guest choosing and leaving its eligible squad,
cross-faction rejection, native squad locks and capacity, legacy controls
and the prior one-weapon choice. The corrected integrated wall cache
has not been delivered. These checks do not establish native terminal
walk-up or either full faction loop.

## Extraction one-weapon kit

Deploy with one weapon uses the first compatible selected banked weapon
with its stored ammo, or an authored faction starter if available. It
asks players to deposit carried weapons before issuing a kit. The second
banked weapon stays with the player. The host uses the existing
reservation, grant and authored Deploy effect.

Windows64 build baf0f0b7 passed 14 focused harness checks, including the
preserved weapon ID, issued magazine count, carried-gear refusal and
confirmation rollback coverage. The native startup smoke on the pinned
integrated supply cache e7d1e447 / bbf3f4f0 loaded the map, advanced 150
simulation ticks and exited normally. These receipts cover the host
action and startup. Ordinary terminal use and both complete faction
loops remain open.

## Extraction Inventory and unarmed deployment

The existing local terminal has an Inventory tab for carried equipment.
It uses the existing native item icons, counts and deposit transactions.
The Deploy list and per-player HUD bank offer unarmed deployment. The
host asks the player to deposit any carried weapons first. It preserves
banked gear and carried grenades and uses the authored Deploy effect.

Targeted tests covered refusal with a carried weapon, bank preservation,
the authored effect, existing HUD actions and failed confirmation.
The final Windows64 build 57d9af73 passed seven focused checks and loaded
exact integrated supply e7d1e447 / bbf3f4f0 on OpenGL. The initial
22-second launch loaded the map but missed the simulation marker.
The 45-second retry reached the 150-tick marker and exited normally.
See build/extraction-inventory-native/retry. The smoke does not
establish ordinary terminal use or completed faction missions.

## Native Extraction terminal item icons

The local terminal menu uses the live map's grenade overlay frame for
frag and plasma rows in both Stash and Carried. Weapon and grenade
labels stay visible beside their icons. Atlas lookup keeps the same
texture decoder and falls back to readable text when art is unavailable.
The host still owns all item transactions. Invader read back the mapped
grenade overlay sequences and default-state flags on installed MegaWorld
and the integrated private supply cache. Exact readback is under
build/terminal-native-icon-readback.
Win64 d391e291 loaded private supply e7d1e447 on OpenGL and passed the
native 150-tick simulation check. A rendered terminal walkthrough on
this executable remains open.

## MegaWorld geometry pressure and HUD submissions

Adapted ChupathingyCE bfc29c0661 using the existing bgfx transient and
static buffer paths. Only missing vertex or index buffers spill. Attempts
are limited to 256 draws and 16 MiB per frame and the buffers are retired
after submission. World draws leave room in both transient buffers for
the native interface. The desktop overlay keeps its existing reservation.

Win64 ba0b3e61 replayed 1,500 ticks over roughly 50 seconds on Vulkan at
1280×720 and 100 fps with World Tracing off. Both runs used installed
MegaWorld 0b07627d / 0e360646, inputs a5b885f7 and fresh application
profiles. All simulation hashes matched. With normal limits the game
used zero overflow buffers and recorded zero geometry drops. With a
forced 2 MiB vertex and 256 KiB index budget, it recovered 1,200,879
draws and dropped 27,287 world draws once the limit was reached. No
interface draw was dropped for geometry in either replay. These counts
are summed over the reported 60-frame windows.

| After the first 10 seconds | Frames | Median ms | p95 ms | p99 ms | Worst ms | Frames >25 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Standard buffers | 4014 | 10.000 | 10.069 | 10.473 | 17.246 | 0 |
| Forced pressure | 4012 | 10.000 | 10.057 | 10.475 | 117.945 | 1 |

The pressure peak followed the frame 1900 screenshot and spent 113.8 ms
in present. The pressure workload intentionally exceeds available world
capacity. It is a geometry and interface test, with 54 focused renderer
and HUD tests passed, and provides no new two-faction Extraction
acceptance. See build/megaworld-hud-reserve/receipt.json.

The same executable then ran two private Vulkan LAN peers on Death
Island 504a21e4 with the fixture's existing independent-residency option.
Ordinary walking crossed 0→3 and 3→0 twice at ticks 350, 554, 1393 and
1531. The guest stayed in BSP 0. Both peers logged zero geometry drops.
The warm connector capture shows the native HUD and the region together.
The host's first outbound frame still took 107.4 ms, with 43.9 ms in
render and 62.9 ms in present. Over the post-warm-up session, host and
guest p99 were 31.64 and 26.20 ms, and their worst frames were 107.36
and 53.70 ms. This run had no matched baseline, so it establishes
crossing behavior and the remaining hitch. See
build/death-island-hud-reserve-crossing/readback.json and the paired logs
for all four transfer events.

## MegaWorld Blood Gulch lighting and Plasma Rifle HUD placement

On Win64 cd40a496 Vulkan with World Tracing off, stock Xbox Blood Gulch
50fe5240 and installed MegaWorld 0b07627d / 0e360646 were captured at
(96, -150, 3) and (349.30423, -56.87489, -16.86321) respectively, at yaw
126, pitch 2 and 1280×540. All 72 stock player starts matched the MegaWorld
translation. The dark foreground, hard triangular shading and different
sky reproduced in MegaWorld at the matched camera. The stock MCC map
1b712ba7 supplied an independent tag reference. Its known external-sound
resource refusal required the Xbox map for native visual comparison.

The stock MCC BSP has 30 clusters referencing its Blood Gulch sky and 15
baked pages. The installed merged BSP 0 has 28 clusters, 27 referencing
Timberland's sky and one Sidewinder's, and 23 baked pages plus the unlit
group. The installed scenario has no Blood Gulch sky reference. These
are compiled authoring differences. The comparison does not isolate
every shaded triangle to a specific texel or normal. See
build/megaworld-bloodgulch-hud-readback/bloodgulch-vulkan-comparison.png.

Both copies of the Plasma Rifle HUD chain contain legacy 480p offsets in
unflagged MCC fields. The loader divides those authored coordinates by
two, shifting the panel, counter, icon and warnings relative to the
meters, which carry the 480p flag in the unprefixed chain. Private
offset-only control edc68fa3 / d63956cf re-encodes 18 offsets across both
chains. Only 40 map bytes changed including CRC. Invader CRC, protection,
external-tag and stub checks reported zero. The first-person Vulkan
comparison used identical test-only Plasma Rifle starting profiles on
temporary copies 20340a5d and 7c43b878. Both completed the native 150-tick
gate. The offset edit changed the top-left geometry but left the lower
meter detached and crowded the grenade indicator. This control failed
visual acceptance and is retained under build for comparison.

Installed weapon background pages include 128-by-32 sheets versus
512-by-128 in stock MCC, with different half-scale flags. The stock
shield and health atlas has four pages. Stock Xbox first-person playback
shows the expected shield fill, health pips and larger motion sensor at
the same resolution. The installed MegaWorld atlas is repacked
into one 512-by-512 page. The newer Spark supply cache e7d1e447 preserves
the affected atlas layouts, unit placements, master Plasma Rifle offsets
and scenario sky list. The complete HUD needs a consistent import of
placement units, atlas geometry and meter encoding. Validation passed
177 HUD and MCC cases, with one platform skip. Per-field readbacks,
map pins and first-person frames are under
build/megaworld-bloodgulch-hud-readback.
[Existing Spark handoff](SPARK_INTEGRATION_CONTRACT.md#installed-blood-gulch-rendering-and-plasma-rifle-hud).

## MegaWorld local Extraction roster and early evacuation prompt

The installed playtest log at playtest-data/logs/debug.txt:107671–108036
identifies MegaWorld 0b07627d with installed mode 0e360646. The 06:10
local launch inherited 127 configured multiplayer bots. The bgfx draw
path reported transient vertex or index exhaustion and skipped draws.
Deployment succeeded. The recorded player did not reach an occupied
insertion notice and got the generic objectives-incomplete response
from Evacuation Call. Two later NPC eliminations did not produce the
authored completion signal.

The local Extraction lobby now uses the authored mode roster and hides the
ordinary bot control. Other local multiplayer lobbies keep the saved count.
When a managed aircraft insertion is pending, a locked aircraft evacuation
call now identifies the Pelican or Spirit and directs the player to board at
base. The change retains the authored objective, activation and banking
checks. The Windows64 build passed 187 focused Extraction, transport and
lobby checks. A stock Chill Out control on the roster change kept all
three configured multiplayer bots.

A controlled Extraction → Play Solo replay used the exact installed
map and the same 127-bot setting on Latest e737588d and candidate
cd40a496d759fe644e9bc7f4554cb31e6298c9b691c4081c21915349cb6209d8.
Both reached tick 540 in the UNSC hub on Vulkan at 960×720 with World
Tracing off. The baseline spawned 127 bots. The candidate recorded
one player and no multiplayer bots. Native spawn poses differed by
about 1.55 units, and the same input walked both forward. From seconds
5–16 after map load, median frame time went from 22.44 to 10.00 ms,
p95 from 35.49 to 11.62 ms and p99 from 47.67 to 17.58 ms. Frames above
33.33 ms fell from 29 to 4. The candidate still had a 60.06 ms frame in
that window and a 163.9 ms frame at second 3.9 with 153.1 ms in the host
tick. Neither short replay logged transient exhaustion or a BSP transfer.
This verifies the roster and hub pacing correction. The reported
cross-region world and HUD flicker still needs a matched crossing.
Logs, native frames and metrics are in build/megaworld-owner-roster-controlled.

The installed map's stage 2 waypoint and missing Squad 02 binding remain
tracked under the [existing Spark handoff](SPARK_INTEGRATION_CONTRACT.md#installed-timberline-objective-and-private-terminal-handoff).

## Restored Zombie Apocalypse traced lightmaps

Compared Windows64 Latest e737588d with candidate
5630cc9bc8b8df8053afb335aa4dad987082264dd9134508fef74e6231e89184 on restored
cache 941c55ae, with installed OpenRemix 08ae81ce on the RTX 4070 Ti. The
fixed spawn camera and frame captures used 640×480 Vulkan. Both builds
completed native startup and simulation. Latest Ray Tracing submitted 35
textured BSP sections and five environment bump maps but skipped the
authored lightmaps. The same build's Path Tracing bound 35 lightmaps. The
candidate binds the same 35 in both modes and keeps zero indirect
bounces for Ray Tracing and one for Path Tracing in this baked scene.

With FSR Quality, an unobscured center-wall crop averaged 12.15 before
and 61.29 after in Ray Tracing, measured as 8-bit luma. The mean absolute
luma change between frames 180 and 270 fell from 4.80 to 0.10. Path Tracing
averaged 61.31 before and 61.28 after. At native resolution, the same Ray
Tracing crop went from 8.51 to 61.55 and the two-frame change went from
3.14 to 0.03. See build/zombie-tracing-owner-reference for the captures,
backend logs and exact rectangle measurements. These are an indoor
spawn-camera receipt for the original restored cache. Classic outdoor
terrain, animated model tracing and GoatH1 parity remain open.

## Single loading screen for MCC maps

Adapted [ChupathingyCE 02e9f375](https://github.com/ChupathingyCE/chupathingyce/commit/02e9f375b63d0c91ce0a9d9b496cfe49c7b14dce).
The MCC conversion screen now owns the configured minimum display time and
the existing cached Vulkan pipeline preparation. The stock cache still
runs its existing loading screen. The MCC lease continues to report
conversion work without counting idle display frames.

Windows64 469265a0d798848abc811eeafbce87878b770245dc81c9741e4bd2917296202a
passed native startup and 150 simulation ticks on installed MegaWorld
0b07627d with Vulkan and restored Zombie Apocalypse 941c55ae with OpenGL.
Both logs recorded one conversion start. The targeted precache fixture
checks that ready MCC maps omit the generic timed screen and stock maps
keep it. The focused Windows checks passed 32 cases with four
architecture skips. All 13 precache suite checks passed on WSL.

In a second smoke check, a D3D11 host and an OpenGL guest each logged
one MegaWorld conversion start and reached tick 480. Stock Chill Out
also reached tick 480 on both peers. These short sessions test loading
and admission. Both stayed below the comparator's 300-sample drift gate.
See build/single-mcc-loading-native-verified/results.json and
build/single-mcc-loading-lan.

## MCC multiplayer BSP budget preflight

Native MCC admission and direct loads now check every compiled multiplayer BSP
header before resource conversion. The fixed-size header check reports the
first failing slot and uses the existing 16-bit placement limit. Stock
campaign admission still checks the initial slot and validates later
destinations on load. The PAS size limit now admits the full triangular table
of 130,816 bytes for 512 clusters. The regional regression checks a later
invalid header, 17 physical slots, and valid, short and oversized PAS tables.
Regional and independent MCC reader tests passed 125 cases with one skip.

Windows64 3986578891f196b84f8181c8cf939a9d66276f71d49106ae78763567ad3354b2
passed a private two-peer OpenGL admission and local movement regression
on Integrated Walkup 9f22d756 / a52b0b38. The host occupied Ice Fields BSP 11
and the guest Timberland BSP 0. Both captures show their own first-person
view and HUD. The exact 14-slot cache's maximum per-slot counts were
112 clusters, 266 portals and 59,434 render surfaces. Its raw BSP sections
total 20,307,068 bytes, and native runtime tags used 36,861,520 bytes. These
are file/load measurements. This run did not exercise crossings, sustained
regional combat, or the upper limits in a native map. Paired logs, pins and
captures are in build/megaworld-29-preflight-final-lan. Stock Chill Out
also passed with an OpenGL host and D3D11 guest. The comparator matched
14 seconds without a mismatched second, with 0.104 world units maximum
separation. See build/megaworld-preflight-stock-lan.

## Local Windows64 Latest updater

Launched Latest/Update Latest.bat from D:/ with no developer shell. The
launcher initialized Visual Studio x64 and ran the managed incremental
build. The exact staged executable loaded installed MegaWorld 0b07627d
and original Zombie Apocalypse 941c55ae, advanced 150 native simulation
ticks on each and exited normally. The managed install matched the
Windows64 SHA-256
e737588d38f18d419b7f5aecb4579ed956a0934ad527db6699dec7ace8d06267.
The installed MCC maps, sidecars, settings, dependency DLLs and checked
Previous files retained their hashes. The missing-Python case exited
with an error. Build and smoke helper tests passed 25 cases with one skip.

## MCC invalid modifier shader diagnostics

Win64 57d8ba6ddbeae8c801c20deb99d532b08417abc74d54addd9eae2d8436b6782a
uses the Chupathingy warning fix with per-map tag-slot tracking. The
production-code fixture covered 64 distinct invalid shaders, 1,000 repeated
draw reports, a high tag slot, two objects sharing the same shader, and
reuse of the same slot after a map change. The renderer and shader-key
suites passed 26 checks with four architecture-specific skips.

Stock Chill Out 81819e9d passed native LAN on the same binary with a
Classic OpenGL host and D3D11 guest. The comparator matched 33 seconds at
zero tick offset and measured 0.089 units maximum pair separation, no
mismatched seconds and no client corrections. Spark capability discovery
also succeeded. See build/modifier-shader-stock-lan and
build/modifier-shader-focused.log. The affected upstream Workshop maps
were not replayed.


## Upstream network and OpenXR regression

Windows64 candidate
f427381524de01175e4701133eab2c8eaa7bfe984d6f58a587180a743a151d2d
built with the existing incremental workflow. The focused suite passed
242 checks with one skip. Production-code fixtures covered corrected
attachment trees, a rejected regional pose, map-authored aim rules and
settings restoration, a skipped packet field between included fields,
and controller haptics revoked before OpenXR session teardown. Haptic
lifetime and input regressions used automated fixtures.

Private same-PC OpenGL LAN on stock Blood Gulch 50fe5240 paired the
candidate and installed Windows64 e737588d. The installed host and
candidate guest passed 23 matched seconds, zero tick offset, 0.097
world units maximum paired separation and 690 accepted prediction
samples. With the candidate advertising 45 and the installed peer
joining at 44, the comparison matched 23 seconds (0.116 units maximum)
and a longer repeat matched 50 seconds (0.075 units maximum). Neither
candidate-host run recorded a mismatched second. The host's drift
sampler collected only 230 and 0 qualifying prediction pairs against
the required 300, so the candidate-host drift gate remains open. Logs:
build/delta-44-45-upstream-interop.

Independent-computer play, direct Chupathingy peer interop, browser
WebRTC and physical headset haptics have no acceptance receipt here.

## Firefight active-wave admission and reconnect

Windows64 candidate
b40c3cebc7261993ff4f02dd53a0bac564976259e0cfc9e85079a30316bb85f6
hosted stock B40 0a7b26d6 through the ordinary Firefight > Runtime
Waves menu. A new same-PC LAN guest joined after the first enemy,
e48d00de, spawned at tick 1140. The guest received set 1, round 1,
wave 1/2, one live enemy, zero carriers pending, zero team score and
seven shared lives. Host and guest agreed the enemy was alive at
ticks 1470, 1500 and 1530.

The same guest process was restarted with its isolated profile and
rejoined the continuing game. The host replayed the current wave
summary. The host then killed the enemy with ordinary aim and fire.
Both peers recorded the same dead actor at tick 1950. The guest
received one score-100 notice, then resupply and reinforcements.
This verifies a private, single-PC active-wave join and reconnect
through one cleared wave. Larger groups and independent computers
remain separate gates. Pins, paired logs, HUD frames and the exact
receipt are under build/firefight-live-status-v1.

The initial candidate 2dc48bb0 completed a separate live-wave
reconnect but called the Windows guest OpenCE Web in the host log.
The client build formatter now uses the existing native platform,
architecture and version fields. The browser's build label and the
protocol fields retain their existing formats. Native and browser
format regressions passed on Windows, and the formatter produced
the Linux x64 label under WSL GCC with fixture build metadata. The
follow-up Firefight logs did not receive the peer-build message, so
live metadata delivery remains open on that exact run.

The native input parser now accepts Windows and Unix line endings
as separators. Previously a file-ending shot or capture command
was consumed without taking a frame. Both cases reproduced in the
existing harness and passed with the fix. The isolated native
fresh-join and reconnect HUD frames were captured with a final
shot command ending in a newline. The incremental Win64 build and
81 focused existing and extended checks passed.

## Upstream first-person animation and OpenXR HUD fit

Windows64 candidate
2dc48bb0c9bd0cd529d5916f55879d426f16e20020c5df370322823b80c90b16.
The first-person regression verifies a native animation cut, repeated
frames in that tick, another local player and resumed blending on the
next tick. A separate case covers a cut after that tick's first draw.
The existing OpenXR case covers asymmetric eye FOVs, 35-degree sizing,
the common field margin for a 120-degree request and invalid size
fallback. The MCC resource suite now calls the updated BSP admission
stub. Focused first-person, OpenXR, MCC resources, texture and shader
suites passed 236 checks with four skips.

The candidate ran stock Chill Out 81819e9d with a bgfx Vulkan host and
D3D11 guest at a configured 144 FPS cap. The two peers used movement,
melee, fire and reload inputs and reached tick 600. The existing paired
comparator passed 18 seconds with zero mismatched seconds and 0.080
world units greatest separation. Screens, inputs, pins, logs and
comparison are under build/upstream-compat-chillout-lan. This is a
desktop smoke. The specific animation cut and angular HUD transform
are covered by the automated tests. A physical headset session and
optical scopes were outside this replay.

## Extraction aircraft landing notices and dual-faction supply access

The Win64 replay 3986578891 on 106016bc / 1312bd19 reached occupied
field landings in Spirit seat 2 and Pelican seat 4 across two local
LAN peers. Both used their native squad selector and Deploy. Squad 02
Marines first appeared at tick 6450 and Squad 01 defenders at 9780,
after their respective touchdown notices. The Pelican guest received
LANDED, WAIT TO DISEMBARK and LANDED around tick 9750 before using
ordinary Action to exit. Both squads killed one defender. The Covenant
player died, received the loss report and used Deploy again. The empty
Spirit stalled on that map before it reached home.

Extraction now waits for three consecutive eligible ticks before
publishing the arrival notice. It retracts a published notice as soon
as the gate closes. Native boarding, egress, authored mission signals
and settlement keep their existing rules. Regression coverage exercises
a one-tick opening and closure, safe opening, closure and reopening.
The incremental Win64 build passed along with 495 Extraction and gear
checks. Another 263 existing Firefight resupply and pursuit, cooperative
checkpoint recovery and recording tests passed.

Private combined supply replay pins:

- Runtime 2d4e657de1dba07717242a5e19609a048fb17e735d8ee95058dd684b907b57d8.
- Map e7d1e44707c4d0300c8112a2dae34eb4356bf9c69dab1edce3381dd7bb48f481.
- Mode bbf3f4f0ac51461faed02cb94ccbb67775f266d7d752593559be157ea9f6dd5b.

On that exact pair the Covenant host opened Store 385 and the UNSC
guest opened Store 384. The guest chose and confirmed the 100-credit
Warthog through the native guest text input and received Insufficient
credits from the host. The run used fresh local profiles. The separate
dde3710e / 47d65936 delivery acceptance remains applicable to that pair.

The Covenant host boarded Spirit seat 2, received one LANDED notice
and then ON FOOT after normal Action, with no intervening warning. The
host killed one Marine and died before Squad 02 readiness. Loss and
report notices appeared. The amended route carried the empty Spirit
back to BSP 11 at (1322.616, 578.962, -12.813), landed with zero throttle.
The last walk-up ended near (1324.772, 583.265, -15.666) without a second
boarding receipt. The route still needs objective completion, occupied
return, banking, reissue and paid supply delivery on the combined cache.
The Pelican change itself has focused regression coverage for the
interrupted notice sequence. The fixed executable's native leg exercised
the Spirit. See build/extraction-integrated-106016bc and
build/extraction-supply-e7d1e447 for fixed pins, captures and paired logs.

Spark independently ran the same fixed executable on the installed
original-restored Zombie Apocalypse 941c55ae / 10ff8461. Both LAN peers
loaded and sampled moving players. They agreed on host health 0.70 at
tick 690. The host receipt counted 75 actors with 21 damage observations
and 20 death observations. This short receipt observed zero carrier
exits and did not establish player-visible barricade behavior or
formation fidelity. Keep the previous longer carrier and Enhanced
Zombie Apocalypse receipts on their exact pairs. Spark's report is
zombie_apocalypse_restored-native-combat-readback.json.

The follow-up on the same runtime and installed cache used the existing
private LAN launcher. Both players moved, fired, reloaded, threw grenades,
died and respawned through native gameplay. Across 181 paired snapshots
through tick 5400, the peers matched 156 living actors, 113 moving actors,
18 damaged actors, 78 deaths and 32 living dismounts by actor, previous
vehicle and seat. Two guest-only dismount samples had the actor already
alive and unseated on the host. Both were alive and unseated on the guest
at the next sample. Formation and targeting parity with the original
Demo, barricades and native postgame remain open on this cache.
See build/zombie-restored-941c55ae-actor-lan/actor-readback.json and both
pinned native logs.

An additional 18 campaign level, checkpoint format and timing, and
network compatibility checks passed. All 15 Spark discovery checks
passed against the exact compiled executable. They cover read-only
discovery and native capability negotiation. Live Forge editing and
regional HREC import remain separate editor integration gates.

## Scripted Escape at the Extraction Gear Terminal

The test-input keyboard now passes through the same held-key filter as
the physical keyboard. The earlier native replay on the grounded-control
map closed the terminal and opened Pause with the same injected Escape.
Win64 SHA-256
733bfecea043fa0618e517dc8facda71d7576d6c6eaa08dc135f868e29370e83
passed 24 focused keyboard checks and an isolated two-peer OpenGL replay
on 29de5d41 / 492597e3. The Covenant host opened Gear Bank 379, closed
the terminal with one scripted Escape, moved 0.171 units on the next
forward input, and opened Pause with a separate Escape. See pins and
host captures window22037, window23711, window23876 and window24024
under build/extraction-terminal-keyboard-handoff. The previous Pause
capture is build/extraction-grounded-controls-29de5d41/host/window48123.bmp.
This receipt exercises the native input test path and menu handoff.


## Optional OpenXR controller melee

Incremental Win64 build
44cf1c5b249e6d995c4c3dd5dd526344e5600ab0b363d753c7a17a28b60db3d4
includes the GoatH1 motion input adaptation. The existing OpenXR input
and render suites passed 186 checks. The new cases cover both hands,
duplicate samples, head-only movement, tracking loss, recentering,
weapon changes, a seat, support brace, native crouch, reload and grip
push-to-talk. Logs are build/vr-melee-focused.log and build/vr-melee-win64.log.

Private stock A30 co-op on the same executable passed with a Vulkan host
and OpenGL guest. The host requested OpenXR and the new gesture option,
then used the native flat-screen path when the isolated OpenXR runtime
was unavailable. The comparator matched 36 seconds at zero tick offset.
Position separation averaged 0.017 units and peaked at 0.069. Maximum
predicted drift was 0.022132 units, with 19 corrections and four seconds of
grenade disagreement. Pins and both logs are under build/vr-melee-a30-lan.
Physical gesture tuning and live OpenXR melee observed by another peer
remain open.

## OpenXR controller and display options

Windows x64 runtime `761c7394c`, installed locally with the guarded
`Latest\Build Latest.bat --no-pause` workflow on 2026-12-13. Both
`Latest\forerunner.exe` and `Latest\halo.exe` matched the build output
SHA-256 `37d5691802abdd969566bf920c903143c774f7ab17f23708fd6eecc7c478952f`.
The updater check preserved the hashes of `Latest\config.toml` and
`Previous\halo.exe`. No release was published.

- `tools/harness/tests/test_openxr_input.py` and
  `tools/harness/tests/test_openxr_render.py` passed 203 combined checks.
  These compile extracted functions with simulated poses, controls, tracking
  transitions and graphics calls. Coverage includes rebinding, handover and
  pause/voice conflicts, repeated grip, optional free-hand motion, flashlight,
  offhand release, movement reference, vehicle sensitivity, HUD fitting and
  convergence, inset projection, direct and multisampled copy and frame reset.
- `tools/test_settings_sections.py` passed four checks including reachability,
  layout and every registered `vr.*` setting. The built executable contains
  the bindings menu and new configuration keys.
- Each of the installed paired maps loaded and advanced desktop simulation
  for a bounded rendered smoke check with zero reported failures.
  MegaWorld supply `c0837526 / 3ebc17a6` took 30.80 s, restored Zombie
  Apocalypse `941c55ae / 10ff8461` took 30.80 s and enhanced kit
  `4f916e2b / 710d7ada` took 30.81 s. These durations include the guard
  and its simulation window. They do not measure headset frame pacing.

**Physical acceptance remains open.** In a local game check the calibrated
standing floor, both physical hands, free reach, repeated brace/release,
hand transfer and return, haptics and manual reload. Verify visor readouts,
depth and zoom alignment in both eyes and check mirror selection. Confirm
button availability on each controller profile, seated vehicle view and
multiplayer fallback with another player. See the
[feature comparison](UPSTREAM_FEATURE_MATRIX.md#livingfray-halocevr-interaction-comparison)
for the exact controls and limitations.

## OpenXR heading and independent grip

Win64 `2c8d74793d377be21ee7c309468c5b20bdcbac9d07b039a1b4626657cd6b3656`
adds one 25 ms support-controller cue on the accepted grip edge.
The existing OpenXR input and render suites passed 171 cases, including
handedness, stock and authored grips, misses and repeated eye sampling.
See build/vr-support-feedback.log and build/vr-support-win64.log.
The stub checks requests. Confirm physical output and timing in the
grouped headset run with Spark's vr_approach.map
`6a61d147e07cbfa63cb9bcab534f6970a189aae9936d0f538de311fc15889149`.
Spark reports the solo Rally and Exit result separately.

Windows64 `81680685611429cc561db7c345572a432f00e3074f9833bd1640e31573d9d029`
includes the co-op HUD fixes and controller correction. Both stick layouts,
an invalid axis and a missing magazine node reproduced an inherited eject
press before the change. All four cases now require fresh input and passed
alongside the normal gesture. OpenXR input and rendering passed 171 checks
(`build/openxr-rebind-regression.log`). No physical session was run.

Stock A30 on this binary passed both private desktop comparisons, 36
seconds each on the map pinned below. The first host request `vk` resolved
to OpenGL, giving two GL peers. Maximum separation was 0.119 units, with
15 corrections, three seconds of grenade disagreement and one of rounds.
The explicit Vulkan host and GL guest reached 0.116 units maximum, 19
corrections and four seconds of grenade disagreement. Both had zero tick
offset, at most one degree of aim separation and no sustained divergence.
See `build/black-echo-openxr-a30` and `build/black-echo-openxr-a30-vulkan`
for pins, actual renderer logs and comparator results. These short sessions
do not measure sustained Vulkan or VR pacing.

Windows64 incremental build on 02075423a6 plus the OpenXR correction,
SHA-256 `7a9c830dc4847181ab41fd5600433b53caa1521b9dc52de0aaf2cc46c27cb134`.
Native input fixtures reproduced vertical walking reverting to body yaw,
collapsed grips keeping stale two-hand aim and a valid palm disappearing
when only offhand aim was lost. Both handed layouts failed the latter two.
A follow-up at 100 degrees of pitch caught direction reversing beyond
vertical. All 167 OpenXR input/render checks now pass, including diagonal
motion and recenter with independent aim. The POSIX configuration suite
passed 95 checks in Ubuntu WSL. See build/vr-livingfray-xr.log and
build/vr-portconfig-linux.log.

The same executable passed the private A30 desktop co-op comparator
(automated Vulkan host, Classic GL guest, same PC, stock map
`4875fa105e6c517589a796cfdcc7fcaa07e98df13d14e601bfc9eb1eab7e30b5`).
Over 34 compared seconds maximum separation was 0.069 units, aim 1 degree,
18 corrections, one second of grenade disagreement, no sustained divergence.
See build/vr-heading-final-lan/{pins,result}.json and match/runs/a30.AB.1.
This run had no headset. The existing physical interaction gate includes
looking down and back up while walking, free-hand orientation, wrist fit
and regrip with both controller layouts. No new hardware or pacing claim.

## Weather palette across a checkpoint revert

The Chupathingy backport `66916b0016` guards the native wind sampler
while a newly loaded BSP is waiting for its first wind update. Before the
patch, focused cases reproduced an out-of-range palette read and a query
for a missing wind tag. Both now return still air in that interval.
Same-BSP wind, authored damping, refreshed wind and no-weather cases
passed. The combined weather, BSP and exchange check passed 122 cases.

Win64 executable SHA-256
`782fcd3f8641be42aea274cf279075befecc9ca9e43189d6894356322c3cd521`
ran the unchanged retail D40 map
`7c6dccc9f928f4a44db992c4d6f5fa6191e9cfd331bb0d0b631540f0fc9bc796`.
The existing HaloScript diagnostic saved BSP 0, switched to BSP 1 and
reverted. On same-machine LAN, both peers reported BSP 1 at tick 570
and restored BSP 0 at tick 810. Each then moved and both peers observed
the resulting positions. See `build/wind-checkpoint-d40-lan`.
The stock run covers native checkpoint transitions. The reported
Halo CE Overhaul 2.0 cache remains a separate compatibility fixture.

Local c38d24ed47 adds ownership to the native wind cache. The two
added regression cases reproduced the old vector from another BSP
when the new palette slot used either the same or a different wind tag.
The sampler now waits for the new BSP's wind tick and handles an
unloaded BSP. Eight focused cases passed. Windows64 executable
`336079fc7a0e872a8ac8ea3a37eb26f818811ddf3c46dd9efeedb864a1a68d90`
repeated the native D40 checkpoint check with both peers entering BSP 1
at tick 570, restoring BSP 0 at tick 810 and moving afterward.
See `build/wind-bsp-unload-checkpoint-lan`.

## Native allied weapon exchange

Win64 SHA-256 `b7628331946cf662040823319ab7ee89e5652eaed3413f3cfc3a9ab0fc2680c5`
ran stock Silent Cartographer (`b30.map` SHA-256
`a6e2ae628f96b666922d6429541068c3e117e8aa5031d00d187b3c853630be0f`)
with two same-machine LAN peers and allied exchanges enabled. Each
initiator approached and aimed at a Marine, then held the ordinary Action
key. The existing AI update pause kept the trade opportunity stable.
Both peers saw the two existing assault rifles change owners in each run.

| Initiator | Player unit | Marine | Rifle to player | Rifle to Marine | Compared ticks |
| --- | --- | --- | --- | --- | --- |
| Host | 911 | 5 | 9 | 914 | 1680–1830 |
| Guest | 906 | 920 | 922 | 909 | 1230–1350 |

Local receipts are in `build/allied-exchange-verified-lan/` and
`build/allied-exchange-guest-lan/`. Forty-four focused checks passed
across the allied exchange, ordinary co-op pickup and native seat
suites. They cover mixed weapon classes, preserved ammunition,
and denial of invalid or stale offers.

The mixed-class check used the same stock B30 cache with Win64 SHA-256
`edb3546412231060c721f390ed1f7c8fb06c49f57ba92e23ed518ed5088759c6`.
After the existing AI update pause, the host walked to a loose Needler
and held Action. By tick 2940 both peers showed Needler 1003 on the
player and the former assault rifle 914 unowned and settled. The host
approached a Marine, stopped and held Action while the offer stayed
visible. From tick 3570 to 3720 the Marine received Needler 1003 and
the host received assault rifle 9. Both peers agreed on each owner
and the original rifle remained on the ground. Raw logs and the
ownership receipt are in `build/allied-exchange-mixed-stable-lan`.
Repeated trades under active combat remain open.

## Stock Silent Cartographer VR interactions and mixed LAN

Incremental Win64 on the local 2051eb2e57 source base, with the stock
interaction integration, produced SHA-256
3ccd86a4efc42e32e2e575fd786423a8d067e480b4d6130e0b8f64ddff121a8e.
Unmodified A30 SHA-256
4875fa105e6c517589a796cfdcc7fcaa07e98df13d14e601bfc9eb1eab7e30b5
ran with a SteamVR Vulkan host and a Classic OpenGL desktop guest on
one PC. The native LAN comparator passed 43 compared seconds with a
0.108-unit maximum positional difference, 1 degree maximum aim
difference and 14 client corrections. Two seconds each had grenade
and round-count discrepancies. Native inputs were automated.

The real Vive session negotiated both Valve Index profiles. It
submitted the cinematic quad and resumed stereo. The 162 focused
OpenXR cases passed, including support-hand detachment, per-finger
fallback, binocular HUD bounds, magazine eject and insertion with the
native reload request, and the existing Spark markers and grip paths.
GoatH1 dae8c8d6 supplied the pose, curl and magazine patterns.
Astromaddie's HaloCE-VR supplied the flat cinema approach.

SteamVR's process cumulative stats for the 61-second connection report
5457 presents, 0 dropped presents and 498 reprojected presents at a 90 Hz
target. Application averages were 6.103 ms CPU and 2.678 ms GPU.
Compositor averages were 0.534 ms CPU and 0.495 ms GPU. The compositor
also wrote a separate global dropped-frame counter after the report.
After a three-second map warmup, 3665 engine intervals had an 11.211 ms
median, 14.405 ms p95 and 22.696 ms p99. The timing sample includes
scripted and automated play. It leaves sustained combat pacing and
physical aim, hand fit, regrip and magazine handling open.

Hash pins, peer logs, engine intervals and the per-process compositor
receipt are under build/vr-stock-integration. The independent GoatH1
bindings proposal remains under build/vr-full-integration/goath1-review.

## Tracked magazine reload and Vive frame intervals

Win64 source `8aefdd0f88`, executable
`4f9f42013ee1347491d1c095aa36bb4abd5e8e581554b797ddb3a5a34004a45a`,
adapts GoatH1 `28f7932d` through Halo's native reload action. The
121 OpenXR input and render checks include mirrored pose capture,
magazine and tube reach, grip ownership, the native fallback, and
cancellation on tracking loss, weapon change and seat entry. Ammunition
and the reload animation run through the existing native simulation.

The same binary passed 32 compared seconds of stock A30 with two
same-machine desktop Vulkan peers and `vr.manual_reload` enabled.
The comparator reported no persistent divergence, 0.175 world units
maximum player position separation, zero client corrections and one
transient ammunition-count mismatch. Frame intervals on A30 were 10.0 ms
median on both peers, with 10.35 ms host and 11.28 ms guest at p95.
The comparison validates the existing desktop route and native peer
agreement. See `build/vr-native-reload-lan`.

A real HTC Vive and two Index controllers submitted native stereo
in stock Derelict using SteamVR OpenXR. Local gameplay produced 2,414
timed frames after excluding the first two seconds on the map.
Engine frame intervals were 11.10 ms median, 13.41 ms p95 and 23.84 ms
p99, with 35 intervals over 22.2 ms and a 121.69 ms maximum. These are
engine intervals, with no compositor dropped-frame receipt. Vive wands,
Quest Touch, and two tracked peers remain separate gates. See
`build/vr-native-reload-vive`.

The player carried a plasma pistol, so this run did not exercise magazine
insertion. The player reported forward stick input moving to the right of
the view. The stick bridge and the game's native forward/strafe mapping
were already aligned. `372730d2c8` uses the headset's horizontal direction
in the tracked camera's basis when rotating the native throttle, with hand
aim still independent. The full input and stereo suite passed 126 cases,
including five movement projections with the weapon aimed sideways.
The correction build
`9677a6154b247b816a7655c00e987e74c49bdb678d32da576ebd1faea1f4c2db`
reached the same Derelict geometry in a private Vive and Index session.
It recorded 2,659 engine frame intervals after excluding two seconds
on the map. Median was 11.12 ms, p95 13.04 ms and maximum 18.23 ms.
In the local CTF run the player confirmed that forward movement followed
the headset both straight ahead and when looking away from the weapon.
See `build/vr-views-relative-walk`.

## OpenXR physical crouch and Win64 owner review

Win64 `ab8f7f73ea`, executable
`20ee3936ebff298e8122631e0a4903ea28c854d36336a73f74b79940e454575e`,
adapts GoatH1's height hysteresis, native crouch flag and camera lift.
The OpenXR input and stereo suites passed 104 cases, including posture
thresholds, button ownership, focus, recenter, seats and invalid poses.
Same-machine A30 co-op with the option enabled and XR off passed 26
compared seconds. Maximum position separation was 0.119 units, with 16
native corrections and three transient grenade differences. This verifies
the existing desktop path. Two tracked players and comfort are hardware
gates. Logs and comparator receipt are in `build/final-vr-posture-lan`.

The asset-free Win64 ZIP in `build/v3-final-acceptance/final-ab8f7f73`
has SHA-256
`489809e217e85eb4f9cf2162d991214a37b0ed6cbc35f6861b74091791ecf0f7`.
The existing packager staged 40 members with the previously verified
OpenRemix provider. Fresh unpack matched every member and answered Spark
capability discovery. Native play reached tick 480 on stock Derelict
(D3D11) and tick 630 on the released MegaWorld preview (Vulkan). The package
retained an explicitly enabled posture setting across a restart. These are
bounded startup and gameplay checks. Latest, Previous and the preceding
owner-review archive retain their hashes.

The final Windows regression batch passed 971 distinct cases and skipped
one. The initial vehicle and Forge harness omitted the production
authorization helper after it moved. Restoring that dependency passed
all 101 affected cases. The runtime is unchanged by the harness repair.
The batch includes Extraction and gear, Firefight, campaign and co-op,
BSP switches, Forge, server rotation, OpenXR and packaged notices.

## Rider ejection after leaving a client map

The OpenCE `cbb69c69` lifecycle adaptation passed 12 host-rule checks,
including normal departure, recovery at next-map initialization, local and
host rules, and saved settings restoration for downloaded maps. Both
removed-cleanup controls reproduced the client setting leak.

Incremental Windows64 OpenXR build SHA-256
`ce33f4faa77b6d0962512da1602c04d7ee0991e9cd208641ba1c9715275087be`.
Stock Blood Gulch same-machine LAN passed the existing scripted combat
comparison for 26 matched seconds. Sampled positions differed by up to
0.080 world units and the client registered three corrections. The drift
stream also recorded a 97.347-unit maximum during this combat run. The
fixture validates map-rule cleanup. The stock LAN run supplies a separate
compatibility check. Authored-map client-to-host and occupied-seat boarding
gameplay remain open. Receipt `build/upstream-rider-rules-lan/result.json`.

## Current weapon ownership during a co-op switch

OpenCE `8bc7401d`'s original fixture reproduced the stale current-weapon
bug in Forerunner. With the guard absent, readying the next weapon also
stowed the old weapon after it had been dropped or attached to another unit.
With the guard, all three ownership cases and the two removed-guard controls
pass. Reconnecting the existing pickup fixture to the regional admission
check restored that suite. The combined check passed 21 cases.

Incremental Windows64 OpenXR build SHA-256
`ccb269d1517586f8a26e3e9210ecbc4d0eda0896d91b6e7c0570819b9abbd2c8`.
Stock `a30` same-machine LAN co-op passed over 32 matched seconds. Maximum
separation was 0.112 world units, with 14 native corrections and transient
round and grenade differences. The regression fixture drives the exact
stale-parent ordering. The LAN run checks ordinary compatibility.
Receipt `build/upstream-current-weapon-lan/result.json`.

## OpenXR Vive wand profile

The final incremental Win64 OpenXR build from source base `841f0f2a73`
compiled and linked. Executable SHA-256
`43b7ada2ed145f239b5423196c0c24397770f2787bd261bf3f64988af0309af3`.
97 input and stereo checks passed. The eight wand cases cover touch axes,
top/bottom/center clicks, held input, inactive click, side clicks and invalid
coordinates. The final source clears the click latch on inactive actions.

The initial wand-profile build `3dde690a` passed same-machine stock
`a30` LAN co-op with XR off and OpenGL on both peers.
26 matched seconds produced no persistent divergence, 0.102 world units
maximum positional separation and 14 native corrections. Transient mismatches
were recorded in two grenade samples and one round sample. Receipt
`build/vr-vive-wand-lan/result.json`.

Physical acceptance needs two tracked headsets on independent local PCs.
Verify profile resolution and aim on each peer, then exchange host and
guest roles for movement, firing, pickup, switch, damage and death. Measure
headset frame pacing and missed submissions during play. The latest tests
provide no new headset measurements.

## OpenXR holster draw

The Win64 OpenXR incremental build from source base `604880d744` compiled and
linked. Executable SHA-256
`20844199bdabdd584416bca351806a03b3cdd6d217d788dda86ca4e49dc07248`.
89 focused input and stereo checks passed, including 14 new holster cases
covering shoulder draw, mirrored hip draw, lost focus, recenter, PTT, bracing,
fast motion, ownership and ordinary weapon-switch input.

Existing same-machine LAN replay on stock `a30` passed with
`HALO_VR_HOLSTERS=true`, XR disabled and OpenGL on both peers.
37 matched seconds produced no persistent divergence, 0.123 world units
maximum positional separation and 14 native corrections. Two samples each
had transient round and grenade differences. Receipt
`build/vr-holster-lan/result.json`. This run covers the desktop fallback.
Tracked draw, rendered hand fit and headset frame pacing remain open.

## Spark CE609 recipient and local session recovery

Spark's three-donor Blood Gulch archive SHA-256 begins `e77bd4c4`. The
fresh desktop library imported the exact 70,833,976-byte CE609 cache
`5f9e9ee70bba3726d4146e6462da97e1a7d2ae501c52136627ed0cc8a716dac9`.
Spark's native recipient action installed it into the extracted Win64
owner-review package `f9cb3f8e` with local CE resource banks. A second
setup reused the matching install. A changed requested hash was
rejected. With the executable review and declared build 0.9.1-dev /
OpenCE 44, Spark prepared an opaque community invitation for the exact
client. The wrong MCC adapter and an unconfirmed handoff were refused.
A direct LAN address is outside Spark's existing invitation format.
The opaque link used here was a preview test vector.

A candidate `81cce382` OpenGL listen host and the extracted package
`554933fd` on D3D11 entered the exact authored map over same-machine
System Link and moved using the existing native input harness. The
guest log verified the host's size and hash. Seventeen matched seconds
had zero mismatches, zero client corrections and 0.046 world units
maximum positional separation. A separate native negative run tried
stock CE Blood Gulch `81764a45` under the same filename. The session
reported a different map revision and denied the unapproved download.

For guest restart, a steady third peer kept the Slayer match active.
The packaged guest closed at host tick 420 and reopened with its same
isolated save. It matched the cache again and resumed play by host tick
751. The steady peer observed the same match through tick 1081. A
two-player control entered stock game-over after its sole guest left.
These tests cover session entry and recovery on one Windows machine.
The successful join used System Link. Live invitation delivery remains open.

The owner-review dedicated server enrolled the client but stalled at
countdown. The current pre-fix build reproduced this with two clients.
Native validation used bloodgulch@ce, then lobby setup passed the authored
custom_maps path to a loader that interpreted it as Xbox. Keep the validated
CE name from rotation admission through lobby setup. A rejected map
selection now follows the existing skip-to-next-entry path.

Win64 d696f8c00014f1ed6f1e7ac5528d54f2acc02561a8e4c51e9ac0f766a94bb93a
started dedicated Slayer on the unchanged Spark cache 5f9e9ee7. Both
private local clients matched the host's cache size and SHA-256 and each
logged 54 gameplay samples. In the two-player restart control, one departure
ended the round and both clients played the next round. With three players,
the restarting peer's last sample was host tick 450. It reopened with the
same local saves, matched the cache and resumed the same round at host
tick 810. The other two players stayed active through tick 1140. The server
logged one round start. This covers same-machine dedicated gameplay and
session recovery with an installed matching cache.

The incremental Windows64 build passed. The existing lobby and rotation
harnesses passed 60 cases and skipped one after the rotation fixture
adopted the Windows temporary directory API. See
`build/dedicated-spark-ce609-fixed` and
`build/dedicated-spark-ce609-active-recovery`.

The installed OpenCE peer declared 41 and refused the host's newer
announcement. Forerunner rejected the requested 41 hosting pin under
its existing compatibility policy. Reverse automation never reached
gameplay. The installed Chupathingy 0.9.2c guest did play on Forerunner's
stock Blood Gulch host. Twelve matched seconds stayed within 0.071
world units and had no mismatched observations. The comparator found
too few drift samples for full acceptance, and the reverse host did
not enroll a local player through the automation.

The LAN comparator now resolves relative staging roots before launching
children in a different working directory. The prior relative-root
trial quit looking for Xbox UI data despite a valid staged map. Focused
Windows multiplayer and package checks passed 245 with 11 skips. The
two MCC fixtures used their required x86 linker libraries. Ubuntu WSL2
ran 39 comparator checks with seven Windows-only skips. Eleven
Windows Extraction ownership, disconnect, restore and binding cases
passed. WSL2 lacks the required Linux Clang and SDL3 build inputs.
These tests leave authenticated objective settlement and restart,
independent computers, internet invitations, public community matches
and Linux runtime packaging open. Receipts and native logs are in
`build/multiplayer-interop-acceptance`.

## Native Linux64 Classic smoke

The managed incremental Linux64 target completed all 2905 build steps
at source `c643061c38` on x86-64 Ubuntu 26.04.1 under WSL2. Clang 21.1.8
and SDL 3.4.2 were staged from Ubuntu packages in the owned toolchain
directory. The executable is
`72900c796354dcb95a6d2a9e7241a493b3ddb08265cd1699ab0e8e48b2685bdb`.
Its native version probe returned OpenCE build-0 and network version 45.
This configuration uses Classic OpenGL and system libraries, with bgfx
and FFmpeg disabled. The managed build restored the Windows build graph.

The existing network comparison ran on two Linux processes with stock
Xbox Derelict `1c6353df` and A30 `4875fa10`. Both peers created
OpenGL 4.5 windows via SDL X11 and Mesa llvmpipe. Derelict reached
Slayer movement, damage and death. A30 reached the native opening
dialogue and subsequent co-op movement and combat. The rendered
comparator returned ERROR for both runs. Derelict produced eight
matched seconds and A30 produced twenty. Neither provided the
required consecutive on-foot prediction samples.

The same A30 executable and cache passed the existing headless co-op
comparison on private loopback with unchanged tolerances. It compared
39 seconds with a zero-tick offset, a maximum player position
difference of 0.113 world units, and a one-degree maximum aim
difference. The host judged 1,166 on-foot samples. Fifty differed
beyond the per-tick threshold, within the existing acceptance limit.
Logs, input pins and comparison reports are in
`build/linux64-native-validation`. GPU-rendered synchronization,
portable packaging and Windows/Linux or independent-computer play
remain open.

### Linux64 owner-review follow-up

The managed Ubuntu 26.04.1 WSL2 build at `208dc84fe6` produced native ELF
`757efa252192d44be55e2f897972b0d11671581c9e165de6011bbe0e506d71e5`
with network version 45. On two local processes, stock Xbox A30
`4875fa10` passed 34 compared seconds headless and 34 GPU-rendered,
using the existing co-op comparator and unchanged thresholds. Both
rendered peers reported Classic OpenGL 4.6 on Mesa 26.0.8 D3D12 and AMD
Radeon Graphics. Maximum peer position and aim differences were 0.122
world units and 1 degree headless, and 0.099 world units and 1 degree
rendered. The rendered run had three transient grenade-count mismatches
and 24 client corrections. Neither comparison reported a divergence.
Reports and exact inputs are in `build/linux64-final-candidate`.

The host-SDK executable and SDL3 both require GLIBC_2.43 and fail the
portable release check at GLIBC_2.31. The WSL2 runs establish local
Classic gameplay on that build. Bare-metal Linux, independent peers,
other Linux rendering backends and portable distribution are separate
gates.

The pinned Debian 11 amd64 sysroot and SDL 3.4.16 source downloaded and
passed their existing SHA-256 checks. The managed portable SDL rule
declines a checkout path containing a space. In the physical checkout,
pkgconf 2.5.1 emitted duplicated and split sysroot paths. A separate
CMake configuration with the documented `PKG_CONFIG_FDO_SYSROOT_RULES`
mode passed the existing `--check-sdl` driver configuration check.
That run used a materialized sysroot under the scratch safeguards.
SDL discovered unversioned library names for some of those files, so
it cannot supply the production package. The existing portable rule
still needs a verified path and exact versioned dependency names before
link, package and clean-install checks. No portable Linux archive
was staged. See `build/linux64-final-candidate/portable-sdl-config.log`
and the [pkgconf manual](https://github.com/pkgconf/pkgconf/blob/main/man/pkgconf.1).

### Managed portable Linux64 package

Source 94e4a63bea built from the physical checkout with its space in
the path. SDL 3.4.16 selected versioned X11, Wayland, audio and udev
runtime names in the pinned Debian 11 amd64 sysroot. The executable and
bundled SDL both require GLIBC_2.29 at most. The extracted archive
resolved the bundled SDL from its own directory. The Debian 11 loader
also started stock Derelict through at least tick 30 with native input.
On WSL2, the same archive rendered Derelict in Classic OpenGL 4.6 on
Mesa D3D12 with AMD Radeon Graphics. Input reached death and respawn
at tick 810 before a clean exit. Six focused Linux packaging and
portability checks passed.

| Artifact | SHA-256 |
| --- | --- |
| Asset-free managed archive | 3c4710c78875f8f690dc8b884f6d041955fb9e63de0ae51f8df3dc0dc0c9a5c4 |
| Linux executable | e8559efd7f32db1f0a8279313919bc5feff97822e9d772e278641c3ad9f89507 |
| Bundled SDL3 | 954dfaff8f26cc49156d19983a18954bcb16db47dc3568c9cf1f62bdfd7f62d6 |

A clean install from the archive launched stock Derelict, created
settings in a fresh XDG profile and reported the managed updater off.
Replacing the stopped test installation's executable and SDL with the
new pair and rolling back to 757efa25 both preserved the same settings
path and the saved vsync value. The extracted executable advertised
Spark discovery contract 1, Linux x64, network version 45 and the native
dedicated entry point.

The same Linux executable hosted dedicated Slayer on stock CE Blood
Gulch 81764a45. Two Linux clients and Windows Latest 999178dd each
matched the exact cache size and hash and entered gameplay over
directed private LAN. The Windows guest closed after tick 180, joined
the same round at tick 492 with its original local save root, and
matched the CE cache again. Both Linux peers remained active through
tick 630. The server recorded one round start. All peers shared one
physical PC. This was the managed Classic profile without bgfx or FFmpeg.

Local package, loader, Spark, settings and rollback receipts are in
`build/linux64-portable-acceptance`. Multiplayer evidence is in
`build/linux64-portable-acceptance/mixed-dedicated-directed`.

#### Full portable Linux64 with bgfx and FFmpeg

Source 56a34c8287 builds pinned FFmpeg 7.1 through its supported relative
source layout and reuses the existing SDL from the managed build. The
asset-free full archive SHA-256 is `96da0d2f013a82a811b351b1ea67f5901399360056bd6f17693ff9fad85fe964`. The executable
is `f02054ef29ae896714b537bb8653a01823a16a8f913fc62f287b35eb8905952d`. The executable and SDL require GLIBC_2.29
at most. The Debian 11 loader started the extracted executable, and
Spark discovery reported contract 1. The original 640×480, 481-frame
Bink intro played into the ordinary menu.

The WSL2 software Vulkan device triggered the normal OpenGL fallback,
which entered stock Derelict. With the per-run blocklist override,
bgfx used Mesa lavapipe and the same map reached tick 811 through
native input. The packaged default is preserved. Hardware Vulkan and
independent machines remain separate owner checks. The additional Linux
FFmpeg path regression and six managed-update refusal checks passed.
Exact receipts are in `build/linux64-portable-acceptance`.

## MCC resource refusal in host setup

The prior Windows owner-review build logged the refusal of MCC Blood
Gulch 1b712ba7, then queued the reason for the next main-menu load. The
host could continue through setup without seeing why the selection fell
back. The current incremental Win64 candidate
3a7051db91f32e90fbf6fff82186fa6fe0d7ff26deb995ebc5e7a6b4ca13359f
uses the existing deferred dialog for a listen host. The package
admission and dedicated playlist refusal retain their existing behavior.

The ordinary LAN map chooser displayed the exact missing sounds.map
reason on selection of the same MCC cache and official resource
sets. After dismissing the dialog, the host backed out, selected stock
Xbox Derelict 1c6353df and started Slayer through the normal lobby.
OpenGL host and D3D11 guest both spawned and moved. Eleven matched
seconds passed the existing player comparison with no mismatched
seconds and maximum separation of 0.076 units. Both MCC staging copies
retained their exact hash and the refusal remained in the host log.

Windows64 incremental build and 63 focused checks passed. Four
platform-specific comparison checks were skipped. This includes the
restored installed-map validation cancellation and changed-file cases
with and without the validation worker. Discovery v1 still advertised
the expected HMV and regional pool features. Screenshot, package
refusal, discovery and player readback are under
build/mcc-host-resource-error. The exact MCC sound resource remains
required. Latest, Previous, the ground preview and the owner-review ZIP
passed their existing hash checks.


## Product Completion V3 Win64 owner review

The optimized Windows x64 owner-review build uses clean source
608c71f7001cd63186a0d8a4f3c6b3b986644bae, with the existing native
renderer, OpenXR and the installed OpenRemix provider (08ae81ce).
Executable SHA-256 is
554933fd1226870e6ab352b8342d34cfd6450c4dc7e2bda1ced77d5366c995d1.
The portable ZIP under build/v3-final-acceptance/final is 38,381,374 bytes.
Its SHA-256 is
f9cb3f8eb8bc44307ad6fd02d927e2b408373a4bc0c4bf52d7ede396b7f7da30.
Every extracted file matched its staged source. The package has the proper
packaged-install marker, runtime dependencies and notices. Halo maps,
user settings and saves are supplied separately. The extracted executable
opened a fresh isolated profile and retained the configured 60 fps cap
after restart. Spark's reference client verified contract v1 and returned
the same source identity.

Stock Blood Gulch ran on D3D11 and OpenGL. Packaged Vulkan and OpenRemix
composited Path Tracing before the HUD on stock Chill Out. Each visible
sample ran at 1280×720 with a 60 fps cap. Timings below use post-warmup
application frame intervals and the Windows peak process working set.

| Gameplay sample | Frame p50 | Frame p95 | Frame p99 | Peak working set |
| --- | ---: | ---: | ---: | ---: |
| Latest OpenGL Blood Gulch | 16.67 ms | 17.09 ms | 17.90 ms | 337 MiB |
| Candidate OpenGL Blood Gulch | 16.67 ms | 17.07 ms | 18.50 ms | 337 MiB |
| Candidate D3D11 Blood Gulch | 16.67 ms | 16.90 ms | 17.48 ms | 895 MiB |
| Candidate Vulkan Path Chill Out | 16.67 ms | 16.97 ms | 17.62 ms | 991 MiB |

These are short capped samples with ordinary input and independent
spawns. A deterministic comparison, VRAM, regional stream/eviction
pressure and long-session stability remain unverified on this package.
Startup and shader-warmup frames are retained in the traces.

The exact candidate passed private two-peer CE609 gsmegaroad through
ordinary LAN menus and movement. The fresh guest downloaded from the
host, matched the reviewed cache hash, and showed the correct lobby
name and thumbnail before play. Player comparison passed 30 seconds
with no mismatched samples. The preceding optimized 28ab3915 build
played stock Silent Cartographer's opening in LAN and then both peers
walked on the beach. Both logs recorded five opening dialogue cues.
Full campaign transitions and a new physical VR run remain open.

The initial representative regression selection reported 740 passes,
144 skips and five Extraction failures. Two fixtures had assumed a zero
wallet after a now-rewarded extraction, one negative control matched
three production call sites, and the paired Deploy controls missed the
co-op mode gate. The fix recognizes the two named co-op Deploy terminals
through the existing selection rule, then performs normal admission.
The regional positive fixture makes the guest's BSP resident before
equipping them. After correction all 456 Extraction checks passed,
including the 14 focused rechecks. The broad selection and its repeat
coverage are separate receipts. Native paired solo-cache co-op remains
pending a compatible authored handoff.

Spark f9f1b0e7 reports ZIP import and native menu startup for stock MCC
Blood Gulch 1b712ba7, with gameplay refused for the sound resource.
The follow-up used the same cache and final package, with official MCC
shared resources copied locally to each isolated peer. The singleplayer
bitmap bank 74e2436e was selected. The multiplayer sounds bank 81658a8d
did not satisfy native admission. The menu stayed on its previous map.
Evidence is under build/v3-final-acceptance/final/mcc-share-resources.
Gameplay for this exact MCC Share export requires a sound resource
that satisfies every native external reference. Do not substitute empty
audio, weaker validation or redistribution of original resource banks.

Latest, Previous, the verified ground preview and retained Be Native
map matched their protected hashes. No public install, update,
publication or promotion was performed.

## Integrated Win64 owner review and Alpine LAN

The asset-free private review ZIP at
`build/v3-final-acceptance/integrated-81cce382/Forerunner-Win64-0.9.1-integrated-review.zip`
is 38,381,416 bytes, SHA-256
`45207c610098c64bc86778d8b5af1efbc94b760585d7eaea7304ceb67bf648de`.
Its 40 archive members matched the existing Windows distribution stage.
The exact executable is
`81cce3825b005b57a2b6d71196955b90bc47c3432b0688019cb03fd0e5d7dae1`.
From a fresh extraction the packaged-install marker took effect, Spark
capability discovery returned contract v1, and the native client loaded
Spark's locally supplied Alpine MCC13 `db41f216`. The package includes the
previously pinned OpenRemix provider and existing OpenXR dependency.
Game data, playtest profiles and settings stay outside the ZIP.

A rendered private LAN comparison on the same executable and exact
Alpine cache passed with OpenGL on the host and D3D11 on the guest.
Both peers joined, spawned, moved, fired and threw grenades with scripted
controller input. The comparator matched 42 seconds with zero tick
offset, maximum position difference 0.195 world units and maximum aim
difference one degree. Three seconds of grenade-count differences
stayed within the existing tolerances. No client movement corrections
were recorded. This was same-machine LAN with the cache already available
to both peers. Live invitation, map transfer and independent-computer
acceptance retain separate gates.

A separate one-kill Slayer QA variant on the extracted package and same
cache used ordinary movement and weapon inputs. Both peers agreed on
damage, the guest's death and a 1–0 result at tick 3960. The game showed
the stock postgame report and proceeded through its normal Continue
prompt. The host selected the same cache through MCC Multiplayer, then
started a new standard Slayer LAN round. The guest joined from the LAN
browser. Both spawned, moved and agreed on reset scores, deaths and
full loadouts. This verifies a completed short round and ordinary
rehost and rejoin. Captures and readback are in `alpine-round`.

Separately, Spark's latest private invitation receipt verified that
`distribution_creator` cache `63afc96b` reached gameplay between a
native Linux WSL2 host and Windows guest over an isolated broker on
the same physical PC. The package was `4bfcb512` and the peer builds
were `72900c79` and `999178dd`. This does not close public-provider
or independent-computer matchmaking.
[Exact invitation handoff](SPARK_INTEGRATION_CONTRACT.md#creator-zip-to-live-private-forerunner-invitation).

The extracted archive's solo OpenGL smoke recorded 1,155 post-warmup
application frames over 11.54 seconds on the RTX 4070 Ti. The p95 and p99
intervals were 10.004 and 10.018 ms. This sample does not cover sustained
MegaWorld streaming, VRAM growth, traced gameplay or other GPUs.
The prior release and ground preview file hashes still match.

## Fresh-guest CE map transfer and lobby refresh

Spark's retained CE609 gsmegaroad cache passed Invader header and CRC
readback (2FEE7644). Its 77,695,844 bytes have SHA-256
bb36c99c4f9acbcb57a67cf715ca344762ce6864a644b2057dff38b565aa66ae.
Win64 5959ce3e advertised the match in LAN. A guest with the CE resource
banks and no copy of the level received the expected refusal with the
default approved index. With a local index containing only the reviewed
cache it downloaded the exact file and could play, while its pregame
lobby still said Unknown Level.

The incremental Win64 candidate
30333ef57866ea49edc25ddf5badd5a2736017c8305923bc3b05d48e017f202a
clears the cached missing-map name through the existing transfer refresh
hook. In a fresh private Delta LAN session on one Windows machine, the
guest chose Join Game, saw the native download screen, downloaded the
exact SHA-256 from the host and saw the correct name and preview in the
two-player lobby before the host started Slayer. The OpenGL host and
D3D11 guest both spawned, walked and turned on the downloaded level.
Player readback passed 35 matched seconds with no mismatched samples
and a maximum position difference of 0.075 world units. The installed
guest cache was marked downloaded. CE resource banks were supplied
locally. The incremental build passed and focused checks reported
119 passed and 8 skipped.

Evidence is in build/ce-authored-map-lobby-fix-lan, including download
and before/after lobby images, both gameplay views, the checksum receipt
and player agreement. The refusal log is in build/ce-authored-map-share-lan.
The test covers direct native private LAN transfer. Spark Online ZIP
distribution, public servers and mixed-platform play remain separate gates.
Latest, Previous and the released MegaWorld map and mode hashes matched
their recorded values.

## SteamVR Vive and Index native play

The existing Win64 5959ce3e build used the active SteamVR OpenXR runtime
with a physical HTC Vive and Valve Index controllers. An initial start
created a Vulkan session, then the Vive remained in standby after
Lighthouse tracking reset. After the user woke the headset in the
tracked area, the private `--vr` run submitted both menu and stereo layers
at 1852×2056 per eye. Both hand profiles were Valve Index.

Stock Derelict carousel.map 1c6353df started through normal local game
controls. Automated input selected the menus and captured frames. During
the user-operated part, native samples moved 9.618 world units between
ticks 510 and 900 and recorded changing aim in place at ticks 1410 and
1470. The desktop mirror recorded the plasma pistol battery decreasing
from 99 to 98. The timed runtime exited cleanly. This is a bounded check
of real hardware, OpenXR submission and local controls. Grip pickup,
two-hand handling, physical reload, mixed VR/desktop peers and longer
sessions remain open. The logs, mirror frames and `vive-readback.json`
are under `build/openxr-vive-awake-native`.

## Settled weapon pickup in Be Native

In private OpenCE LAN on Be Native bce7a0a3 / fc76140a and Win64
5959ce3e, the native Covenant terminal dropped the guest's incompatible
rifle at tick 960. Both peers saw object index 20 in flight, then at rest
at (38.46, -104.25, 0.66) by tick 990. The host walked over it. At tick
1980 both peers removed the loose item and agreed the host's rifle
reserve went from 240 to 420. This verifies native drop, terrain
contact and one proximity ammo transfer. The later grenade test
occurred after the pickup, so blast response remains open. Evidence is
in `build/be-native-dropped-gear-lan/native-drop-readback.json`.

## Silent Cartographer co-op cinematic

Stock Xbox B30 a6e2ae62 played its unskipped opening in private LAN.
On Win64 9fbcb622, the OpenGL host showed 90-pixel top and bottom
cinematic bars at 960×720. The D3D11 guest showed none in the sampled
opening views. Every incoming presentation tick reapplied the true
letterbox flag and reset the guest's animation timer before the bars
could grow.

Win64 5959ce3e applies the existing flag only when it differs from the
guest's cinematic state. In the replay both peers showed the full bars
during the cinematic and cleared them on the beach. Ordinary forward
controls then moved the host 4.42 units and the guest 4.21 units. All five
named Cortana, pilot and sergeant insertion cues started on both peers
and were captured in each final software mix. Relative cue timing after
the first shared cue differed by at most 75 ms in the fixed replay.
The two listeners and audio recording starts varied. The capture used
the software mix, with physical audio devices outside this check.

Incremental Windows64 built and 64 existing cinematic-title,
skip-checkpoint and cooperative audio checks passed. Baseline captures
are under `build/b30-cinematic-dialogue-lan`. Fixed captures, mixer logs
and `cinematic-readback.json` are under
`build/b30-cinematic-letterbox-fixed`.

### Silent Cartographer automatic LAN checkpoint recovery

The optimized Win64 build from 4c6c4191d917ba9443e2fdad87b9922624f0c7d6
(a90a1a74b5d1ad4a08809a654ea3c6f40afcba24181bbc193a6255600eb493d7)
ran the unchanged Xbox B30 a6e2ae62 on Easy through the ordinary private
LAN menus. At 960 by 720, four opening views on each peer measured 90
black rows at both edges. The bars cleared by the next sampled beach
view. Both peers ran the native camera and Pelican insertion, with
matching sampled cinematic actor counts and seat assignments. All five
named cues started on both peers and appeared in the final software
mix. Script start ticks differed by up to two ticks. Custom actor
animation cues and physical audio output remain separate checks.

Both players moved and fired on the beach, then died to grenades
thrown through the normal controls. Both peers showed two deaths at
ticks 4080 and 4140. The host automatically restored 3035 ticks of
world state while keeping the network clock at 4147. By tick 4170 both
peers showed both players alive at the saved positions, with full
health and shields, four frag grenades, 300 rifle rounds each and
restored death counts. Both peers then walked and fired again. The
host pause menu showed the restored beach-clear objective, and the
native sergeant cue replayed on both peers. The host's confirmed level
restart returned both peers to the same enlisted-player lobby. A
focused repeat used the lobby's Start Game key and carried both peers
back into B30. Both peers replayed the first four cues and were still
aboard the Pelican at tick 1050 when the test reached its time limit.

All 167 focused cinematic and checkpoint checks passed. Captures,
final-mix event logs, input and native readback are under
`build/b30-cinematic-recovery-current`. This run covers the stock
insertion, automatic team-wipe recovery and replay of the beach
opening. Completing the restored objective and advancing to a named
successor were outside the observed sequence.

## Black Echo native cinematic and retry handoff

**Cooperative rescue retry and fresh operation, 12 December.** Same CE609
`85ece60ae63b324fbc88ec9df23dc1c55f4452fac99eeb5127a89bbdd8136ca8`
and owned banks below, private OpenCE v44 on one Windows machine, OpenGL
host in hub and D3D11 guest using normal Deploy, seat 4 and landed exit.
In `build/black-echo-85ece60a-rescue` Win64
`81680685611429cc561db7c345572a432f00e3074f9833bd1640e31573d9d029`
used one controlled loss after natural insertion. The host cue erased
be_marines at tick 5011. The mission issued failure and restored its own
checkpoint at clock 5077 (2296 ticks back). Both peers showed failure,
then the escort prompt and living Marine e2850002. The guest walked to
(50.371,-89.180,0.134). Both logged e2e60011/e2a1012d at tick 7200 and
showed the facility objective. Compare host frames 17532/18538/27318
and guest 17565/18567/27643.

Win64 `9d7f57ae0272627ecac5f120a44b44a36b7fcadaf616f481f0767b3d6b253e7d`
in `build/black-echo-85ece60a-fresh` repeated controlled loss, restoring
991 ticks at clock 4177. Host frame 15020 offered Restart Level, guest
15278 did not. Neither offered manual load. Normal host confirmation
(16758) restarted both peers at the hub. Guest P1 deployed again and
host 20547 showed the opening objective with Restart Level hidden.
Both folders contain pins, inputs and paired logs. Banking remains
suspended on restored worlds. Natural combat loss, clean settlement,
named successor and authenticated rewards remain separate gates.
532 checkpoint, navigation and Extraction cases passed.


**Ordinary Black Echo LAN progression, 12 December.** Exact CE609
`85ece60a` and three [bank hashes](SPARK_INTEGRATION_CONTRACT.md#black-echo-private-authoring-handoff)
as below. Windows64
`4c843826b63445b9847059b0fd499011f8663162792875149f8c35f0b1933ea7`,
OpenGL host P1 and D3D11 guest P0, same machine, private OpenCE v44,
Extraction on, Extra Enemies None, Firefight director off. Only the
session guest deployed. The isolated host had no saved player profile.

- Before correction, host confirmation of Load Last Checkpoint failed
  handler 11 under Extraction. CE's fullscreen OK button lives in a child
  list. Both peers now omit Load Last Checkpoint and Restart Level where
  the mode owns recovery. The existing script path remains separate.
- On `350f4452` the host's opening objective was absent on the guest
  even after Deploy. The fixed host replayed objective 2 for newly loaded
  machine 1. Both showed the boarding instructions, then the escort
  objective and finally “Investigate the Covenant facility”.
- The guest used Deploy and the Pelican seat 4 offer at tick 1800,
  rode by 1830 and disembarked at (78.294, -125.341, 0.417). The Advance
  sound started at host/guest ticks 3899/3900. Both cameras visited
  (51.3, -88.7, 2.6) and (58.2, -87.2, 2.3), then returned to first person
  by tick 3990. The surviving Marine and guest reached the rally. Both
  peers recorded encounter actor `e3ce0011` at tick 10020, within 0.01
  units of each other.
- Receipts in `build/black-echo-85ece60a-{opence,pause,hud}` include input,
  pins, peer logs and captures. In the final hud directory compare host
  windows 02203/14707/34910 and guest 02150/14747/34831. The checkpoint,
  epoch and navigation suites passed 190 cases including negative controls.
  No forced mission failure, authenticated progression or successor
  transition is claimed. The Marine survived until the rescue succeeded.


Win64 `81cce382` admitted Spark's CE609 retry cache
`85ece60ae63b324fbc88ec9df23dc1c55f4452fac99eeb5127a89bbdd8136ca8`
on OpenGL and D3D11 peers using the exact CE banks. The older
`23ea7826` had the two cameras at (-10, 10, 6) and (-10, -10, 6),
outside the rescue scene. Both peers followed the authored view.
Spark's intervening `aaa68ea2` moved both positions, with incorrect
angles in the compiled readback. The final cache gives the positions
(51.35, -88.70, 2.60) and (58.20, -87.20, 2.35) and yaw/pitch
(42.72, -14.94) and (152.75, -16.25) degrees.

The standard co-op scaling on aaa68ea2 produced two pilots, while
the script waited for one. Both players boarded seats 4 and 1 through
normal controls and the aircraft remained parked. The documented
fixed-count Extraction launch on 85ece60a admitted the hub, kept a
single pilot and Marine, set the pilot seat and reported landed 1.
The guest used the actual Deploy control. The host refused deployment
because the guest lacked a bound Delta account with profile sharing.

A separate diagnostic on the same live exact map placed the authored
Marine and invoked the authored scene through the host console. Both
peers reached the insertion and departure views at sampled ticks 3720
and 3750 and returned to the game view. Their exact advance sound
started at ticks 3699 and 3700. The host's native custom animation
time counted down from 33 through 4. Guest console authority was
preserved. Camera telemetry shows both cuts. Captures show letterbox and
the return to the player view.
The guest's Marine clip and authored checkpoint
restore, completed objective replay and named transition remain open.
The existing stock Silent Cartographer recovery result remains valid.

Scene captures, the exact crew and camera readback, and logs are in
`build/black-echo-cinematic-85ece60a-fixed-count`.

## Spirit south-pad occupied return and hull contacts

Win64 14243282dd139c2f4fdc6ee44b570f5c327c96c44cfaad6a8ee3dc4229592ae4
ran Spark's unchanged south-pad cache f5dd39a9 and receipt f10f05bd1 in
private LAN. The Covenant host deployed, entered seat 8, disembarked
in the field, activated control 387, waited through recall and entered
seat 1 at a measured 0.707 units. The UNSC guest stayed in BSP 0.
The flight and banking used the existing native commands and rules.

The existing powered mass-point debug switch now logs the solver's
selected surface, owner, normal and depth. During occupied home command
2 toward (1330.650, 558.500, 0.500), tick 14070 showed the left front arm
touching BSP 11 face 153 at depth 0.0469 (normal -0.23548, -0.95515,
-0.17956) and the rear contacting face 3114 at depth 0.1081 (normal
0.82897, 0.55751, -0.04469). The gun alternated between face 559 and
snow boulder e6800411 at (1330.0325, 554.9653, -15.2536). At tick 14280
the same boulder touched the gun at depth 0.1273 and the rear at 0.0704.
The right front arm then contacted face 152 at tick 14340. These were
live hull contacts on the approach to p0. The older stationary guest
pose still needs a matched capture of its contacts.

The occupied craft advanced to command 3 after about 28 seconds.
Command 6 to p5 returned FAILED, then command 8 reached the original
home volume. At tick 15390 the craft retained seat 1, landed at center
(1323.789, 574.949, -13.910), and rested upright with up.k 0.978. The
host received a single GEAR BANKED result (stash 1/32, one plasma
grenade), and used ordinary Action to disembark. The UNSC guest received
no bank. Same-cache guest deployment separately passed, while two local
seat-8 predictions were corrected back to an unseated host state.
Repeatable guest return, p5 clearance and redeployment remain open.

Windows64 incremental build and nine focused transport and BSP checks
passed. The original diagnostic replay and the host-rider follow-up are
under `build/spirit-south-pad-contact`. The follow-up subdirectory is
named `v44`. Its lobby advertised version 43 after the map selection.

### Repeat occupied Spirit return from native seat 2

The private Win64 review executable `81cce382` replayed the unchanged
south-pad cache `f5dd39a9` and mode receipt `f10f05bd` through the normal
Extraction and LAN menus on two processes. A first approach walked off
the upper deck and ended through the host menu. In the second match the
Covenant host followed the south rim from the alternate upper-deck
start (1313.172, 575.426, -14.350), collected two plasma grenades,
used Deploy, and boarded the Spirit in seat 8 at tick 2910.

The player rode the insertion, stepped out, and used field control 387.
After the native countdown and recall, the Spirit came to rest at
(1330.836, 558.436, -13.472). The player boarded seat 2 at tick 7320.
The occupied return left the ground, then stopped on a later part of
the approach. The grounded center held near (1327.567, 560.943,
-11.424) from ticks 10260 through 13140, about 96 simulation seconds.
Up.k stayed near 0.52, throttle near 0.33 and seat 2 remained occupied.
The UNSC guest stayed connected and healthy in BSP 0 while the host
rode in BSP 11. The stall pose differs from both the earlier remote
seat-1 stall and the successful host seat-1 touchdown.

The native gear record still showed an active deployment with no stash,
escrow, credits or completed extraction. The host ended the match through
the ordinary menu and received RUN LOST. The exact hull contact on this
seat-2 route was unobserved. The map needs a checked occupied approach
from this pickup pose before using this route to verify settlement,
gear persistence or redeployment. Readback and frames are in
`build/integrated-spirit-f5dd39a9`.

### Boulder-corrected Spirit occupied return and bank

Win64 29b71c74872bd7061e978230d41b01edfd93c5b2872716400b3d36de542efb24
ran Spark 3822d55d's map 43877414 with receipt c134a88f in private
same-machine LAN. The Covenant host used ordinary Deploy and Action,
inserted in seat 8, disembarked, held field control 387 and recalled the
Spirit. The UNSC guest stayed healthy in BSP 0. The recalled craft
settled at (1330.790, 558.409, -13.537), up.k .988. The host boarded
seat 2 at tick 10590 from 0.435 units.

Occupied home command 2 dwelled 54 seconds before advancing to command 3.
At tick 10980 the hull center was (1330.581, 558.387, -10.904). The gun
contacted BSP 11 face 451 at depth .0131. Later the rear contacted face
3814 at depth .1273 at tick 11970. No passenger Spirit contact with the
relocated boulder was logged. During empty recall command 5, the right
front and middle arm contacted the pine e61303a4 at
(1336.3552, 558.3568, -14.7383) and the right rear arm touched face 153.
Recall cleared the contact and landed. The occupied home flight entered
commands 6 and 8, banked at the southern pad and settled upright at
(1323.807, 574.951, -13.575), up.k .972.

The HUD and the checksummed host gear record confirm one bank, one
recovered plasma pistol, one plasma grenade, one extraction and 25
credits. The guest received no bank. Ordinary Action released seat 2
after the craft settled. The host reached the east doorway approach
from the apron at (1320.598, 576.426, -14.441) and did not reach the
upper Deploy terminal on that approach. Same-match gear reissue and
second boarding remain open, along with seat 1 and remote-rider replay.
Runtime and authored bytes were preserved.

Pins, input, contact samples and the captured bank are in
`build/spirit-departure-43877414-lan`.

Spark `9ee424c3` surveyed the doorway jog to upper Deploy on the unchanged
`43877414` / `c134a88f` pair. Follow-up Win64 `bb5a2932` LAN sessions
admitted both factions. One walked from a western Covenant spawn and
dropped from z -14.350 to -15.650 near (1317.429, 575.266), before the
surveyed jog. The stricter control spawned outside the surveyed upper
walkway and stopped before steering. These runs leave the approach from
the actual seat-2 exit, gear reissue and repeat boarding open. See
`build/spirit-deploy-doorway-coop/route.json` and
`build/spirit-deploy-walkway-native/alternate-start.json`.

### Seat-2 apron replay and native floor readback

The exact 43877414 cache and c134a88f mode receipt repeated the occupied
Spirit insertion, recall, seat-2 return and one bank on Win64
3ccd86a4efc42e32e2e575fd786423a8d067e480b4d6130e0b8f64ddff121a8e.
Native Action used upper Deploy datum 381 on initial departure. The
Covenant host rode seat 8 for insertion and seat 2 for evacuation. The
UNSC peer stayed in BSP 0. The bank stored one weapon and one plasma
grenade. The same healthy host exited onto the southern apron at
(1322.751, 579.384, -15.571) at tick 12060, then stopped at
(1321.689, 576.599, -15.037) before the surveyed east doorway jog.
The interaction record at tick 14340 was action 0, object -1.
Gear reissue and second boarding remain open.

Spark's native cache readback puts BSP 11 floor face 2890 under the
stopped player at Z -15.0652. All 15 samples from (1321.689, 576.599)
to (1320.600, 576.400) hit face 2890, climbing 0.5948 over 1.107
horizontal units. That is a 53.7% grade along the attempted diagonal.
The readback identifies the floor. The runtime contact trace for the
exact obstruction is still open. Spark will target the approach grade
and preserve the southern pad and accepted bank. Tunnel lightmaps
retain their separate handoff.

Pins, input, native interaction logs and the preserved bank are under
build/spirit-seat2-east-jog-native.
[Creator handoff](SPARK_INTEGRATION_CONTRACT.md#boulder-corrected-spirit-return-receipt).

### Stock dropped item physics over LAN

The same Win64 executable played unchanged Xbox Derelict 1c6353df
in a two-peer OpenCE LAN Slayer match. Ordinary grenade inputs killed
the host player. Native plasma pistol object 60 moved from
(-5.61, 3.77, -1.89) at tick 1050 to (-5.23, 4.17, -2.24) at tick
1080, with no owner and the rest flag clear. By tick 1110 both peers
agreed it was resting at (-5.26, 4.82, -2.77). The dropped frag grenade
also settled, with a 0.01-unit difference between the reported positions.
Logs are under `build/spirit-south-pad-contact/stock-item`. This checks stock drop and settling.
Cross-region dropped item physics and player contact remain separate.

## Ice Fields LAN foot loop and regional AI

On exact Spark 36d29660 / 6325113e and Win64 f0b51b57, two private
Extraction LAN runs stopped host simulation on the Ice Fields approach.
In the second run the guest held at (1337.570, 529.050, −15.703) and
received no host tick beyond 10434. The host's symbolized stack ended
in `halt_and_catch_fire` from `structure_bsp_get_cluster_pvs`. Firing
position evaluation used a region's cluster indexes against the host's
foreground BSP. The runtime fix uses the existing actor BSP for the
native visibility and collision checks.

Incremental Win64 9fbcb622 and 73 existing encounter and actor-readback
checks passed. On a private 36d29660 derivative dfdf0865 / a6778fe2,
only eight existing Covenant hub starts were pinned to start 1185.
Byte comparison permitted only those positions, headings and the
cache checksum. Invader reported a valid CRC, zero stubs and zero
protection flags.

Normal movement took the D3D11 guest's same body e6aa043b across
11→10 at tick 4182 and 10→11 at 4788. Both peers agreed on the
return at (1337.141, 527.720, −15.707), with full health and shields
and the two plasma grenades collected en route still held. The
OpenGL host stayed in BSP 0. Its resident masks were 0x801, 0x401
and 0x801, with zero collision-reference allocation failures. Two
Ice Fields actors retained their handles and vitality across the
leave and return, while the host's local actors kept moving.
The corridor was very dark in the guest view. This verifies physical
infantry traversal at the tested mouth. Vehicle clearance, the
Carousel end and lighting across backends retain their own gates.
Private receipts and captures are under
`build/megaworld-ice-fields-bsp-sight-hub-replay`. The control stack is
`build/megaworld-ice-fields-36d29660-lan-route/host-stall-stack.txt`.

## Ice Fields–Carousel occupied Ghost crossings

Win64 9fbcb622 ran Spark's unchanged route geometry in private LAN
stage a35ede2d / 0754c130. Byte readback limits cache changes to hub
starts, the native Ghost placement and its roster flags, and the CRC.
The matching private receipt keeps the staged Ghost outside the random
pool. An OpenGL host stayed in BSP 0 while the D3D11 guest boarded the
Ghost using ordinary Action. Both logs agreed on Ghost e3930124,
driver seat 0, for 395 common samples. The guest crossed 11→10 and
10→11 at ticks 5409 and 6240, then crossed 11→10, 10→3, and 3→10
at ticks 8115, 12893, and 13388. Host residency included 0x801,
0x401, and 0x9 with zero collision-reference allocation failures.
The timed run ended partway through the long return inside BSP 10,
with both players healthy and the guest still in seat 0.

Stage 99627c1f / d2e0cb3a took the Ghost beyond the upper Carousel
turnaround to the lower deck. At tick 14430 it was upright at
(787.210, −23.598, −30.740). By tick 14490 its up.k was −0.008 at
the lower ramp approach and both clients logged the player's death by
14520. No return switch occurred. This separates the lower-deck
rollover from the previously verified upper lane. The cause of the
rollover and the very dark D3D11 connector view remain open.

Receipts and frames are under `build/megaworld-ice-fields-ghost-crossing-lan`
and `build/megaworld-ice-fields-ghost-roundtrip-lan`.

## Continuous Ice Fields to Carousel Ghost round trip

On Win64 9fbcb622, the D3D11 Covenant guest boarded Ghost e3930124
through ordinary Action, drove from Ice Fields through the connector to
Carousel's upper landing, reversed back across the switch and drove to
Ice Fields in one uninterrupted private Extraction match. The OpenGL host
stayed at (−17.873, 65.990, −17.752) in BSP 0. Transfers 11→10→3→10→11
occurred at ticks 3032, 8834, 8982, 14268. Both peers agreed on
driver body e6aa043b, Ghost e3930124 and seat 0 across 414 common
seated samples. The guest finished at (1341.999, 531.748, -14.940) with full
health and shields, the same weapon and all three plasma grenades.

The host's resident masks followed 0x801, 0x401, 0x9, 0x401 and 0x801
with zero collision-reference allocation failures. Both sampled live Ice
Fields actors retained their identifiers and vitality. This reuses
byte-bounded stage 99627c1f / d2e0cb3a from Spark 36d29660 / 6325113e.
Only the eight existing Covenant hub starts, stock Ghost placement and
roster flags, mode registration of that row, and CRC differ from Spark.
The lower-deck rollover, connector darkness and Warthog
acceptance retain their existing gates.

Native logs, exact receipts and endpoint frames are under
`build/megaworld-ice-fields-ghost-upper-loop-lan`.

## Death Island Warthog LAN round trip

Win64 `ad6960b2` completed the Death Island bridge round trip in one LAN
match using `HALO_DEBUG_INDEPENDENT_REGIONAL_BSP=true` on both peers.
The private `abc29c35` derivative
of `bff59561` changed existing Slayer start positions and the stock
Warthog placement and facing to start at the original bridge approach.
Readback limited changed bytes to those rows and the cache checksum. The
native bridge, switches, BSP collision, and environmental data were
identical to the parent cache.

The guest boarded normally and kept driver seat 0 in Warthog
`e2710002` through 0→3, 3→4, 4→3 and 3→0. The host remained healthy in
BSP 0. Host transfers arrived at ticks 2070, 9018, 9486 and 17916. Both
peers agreed on the same seat through 533 samples. Maximum sampled position
difference was 0.358 units. Both reported final position (-206.002, 493.712,
-23.528) and full health and shields. The host held masks 0x1, 0x9, 0x11,
0x9 and 0x1. Peak resident geometry was 10,600,812 bytes and the host
reported zero collision-reference allocation failures.

Off-center contact checks refused the first island approach and two
base-return approaches. The validated route used the middle of the
island landing and the west half of the base return. The Spark contract
records the sampled collision differences. The guest reversed through
the bridge under ordinary controls. This verifies the bridge round trip
from the placed test start. The longer approach from stock starts and
other routes retain their existing acceptance scope. Evidence is under
`build/megaworld-death-island-warthog-lan`.

## Relay Foundry native multiplayer door

Latest Win64 1a20f20d (master 989b173017) reuses authoritative named machine
phase and device-group messages for ordinary scripted MCC matches. On exact
Spark cache 7bd16e1c, a paired LAN run went from a repeatable guest stop at
X=13.680 to both players crossing the door at X=14. Each peer saw the host
reach about X=22 and the guest reach X=24.925. The host mixer captured opening,
end-of-motion and closing sounds. Twenty-four focused checks passed. The
separate BSP harness still fails on its existing missing equipment-pool
fixture field, reproduced against the unmodified source.

The complete Golden Map remains dependent on Spark. This cache contains one
machine, a door trigger, two scripts, four player starts, and baked lightmaps.
It has no authored AI encounters, vehicles, or objective progression.
Paired gameplay used a private LAN launch and normal movement. Current
automated menu trials reached Server Setup but did not enter the match.
Full mission, normal-menu restart and gameplay persistence remain open.
Evidence is under `build/zombie-lan-verified-b6172c81/relay-foundry-*`.

## Owner Review Arena authored door over LAN

Spark preview.8's retained native arena is MCC13
`08bf37bf6d556746307565b0139144d4b49d339a4dc4459f10cf32ba7df6522b`.
The editor authoring and fresh Share ZIP reopen were already recorded
by Spark. Win64 `0df2a8bd` admitted that exact cache on both peers,
using Vulkan on the host and D3D11 on the guest. Both logs reported
the SHA-256 match.

The door was closed at start. The host walked to X=11.500 and both
peers saw it open while the guest stayed at X=4. A delayed approach
found it closed again. The players stopped at X=13.680 and X=13.280.
Both backed out of the trigger. On a continuous second approach they
passed the X=14 door.
At tick 4380 the host measured the players at X=21.180 and X=20.957.
The guest saw X=21.227 and X=20.957. Both then faced back and saw the
closed door from the far side. The stock door has a timed close even
with automatic activation disabled. The generated script rearms
after all players leave its trigger.

The map and scripts were preserved. This is a bounded same-machine
LAN test of one authored device and trigger with the exact cache
already installed on both peers. Runtime Forge edits and independent
host/guest machines retain separate gates. The admission logs,
crossing samples and paired frames are in
`build/owner-review-arena-08bf37bf-lan`.

## MegaWorld passenger and encounter acceptance

Private Airlift Operation `c9081b58` / `5a17b129` opened through the normal
Extraction menus on two Win64 LAN peers using `999178dd`. The UNSC host
deployed from the gear terminal, boarded Pelican seat 4 with ordinary Use,
flew to Timberland and disembarked at full health. Squad 01 started its
authored operation and the field defenders killed the host. The runtime
recorded the lost reservation and woke the authored abort handler. The run
ended before the UNSC recall. The Covenant guest fell from z −14.350 to
−15.650 by the upper Deploy terminal and received no action at the tested
lower gear terminal approach (1316.245, 575.997, −15.650). Neither craft made
an occupied return. Evidence is in `build/aircraft-v3-airlift`.

Passenger hold `38674660` / `53bb4657` on Win64 `0b815c4b` let the UNSC
LAN guest deploy, board seat 4, disembark and complete the field call.
The guest received the corrected countdown cue. The empty aircraft left
the authored home approach target (−23.000, 35.000, −13.820) for a flight
hold at its old contact point (−18.748, 37.749, −14.122). It stalled on the
ground at (−16.848, 38.419, −15.637), up.k 0.879 with throttle 0.205, past
the return volume's east edge at x −19.000. No pickup or bank occurred.
Invader extracted the exact cache's native command list and return volume.
The seat, movement and call inputs and both peers' logs are retained under
`build/aircraft-v3-passenger`.

Win64 `bd5fba20` stopped the empty Pelican inside its authored home volume
on the same `38674660` cache. At tick 9240 its center was
(−23.887, 38.964, −14.480), with native ground/rest/landed, up.k 0.983,
zero throttle and the authored home target still recorded. The UNSC player
boarded seat 4 for insertion, disembarked and finished the recall countdown.
Patrol fire killed the caller. A redeployment also ended in field combat
before a second boarding. The player never banked in this run.

In the same private LAN match the Covenant guest deployed from the upper
south rim, boarded seat 8, landed, disembarked and called evacuation. The
recalled Spirit reached the pickup and the guest boarded seat 2 with normal
Use. Host and guest readback tracked the occupied return in BSP 11. At tick
14970 the Spirit was landed and settled at center (1322.389, 583.578,
−12.812), beyond the authored north edge at y 582.000. The host withheld
banking while the guest remained aboard. Evidence is retained under
`build/aircraft-v3-stophold`. Incremental Windows64 compilation and all 156
selected pilot, seat and settlement regressions passed. The added control
failed with the old flight halt restored. Latest and Previous were held.

The `bd5fba20` repeat on `38674660` / `53bb4657` traced the native Spirit
commands. The empty craft reached `pt_spirit_home` #8 (p3, face p4) and
enabled recall. The LAN guest walked the upper south rim from
(1317.380, 573.997, -14.350), used Deploy and seat 8 for insertion, exited,
used recall control 387, then boarded seat 3 at a native distance of
0.902. On that occupied return #2 accepted p0. The hull remained in
contact at origin (1334.333, 546.866, -1.171) at tick 14940, with
up.k 0.871, motion 0.0077, and throttle 0.098. It never reached #3.
Exact-cache BSP and scenery readback put the floor about 14.3 units below
the origin and identified tall pine row 709 within 3.45 units horizontally.
The contact datum was not captured. In the earlier north-pad miss,
the Spirit still headed north near the commanded landing point. At tick
12870 its center was (1322.412, 576.544, -10.804), forward.y 0.938 and
motion 0.3311, before settling 1.578 units beyond the north edge. The
command result for that occupied approach remains unverified. Host,
guest and command traces for the repeat are in
`build/aircraft-v3-spirit-home-trace`.

Win64 `bd5fba20` on passenger-only `73baf6b0` / `6f6ca02d` completed an
occupied UNSC evacuation through the normal private Extraction host menu.
The host deployed at control 380, entered Pelican seat 4, disembarked
at Timberland and completed the call at control 386. The recalled Pelican
spent about 82 seconds on its first command before continuing. It settled
at the field with up.k 0.985 and zero motion. The host reboarded through
seat 1 and stayed seated for the occupied return. The native bank confirmed
one weapon and one frag in the stash. The isolated gear file validated
its checksum and recorded one extraction, zero escrow and zero reserved
items. The player exited at the hub, returned to control 380, redeployed,
and boarded seat 4 again. The second occupied insertion settled in the
field at center (-28.936, 47.310, -16.320), up.k 0.959 and zero motion.
The player initiated seat exit before the fixed smoke window ended.
Logs and the settled gear readback are in `build/aircraft-v3-unsc-passenger`.

In a two-peer LAN run, Win64 `bd5fba20` on combined candidate
`420ecde6` / `379b5a6f` admitted UNSC Deploy and Pelican seat 4. The
occupied Pelican settled at center (-12.113, 47.514, -15.560), up.k 0.967,
with the guest in BSP 11. The host disembarked, reached control 382 at
(-9.395, 45.959, -17.508) and died under Timberland patrol fire before
recall. Native gear settled as a loss with zero stash, reservation,
escrow or extraction credit. Logs and gear readback are under
`build/aircraft-v3-unsc-coop-combined`.

On the same combined cache and runtime, the host left the occupied
Pelican near (-13.595, 46.448, -17.855), walked west beneath the guard
ridge and used control 386 (`extraction_pelican_activate`). Both guards
remained alive. The host completed the ten-second call at full health
and shields. The empty aircraft accepted `pt_pelican_home` #5, p2
(-18.800, 35.000, -9.500), but never reached #6 or started
`pt_pelican_recall`. It remained in native ground contact near
(-18.3, 49.2, -15.0), with zero throttle, through tick 11310. The
previous control 382 is `extraction_unsc_ground_call`. The stall
precedes the pickup and is separate from the earlier combat loss.
Evidence is under `build/aircraft-v3-unsc-combined-native-combat`.

The isolated combined derivative `d872177c` / `61599676` replaced only
command 2 of `pt_pelican_hold` with native wait and resealed the cache.
The same runtime held at the Timberland insertion and allowed seat exit
inside the pickup volume. The empty Pelican reached `pt_pelican_home`
#7 and settled inside the hub at (-23.886, 38.967, -14.481), up.k 0.983
and zero motion. The first run on this derivative ended in patrol fire
before call activation. After respawn, another attempt reached the
parked Pelican at the hub under fire and died before boarding. The hull
remained in the pad with zero motion. The derivative passed the earlier
empty home leg. The combined pickup and bank remain open. Native
command traces and the byte readback are under
`build/aircraft-v3-unsc-combined-native-wait`.

Before the match-end fix, two UNSC peers on the same combined derivative
entered postgame at match start, after native Extraction admission. Win64
`ad6960b2` lets admitted Extraction own its end conditions. Both UNSC peers
stayed in the match, used Deploy and boarded the same Pelican in seats 4
and 1. Both peers reported that hull and both seats through insertion.
The hull settled at (-28.918, 47.181, -16.370), up.k 0.952 and zero motion.
Both exited with normal Action. The host used control 386 and reached
EVAC SIGNAL READY at (-25.758, 47.876, -17.207). The empty Pelican spent
about a minute in contact near the hub before lifting. Timberland patrol
fire killed both players before pickup and both reservations settled as
losses. Live-patrol boarding after recall and banking on the combined
map remain open. The incremental Windows64 build passed. The two
existing harness suites had 451 passes and 14 unrelated failures,
each reproduced using the unchanged master copy of game_engine.c.
Evidence is under `build/aircraft-v3-unsc-combined-native-wait/coop-acceptance`.

On passenger-only `73baf6b0` / `6f6ca02d` with two Win64 `bd5fba20`
LAN peers connected, the UNSC host deployed, inserted, recalled at
control 386, boarded seat 1 for evacuation and returned. The host's
profile-owned record showed one weapon, one frag, one extraction, 25
credits, and zero reservation or escrow. The checksum and generation
were unchanged after waiting and exiting. The inactive Covenant guest
retained its original loadout and had no durable gear record or reward.
BSP residency excluded the UNSC hull from that guest's view.

The Pelican banked near center (-23.225, 32.068, -14.551), then rolled to
(-26.379, 23.128, -19.039). The host exited using native Action once it
settled. The hull blocked the exit route from the resulting position.
The native command log shows `pt_pelican_hold` #2 failed on a loop with
no target. After process restart, the same isolated profile opened the
Gear Terminal with the same checksum, one weapon, one frag and 25
credits. Selecting Deploy with saved gear moved the recovered assault
rifle from the stash to its reservation and left credits and extraction
count unchanged. The host then boarded seat 4 and exited the landed
aircraft at the second field insertion. Evidence is in
`build/aircraft-v3-unsc-coop-passenger` and
`build/aircraft-v3-unsc-coop-reopen`.

An isolated native-hold derivative `904a17ed` / `b81ca182` changes only
the second Pelican hold command to native wait plus the cache checksum.
Win64 `bd5fba20` stayed unchanged. This LAN run put the remote guest
on UNSC through the pregame team selector. Both peers reported the same
Pelican handle and passenger seat during insertion (seat 4) and return
(seat 1). The guest HUD and host agreed on a single session bank of one
weapon and one frag. Neither peer created a durable gear record. The
parked hull settled at (-26.637, 33.225, -14.643), up.k 0.956 and zero
motion. The guest left the seat normally, walked around the west slope,
used Deploy again and boarded the same Pelican in the same match. Both
peers showed seat 4 on the second flight with the reissued rifle. The
Pelican settled at the field (up.k 0.953, zero motion) and the guest
exited using ordinary Action. The host logged one bank across the
match. The guest HUD capture, peer comparison and byte-diff receipt
are in `build/aircraft-v3-unsc-coop-native-wait`.

On the exact passenger native-wait derivative `904a17ed` / `b81ca182`,
Win64 `ad6960b2` carried two UNSC players using ordinary controls. Both
peers agreed on Pelican `e7f403a1` and seats 4 and 1 for insertion and the
occupied return. Both completed the ten-second call and each banked one
weapon and one frag. The guest received one LAN session bank. The host's
checksum and saved-profile owner matched, with one extraction, 25
credits and no remaining escrow. Waiting and normal seat exit left that
record unchanged. Both players used Deploy again with the rifle and frag.
The host's new reservation held one weapon and one frag, and its credits
and extraction count stayed unchanged. The guest had zero durable files.
All 49 gear and native persistence tests passed.

The same trial exposed a second-flight blocker. The Pelican continued to
move with zero throttle after banking near the north edge of
`pelican_return`. By tick 18300 it was at rest with native landed state
at center (-21.930, 41.015, -16.135), 1.615 units north of y 39.400.
The host approached within 1.25 horizontal units of the parked hull and
normal Action offered no seat. Both runs were redeployed, but no second
flight occurred in this trial. The previous guest-only second flight
remains verified. The exact pad and command readback, matched peer
traces, and gear records are under
`build/aircraft-v3-unsc-combined-native-wait/passenger-acceptance`.

Win64 `21f795ef` loaded `420ecde6` / `379b5a6f` through the normal
Extraction host menu with both factions in private LAN. The Covenant guest
spawned upstairs at (1317.380, 573.997, -14.350) and fell to the lower
floor at z -15.650 while approaching Deploy. The tested lower-floor
position did not offer the upper control. The match did not reach aircraft
boarding or settlement. Spark received the access, recall touchdown and
missing squad objective binding findings for this exact combined lineage.
The existing 86 transport and nine selected regional and progression cases
passed. The native file backend also passed gear transfer and progression
across process restarts. See the `flagship-current` logs under
`build/megaworld-passenger-46c3372c`. Latest was held.

Private two-faction LAN loaded passenger cache `73baf6b0` / `6f6ca02d`
on Win64 `a70c2d54`. The UNSC guest boarded seat 4, flew to the field,
disembarked and used the recall control. The empty Pelican stalled during
recall and never admitted an occupied return. The Covenant host used Deploy
and reached the landed Spirit. Read-only diagnostics found a valid passenger
entrance, the friendly pilot, and a zero-vitality hostile gun in seat 9.

On the combined Spark cache `420ecde6` / `379b5a6f`, Win64 `8b370d9d`
restored eligible Spirit seats without releasing the occupied gun slot or
allowing live hostile occupants. The closest sampled upper-walkway entrance
was 1.079 units away against the native limit of 1.0. No ordinary Spirit
boarding or occupied return was witnessed. The recalled Pelican ultimately
rested outside the pickup volume at (-19.522, 41.226, -16.076).

Combined LAN drew all 19 pools once. Both peers saw the Timberland guard
identities. A guest rifle hit changed the same guard's health on both peers
to about 0.967, and both saw it move. The guest walked BSP 0 → 12 past
the former pine to x < −21 and returned to BSP 0 while the host stayed
in BSP 11. The held mask reached 0x1800 while BSP 0 was unloaded. Both
guards returned with the same handles and the injured guard retained its
health on both peers. The compiled scenario has no squad
objective-ready device group. Persistent objective credit cannot be tested
through this mission, and anonymous LAN guests retain session-only gear.
The 11 focused tests passed. The expanded selection reported 112 passes
and the same five failures reproduced on the unchanged source. Latest
remained on the prior verified release. Private evidence is retained under
`build/megaworld-passenger-46c3372c`.

## Extraction progression settlement

Win64 `a70c2d54` passed 64 focused checks covering gear compatibility,
authenticated owner boundaries, objective gating, wallet changes and real
file reopen across child-process exits. Reopening recovery escrow awarded
one extraction and one authored operation exactly once, with weapons and
both equipment types intact. A later failed deployment lost its issued
weapons and kept the earlier counters, banked equipment and 50 credits.

On the released `fcfe9d44` preview in private LAN, the UNSC guest completed
a ground extraction and then redeployed the banked weapon. The Covenant
host died in the field after Deploy. The isolated native file recorded a
lost run, empty reservation and zero credits. The LAN guest used the
existing session-only stash. A full authenticated two-player restart with
live authored objective completion remains open. Latest was held.

## Sealed MegaWorld traversal over LAN

Win64 `ce00ddd8` and Spark's private cache `fd7a49fa` with mode receipt
`868a8adf` loaded through the normal Extraction menu. The host rolled
all 19 regional pools once, with three weapons and one vehicle per pool.
The UNSC guest respawned and deployed to a different pool after losing
their initial loadout. The active world remained on run 1.

The Covenant host walked BSP 0 → 12 → 13, saw the Infinity pool
materialize on arrival and returned to BSP 12. The UNSC guest drove the
same rocket Warthog and driver seat across BSP 0 → 12 → 0. Host and guest
agreed on 580 seated samples. Their 244 paired vehicle positions differed
by at most 0.234 world units. The held BSP mask reached 0x3000 while the
players occupied Infinity and the connector, with BSP 0 unloaded.

Full vehicle clearance is blocked by Timberland pine scenery row 48 at
(-13.952533, 17.837317, -20.970552), mask 0x1001. The Warthog stopped
against it on two lines and reversed out. Independent Invader readback
of the sealed cache found 14 native BSPs and zero native encounters or
AI command lists. Spark received both authoring defects. Cross-region
AI persistence and a guest-owned ground bank were not verified in this
run. No runtime change or promotion. Private receipts and captures are
in `build/regional-covenant-lan-fd7a-7d25`.

## Firefight escalating waves under two-peer load

Win64 ad6960b2 ran stock B40 0a7b26d6 on Normal through Firefight →
Runtime Waves on a loopback LAN. The host used the existing settings for
eight initial enemies, growth of four, two waves, three shared lives and
resupply. OpenGL host and D3D11 guest used ordinary movement, aim,
weapon fire, grenades, reload and pickup input.

The opening match cleared eight enemies, resupplied, and progressed to
twelve enemies. The team spent its shared lives and lost with five Grunts
remaining and a team score of 1,500. Both peers returned to the lobby.
Starting again from the lobby reset lives, score and wave. Both players
fought through the same escalation, received native resupply, lost one
life each, and saw victory at 2,000 points with one shared life left.
Both returned to the lobby after victory.

The existing actor check passed both matches. Each peer sampled all eight
and all twelve enemies alive at once in their respective waves. The
wave-scoped rematch comparison matched 779 actor samples across 57
snapshots with no persistent divergence and a maximum paired position
difference of 0.083 world units. All 20 wave actors moved, took damage
and died on both peers. The full actor comparison passed at its existing
thresholds. Thirty existing actor-check tests passed.

The retained receipt, logs, comparisons and both victory captures are
under build/firefight-density-configured. The initial setup was discarded
after Runtime Waves briefly advertised its pregame lobby using the default
online setting. The gameplay runs explicitly disabled Internet play.
This covers two local peers and a peak of twelve wave actors on B40.
Higher loads, cross-computer performance and the enhanced Zombie authored
cache remain open.

## Firefight cooperative completion

Win64 ce00ddd8 completed a private two-player B40 match via Firefight →
Runtime Waves. Five waves crossed a round and set boundary, refilled owned
weapons, and ended at 500 points. Both peers saw all five enemies alive and
dead, shared lives fall from three to one, victory and lobby return.

The same build loaded Spark's private 4a4388c0 / matching MCC13 receipt via
Authored Encounter. Both peers cleared its two native waves, read the
300-point score and saw Victory. Restart Level reset both loadouts and
started a fresh wave. Both peers then saw Defeat after losing the round.
The map's script owned these authored runs. The 68 focused pursuit,
resupply, respawn and outcome checks passed. Private receipts and captures
are in build/firefight-sets-e930a095-complete.

## Authored Extraction pool draws over LAN

Local Win64 `ce00ddd8` admitted Spark's Ice Fields cache `6ef83fda` with
its authored pool rows added to the private mode receipt. Two deployments
each drew two weapons, one equipment pickup, two vehicles and one encounter
in BSP 11. Weapon and vehicle rows changed between matches. In the shared
BSP, host and guest matched all five spawned items and both guard identities.
The fixture contains one equipment and one encounter choice.

The regional vehicle harness passed guest-only activation, preserving unpooled
stock and preventing a defeated encounter from respawning. Live loot, vehicle
and enemy persistence across a BSP exit and return remains open. No build
was promoted from that trial. See
`build/extraction-ai-sync-live/evidence/regional-pools-lan-readback.json`.

## Extraction post-run report and ground redeployment

Incremental Win64 7baf22c6 reproduced the ground loop on the retained
fcfe9d44 / d7c07e86 pair in private two-peer LAN. Ordinary controls
took the UNSC guest from Deploy to the field terminal, through the
native ten-second ground call, back to the hub, into the gear report
and into a second deployment. The Covenant host remained in BSP 11.
The guest received one session stash bank for one weapon and one frag,
then one private report hint. Use and Reload + Use at gear bank datum
378 showed one extraction and 25 credits. Report access did not
produce a second bank. The recovered weapon and frag reissued on
redeployment. Pins, input and logs are in
build/extraction-report-ground-fcfe9d44.

The focused faction debrief case reproduced the missing bank guidance
before the fix. The final 495 Extraction and gear checks include the
returning passenger, another faction's hub, the correct owner on foot,
one announcement and unchanged bank data. They also exercise the
gear-terminal reminder and existing loss and escrow paths.

On current MegaWorld 0b07627d / 0e360646 with the same binary, both
peers joined and normal UNSC Deploy succeeded. The native Action offer
at ground terminal datum 382 refused evacuation with the authored
squad objective still incomplete. This was a gate check. Full
objective completion, settlement and authenticated restart on the
current pair remain open. This replay is in
build/extraction-report-native-lan.

The retained exact-pair captures show UNSC Deploy datum 380
at (-17.050, 64.049, -17.618) and ground evacuation datum 382
at (-9.104, 45.864, -17.364), both in BSP 0. The front approaches
offered native Action for both controls. Deploy began squad 1's authored
setup. The guest reached datum 382 at (-9.279, 46.232, -17.468)
on foot at full health and shields. Its screenshot shows the
holographic control above the ground texture and the objective refusal.
The views establish appearance and reachability from those approaches.
They do not measure model-base clearance or attribute a runtime offset.
See deploy-380.png and ground-call-382.png alongside the exact pins and
peer logs. The combined objective-completion replay is currently open.

## MegaWorld Extraction mission guidance and terminal reachability

On the installed 0b07627d / 0e360646 pair, Win64 7baf22c6 ran two
same-machine LAN peers through the ordinary Extraction menus. The UNSC
guest used Deploy 380, boarded Pelican seat 4, flew to Timberland and
disembarked at (-29.738, 46.796, -17.046) with full health and shields.
The HUD said "Complete your objectives. Wait for the evacuation prompt."
It gave no defender objective, and the visible marker led to the
evacuation call. Native rifle hits damaged two upper-ridge actors.
The authored defenders at the lower bunker survived. The guest then
reached control 386 at
(-25.447, 47.997, -17.262). The UI offered E to call the aircraft.
Action produced OBJECTIVES INCOMPLETE, with the guest still healthy
and deployed. There was no recall or settlement in this run.
Pins, ordinary inputs, both peer logs and field-on-foot.png,
field-waypoint.png and pelican-call-386-locked.png are under
build/extraction-unsc-mission-0b07627d.

On Spark's private e135dc08 / a55bb81f pair with the same executable,
both peers again entered normal LAN Extraction. The UNSC guest walked
to the lowered Pelican call at (-25.025, 48.067, -17.144). The host
logged Action 10 for object 386 while the guest was close, and the
guest captured the terminal from the west at (-26.436, 48.057, -17.160).
This was a reachability check before deployment. The Covenant host
started at (1313.169, 578.214, -14.350) and dropped to the lower floor
on the direct east approach. At (1319.590, 578.049, -15.650) normal
Action toward bank 379 and Squad 02 selector 389 yielded action 0,
object -1. The upper route from this spawn, both Covenant hub control
uses and the Spirit call remain open. See build/extraction-guidance-e135dc08
for full pins, native logs, inputs, pelican-call-386-corrected.png and
covenant-lower-approach.png. Latest and Previous stayed on their installed
hashes.

### Timberline native defender completion

Spark's private 5b08b14d / 492521c5 pair on Win64 7baf22c6
passed ordinary UNSC Deploy, native Pelican seat 4, occupied insertion
and field exit with the Covenant peer remaining in BSP 11. The stage 2
waypoint appeared at the lower bunker beside the two authored defenders.
The on-foot text still gives generic objective guidance. Both guards
took combat damage. The first player death triggered RUN LOST,
SQUAD 01 READY and REPORT READY. Normal Deploy accepted the same guest
again and reset the two defenders.

The empty Pelican parked on the home approach with center
(-20.382, 37.114, -15.001), ground 1, landed 1, up.k 0.981 and zero
motion. On the tested redeployment approaches the host offered no seat
from either side, including (-20.124, 37.086, -15.954). A fresh
insertion and the same-session second boarding gate are separate cases.

On the redeployment's on-foot route the guest killed the first defender
with the assault rifle at the bunker and the second with a plasma
grenade. Both dead flags were visible in the authoritative log by tick
24150. The host sent OBJECTIVES COMPLETE to the guest, who went down
in the same exchange. This verifies the authored readiness transition.
That attempt yielded no evacuation call, occupied return or bank.
The pins, both peer logs, inputs and first-defender-down.png are under
build/extraction-briefing-5b08b14d.

### Timberline same-session evacuation and gear reissue

A fresh two-peer LAN match on the exact 5b08b14d / 492521c5 briefing
pair and Win64 7baf22c6 completed the UNSC loop in one guest run.
The guest deployed at 380, boarded Pelican seat 4, inserted and
disembarked normally. The stage 2 waypoint led to the lower bunker.
Four native Elite actors were live there at tick 4110. eb46027c
and eb430279 first appeared at tick 960 while the guest stood at the
hub. ed5d027f and ed5a023a first appeared at tick 2310 during the
walk to the Pelican. This was one deployment. The previous match
showed two defenders and drew the separate upstairs row 2
gs_timberland_guard. The clean host logged a pool draw of row 4
gs_timberland_patrol. On exact Invader readback, row 4 and objective
row 6 gs_timberline_defenders share actor palette row 2, starts
(-14.580, 51.150, -17.680) and (-12.464, 48.903, -17.520), and
facing 133.280 degrees. Vacant-squad row 7 uses actor palette 4 and
different starts. The extra pair comes from authored overlap.

At tick 2310 player 1 was still on foot at
(-21.090, 40.976, -17.242). The first seat-4 record was at tick 2670.
The preceding walking sample at 2280 was
(-20.878, 43.246, -17.588). Native insertion volume row 34 has
axis-aligned orientation and corner (-35, 41, -17.8) with size
(14, 12, 7.15). These samples are consistent with briefly entering
its southeast corner on the way to the Pelican. The exact
trigger-test tick was not instrumented. The extraction readback
is in build/extraction-briefing-5b08b14d-encounter/native-readback.txt.

From (-20.220, 50.269, -17.631) the guest killed three Elites with
the assault rifle. After picking up a dropped plasma grenade, the
guest killed the fourth and withdrew to (-19.882, 51.156, -17.670)
at full health and shields. The host sent OBJECTIVES COMPLETE.
Action from (-25.441, 48.028, -17.261) at call 386 started the
ten-second countdown. The recalled Pelican landed around
(-29.018, 47.166, -16.362). A north-side walk around its nose
reached (-29.211, 48.078, -17.116), where native Use boarded seat 1.

The occupied return landed at home. The host recorded exactly one
SESSION GEAR BANKED for the UNSC guest, then woke the Pelican crew
and Squad 01 authored completion hooks. The guest exited normally
at (-19.257, 37.772, -17.002). At control 378 the guest report
showed one extraction, one objective, one secured assault rifle,
zero rounds and 50 credits. Another normal Deploy reissued the
empty rifle and resumed the operation. Neither report access nor
redeployment added a bank. The Covenant host received no settlement.

The separate Covenant central-spawn route failed under ordinary
forward input. At x 1317.375 the host was on the upper floor at
y 579.206, z -14.350, then was on the lower floor at y 576.956,
z -15.650. It remained on the lower floor at y 575.080 and did
not use bank 379 or selector 389. The surveyed west strip from the
other spawn and the southern apron grade remain separate.

Exact pins, native inputs and both logs are in
build/extraction-briefing-5b08b14d-clean. The retained frames include
evacuation-countdown.png, occupied-return.png,
unsc-recovered-debrief.png and covenant-middle-strip-drop.png.
Second occupied insertion after settlement, authenticated restart
and independent-computer play remain open. Neither release slot nor
authored cache was modified.

On the native Select Map screen at 960x720, the 5ced4b66 sidecar
displayed up to "Pelican, clear the..." and clipped the objective
location. The same cache and mode rendered the complete line
"Clear the guards at Resupply." with a shortened local QA-only
sidecar be016e5f. The original and shortened captures are under
build/extraction-briefing-5b08b14d-menu-live and
build/extraction-briefing-5b08b14d-menu-short, respectively.

### Covenant western-spawn deployment and Spirit recall

On 5b08b14d / 492521c5 and Win64 7baf22c6, the Covenant host
used the western upper-floor route from (1314.544, 579.594,
-14.350) through (1313.364, 575.150, -14.350), then the south
rim and east jog. Selector 389 offered Action at
(1318.775, 575.888, -14.350) and joined Squad 02. Deploy datum
381 offered Action from (1318.793, 575.088, -14.350). Native
seat 8 accepted the host by tick 12930. The UNSC guest remained
healthy in BSP 0. The upper bank 379 remained unusable from
the tried approaches.

Normal field exit reached (1332.016, 558.926, -15.158). The
host reached call 387 at (1328.032, 562.803, -15.209), activated
and completed the ten-second countdown. The recalled Spirit
remained near (1326.776, 560.677, -6.879) through tick 19110.
It had up.k 0.995, throttle 0.325, no legal seat and less than
0.002 measured motion from tick 16170. A second native call
acknowledged recall and did not move it. The skyward frame shows
the craft beside a rock shelf. No live collision owner or active
command index was recorded. The compiled list and exact pins
are linked in the integration contract.

The isolated 878c4fab / eef6a771 UNSC repair kept its objective
pair dormant throughout the usual walk to the Pelican. The
regional pair was already present. The guest was in seat 4 from
tick 2670, and the new objective pair first appeared at tick 3090
when seat 4 was airborne at (-29.011, 51.262, -10.497). The guest
landed and disembarked normally at full health. This closes the
boarding-walk regression for the tested route and leaves the
landed-only gate to the newer combined cache.

### Combined Covenant field insertion and loss

Win64 7baf22c6 with 9772d4b5 / 7c90faf5 passed both native landed
field objective gates in private two-peer LAN. UNSC used seat 4 and
its objective actors first appeared at tick 10800, at Pelican rest.
Covenant used seat 2 at tick 17520. Its Marine pair first appeared at
tick 18360 after the Spirit's LANDED cue. Both players disembarked
through native Action. The Covenant host died in field combat, with
both Marines still alive. The abort callback and RUN LOST, SQUAD 02
READY and REPORT READY notices fired. See the detailed
[map handoff](SPARK_INTEGRATION_CONTRACT.md) and
build/extraction-combined-9772d4b5. Successful Covenant combat,
evacuation and settlement remain open.

### Sheltered Covenant court and same-player redeployment

The exact 9ac3ef89 / 68c2922f follow-up and Win64 7baf22c6 passed the
native selector, Gear Bank, Supply Store and Deploy. The host opened
the store and bank at full health and shields after vacating Squad 02
and its two rival actors reappeared on their west-side patrol. After
a later field loss, the owner read the debrief, used Deploy again and
boarded Spirit seat 4 from (1324.368, 579.716, -15.660) at tick 14490.
The same Spirit then made a second occupied insertion. See
build/extraction-sheltered-9ac3ef89/host.log, pins.json and
court-report.png. Seat 4 disembarked at (1330.477, 557.172, -15.176).
The second field attempt also ended in the authored abort and report
before player 0 could clear the objectives. Occupied evacuation and
successful settlement remain open.

### Squad 02 field objective and recall

Windows64 7baf22c6, cache 9ac3ef89 and mode 68c2922f, same-computer
LAN. In build/extraction-squad02-{ridge,pilot}-9ac3ef89 the Covenant
host deployed, boarded e8160002 seat 2 and disembarked normally.
Walking over the ridge near (1327.2,559.8) brought the authored pair
into view. Both hosts logged two operation NPC eliminations, OBJECTIVES
COMPLETE, ordinary Evacuation Call use and the ten-second hold.
The guest stayed in BSP 0 and had no local replica of the remote
host. This verifies the host objective and readiness on a live LAN
session. It leaves same-region cooperative combat and authenticated
settlement open.

The ridge run stayed grounded near home after a second call. The pilot
run reached command 3 of pt_spirit_recall but remained 6.187 units
above the caller through tick 5460. At tick 5160 the solver reported
BSP 11 faces 362, 514 and 3461 plus pine e63503c6. Boarding stayed
locked. See the exact mass points in the Spark contract and pilot.log
alongside the two peer logs. No evacuation seat, bank or reissue.
Separately, the earlier loss in build/extraction-squad02-field-9ac3ef89
returned the empty ship to (1322.712,575.657,-12.036). At tick 4740
the unlocked seat 2 was still 2.140 units away with action 0. The
previous lower empty arrival and seat 4 redeployment remain valid.

Vulkan host frame-times.csv on the ridge run covers 248.7 seconds after
map load at 960×720 on an RTX 4070 Ti, with the OpenGL guest on the
same machine. During seconds 10–120, including insertion and combat,
10,877 frames had median 10.000 ms, p95 11.084, p99 15.528 and five
over 33.33 ms. The 64.081 ms maximum included 54.8 ms in present.
Separately, a 265.659 ms frame at +4.424 s spent 257.0 ms in tick.
Neither logged pipeline creation. The first two post-load frames
were 551.736 and 1275.869 ms. Frame logging changes background
pacing. This is desktop diagnostic evidence only.

Native Windows file recovery, Extraction, OpenXR input/render and
recording checks passed 647 cases. Checkpoint recovery and off-map
attachment fixtures now include the slot helper used by the native
network inventory wrapper. The recovery, attachment, allied exchange,
cinematic skip and timed camera groups passed 189 cases. Logs are
build/sheltered-focused-verification.log and
build/sheltered-progression-restored.log. Disposable saves verify
restart handling. Only one current named device enrollment was found,
so the two-account live objective, credits and stash restart is open.

### Native Linux64 directed LAN guest restart

WSL2 ran actual Linux64 Forerunner processes using stock Carousel and
native direct-IP joins, with online play disabled. The server at
127.0.0.250 retained one round while the guest at 127.0.0.253 stopped
after host tick 119 and restarted with the same saved profile. The
guest and a stable peer reached host tick 690 in that round. Two other
clients stayed connected during the restart. The restarted guest's
saved profiles were byte-identical across the run.

Linux64 f02054ef29ae896714b537bb8653a01823a16a8f913fc62f287b35eb8905952d
and Carousel 1c6353df6e4530437841b09775e62fa067caa46bb0e40f4579bbf2276991a38e.
See build/wsl-direct-ip-dedicated-live-rejoin/receipt.json.
This establishes same-computer Linux64 native profile and direct-IP
rejoin. Extraction progression and independent-computer acceptance
remain separate gates. The Win64 Extraction guest on 9772d4b5 received
the expected LAN SESSION STASH notice on Deploy. An unsigned remote
guest's native stash expires on disconnect or at match end.

## Extraction supply store on the MegaWorld aircraft handoff

A Warthog ordered at the faction Store can now finish delivery after the
buyer starts deployment. The order still belongs to the same player and
uses the authored cargo pad. The host charges once at release and removes
the payload if the wallet write fails.

The 497 Extraction and gear checks passed, plus a negative control
that restores the old hub-only release check and fails the new case.
Incremental Win64 build 6aa999b2 passed. In a headless LAN smoke, both
peers loaded the pinned combined cache e7d1e447 / bbf3f4f0 and sampled
both player bodies. That map load used Slayer setup. Paid delivery after
deployment and occupied evacuation through banking still need a native
Extraction replay on the combined pair. Supply routes currently end at
the faction cargo pads. Field delivery needs a safe authored destination.

The matching Spark `dde3710e7` map and `47d65936` receipt are in Latest
alongside the existing MegaWorld preview. Private LAN tests used ordinary
terminal controls and isolated, seeded wallets. UNSC paid 25 credits for one
overshield. An unaffordable Warthog and a repeated request were rejected,
and a second flight cancelled before release left the balance at 50.
Covenant paid 100 credits for one Warthog and 50 for one rocket launcher.
The three releases produced distinct native payloads in their cargo BSPs
and each charge advanced the wallet by one saved generation.

The final Win64 build `9be2357b` repeated the UNSC order with both maps in the
catalog and displayed the confirmed delivery in the terminal. Twenty-five
credits were debited once from the seeded 75-credit wallet. The exact
runtime, map and receipt were installed in Latest. Evidence is in
`build/extraction-wallet-native/supply-latest-release.json`.

## Ice Fields live Extraction AI over LAN

Windows x64 `b5babfb7b63ee53881070bf1801128c77a991eab08a35c0dae82c18dfedd853b`
(source `1b9223503`) loaded Spark's exact `6ef83fda` cache and `84d17af1`
mode receipt. Two Covenant players entered BSP 11 by the east ramp in a
private LAN match with a third, idle UNSC player. Both peers saw the same
two guards spawn and move. The host recorded both guards in fight state.
Both peers recorded the guest's shield dropping from 1.00 to 0.96 and later
to 0.12. The guest damaged a guard and both peers recorded its death at
sampled tick 4128. The second guard survived the comparison window.

The native actor check passed 294 matched snapshots and 565 actor pairs.
The maximum recorded position difference was 0.056 world units. The
other BSP's pilots were outside this encounter comparison.
See `build/extraction-ai-sync-live/evidence/ice-fields-actor-comparison.json`
and the `ice4-host` and `ice4-guest` logs. All 34 actor readback tests passed.
The existing AI and networking code needed no changes for this encounter.

## Covenant ground bank over LAN

On Win64 `7d25057b` with released `fcfe9d44` / `d7c07e86`,
the host opened Extraction from the normal menus and a separate
LAN client joined through the test discovery helper. Normal team
controls assigned Covenant to the guest. The guest used Deploy,
took the upper bridge and west ramp, reached resupply and the field
terminal, held its zone, and returned by the west ramp on foot.
The host reached phases 1, 2, 3 and 5. The guest received and drew
the matching `SESSION GEAR BANKED | Stash 1/32 | Frag 0 Plasma 1.`
Both logs agree on the return position (1312.922, 576.674, -14.350)
and removal of the equipped weapon and grenade at tick 15210. The
guest left normally and the host ended the match without a crash.
Receipt, input tapes, both logs and `guest/window56755.bmp` are in
`build/regional-covenant-lan-bank-7d25`. This proves session-only
settlement on the released ground preview with the private build.
The full-world return on `fd7a49fa` and account persistence remain open.

## Split-screen pause navigation

On the released `fcfe9d44` / `d7c07e86` Extraction preview, the
Win64 `407f9675` top viewport clipped Leave Game and drew the
button key between Controls and Moderation. Cache readback found
the split-screen key anchored inside the original list's range.
The existing pause patch now fits the list and key together for the
stock split-screen box when the rows fit.

Win64 `7d25057b747f90cbad4cc50f2bb73f5c9ac0bb241458103ce292e27e07273af5`
opened the same map through normal menus. Start opened the pause
menu, Down selected Leave Game with its full outline visible,
and Back restored both gameplay views. The Covenant viewport
continued to render underneath. See
`build/regional-split-pause-7d25057b/window03996.bmp` and the adjacent
receipt and native log. Tested with two local players at 800×600.
Latest and Previous were preserved.

## Two local Extraction players in separate resident BSPs

The existing local test launcher can exercise one-BSP Team Slayer.
It now waits for all requested local profiles to be acknowledged
before starting. An opt-in private test can add the second profile
through normal client admission after the normal Extraction menu
admits the host. Fourteen focused readiness checks passed.

On exact released `fcfe9d44` / `d7c07e86`, the ordinary Extraction
menu and two acknowledged profiles exposed a spawn assertion in
Win64 `120E50CF`. The stack traced it to a light attached during
off-foreground object placement. Its cluster reference now carries
the owning BSP and the shared list is bounded by storage capacity.

Win64 `407F9675058CB3AE361C947F6080448A60D53B8ED6A6E97F162C6AEB7191D3F5`
booted the same map through the same menu. It drew the UNSC view from
BSP 0/cluster 3 and Covenant view from BSP 11/cluster 73. Both regions
stayed held at mask `0x0801` (9,669,792 bytes). Between ticks 450 and
540 the UNSC player walked from Y 64.283 to 62.033 while the Covenant
player stayed at (1313.169, 578.214, -14.350). Both stayed at full
health and shields. See `build/regional-split-menu-407f9675` for exact
hashes, normal menu inputs, the split-screen frame and native log.
The second profile was test-assisted. Physical second-controller
joining, overlapping region boundary travel, and remote paired
acceptance remain open. Latest and Previous were preserved.

A follow-up on the same pairing kept both players healthy while UNSC
approached the hub controls. Normal Action at (-16.081, 63.567, -17.752)
used the faction terminal (object 378), which correctly directed the
player to Deploy. The session expired before Action acquired the
separate Deploy terminal (object 380, -17.050, 64.049, -17.618). The
Covenant player stayed at (1318.728, 575.415, -14.350). Resume at the
Deploy terminal with its verified interaction side before queuing
Action. This run did not reach the field. Inputs, frames, hashes and
logs are in `build/regional-split-deploy-407f9675`.

Same map/runtime, normal menu and test-assisted second profile:
UNSC used Deploy from (-16.569, 63.909, -17.752), left the bunker,
used the field terminal, held the zone, then returned on foot and
banked at (-16.758, 64.118, -17.752). The native log reports phases
1, 2, 3 and 5 with one weapon and one frag banked. The isolated
profile record independently verifies an escaped settlement, no
open reservation or escrow, and a valid SHA-256 payload checksum.
Covenant stayed at (1315.958, 573.084, -14.350) in BSP 11 with full
health and shields throughout. See `build/regional-split-bank-407f9675`
for the input tape, exact pairing, native log and bank readback.
Remote Covenant settlement and cross-BSP travel remain separate gates.

## Ice Fields corridor interior lightmap comparison

The current Win64 runtime 14243282 ran exact Spark MCC13 36d29660
and receipt 6325113e with Classic settings and 960 by 720 output.
A controlled start near the Ice Fields mouth and ordinary forward
input loaded BSP 10 through the native 11-to-10 seam. The detached
camera then held (867.4, 59.1, -26.3) at a 70-degree lens. This
matches the position and heading of the retained dark guest view
to the recorded precision. The comparison used a settled camera
and a verified resident BSP for each render backend.

OpenGL, D3D11 and Vulkan all reported median RGB (0, 0, 0) in four
25-by-25 crops of the left and right walls, floor and ceiling. The
same distant opening crop measured (46, 40, 77) in all three. The
native chart-identifier view displayed the metal surfaces. This
isolates the symptom from a missing tunnel or a D3D11-only result.

Invader extracted BSP 10 lightmap tag
`levels/spark/assembly_92b9ce75/region_10.bitmap`. Both RGB565 pages
match the cache bytes starting at offset 183269674. Page 0 has 6,071
black texels out of 8,192 and page 1 has 1,512 out of 4,096. The only
remaining packed values on either page are 0xf800 and 0xffe0. The
isolated environment diffuse-light T2 probe returned zero at all
four interior crops. Its overall output was also black, so it does
not establish which nonzero texels are sampled elsewhere. The normal
views and native readback support an authored-bake follow-up.

The older 867b8ec7 witness verified a local mouth seam correction on a
different layout. The Spark integration contract records the exact camera and BSP tag for a new
corridor bake on the current route. The runtime lighting settings
and original caches remain intact. Matched frames and byte readback
are under `build/ice-fields-connector-source`.

## Ice Fields baked tunnel and two native foot crossings

Spark's MCC13 c202d3fe relight with mode receipt ac4cb7e9 passed a
Classic OpenGL tunnel rendering and foot seam check on Win64
3ccd86a4efc42e32e2e575fd786423a8d067e480b4d6130e0b8f64ddff121a8e.
The existing regional Extraction lobby admitted both peers on one PC.
Native debug-camera positioning set up the Covenant player at the
known BSP 11 mouth start. Ordinary movement carried the same biped
e6a60437 through switch 21 (BSP 11 to 10) at tick 1654 and switch 20
(BSP 10 to 11) at tick 2453. It returned to
(1337.141, 527.720, -15.707) at full health and shields. The UNSC
guest stayed in BSP 0. The host logged zero collision-reference
allocation failures.

After BSP 10 became resident, the Classic capture used the retained
960×720 camera at (867.4, 59.1, -26.3) and 70-degree FOV. At four
matched wall, floor and ceiling patches the parent capture was
RGB (0, 0, 0). The baked build measured left wall (86, 102, 122),
right wall (91, 106, 123), floor (83, 95, 110) and ceiling
(105, 119, 137). The parent comparison uses Win64 14243282.
The relit pair also rendered the textured mouth from BSP 11 after the
return. Captures, camera readbacks, crop coordinates and peer logs
are under build/ice-fields-chart-c202d3fe-walk. The scope is OpenGL
and the Ice Fields foot seam.

On the regenerated b2b5adf2 / 375464e6 pair, Win64 7baf22c6 ran
two local peers at 960×720. Only the mouth start used camera placement.
Normal walking took the host through switches 21 and 20 with the guest
in BSP 0. D3D11 transferred at ticks 836 and 1208, Vulkan at 714
and 1083. Both hosts logged resident 0xC01 and held 0x401 at tick 900.
At the retained 70° interior pose, the same 17×17 median RGB samples
on D3D11 were (81,98,117), (90,105,121), (83,95,110), (106,119,137)
for left wall, right wall, floor and ceiling. Vulkan differed only on
the left wall (81,97,116). Both mouths showed the snowy exit.

With script camera control released before walking, the HUD and
player camera showed the lit tunnel and return on D3D11 (788,981)
and Vulkan (730,923). See build/ice-fields-b2b5adf2-{d3d11,vulkan}
for resident.png, mouth.png, colors.json and camera readbacks, and
build/ice-fields-b2b5adf2-play-{d3d11,vulkan} for first-person.png
and return.png. Each directory contains pins.json and both logs.
Vehicle draws on the matched runs were 170 and 174. No Warthog
boarding or occupied traversal was established on that pair.

### Private Ice Fields driver and upper Carousel transfers

On 02bf8568 / 722273a7 and Win64 7baf22c6, the host walked from
the BSP 11 spawn via the west exit to the guest-deployed Warthog.
The first offer on the near side was the passenger seat. The driver
walked around it to seat 0. The host log retained eaf1028f in seat 0
at all 623 one-second samples from 5430 to 24090. No forced boarding,
camera relocation or map editing was used.

| Tick | Switch | BSP | Vehicle transfer position |
| --- | --- | --- | --- |
| 11531 | 21 | 11→10 | 1335.081, 526.290, -15.353 |
| 18576 | 19 | 10→3 | 793.271, -15.712, -29.350 |
| 18675 | 18 | 3→10 | 794.087, -14.860, -29.350 |
| 23425 | 20 | 10→11 | 1336.669, 528.426, -15.334 |

The driver reversed outbound and changed direction on the upper
landing. Returning along the wall, forward travel stopped short of a
transfer. Backing up triggered 20. The last held mask was 0x801.
Both local players finished alive. The guest stayed at
(-16.578,63.897,-17.752) and its trace labeled the absent remote
unit dead with zero deaths. Only the host observed the driver.
The staging wait expired after the four transfers and cleaned up both
processes. Full map exit and lower deck passage remain untested.
See build/ice-fields-driver-02bf8568 for the logs, frames and pins.

The Vulkan host at 960×720 logged 23,401 outbound frames 39900–63300
with median 10.000 ms, p99 10.522 ms and three above 33.33 ms.
Return frames 63660–79440 had median 10.000 ms, p99 10.745 ms and one
above 33.33 ms. Frame 63209 included 58.5 ms in render and no pipeline
creation. The GPU samples in those windows peaked at 0.21 and 0.20 ms.
These are two-process desktop measurements with diagnostic frame
logging. The additional native co-op vehicle and Forge, recorded flight
and gear suites passed 145 cases in build/sheltered-authority-tests.log.

On private 1031ad4e / 2a32e762 and Win64 7baf22c6 the guest deployed
row 164 as eb87028f. The Spartan host boarded seat 0 and reversed into
BSP 10 at tick 14344. The driver then traveled forward through the
widened return trigger at tick 14847 and steered right past the
boulder to open ice. Held masks changed from 0x401 to 0x801 and the
guest remained in BSP 0. The movement and contact trace in
build/ice-fields-exit-1031ad4e covers the changed seam only.

## 11 December - Desktop Vulkan selection

The incremental Windows64 build (executable SHA-256 81cce382) loaded
stock Carousel 1c6353df in seven isolated local Slayer sessions. The
vulkan spelling in both the config and environment started bgfx Vulkan
on the RTX 4070 Ti. The existing bgfx, OpenGL and D3D11 selections each
started the requested backend. All seven sessions reached ordinary
player ticks and exited normally.

With the pinned OpenRemix provider 08ae81ce, the vulkan alias also
imported and composited shared frames before the HUD in both Ray
Tracing (zero indirect bounces) and Path Tracing (two indirect bounces),
at native 960 by 720 with two samples per pixel. These are startup and
composition checks on one Windows GPU. The incremental build passed,
with 19 focused tests passed and two skipped. See
`build/ice-fields-connector-source/renderer-smoke` for logs and hashes.

## 11 December - Blood Gulch gameplay frame pacing

Fifteen-second post-load windows used stock Blood Gulch, Classic rendering,
1280 by 720 output and a 60 FPS cap on a Windows RTX 4070 Ti. A local
Slayer player moved, turned and fired using normal input. Each sample
started with a fresh private save. Spawn and camera direction varied.
Windows supplied process CPU time and working set. NVIDIA SMI measured
the full desktop GPU and VRAM use. These are ordinary gameplay samples.

| Build and backend | Frames | p95 / p99 frame time (ms) | Frames above 25 ms | CPU (% of one logical core) | Mean working set (MiB) | Median whole-GPU use |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Latest D3D11 | 899 | 16.675 / 16.885 | 2 | 31.3 | 733 | 11% |
| QA D3D11 | 900 | 16.673 / 16.803 | 0 | 31.7 | 774 | 26% |
| Latest Vulkan | 880 | 21.293 / 31.032 | 23 | 31.9 | 442 | 30.5% |
| QA Vulkan | 899 | 16.671 / 17.003 | 1 | 44.5 | 430 | 29% |

QA executable SHA-256 starts 14243282 and predates the renderer alias.
The Latest Vulkan log attributes one 85.5 ms bgfx submission to a frame
with 79.2 ms spent creating a graphics pipeline. The route variation
and one sample per case preclude a build-to-build speedup claim. A
repeatable cold and warm route is still needed for optimization.
Repeated large-world crossings, sustained VRAM use and stress limits
remain open. The backend-verified readback is in
`build/rendering-stock-motion/verified-backend-readback.json` and both
Vulkan traces are in `build/rendering-stock-vulkan-motion`.

## Vulkan warm-cache writes

The pinned Win64 baseline `81cce382` rewrote all 68 unchanged pipeline
files on a warm replay. The `0df2a8bd` build reuses ChupathingyCE
`ac4efa420f` to skip persisting a blob that matches the one just read.
The same warm cache retained all 68 hashes and timestamps. A separate
run substituted three valid blobs from another pipeline on the same
GPU. It replaced all three and left the other 65 untouched. The new
pipeline in the warm route was still written. The recorded 930
Blood Gulch ticks agreed in baseline, cold, warm and refresh runs.

On this RTX 4070 Ti, post-warmup p99 was 16.681 ms on baseline warm and
16.686 ms after the fix. The observed warm maximum went from 26.087 ms
to 22.557 ms. One replay per build gives no general frame-time claim.
Fresh cache sizes differed with the separate executable paths. A
300-tick control installed both binaries successively at the same
owned `halo.exe` path. Both cold runs wrote 65 files totaling 136,947,198
bytes. This correction removes redundant warm writes. Cold graphics
pipeline stalls and sustainable large-world resource use remain open.
Stock OpenGL and D3D11 both matched the same first 300 replay ticks.
The incremental Windows64 build and 12 existing renderer checks passed.
Receipts are in `build/vulkan-pipeline-control`.

## Vulkan cold pipeline preparation

The Win64 adaptation uses ChupathingyCE's pipeline recipes and hidden-sweep
deduplication. Build `949279186139205f90ac56f80ddc003ca3b244c88617c591869e8e685ca45220`
supplied the full replays. Build `0703c3d0a0f5346310681300876790594308faf9d53d8377d75ef5267d3df985`
also deduplicates recipes shared by the stock and local lists.
The existing shader-key cache carries state and stencil and the loading
screen submits bounded batches into private targets. Seven UI and 91
Silent Cartographer recipes came from the same native Win64 renderer and
stock caches. The stock list's generated pixel IDs were renumbered without
replacing the older recipes. The bgfx pin and driver cache remain in use.

On the RTX 4070 Ti, a cold application-cache Silent Cartographer replay
submitted the listed recipes before map readiness. With recipes present,
98 of 103 driver entries were first written before readiness and five
after. Without recipes, 10 were written before readiness and 93 after.
All 900 simulation ticks matched. There were still three frames above
25 ms in the first two seconds, including the map-ready transition.
This was an empty app cache, with the system driver's cache left in place.
The final build `29b71c74872bd7061e978230d41b01edfd93c5b2872716400b3d36de542efb24`
matched the first 300 ticks and prepared all 98 stock recipes before play.

The released 19-BSP MegaWorld cache `0b07627d` ran 3,600 ticks in private
Vulkan Slayer. The recorded control moved and fought within BSP 0.
After warmup, a 101-second resource window averaged 34.5% of one logical
core, 869.4–880.0 MiB process working set and 2,978.9–3,090.8 MiB private
commit. Median whole-GPU use was 30%. Whole-desktop VRAM ranged from
2,391 to 2,644 MiB. Frames after ten seconds had p99 of 10.529 ms and a
144.546 ms maximum. The matching frame spent 141.4 ms retiring 1,024
Vulkan allocations. Scope is the sampled route and single-region load.

The 2,700-tick replay with learned recipes submitted 58 MegaWorld
pipelines under the loading screen. Driver entries first written after
map readiness fell from 60 to three. Across 70.9 measured seconds after
warmup it used 35.6% of one core, 864.3–874.1 MiB resident and
2,974.7–3,065.8 MiB private commit, with 29% median whole-GPU use and
2,380–2,484 MiB whole-desktop VRAM. Frame p99 after ten seconds was
10.244 ms. The 160.574 ms hitch included 157.0 ms retiring 1,048 allocations.
These measurements do not establish a sustained pacing improvement.

OpenGL and D3D11 both agreed with the first 300 native Silent Cartographer
ticks. The opt-in Vulkan sweep submitted 72 Silent Cartographer draws,
skipped 10,477 repeated states, skipped none for room and agreed on the
same first 300 ticks. The short prepared MegaWorld rerun matched its first
300 ticks and submitted seven distinct UI recipes instead of 14 entries
from the combined lists. The incremental Win64 build and 38 focused
shader-key, model-effects and OpenXR checks passed. Four unavailable
architecture cases were skipped.

Receipts and frame traces are in `build/vulkan-cold-precache`. The new
loading-screen path is desktop SDR Vulkan. HDR and tracked headset timing,
unseen pipeline states, crossing multiple regions and full-world budgets
remain open.

### Menu teardown during a screen replacement

The Chupathingy backport detaches an already-closing child before its
parent and siblings are freed. The focused regression exercises the
child's deleted handler replacing the screen. With the old links
restored, it fails. The adjacent controls harness now passes its state
to the current scripted pointer helper. All 20 widget and input checks
passed. Windows64 `f285079d36f5bdaa2d6f08b2d3a5af824db952add2acd7a7d02ae18903fe85dd`
created a profile, hosted Battle Creek and admitted a second player
through the native LAN menu. Both opened and closed Forge Tools and
agreed on player positions at tick 300. Gameplay smoke receipts are in
build/upstream-menu-native-f285079d.

### MCC texture packing on Vulkan

On RTX 4070 Ti, two runs per build replayed the same 600 ticks from
MegaWorld `0b07627d / 0e360646` with the retained shader recipes and
a 100 fps cap. All simulation hashes matched. The before build
`18164cee` measured 11.061 and 10.460 ms p99 at ticks 300–599. With
the OpenCE packer, `de7afc7d` measured 10.861 and 10.711 ms. All four
runs had zero frames over 25 ms in that window. Each had a 149–166 ms
frame near map readiness. The route stayed in BSP 0.

A CPU comparison compiled both packers with Clang -O2 and alternated
the variants on the same 2048×1024 RGBA image. Eighty calls per sample
averaged 5.088 and 5.200 ms before, and 2.212 and 2.138 ms with the
native swizzle. Both produced identical bytes. This measures packing
only. The native replay does not establish an end-to-end loading or
frame-pacing improvement. Focused coverage includes byte, word and
long texels, rectangular, cube and volume layouts, linear padding and
the DXT mip tail. Windows64 built and 29 checks passed, with one skip.
Exact inputs and frame traces are in build/upstream-swizzle-matched.

### MegaWorld combat pacing and allocation retirement

Exact installed MegaWorld `0b07627d / 0e360646`, Win64 Vulkan on
RTX 4070 Ti, 1280×720 at 100 fps, identical recorded inputs and
shader recipes. All four runs matched all 1,500 native simulation
hashes in both run orders. The recording included native combat and
up to two living actors in foreground BSP 0. It exercised no release
of a remote BSP hold. At ticks 300–1499:

| Run | p99 | Maximum | Frames over 25 ms |
| --- | ---: | ---: | ---: |
| f285079d before | 14.092 ms | 31.371 ms | 5 |
| f2abc4aa after | 75.101 ms | 337.558 ms | 313 |
| f2abc4aa first in reverse order | 17.275 ms | 67.494 ms | 12 |
| f285079d second in reverse order | 11.991 ms | 52.237 ms | 2 |

The 337.558 ms interval includes 326.1 ms recycling 18 allocations
inside CommandQueueVK::consume. The 98 Vulkan object destructions
rounded to 0.0 ms. MemoryLruVK::recycle may synchronously free cached
device memory at its existing count or byte cap. Current profiling
combines those evictions with other recycling work. It does not
measure individual frees or attribute them to a resource class.
The extreme outlier did not repeat. Both candidate samples still
had higher p99 than their baseline pair, so there is no sustained
pacing acceptance for this build. See build/region-pacing-megaworld-combat
and its -reversed counterpart. Another 178 focused OpenXR input,
render and Vulkan startup checks passed. This is a desktop and
automated test batch. Populated multi-region combat and physical
headset pacing remain open.

### Short Death Island seam and bounded BSP reuse

Two same-PC private Windows64 Vulkan LAN runs used Death Island driver
`504a21e49adbc95d222a0f607b6fd6b0fb2643ec5c42e38e2abcea5cbf05d181`,
960×720 and a 100 fps cap. After boarding through native Use, the guest
drove and reversed along the short base approach. The host stayed in
BSP 0. Baseline `f285079d` transferred guest P1 0→3→0→3 at
621/882/1084. Candidate `f2abc4aa` transferred guest P0 at
1673/1929/2130. Each paired seat sample matched Warthog e2710002 seat 0
(49 baseline, 38 candidate). Largest host-tick-aligned position
differences were 0.184 and 0.054 game units rounded up.

The checked 646,292-byte BSP 3 became preview-only after the candidate
returned to BSP 0. The host trace at ticks 1950 and 2100 showed resident
mask 9, simulation hold mask 1 and a 54,802,992-byte tag window.
The next transfer restored hold mask 9 with no preview bytes. The
baseline could repopulate a nearby visible preview before the next
sample. The native-code regression directly checks reuse without a
second geometry load, no live placements from a preview, and release on
unload. Windows64 built and 148 focused checks passed with one skip.

| Crossing | Host maximum before / after | Guest maximum before / after |
| --- | ---: | ---: |
| First 0→3 | 19.874 / 16.596 ms | 80.954 / 148.729 ms |
| 3→0 | 23.731 / 22.419 ms | 32.229 / 32.739 ms |
| Repeat 0→3 | 24.742 / 10.586 ms | 19.423 / 22.810 ms |

Each window is −0.9 to +0.6 seconds from the host log observation.
Approach coordinates and vehicle seats agree. Spawn sides, boarding
paths and timings differ. The first candidate guest spike had 0.1 ms
of simulation, 76.6 ms of rendering and 69.9 ms of present including
60.7 ms in bgfx pre-submit commands. This is distinct from the Ice
Fields host simulation spike. The comparison does not establish a
general frame-time reduction or a hitch-free crossing. Evidence is in
build/region-pacing-native-pairs/before and
build/region-pacing-manual-after/after.

### Death Island loading-screen pipeline replay

Two fresh Win64 Vulkan LAN profiles ran the same foot route from
BSP 0 through the short seam into BSP 3 and back. A second peer stayed in
BSP 0 in the Warthog driver seat. Both runs used cache 504a21e4, executable
733bfece, 960×720 and the 100 fps cap. The prepared run seeded only the
two peers' learned recipe lists, deduplicated to 89 recipes. All 89
submitted at the loading screen. The app pipeline caches started empty;
the system driver cache was retained. Both outbound transfers occurred
at (-205.597, 490.310, -23.882), and the reverse crossings differed by
less than 0.01 units.

The first host transfer frame took 231.5 ms cold and 209.3 ms prepared.
The bgfx commands before submission consumed 134.3 and 132.4 ms. Both
runs retired over 1,000 Vulkan allocations a few frames later. Session
ages and the parked Warthog position varied. The preparation covers
learned keys, and this exact first-entry hitch remains. The leading
stall in both runs is resource work ahead of Vulkan submission. Neither
run isolates which bgfx command type accounts for that cost. See the
paired logs and pins under build/region-pipeline-preparation-lan/cold and
build/region-pipeline-preparation-lan/prepared-route.

### Vulkan cached geometry at the Death Island seam

Private Win64 two-peer system link, protocol 44, 960×720 window, 100 fps
cap, RTX 4070 Ti. Both clients ran on the same machine. Another instance
of Latest was open. Test folders below are under build/pass2. Each
pins.txt records the runtime and map SHA-256. These are diagnostic sessions
with scripted inputs. They do not certify internet play or final gameplay.

Rechecked ChupathingyCE 993be47c85. Its retained geometry still uses
individual static buffers. Reused the linked bgfx 4608478e1196
dynamic vertex allocator (bgfx_p.h) for Vulkan retained geometry.
It suballocates device-local ranges and defers destruction. Cache misses
upload once, rewrites release the old handle and allocate a fresh range.
Other backends keep their original bindings. No capacity or quality changes.

Death Island 504a21e4, host from (-207.783,496.712) through switch 4 at
(-205.799,490.274,-23.882), guest resident in BSP 0. Both runs held
0x9 with the players apart. The guest had no local unit for the distant
host, then observed the host again on return. Both peers stayed connected.
The runs created 271 textures and issued 2,468 texture updates apiece.

| Cold transfer | heavy a157e878 | paired f7e8a417 |
| --- | ---: | ---: |
| Geometry | 267 creates, 24.73 MiB | 6 backing buffers, 265 updates, 24.71 MiB |
| Geometry commands | 29.0 ms | 3.5 ms |
| vkAllocateMemory | 498 calls, 114.12 MiB, 47.8 ms | 280 calls, 111.49 MiB, 25.2 ms |
| Pre-submit command batch | 64.2 ms | 40.2 ms |
| CPU render / present / simulation | 50.1 / 77.7 / 0.6 ms | 48.2 / 52.4 / 0.6 ms |
| Cold frame | 128.57 ms | 101.30 ms |
| Return worst | 22.62 ms | 16.63 ms |
| Warm repeat worst | 20.48 ms | 35.92 ms |

Transfer windows cover 0.35 s before to 0.75 s after the observed log
entry (100 ms polling). Timings overlap. Texture creation took 25.7 ms
after pooling. The warm repeat spent 21.6 and 24.5 ms in CPU rendering
on consecutive frames. A single comparison cannot establish a warm gain.
Do not conflate this view with the older 107.4 ms crossing.

Host frame times in ms for 1,500 frames after the first 120 map frames.
Start is elapsed seconds from the first process sample to the first map
frame, including lobby wait. Peak is Windows process peak working set
in MiB, not GPU memory. Blood Gulch 50fe5240 spawns and cache warmth
varied. These runs show the range of results, not a controlled speedup.

| Folder | Median | p95 | p99 | Worst | Start s | Peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| heavy | 10.00 | 10.47 | 19.66 | 128.57 | 10.57 | 861 |
| paired | 10.00 | 10.44 | 16.05 | 101.30 | 10.51 | 859 |
| stockStatic | 10.00 | 10.04 | 10.31 | 10.77 | 8.82 | 541 |
| stockPooled | 10.00 | 10.33 | 11.31 | 14.72 | 10.96 | 552 |
| rayLan | 10.00 | 10.06 | 10.39 | 118.91 | 8.65 | 3627 |
| pathLan | 14.80 | 37.75 | 52.65 | 83.43 | 8.93 | 1120 |
| zombies | 10.00 | 10.24 | 10.49 | 20.37 | 12.35 | 781 |

The first stockPooled map frame took 1,426 ms versus 355 ms on stockStatic.
The guest on stockPooled reached 29.04 ms worst versus 10.50 ms on
stockStatic. The different spawns and concurrent GPU use leave stock
regression acceptance open. Excluded launch attempts without a joined guest.

The rebuild 5cfbfb25 ran rayLan, pathLan and zombies with the same
source. OpenRemix on the host and classic raster on the guest. Both
traced sessions showed the world and HUD in captured frames. Pipeline
preparation took 345 ms for ray and 403 ms for path while the raster view
remained available. The 118.9 ms ray hitch included 97.9 ms of Vulkan
command recording. A reported 8.6 ms pipeline lookup alone cannot explain
it. This does not establish LT2 parity or exclude intermittent black frames.

Restored Zombie Apocalypse 941c55ae / 10ff8461 reached 69 actors on
both peers at tick 2040 and matching 4/3 player deaths at tick 2070.
Across all 6,087 frames after warmup, host median / p95 / p99 / worst
was 10.00 / 17.56 / 35.05 / 109.91 ms. The worst loop logged 7.5 ms
of simulation and 90.3 ms outside the named stages at the tick 1440
actor dump. Do not attribute the whole stall to AI.

The sparse repeat logged actors every 60 seconds instead of every two.
Host and guest counted 64 at tick 1800. Across 6,302 frames after warmup
the host measured 10.00 / 16.12 / 31.43 / 110.84 ms. The worst loop
included 2.0 ms simulation, 24.1 ms rendering and 84.6 ms presentation.
Vulkan command recording took 82.6 ms including a new 35.6 ms pipeline
(35.9 ms lookup and creation). A thinner log alone cannot fix pacing.
These sessions did not measure dedicated throughput, headset timing,
per-frame GPU execution time or network bandwidth.

### Vulkan staging allocations at the Death Island seam

Same-PC private Vulkan LAN on 504a21e4 reproduced the host's cold transfer
at (-205.597, 490.310, -23.882), with the other peer seated in BSP 0.
Baseline Win64 a27f96ee spent 84.9 ms in the pre-submit command batch.
Of that, 2,601 texture updates took 66.3 ms and 281 geometry buffer creates
took 12.0 ms. Vulkan made 1,160 device allocations in 60.9 ms, including
allocations inside texture and geometry uploads. Staging handled 78.47 MiB
in 66.5 ms. Driver creation of the buffer and image objects themselves took
0.5 and 0.4 ms. The API frame wait was 0.0 ms. A later frame took 25.0 ms
retiring 1,080 allocations. These timings overlap within the command batch.

Win64 581cb8cc reused the pinned Vulkan renderer's staging scratch allocator,
adding up to four lazy 16 MiB pages per in-flight slot. The existing frame
fence controls reuse. The pages use the existing retirement path after four
unused turns of the slot. Large or unaccommodated uploads retain the
dedicated path. Three pages carried 48 MiB on the patched crossing. The same
2,601 texture updates took 11.5 ms, and pre-submit commands took 33.1 ms versus
86.0. Device allocations fell to 128 in 12.1 ms. Host CPU rendering on that
frame remained about 49 ms. No authored data or BSP residency rule changed.

In the later 107.4 ms capture, the pre-submit batch spent 22.3 ms
creating 276 vertex buffers, 20.7 ms creating 283 textures and 8.6 ms
on 2,601 texture updates. The overlapping 38.2 ms comprises 475
`vkAllocateMemory` calls for 118.17 MiB. The API frame wait was 0.0 ms.
The pinned backend already checks its 128 MiB device-memory LRU before
calling the driver. It recycles retired whole allocations of compatible
type and size. These logs isolate cold allocation misses. They do not
show that increasing the cache cap or changing eviction would help.

In the pinned Vulkan backend, buffer and texture creation ask for
device-local backing memory before binding and keep it for the object's
lifetime. Destruction queues the allocation in the in-flight slot.
Only the retired slot returns backing memory to the LRU. The cache
matches memory type and a whole block from the requested size up to
twice that size. Still-live BSP resources and replacements in the
same pre-submit batch cannot supply it. The existing fenced staging
pages address transient upload allocation; they do not replace
destination image and vertex-buffer allocations.

| Transfer window | Baseline median / p95 / p99 / max ms | Overflow median / p95 / p99 / max ms |
| --- | --- | --- |
| Cold 0→3 | 10.00 / 12.31 / 77.82 / 146.18 | 10.00 / 10.29 / 80.17 / 92.67 |
| Cold 3→0 | 10.00 / 10.02 / 18.96 / 19.50 | 10.00 / 10.01 / 18.79 / 23.66 |
| Warm 0→3 | 10.00 / 10.12 / 17.93 / 19.33 | 10.00 / 10.01 / 16.99 / 20.76 |
| Warm 3→0 | 10.00 / 10.06 / 12.74 / 15.90 | 10.00 / 10.02 / 11.94 / 16.11 |

Each window is −0.35 to +0.75 seconds from observing the transfer log,
at 960×720 with a 100 fps cap. The first outbound coordinates match
exactly. The returns and replay positions match closely. The first
window had four frames over 25 ms before and two afterward. Its p99
varies with the small sample count. Vulkan's CPU rendering and the first
static buffer batch still produce a visible hitch. Both peers stayed
in the match and collision reference allocation-failure counters stayed
at zero. Focused bgfx, model-effects and regional transition checks
passed 123 cases. The comparison and native logs are under
build/death-island-resource-profile.

In a separate local Vulkan MegaWorld combat comparison, both executables
replayed 1,500 recorded gameplay ticks on 0b07627d. All simulation hashes
matched. The replay used the retained map and UI recipes, fresh application
caches, 1280×720 and a 100 fps cap. Over the interval starting ten seconds
after map readiness, median stayed at 10.00 ms, p95 went from 11.63 to
10.01 ms, p99 from 24.03 to 10.37 ms and maximum from 85.69 to 15.05 ms.
The count above 25 ms went from 33 to zero. The run used one BSP and
one render peer and retains the system driver cache. See
build/bsp-staging-combat-comparison/frame-summary.json for frame counts.
The independent headset and occupied vehicle and aircraft pacing gates
remain open.

### Vulkan vertex expiry and present stalls

The 157.0 ms allocation batch appeared four frames after the 60-frame
vertex expiry sweep. The pinned bgfx queue deferred free work until the
relevant frame slot was safe. Its object destruction took 0.1 ms on
that frame. The tested ChupathingyCE and bgfx revisions retain bulk expiry
or synchronous recycling. Source `e7e8dfd6da` isolates the cadence from
the earlier reverted combined change. Vulkan spreads the same idle
expiry over 64 frames. The bgfx memory policy and fences are unchanged.

On current Win64, matched RTX 4070 Ti replays used cache `0b07627d`, the
same 2,700 recorded ticks, learned recipes, application-cache setup,
output size and fps cap. All tick hashes matched. After ten seconds,
p99 went from 10.277 to 10.034 ms, maximum from 111.228 to 12.514 ms and
frames over 25 ms from 12 to zero. Maximum logged retirement went from
108.3 ms for 1,116 allocations to 9.1 ms for 68. Peak reported vertex
cache was 47 then 48 MiB. This match stayed in BSP 0.
Both submitted all 58 listed map recipes. See
`build/vulkan-retirement-matched/comparison.json`.

The corrected Win64 completed 166 focused renderer and OpenXR tests,
with four unavailable architecture cases skipped. Classic OpenGL's
first 300 B30 replay hashes match the retained run exactly. Stock
Chill Out with the previously verified OpenRemix provider `08ae81ce`
imported and composited its live Vulkan BSP before the HUD. Logs are
in `build/vulkan-retirement-matched/renderer-regression`.

### Ice Fields regional Vulkan and LAN pacing

Win64 `f93d4593` played the retained Ice Fields route on the private QA
cache `dfdf0865` and mode `a6778fe2`. The fixture uses the same eight
Covenant start overrides as the prior walking receipt. Two processes on
one PC joined through the native Extraction lobby at 960×720 with a
100 fps cap. Ordinary movement carried the guest from BSP 11 to 10 at
tick 3498 and back at 3746 while the UNSC host remained in BSP 0. Native
AI wounded and killed the host, who respawned and returned fire. The
guest picked up grenades and both peers agreed on its final position.
Host BSP residency changed from `00000801` to `00000401` and back. The
collision proxy pools reported zero allocation failures.

About 147 seconds of map frames were recorded per peer. After ten
seconds, host and guest p99 were 10.561 and 10.313 ms. The host had nine
frames over 25 ms and the guest had two. The host peaked at 162.023 ms
on the return crossing, with 156.9 ms in the simulation tick and 1.6 ms
in present. The guest peaked at 75.068 ms with 67.3 ms in a new graphics
pipeline. Maximum logged retirement was 32.6 ms for 25 allocations on
the host. The capture scopes the remaining crossing and pipeline hitches
to different stages. It provides no matched comparison for those hitches.

Host and guest mean CPU use was 0.584 and 0.338 of one logical core.
Peak sampled working sets were 1,183 and 984 MiB. Whole-GPU utilization
peaked at 26% and desktop VRAM at 4,449 MiB with both peers active.
See `build/vulkan-retirement-matched/ice-fields-lan-sustained/readback.json`
and adjacent raw logs. The physical Derelict Vive pacing evidence predates
this patch. The owner confirmed the Vive worked and moved on without a
new timed headset capture.

### Blood Gulch prediction spike

The prior 97.346741-unit maximum follows the host log's
`the host brings player 1 near the first` message. The scripted combat
fixture used `object_set_position` to bring the respawned guest from
across the map into firing range. At tick 690 both peers placed the guest
near (83.9, -156.8). At 720 both placed it near (36.3, -71.1).
The next host interval's maximum was 0.000008 units. The sampled
spike was the in-flight mismatch across the deliberately relocated
position. No production prediction correction was made.
See `build/upstream-rider-rules-lan`.

## Ice Fields connector floor lighting

Spark's `867b8ec7` / `11572552` uses the same boulder-corrected
geometry as `9c6c1ddf`. Readback `908d71e1` verifies the localized
RGB565 bake change. The matched Win64 `0344214C` OpenGL view from BSP 10
replaced the blue-black band with a neutral grey join. The median of
screen pixels x396–404/y322–329 moved from RGB (19, 26, 35) to (66,
66, 68). A stock snow patch at x317–326/y299–302 stayed (184.5, 196.5,
224). Compare `build/icefields-join-lighting-867b8ec7/window03862.bmp`
with `build/icefields-boulder-9c6c1ddf/window03756.bmp`. The exact
candidate launched through Extraction menus. The matched camera check
does not establish traversal or fix the lower deck ladders.

## Compact Ice Fields lower deck climb regression

A normal Extraction start on exact `9c6c1ddf` / `91bd1a86` using Win64
`0344214C` placed the Covenant player at (924.928, 189.978, -14.350).
A normal southward step dropped to the lower deck at Z -15.650. Neither
visible ladder raised the player at the aligned east-facing west
approach (925.624, 187.141) or west-facing east approach (927.064,
187.214). The normal test ended before reaching the revised tunnel.
See input, log and ladder frames in `build/icefields-boulder-foot-9c6c1ddf`.

Spark found that both `9c6c1ddf` and its parent `d0c4c13b` retain normal
solid wall faces at these positions but lost the four two-sided
climbable collision polygons. Stock Ice Fields and the earlier
`BF748855` cache have these faces with flags `0x05`. The rock move is
independent of this existing rebuild defect. Lower-deck escape and
the revised tunnel's ordinary lane clearance remain open on that cache.

The separate control `dd1c47f7` / `ea87f750` / `da6945ca` changes only
the two active ladder faces' flag and the native checksum. On the same
Win64 build an ordinary start reached the west ladder on foot, at
(925.604, 187.124, -15.650). Look up and forward climbed onto the upper
deck at (926.718, 187.142, -14.350) by tick 3510, retaining full body
and shields. See `window12448.bmp` and `window13815.bmp` under
`build/icefields-ladder-control-dd1c47f7`. The east ladder, normal
authoring preservation, combined cache and revised tunnel traversal
are still pending. Latest and Previous were preserved.

## Ice Fields connector boulder visual clearance

The exact `9c6c1ddf` cache and `91bd1a86` mode with readback
`aeffebe9` loaded in the private Win64 `0344214C` OpenGL run.
Spark moved Scenery-761 off the tunnel wall. At the matched detached
BSP 10 camera (938, 129.561, -15.45), the interior boulder protrusion
is gone, with the Ice Fields player in BSP 11 and the other exterior
models still visible. Compare `window03756.bmp` and its hash receipt
in `build/icefields-boulder-9c6c1ddf` against `window03741.bmp` in
`build/regional-neighbor-models-0344214c`. The dark baked floor band
remains. This checks the changed scene from the retained view.
Ordinary travel and vehicle clearance on the revised map remain open.

## Sidewinder–Timberland road on foot

Spark CE609 map `bc6dcb5844b2b8c51f8e80e18cb6e4fc674f519147b3afe077a610f106dbbf9e`
and receipt `18e0a941fad475ddf037ce115cf159f3d887b132173c726546f95b6e2416cf2e`
loaded in private Win64 `0344214C` via Multiplayer > Create LAN > Slayer.
The normal Sidewinder spawn (108.073, -3.373, -17.060) reached the road
via (90.621, 17.168) and (75.228, 25.762). Body `e3720103` walked to
Timberland (35.471, 35.962, -21.416) and returned to Sidewinder (77.152,
36.312, -21.075) at full health and shields. See the exact receipt,
inputs, log and `window36836.bmp` in `build/sidewinder-timberland-native-bc6dcb58`.

Spark identified the two unsupported fixtures above the road as
scenery rows 204 and 205 of the exact map. Their old donor heights are
about 4.01 units above the new road. Map art is still open. Cave travel,
Warthog round trips and preserved teleporter function remain unverified.
This is the private two-map road candidate. Latest and Previous stayed put.

## Resident models visible across BSP openings

Private Win64 `0344214C81089576D01EC2B34A45A4A9538FFE0190D7C06C55779A9C8CABEBFA`
ran exact `d0c4c13b` / `36e2d953` through normal Extraction menus. At
the same detached connector eye as the terrain A/B, BSP 10 drew with
BSP 11 holding the player. The OpenGL trace selected 60 Ice Fields
models. The matched frame now shows resident trees and boulders absent
from the older capture. One boulder visibly intrudes into the left
side of the corridor. Spark has the exact view to check its placement.

The renderer uses the prepared terrain neighbor list and the existing
model budget, with local objects and local shadow receivers given
priority. Stock Blood Gulch `50FE5240` passed a native single-view
render smoke. The requested second local player did not appear in that
smoke, so split-screen, independent paired first-person occupancy,
and live neighboring actors and vehicles remain open. Exact artifacts
are in `build/regional-neighbor-models-0344214c` and
`build/regional-models-classic-0344214c`. Latest and Previous stayed put.

## Foreground terrain visible from a neighboring viewport

Exact compact map `d0c4c13b9bf3863be0d28fa30c417877756588df4b241092bbe98320cd7958f5`
and mode `36e2d953d53d7772f11e9295b9140cc9ec7208bf626b8d5de8c245b04d7b87fb`
were opened through normal Extraction menus in private OpenGL. At the
matched detached connector camera (938, 129.561, -15.45), BSP 10 rendered
while the player stayed in Ice Fields BSP 11. Control `659E162E` drew a
purple opening. `D54B7BB6FF0F6C7538345C88269C840DB2F48DFD9A8B4D75A80722639F67F007`
drew the exterior terrain and terminal, submitting 2,954 of 12,903 neighbor
surfaces under the same 4,096 limit. The foreground binding was reused
without a new cache load or a player transfer. See the exact receipts,
logs and frames in `build/regional-neighbor-aperture-{659e162e,d54b7bb6}`.

Ordinary first-person follow-up on the same build, map and receipt
reached the Ice Fields landing from a natural Covenant spawn. The same
body `e6a00431` crossed 11→10 at tick 7117 and 10→11 at tick 7714,
kept full health and shields, and ended outside at (948.666, 139.448,
-15.702). The pre-switch OpenGL view from BSP 10 shows the Ice Fields
cliff, snow and green device. See `build/regional-first-person-d54b7bb6`
for the inputs, hashes, log and `window26894.bmp` / `window27194.bmp`.

Spark traced the dark band to the baked material change at the nearly
coincident donor-mouth and connector floors. The tonal join remains
visible in first person and needs an authored lighting correction.
The same runtime batch routes object shadows through the viewport's
structure. Existing shadow probes passed. The generated Video Setup XML
comparison differs on existing camera labels. Live secondary shadows
and split-screen remain open. Latest and Previous were preserved.

## Dynamic environment lighting in secondary views

Private Win64 `f5b865a4c2037e89aa07434413c4e948a2f58a1f5aecec3ebfb92e3f48be5dc5`
runs the native diffuse and specular point-light passes for the viewport BSP.
Their cluster, node and leaf queries use that structure before submitting
the matching render triangles. A compiled routing fixture covered both
passes, the prebuilt full-viewport path, foreground and absent structures.
Restoring foreground-only lookup failed the secondary-view assertion.

Exact `d0c4c13b` / `36e2d953` launched through standard Extraction menus.
Normal flashlight and fire input produced up to five dynamic lights in the
Ice Fields view. At tick 751 a controlled camera switched the view to
BSP 10 while only BSP 11 remained held. The lit tunnel rendered without a
crash. The screenshot checks scene integrity; it does not isolate a dynamic
light inside the secondary BSP. Run evidence is in
`build/regional-env-light-f5b865a4`. Split-screen and a live secondary
emitter remain acceptance gates.

## View-qualified regional lights and door occlusion

Private Win64 `9e66c83d458604677ad667af44b88bfbb08d4cf4e21961086d60f8d394f64d34`
links point lights against the owning resident structure and selects by
the viewport BSP. Native cluster iteration retains the same reference
pools and qualifies the reverse object references. Door portal pairing
and authored lens flare markers now use the viewport structure.

The compiled two-BSP fixture covered identical cluster IDs, each view's
lights, a shut portal in only the second BSP, clearing on view switch,
and the classic path. Removing light ownership made the same fixture
fail. Normal Extraction menus on exact `d0c4c13b` / `36e2d953` rendered
the Covenant spawn. A separate controlled camera rendered BSP 10 while
only BSP 11 was held for simulation. OpenGL receipt and frames are in
`build/regional-light-view-9e66c83d`. That view did not isolate a live
closed-door or dynamic-light sample. Paired and split-screen visuals and
secondary BSP environment diffuse/specular passes remain open.

## Named devices in occupied neighboring BSPs

Win64 `B9CECFFF90BCD6FA5F8F35175EF36BE80C25D205D174818422F5CCC13B9CA9A3`
uses the device's connected BSP for synchronization of named authored
devices when independent regions are negotiated. A compiled fixture
exercised the actual sender and receiver with the host in BSP 0 and a named
device connected in BSP 11. A position and power change reached the receiver,
a disconnected device was skipped, and a scene refresh resent the state
after reconnect. The old foreground gate failed the same change. The
fixture also covered the unchanged classic and unnamed-device guards.
Live paired door/control operation and late join remain unverified.

## Covenant hunt redeployment and personal kill credit

Normal-menu private Covenant host on Win64 `76e82e3b`, the sealed hunt
cache `bf748855` and receipt `796c12cf`. Squad 02 deployed, died in its
first authored hunt, then deployed again in the same match. Each loss
settled and woke the authored abort. In operation 2, a normal plasma
grenade killed actor `e95201b4`, and the host credited player `ec700000`
one NPC kill. At tick 22950 the native actor record showed that same
body dead and actor `e95001b1` still alive. The player died again by
tick 23040. No quest clear, bank or guest replication was observed.

Exact hashes, input, OpenGL frames and host logs are in
`build/covenant-hunt-bf748855-76e82e3b`. The proven ground route uses
the upper north bridge and west ramp. On the next run, make contact from
(1321, 568) and retreat behind the Scorpion's cover immediately after
throwing. This trial preserves the earlier two-client spawn/damage proof
and adds single-host credit. Guest death replication, both authored
clears and Covenant banking remain open.

## MegaWorld map chooser filtering

Private Win64 `76e82e3b4de2c9476845c94bfbf6d4c9176a4bb4bd7afc0865d3e4203e41b7dc`
with exact `d0c4c13b` / `36e2d953` ran both ordinary MCC chooser flows.
After switching Show from Xbox to MCC, Create LAN and Play Solo each displayed
one MegaWorld result with no campaign rows. Both selections loaded the map and
rendered a first-person spawn. OpenGL inputs, captures and exact hashes are in
`build/map-view-76e82e3b`. The prior runtime showed campaign rows below the
same MegaWorld result (`build/carousel-spartan-d08ec305/window09228.bmp`).
The retained Spartan Slayer starts were in BSP 0. The compiled route to the
vehicle-capable ramp is 0→2→3, with the first switch near (662.02, -0.02,
-68.21). A playable Spartan approach to that switch and the Warthog trip
remain open. Existing Ghost and infantry proofs are independent of this menu fix.

## First activation of unmasked regional stock vehicles

Win64 `D08EC305D454B94B79F456CFA840A695E282D221D2115130DD2BA19918683D2C`
ran exact unchanged `d0c4c13b9bf3863be0d28fa30c417877756588df4b241092bbe98320cd7958f5`
with mode receipt `36e2d953d53d7772f11e9295b9140cc9ec7208bf626b8d5de8c245b04d7b87fb`.
Normal Covenant deployment rendered the west rocket Warthog and nearby
Ghost. The Elite boarded and drove the same Ghost (`e3950126`) through
11→10 at tick 12922, 10→3 at 14754, 3→10 at 15199, and 10→11 at
16639. It turned on the lower Carousel approach near (787.210, -23.581,
-30.740) and returned to Ice Fields seated, with full health and shields.
Normal driving and the four recorded root transfers establish the Ghost
round trip. The local vehicle regression checks cover untagged first activation,
explicit BSP ownership, Extraction vehicle selection and drop recovery.

The exact map's Elite animation graph provides Ghost driver entry/exit
clips but no Warthog driver or gunner entry/exit clips. Both Warthogs
have valid driver markers. Keep the ordinary native seat checks and
use a Spartan driver for the outstanding Warthog round trip. Run evidence
is in `build/carousel-vehicle-home-d08ec305`.

## Full Ice Fields–Carousel loop on foot

Exact private `d0c4c13b` with mode receipt `36e2d953` and readback `a57a0fbc`
ran from the normal Extraction menus on Win64 `02AA847E`. Covenant unit
`e6a00431` crossed 11→10 at tick 16133 and 10→3 at 19630. It descended the
ramp to (785.714, -21.041, -31.404), climbed it, then crossed 3→10 at
20462 and 10→11 at 23411. It finished at (952.895, 142.653, -15.743) with
full health and shields. The restored Ice Fields lighting was readable in
first person. No teleporter or scripted reposition was used.

The east Warthog pad was empty on this build. Normal movement crossed its
authored position and Use did not board a vehicle. Spark confirmed row 164
at (931.804688, 181.796799, -15.921726), valid stock spawn flags, zero BSP
mask and native containment in BSP 11. The baseline and complete foot
route are retained in `build/carousel-warthog-d0c4c13b/{debug.log,buttons.txt,receipt.json}`.
Latest and Previous were preserved.

## Direct Carousel ramp on foot

Exact private `2d365ba8` with mode receipt `46a5753c` and authoring readback
`06940fd1` loaded from Extraction > Choose Map & Host on Win64 `02AA847E`.
The normal lobby switched to Covenant. Ordinary controls took the same unit
`e6a00431` through 11→10 at tick 5249 and 10→3 at 8420. It walked down to
(786.461, -21.860, -31.404), climbed the revised ramp directly to the upper
apron, and transferred 3→10 at tick 9229. All three crossings and the ramp
return retained full health and shields. The ramp return used no teleporter.

The private harness timed out normally at tick 10170, partway back along
BSP 10 at (843.248, 32.701, -28.045). This verifies both directions at the
changed Carousel end. The full Ice Fields return on this exact pair and
Warthog round trip are still open. Evidence in
`build/carousel-foot-2d365ba8/{debug.log,buttons.txt,receipt.json}` includes
the input sequence and first-person renders. Latest and Previous were preserved.

## Ice Fields stock-lighting comparison

Private `d0c4c13b` with receipt `36e2d953` and readback `a57a0fbc` passed a
matched occupied camera comparison against parent `2d365ba8` on the same
Win64 `02AA847E` and OpenGL 800×600. Both runs recorded BSP 11, leaf 6737,
the same detached camera and a healthy unit at the wall. The 100×80 wall
patch at (390,100) changed from mean screen RGB (3.98,4.02,0.00) to
(48.37,67.27,96.04). The wall remains opaque and its texture is readable.
Evidence in `build/icefields-lighting-d0c4c13b/matched-wall.png`, with exact
seals and logs beside both captures. This is a controlled visual test.
Ordinary first-person, the Warthog round trip and pool acceptance remain open.

## Detached regional camera

Private Win64 `02AA847EE41078C5D7FEA5CD91285CC89514D194AC66AEB003321FD53AA0D8DB`
rendered the floor, walls and ceiling from BSP 10 on exact `6804a24b` while
simulation remained in BSP 11. The native pose was (938, 129.561, -15.45).
The matched `3F5DBE10` build selected the same leaf and cluster but produced
a blank view because it gathered the foreground BSP's triangle vertices.
The focused compiled camera check also covered classic fallback, followed
unit priority and per-window history. The image and native trace are in
`build/regional-camera-02aa847e/{comparison.png,debug.log,receipt.json}`.

The connector's far opening still looks blank at this pose. The native
test was a controlled detached view. Ordinary first-person, remote dynamic
effects and split-screen acceptance are still open. The sealed Carousel
candidate `2D365BA8` and its `46A5753C` mode and `06940FD1` readback receipts
were rehashed for the next foot/Warthog run. Latest remains unchanged.

## Neighbor BSP material passes

Private Win64 `5797C58E04C8E746C836AEFA7D99C143DF03E0D7E18E15DED6043052B0708FCC`
submits specular lightmaps and transparent surfaces for each prepared
neighbor through the existing material renderer. The compiled routing probe
covered classic foreground, two neighbors with different lightmap modes,
and neighbor-only submission into one transparency queue.

On private `6804a24b`, a controlled OpenGL camera in Ice Fields drew the
connector mouth with BSP 10 resident as a 5,844-byte preview through tick
300. See `build/regional-neighbor-materials-5797c58e/{receipt.json,debug.log,view.png}`.
The fixture did not isolate a known transparent or specular neighbor surface.
The native check covers a single visible connector. Junctions, separate
player cameras, and ordinary traversal remain open. Latest stays unchanged.

## Regional proximity voice

Private Win64 `EA146200336746A7A2939C1DE3EC5949034AAB48C2B63E9701D45CC203B7D191`
uses BSP ownership for proximity routing in both voice paths. The compiled
native harness covers overlapping regions, a transfer into a shared region,
missing ownership, and existing lobby, team and party routing. Optional
proximity obstruction now uses the same region as playback. The wire format
is unchanged.

The stock Blood Gulch audio probe on this candidate and Latest `DEACA69B`
logged the same environment, weapon sound start frames and recording length.
The candidate produced nonzero final mixer output. Voice capture was off.
See `build/stock-positional-audio-ea146200/receipt.json` and both debug logs.
Live two-region party testing still needs a native gameplay session.

## Regional positional sound and Ice Fields opacity

Camera rendering and sound now share region selection. Detached audio picks
resident simulation geometry, while rendering can still use preview geometry.
The focused harness covers both paths and followed-unit precedence. Win64
`8b27ed9e` ran the released `fcfe9d44` through the normal Extraction menus
with two test-assisted local profiles in BSPs 0 and 11. The mixer emitted
positional effects and nonzero stereo output while UNSC fired and moved.
See `build/regional-split-audio-capture-8b27ed9e` for hashes, logs and mixer
readback. Detached gameplay and tracked VR audio still require native proof.

Private Win64 build `118F03B83C7038DE926CDC14525D944C0F6D7A9AE7AC422E319C7E29A87E1383`
compiled the regional positional sound changes. The existing native sound
harness verifies matching-BSP listener selection, suppression when only
another BSP has a listener, and obstruction invalidation after a same-tick
transfer. Live two-region audio mixing still needs gameplay verification.

Latest `DEACA69B` loaded private `6804a24b` (mode receipt `09532f41`,
visibility readback `ef328be9`) in controlled Slayer, OpenGL 800×600. At the
preserved BSP 11 camera pose, the restored wall now occludes the snow and sky
that were visible on `c5bb94da`. The wall is nearly black at that pose. Native
first-person readability and traversal remain open. See
`build/ice-fields-opacity-6804a24b/{receipt.json,debug.log,matched-review.png}`.
The receipt was hashed, and Slayer did not consume it. This private map and
the new sound build remain outside Latest.

## Windows native renderer startup baseline

Latest `DEACA69B00335F048795C611AF09DED5EA75A7EE41DA0421F0816EAE7865CE5C`
loaded the stock Xbox UI (`35E3E560478D85178749BE310AD13D6D6ECDE618D32675261A3554592333A833`)
at native 1280×720 in OpenGL 4.5 and bgfx Vulkan without fallback. Both
selected the RTX 4070 Ti with NVIDIA 621.40. Vulkan enumerated the AMD integrated
GPU as well. Visual review confirmed the ring scene, Halo and Forerunner marks,
menu labels and complete selection outline on both backends. This run reached
the main menu; no gameplay scene or RT provider was loaded. Evidence in
`build/native-render-baseline-deaca69b/{gl,bgfx}` uses isolated data and saves.
The unthrottled screenshot cadence produced 398 OpenGL and 8 Vulkan captures,
so these frame logs cannot support a matched performance comparison. One frame
per backend and the logs are retained; 1,677,376,824 bytes were reclaimed.
For matched performance runs, disable screenshots, take visual frames in a
separate bounded run, and sample only after the same gameplay scene has loaded.

Periodic screenshot capture accepts a per-run request limit. In private
Win64 candidate `B628807E78E4466A7D9D0138A7D8BCC8545234563B19B5D711EC92D7A71191DC`,
OpenGL and native Vulkan each produced only the requested two 800×600 captures
at frames 0 and 3, then continued to the normal eight-second exit. Logs and
frames are in `build/periodic-capture-acceptance-b628807e`. Scripted and
player-triggered requests use their prior paths. Candidate stays private
for the next renderer batch.

## Be Native Covenant appearance in LAN

Win64 9fbcb622 loaded the exact private copy of Spark's shipped Be
Native CE609 map bce7a0a3 and Extraction receipt fc76140a, with the three
installed CE resource banks. The private host and guest saved Yellow and
Red respectively through the native profile editor. Both selected Covenant
at the authored terminal through ordinary Action in OpenCE LAN, retaining
full health and shields. Both peers agreed on the authored Elite tag
e51a03a6 and living bodies e2900009 and e28d000d.

The OpenGL host saw the guest's Red Elite. The D3D11 guest saw the host's
Yellow Elite. Both peers agreed on left/right grounded movement at ticks
5550 and 5760, airborne at 5610 and 5820, and soft landing at 5640 and
5850, respectively. The host kept its local profile and the guest used the
existing LAN session stash. The default Delta room trial showed the bound
profile requirement for both players at the same faction terminal.

The readback and appearance frames are in
`build/black-echo-elite-colors-opence-lan`. Native color selection frames
and the Delta control are in `build/black-echo-elite-colors-lan`.
This is Black Echo hub and character acceptance in Extraction.
Mission dialogue, checkpoint retry, map progression, reconnect and
first-person Elite arms remain separate gates.

## Be Native field guidance release

Latest Win64 is `DEACA69B00335F048795C611AF09DED5EA75A7EE41DA0421F0816EAE7865CE5C`
(source `4d5ea294c`). Previous is `3BC670B6`. The executable-only promotion
verified eight installed map and sidecar hashes, including Be Native,
MegaWorld and Zombie Apocalypse.

- Through normal Extraction Solo menus and controls on Be Native
  `BCE7A0A352338C9E34B94CFAE0CF84BCD950B4D5052DFF33887369F8A41F4D90`
  with receipt `FC76140A09ADC61561997BA5EAC676501A0701C2C14BD2C211E2C9CDAF019068`,
  the UNSC player deployed, boarded Pelican seat 4, waited for the native
  landing cue and exited with Action at full health. The on-foot mission
  and evacuation prompt appeared once after exit.
- Evidence: `build/extraction-foot-guidance-deaca69b/logs/debug.txt` lines
  4961 and 4988 and `screens/window19587.bmp` in the same trial. Low circling
  before landing reproduced. The route, Covenant, remote delivery and
  evacuation completion remain open.

## Private LAN Forge equipment lifetime and guest edits

Two isolated Windows copies on one computer, OpenGL, network v44, guest
edits enabled, stock Battle Creek
`c65ac17d830552cdebfc173c1e8aa17f1f009149138c2c8e72afda1f79f88a60`.
In build/forge-duo-2c8d7479 (runtime
`2c8d74793d377be21ee7c309468c5b20bdcbac9d07b039a1b4626657cd6b3656`),
the host placed an overshield and health pack through the equipment
catalog at samples 11520 and 11850. Each disappeared 900 ticks later
without a pickup. Load Saved brought both back at 13230. Both vanished
at 14130 even after the guest rotated the shield. The multiplayer purge
treated editable copies as abandoned drops. The earlier health pack
also expired at 2460, before the host walked out of the tunnel.

In build/forge-purge-18164cee, runtime
`18164cee39f92189b40f8e8ef45eaeae12efd4fa39cf5efa23fd1ff2029872db`,
the host loaded the same duo-forerunner.hmv at sample 570. The first
resave matched all 245 bytes (699e14e9). Guest F5 rotation changed only
the overshield yaw to 1.5708 radians (one-forerunner.hmv, 19980029).
The health pack rotation was refused for clearance, leaving that save
unchanged. Select and Move placed the pack at (7.056,8.926,-0.217)
from (9.681,14.173,-0.217) while retaining the rotated shield.
Guest removal reduced the host's 32 items to 31 at 6870. Nonempty
load was refused. Removing the second copy left 30 at 8010. Confirmed
Load Saved restored 32 on both peers at 8370. After another 900 ticks,
moved-forerunner.hmv and restored-forerunner.hmv matched byte for byte,
including both native transforms and a valid payload CRC, SHA-256
`5ec6a2a77e441bd5534c26abe59d00a6d01dcfbe9f4b28c5b87363eea34f28e0`.
Ordinary host pickup left 31 at 9810 and both peers reported shield
2.84 at 10080. See guest frames 21230, 28227, 30497, 34259 and 37649,
host 31715, 35478, 39372 and 40326, both .input and .log files and pins.json.

Guest total item counts led host replacement/deletion batches at samples
900, 1800 and 2700 and agreed again 30 ticks later each time. No duplicate
HMV records. This covers two stock equipment copies and the native guest
menu only. Independent computers and live Spark editing remain separate.
build/forge-purge-check.log records 102 passing native harness cases.

## Local Forge two-object save and restore

In an isolated local profile, Win64 7baf22c6 opened Local Forge on
Battle Creek c65ac17d. The F5 equipment palette placed a health pack
and overshield at different positions. Save Layout wrote a 245-byte
forerunner.hmv with a valid payload CRC and SHA-256
5f0e22d2ee333ea7c2742d177de6c3cd0b41e3bfb2c5c4b3e3054b74193ab3ae.
Load Saved with confirmation restored both. The independent readback
had two records at (8.221,15.425,-0.217) and (8.030,16.162,-0.217).
See build/forge-local-two-7baf22c6/0-forerunner.hmv, restored.png,
host.input and pins.json. Peer editing and Spark import remain separate.

## Forge and camera settings release

Latest Win64 is `18E298F5CE8B67BFD9FE4737ED4E03ABCC24BC594A3368E4ED053CA474D15DCB`
(source `2c82bbf2e`). Previous is `E930A095`. The installed Be Native and
MegaWorld map/receipt hashes matched before and after the executable rotation.

- Normal Local Forge menus on stock Battle Creek `C65AC17D` confirmed F7
  enters flight, Space moves the camera, F5 opens and closes the Chupathingy
  side browser, and F7 returns player control and the weapon. The Vehicles
  category and Properties tab opened while gameplay remained visible. An
  earlier UI-equivalent candidate `13D2DED7` also placed an assault rifle from
  the native palette. Frames: `build/forge-browser-18e298f5/screens`, with
  placement in `build/forge-browser-13d2ded7/screens/window22749.bmp`.
- Be Native `BCE7A0A3` through Extraction → Play Solo confirmed live
  Z/X/Y preview while the game is paused. Uncovered scene pixels changed on
  every axis adjustment and returned exactly to baseline on Back and reopen.
  Accept saved only Z=4.2 after the canceled draft. Frames and debug log:
  `build/camera-preview-18e298f5`.
- The owner session reached Be Native's landing prompt 74 s after deploy.
  The cause of the low circling remains open. The Zombie comparison session
  used `05A4268A` and logged repeated blocked carrier exits. No actor ID
  links those exits to the reported stationary bodies. Keep the original
  map, enhanced Warthog and Monitor spectator work separate.

## Firefight round and set release

Win64 E930A0952A9B899DA0DEF9CB0EDDE32E6DD23C0FBC3DED2204CD4626EA81AF80 is in Latest. Previous holds F3867A7C. Normal Firefight menus on stock B40 0A7B26D6 selected three waves, one wave per round, two rounds per set, one initial enemy and resupply. Native solo-host combat used the existing aim/trigger harness with finite ammunition. Host logging shows round clear at 100, set clear at 200, entry to set 2, three native kills, two resupplies, victory at 300 and return to pregame. Logs and frames: build/firefight-sets-e930a095-complete. The release and Previous seals match; B40 and the released MegaWorld pair are unchanged. Grouped peer late join and reconnect still need native proof.

## Windows small app icon

Win64 candidate `1466b288` started in an isolated rendered desktop window.
The two native window icon slots returned the exact new 16- and 32-pixel
artwork. The executable resource contains all nine requested sizes, and the
64-, 128-, and 256-pixel artwork matches the previous icon pixel for pixel.
This candidate also contains the private regional changes awaiting gameplay
verification, so the installed Latest remains the released ground preview.

## Forerunner menu branding

Win64 candidate `128d8047` rendered the main and Extraction menus at
800×600 using the updated Forerunner headers. The source check covered all
six screens that share the header, and the tracked tagline search came back
empty. A trial of the existing loose XML replacement on installed
`2757225e` was rejected because Windows listed the same embedded XML path
with both slash styles. The override was kept out of Latest.

## LAN Extraction browser label

Win64 candidate `d22a998a` advertised the retained MegaWorld Extraction
preview through the normal LAN menus. The guest's 800×600 browser displayed
“Extraction” in full and joined the host using the existing version-44
session. The game still uses Slayer internally. The focused Windows
gametype checks covered the new label and the fallback for standard Slayer,
CTF and unknown kinds. Rendered evidence is
`build/regional-pool-authority/extraction-label-final-guest/screens/window01920.bmp`.

## Product Completion V3 regional Extraction and combat

Private Win64 candidate `351701a5fa23a9b9fbe3dd2365986f4b78f336e3cf78b191bdc28a19609287d5`
builds the pool, item recovery, AI and combat changes against the accepted
renderer and residency baseline. Latest continues to ship the existing
ground preview and its published mode receipt.

- The released native cache `fcfe9d44` loaded through ordinary menus with a
  private Spark pool receipt. The host rolled three weapons and one vehicle
  for each of two logical regions in BSP 0. A separate two-BSP fixture and
  earlier LAN trials verified host-selected loot shared with a guest,
  faction-compatible deployment, and consumed loot surviving a transition
  without respawn. The focused harness verified spawn retry without spending
  the selection, destroyed vehicle non-respawn, drop reconnect and classic
  vehicle respawn. Live recovery of the same dropped item and vehicle wreck
  through a region round trip remains open.
- Both machines joined a private LAN lobby before loading hunt cache
  `bf748855` with receipt `796c12cf`. With the host in BSP 0 at full
  vitality, the guest in BSP 11 threw a grenade using ordinary input. The
  host recorded the grenade expenditure and the guest's death by tick 2400.
  The guest respawned and the host remained healthy. This verifies damage in
  the remote region during independent occupancy. It leaves simultaneous AI
  combat and effect presentation in both regions open. Host and guest logs
  are under `build/regional-native-trial/megaworld-hunt-bf748855/effect-combat-host`
  and `effect-combat-guest`.
- Focused tests cover actor suspension/resumption, encounterless visibility,
  scripted reattachment, retention during memory pressure, and server-owned
  effect routing with the correct BSP, attack attribution and water rules.
  Negative controls reproduced the prior cleanup and damage routing failures.
  Win64 candidate `abf6c475` additionally classifies foreign effects by resolved
  damage and object-spawn parts. The focused native Windows harness verified
  that an unflagged map effect remains eligible and sound-only or missing-tag
  parts are skipped. Restoring the old flag-only check failed that regression.
  Win64 candidate `01870eef` uses the same classification when the effect
  pool fills. A focused Windows test verified that the classic reserve policy
  remains intact, regional gameplay reclaims a cosmetic slot and its
  locations, and a pool of gameplay effects evicts none. Live acceptance
  under effect saturation, an unflagged effect in a remote region, and
  unload/return with active authored actors remain open.
- Win64 candidate `9c784cfd` rendered the native motion tracker in the
  released `fcfe9d44` preview after a normal-menu LAN host launch. A focused
  Windows regression exercised two viewports over vertically overlapping
  regions and verified each radar drew candidates from its own BSP, rejected
  the old sweep after crossing, and retained classic height-independent scans.
  Live split-screen with both viewports over an overlapping boundary remains open.
- Win64 candidate `6e525206` opened the released `fcfe9d44` ground preview
  through the normal LAN menus. The UNSC player used Deploy, walked to the
  resupply site and received the field evacuation cue. Focused checks covered
  coincident coordinates in another BSP, the field cue, the bank target, and
  resuming the local route after entering the correct BSP. A live crossing
  between overlapping field and hub scenes remains open.
- A normal-menu two-machine LAN match on Win64
  `6e525206fc9c2fe3e1841fc6812d448dc34fdd14a25eb4121c54a744292dfbb6`
  used hunt map `bf748855` with receipt `796c12cf`. The UNSC host deployed
  Squad 01, took authored hunt damage in BSP 0 and lost the run while the
  Covenant guest remained healthy in BSP 11. The host then started operation
  2 while the guest used its faction terminal to start Squad 02 operation 1.
  Both retained independent deployments. The timed session ended with the
  Covenant guest short of its hunt volume, so simultaneous AI combat,
  synchronized kills, and authored objective credit remain unverified.
  Logs are under `build/regional-native-trial/megaworld-hunt-bf748855/v3-two-hunts-host`
  and `v3-two-hunts-guest`.
- Win64 candidate `cfb7f039` keeps the destroyed pooled vehicle out of
  ordinary corpse cleanup. The focused Windows pool check verified that the
  same dead vehicle remains through regional deactivation and reactivation,
  that stale object handles and invalid home indices get no protection, and
  that manual removal does not replenish the pool. The classic vehicle
  respawn regression passed. Live combat, cleanup pressure and returning to
  the visible wreck with a guest still need native verification.
- Win64 candidate `9b5ceb84` keeps host-owned replicas out of client
  garbage accounting and collection. A focused Windows check used the
  native deletion guard and garbage list function. It verified that a
  host-owned replica stays off the list, a local object can still be
  collected, a recycled slot is checked by full handle, and ownership
  changes still allow a stale garbage mark to be cleared. The old path
  failed the reproduction. The same executable hosted exact released map
  `fcfe9d44` plus the retained private two-region pool receipt via normal
  LAN menus. It issued one vehicle and three weapons in each occupied BSP.
  At tick 450 both peers reported Scorpion slot 1438 in BSP 11, and the
  guest did not receive the BSP 0 Warthog. A normal grenade throw killed the
  Covenant guest while the host remained healthy in BSP 0. Plasma pistol
  slot 1079 remained on the host during the guest's death (ticks 3600 and
  4050), then was present unowned at the same position on both peers after
  the guest respawned (ticks 4500 and 4950). This proves continuity through
  the remote occupant's death and respawn. The Scorpion was not confirmed
  destroyed. A physical switch round trip and visible wreck recovery remain
  open. Logs are under `build/regional-pool-authority/pool-roundtrip-host`
  and `pool-roundtrip-guest`.
- Win64 candidate `82d36833` preserves regional roots during a foreground
  handoff when no living player holds any region. A compiled Windows
  regression exercised the actual trim functions with zero occupied regions,
  a partially retained set, and a classic disconnect. The old zero-mask
  behavior failed to park three loose objects. The updated path parks the
  drops and vehicle, detaches the named control, and leaves carried equipment
  alone. An ordinary input run across this exact handoff remains open.
- Win64 candidate `ff96729d` preserves existing collision ownership when
  a regional move cannot allocate all destination cluster references. The
  compiled regression exercised exhaustion of each reference pool after a
  partial allocation. It also verified that an overlapping destination
  with forgotten reverse references removes the old membership and leaves
  the new one intact. Skipping the reverse lookup repair failed that check.
  Rendered movement under reference pressure remains unverified.
- Win64 candidate `3ac58012` recovers a loose drop using the recorded
  carrier BSP when its release pose has no cluster. A compiled regression
  checked a clear release and a wall hit in BSP 11, missing destination
  geometry, and exhausted references. It also covered the existing
  projectile and classic paths. Restoring the foreground fallback failed.
  A rendered drop at a boundary still needs both peers to verify it.
- Win64 candidate `7f27a197` reuses unchanged qualified cluster references
  under allocation pressure. The focused Windows regression kept the same
  handles when both reference pools were full, verified rollback on each
  kind of allocation failure, and measured temporary peaks of 3 cluster
  and 2 data references in that intentionally tiny fixture. Desktop
  partitions keep their existing 8,192-entry capacity. A normal two-machine
  LAN run of `fcfe9d44` with the private pool receipt held BSPs 0 and 11 and
  moved both players. Peak process working sets were 776.5 MiB host and
  687.9 MiB guest. These include the renderer and all other game memory.
  The timed exit produced no per-partition report. Native reference peaks,
  BSP-only residency and crossing pressure remain unmeasured. Logs are
  under `build/regional-pool-authority/pressure-native-host` and
  `pressure-native-guest`.
- The full-source Win64 candidate `7fdae7fe` sampled live BSP residency
  and collision references through the existing opt-in network test log.
  Two players entered `fcfe9d44` from normal LAN menus. The host first
  held BSPs 0 and 11, then released 11 when the guest died and held it again
  after respawn. The host walked into BSP 12 while the guest stayed in BSP
  11. At tick 3750, the host held 2,086,656 bytes in BSPs 11 and 12 and kept
  BSP 0 as a 7,588,012-byte preview. The largest sampled residency was
  9,674,668 bytes within the 34,013,792-byte address window above the tags.
  Host collision pools peaked at 738/8,192 collidable and 542/8,192
  noncollidable references, with 3,336 unchanged links reused and zero
  allocation failures through that sample. The guest kept BSP 11 across
  the host's crossing. The timer ended before a return was observed.
  Logs are under `build/regional-pressure-profile/residency-host` and
  `residency-guest`. This is a ground-preview pressure sample, with stress
  coverage and the combat/loot/wreck round trip still open.
- Production promotion now requires complete pool coverage. The existing
  released ground preview and a synthetic full roster passed preflight.
  The retained partial receipt, duplicate region IDs, missing vehicles,
  shared pickup rows and a production request without a receipt were
  rejected before installation changes.
- The same Win64 build exercised both authored hunts in one normal LAN match
  on `bf748855`. At tick 12300 the host reported four live hunt actors, two
  near the UNSC player in BSP 0 and two near the Covenant guest in BSP 11.
  The guest received its two actors with matching network IDs and sampled
  positions. The UNSC player's shield dropped to 0.40 and the player died
  while the Covenant hunt remained active. The Covenant player's shield later
  dropped to 0.57 in the field. This verifies overlapping encounter simulation
  and guest damage. Synchronized player kills, both objective settlements and
  the loot/wreck round trip still need verification. Host peaks were 1,006
  collidable and 542 noncollidable links out of 8,192 per pool, with 21,378
  collidable links reused and zero allocation failures through tick 14100.
  Both BSPs held 9,669,792 bytes in a 32,759,728-byte address window. Logs:
  `build/regional-pressure-profile/two-hunts-live-host` and `two-hunts-live-guest`.
- The full Spark handoff matched all four SHA-256 pins: map `fd7a49fa`, mode
  receipt `868a8adf`, description `3ddb6728`, and native readback `3ce3b0da`.
  The promotion preflight accepted all 19 logical regions. The exact map
  also started through the normal LAN menus. The host rolled three distinct
  authored weapon rows and one vehicle row per region once. The guest did
  not reroll, and both logs showed the same selected Hang 'Em High Ghost.
- The first private run on that map rejected a deployment after selecting a
  preview-only BSP. An activation-only Win64 candidate `75dcbb26` moved the
  UNSC guest into previously unvisited BSP 13. A host sample before and
  after the transfer retained the Covenant player's BSP 11. That candidate
  later asserted in `unit_inventory_get_weapon` after a separate local host
  deployment, where regional placement compacted the object heap during
  Use and invalidated a cached unit pointer.
- Win64 candidate `8dcb0d7b` includes the activation ordering and refreshes
  unit pointers after placement and Use. In a new normal-menu match on the
  same map, the UNSC guest deployed to pool 11 and the Covenant host left
  BSP 11 for pool 4 in BSP 0. Both logs still showed live players after tick
  36000. The guest boarded the new Hang 'Em High Ghost (placement row 236,
  datum slot 1491) and drove it from (-218.78, 499.28) to (-214.13, 498.62).
  Host and guest agreed on the rider and destination. Logs are under
  `build/regional-pressure-profile/full-pools-fixed-{host,guest}` and
  `full-pools-live-{host,guest}`. The Windows Extraction harness covered
  preview-to-simulation ordering, failed activation with another held region,
  faction/squad selection and gear rollback.
- The same `8dcb0d7b` LAN session continued on exact `fd7a49fa`. At tick
  40200 the selected Hang 'Em High sniper rifle (placement 518, datum slot
  1390) was still at its authored pickup. At 40650 both clients reported
  it attached to the UNSC guest. The guest walked from BSP 0 into the
  previously unloaded Death Island connector (BSP 4) and back under normal
  controls, then entered the connector again while the Covenant host
  respawned in BSP 11. The host's tick 47250 mask was `0x0810`, holding
  only BSPs 4 and 11. At tick 48000 BSP 0 was resident again
  (`0x0801`). Both peers reported the same carried rifle, no replacement
  at its authored pickup, and the same parked Ghost (slot 1491) at its
  driven location. That proves a consumed pickup and parked vehicle
  survived an actual host-side unload and return on the full pairing.
  The guest rendered the returned Ghost up close, but subsequent Use inputs
  did not reseat the rider. At tick 54840 the player stood at
  (-214.621, 499.117, -22.367) facing yaw -45, pitch -18. The current
  trace does not include the vehicle's seat entrance or cluster ownership.
- The foreground-only refresh used a vehicle reconnection pass that the
  full structure-BSP reconnect callback skipped. Win64 `1bbcc126` uses
  the same regional root restore for both paths. The focused harness
  verified both callbacks, the populated-region guard, cinematic
  suppression of new placement, and the classic single-BSP path.
  A new normal-menu two-player LAN match on exact `fd7a49fa` admitted
  both factions. Both peers recorded the UNSC guest in seat 0 of the new
  Beaver Creek Ghost (row 229, datum `e83205c3`), then driving it from
  (464.412, -38.136) to (463.434, -39.524). A grenade later overturned it;
  the host still reported health 1.000 and no damage flags. Logs are under
  `build/regional-pressure-profile/full-pools-reconnect-{host,guest}`.
- Exact-cache Invader readback resolved all 37 vehicle tags in `fd7a49fa`
  to eight collision tags. Every collision tag has maximum body vitality
  zero, including the Beaver Creek multiplayer Ghost. This accounts for
  the rollover without body damage. Spark identified the editable stock
  campaign Ghost with body vitality 160 for a separate private wreck
  fixture. The vehicle harness now parks the actual issued wreck, refuses
  a neighboring BSP's reconnect, and rebinds the same dead datum on return
  through the runtime vehicle reconnect function. All 100 tests in the
  vehicle harness passed.
- Using `1bbcc126` on the unchanged full-world control, the guest walked
  the Chiron corridor from BSP 0 to BSP 1 and back as the Covenant host
  remained in BSP 11. The host masks at ticks 22200, 22350 and 23250 were
  `0x0801`, `0x0802` and `0x0801`. The same overturned Beaver Creek
  Ghost, datum slot 1475, returned to the guest's object list at
  (463.71, -40.21, -17.89). The guest returned on foot, flipped the Ghost
  upright with Use, and entered seat 0 of the same datum e83205c3. Both
  clients recorded that seat at tick 42270.
- The private campaign Ghost map `4719a713` and receipt `213b2d85`
  matched the Spark handoff. The normal Play Solo flow opened the exact
  pair and materialized row 229 as `vehicles/ghost/ghost`. Initial hub
  simulation held only BSP 0. The first normal deployment activated
  previously unloaded BSP 3 and moved the player into Derelict. The
  loadout left rifle slot 927 loose in the hub after BSP 0 unloaded.
  On the native hub respawn, that slot disappeared while the identical
  starter rifle's total ammunition rose from 240 to 420. The existing
  ammunition pickup path accounts for that result. Equipping the same
  loose datum and native destruction of the campaign Ghost remain open.
  Logs are under `build/regional-pressure-profile/wreck-native-solo`.
- Still pending on the corrected full-world pairing:
  cold deployment in the paired LAN session, both-faction banking, and
  return to the same loose drop and a confirmed wreck. The separate hunt fixture still
  needs synchronized kills and objective credit. The saved
  checkpoint and logs do not identify the operation that triggered the
  reported restriction. No restricted operation was retried. Latest and
  Previous were preserved.

## Compact Ice Fields to Carousel infantry route

Exact private MCC13 map `919fbcce` with receipt `204b37f6` loaded through
Extraction on installed Win64 `2757225e`, using a private data and save root.
The normal lobby Switch Team control selected Covenant and spawned the Elite
in BSP 11. Ordinary movement took the western approach around the Ice Fields
obstacle, then crossed 11 → 10 at tick 12300 and 10 → 3 by tick 15750.
The connector interior rendered with visible floor, walls and ceiling.

The player landed on lower Carousel and the direct return stopped on the
-32.206 floor beneath the connector. Walking into the stock teleporter
334 → 335 put the player on the -29.704 upper deck by tick 18480. From there,
ordinary movement crossed 3 → 10 by tick 19200 and 10 → 11 by tick 22650.
The player reached (950.319, 141.497, -15.401) at full body and shield.
Logs and frames are in `build/regional-pressure-profile/compact-native-route`.
This verifies the infantry round trip via the stock teleporter. The direct
Carousel approach and Warthog round trip are open. The private map stayed
out of Latest.

## Active MegaWorld checkpoint — 2026-11-27

Promoted after the owner's Nov 27 scratch purge: Win64 `f3867a7c8205509eb3a8e0403d28853875f546dae6ff2bc741697b75427a98aa` on the unchanged `fcfe9d44`/`d7c07e86` preview. Ordinary Extraction menus, local lobby and Start Now reached the healthy UNSC hub, with native ticks recorded through shutdown. On the first selection Server Setup waits for MCC admission and may need a second Start Game press. Actual proof: `build/latest-f3867a7c-playable/logs/debug.txt` and rendered frames. Previous holds the former Latest `2757225e`. This is launch acceptance, not off-BSP lighting, full-pool acceptance or new map promotion. The owner purged older Forerunner scratch, so historical evidence paths below are original locations and may need exact fixture restaging from Spark. The sealed `fd7a49fa` handoff remains separate.

All SHA-256 pins below are exact. Earlier detailed checkpoints remain in
local Git, including e8fb86f2e. Existing accepted evidence above stays in place.

| Pair | Executable | Cache | Spark receipt |
| --- | --- | --- | --- |
| Pre-purge ground preview | 2757225e3690c93dfe37dfdc97920707867a4ede204b6b486cece6680b1f4b93 | fcfe9d449aed9683421e22ed80c412e74ebb05fdcb121ae988b13b3ea5e7f01f | d7c07e868df9f1158f023cc11b5fdcc025e853dd158b34ab5257cbb08a8366da |
| Full-world LAN | 1bbcc126dd51016596fd2910035be5fc149c69d76ce6047414b157f85ed47204 | fd7a49faf877d9565b8472d82beceaf726af74ea6142b9f07e550576f09646ca | 868a8adfbaab27b9a14f5d1edfc3ab641a14516646e0156f08bb51dfff297855 |
| Private damageable Ghost | Same 1bbcc126 | 4719a713cb7bc29e9371a925a7f4fb074c0e2221ed6ff7a33063f10d25019ddb | 213b2d85d35423e867e32740f6d2e9adb6d3acbb17c888c22f72c0767bec835c |
| Retained hunt fixture | Earlier 7fdae7fe prefix in test record | bf748855e1d748823638ec4caeb9f7db113c18cac45789ef1973f07c64fc297e | 796c12cfd3ee21ab8ef92f318617ab837ccdf0632551ec62dca49de8ea42773a |
| Compact art and ramp candidate | 2beae96af735a98f1b64c89a4e39895851f384d213cbe7d0af3849baedef62ac | b5178c77a6844595c41d5e000e1bdcc90058d18e7388ab856e55b12c9838400b | 4a7f6920c00e3d19b63df483cead1385a798a282408140300a6dba11caf75c91 |

Pre-purge Previous was 6fa0c1e3552b60496d07ad80674c59bb6d24367799adff25fae0c5983c9ac3ab.
Private run folders under build/regional-pressure-profile retain logs/debug.txt,
screens, pid.txt and each private input feed. Reverify PID and path before use.

- **Accepted full-world results.** Both factions deployed in the same LAN
  match. Pool selection stayed shared, and the Beaver Creek Ghost could be
  reboarded after true regional unload and return. On the timerless pair
  full-pools-bank-host and full-pools-bank-guest, the UNSC host walked from
  Blood Gulch through Sidewinder, collected field plasma slot 1134, used
  terminal slot 382, and returned on foot. Host phase 5 at 03:51:33 read
  GEAR BANKED | Stash 1/32 | Frag 1 Plasma 3. At tick 35340 the equipment
  was gone from the live host. Both logs stayed in the LAN match and the
  Covenant guest remained alive. The bank notice is private to the owner.
  The read-only Sidewinder bypass and Timberland routes are in the host's
  route folder. Remote receipt of an UNSC bank remains unverified.
- **Covenant guest.** Preserved prior 1bbcc126 deployment into pool 7.
  In full-pools-covenant-bank-host the guest's normal departure at 04:29:00
  cleared the negotiated regional capability and the host asserted in
  combined player PVS. Exact old executable disassembly identifies the
  player cluster lookup. The private PVS fix
  bed26fb49e3b37d778e5027e3f5a2605c7158ba0312b756e0092c2574000141e
  deployed the guest to pool 12, BSP 1. On normal guest departure at
  04:42:15 the host passed removal, capability reset, and game over without
  the assertion (full-pools-peer-exit-host, past tick 11970).
  Chiron stock source row 237 did not move the guest on this build. The host
  searched only its foreground BSP. A second private candidate
  7709b08bb6571d91c1a651b4da7f207ea47e4f31490c6b1859fd171e327cad2c
  contains the BSP-qualified teleporter lookup, collision and placement patch.
  The exact same fd7a49fa/868a8adf map pair is running in
  full-pools-regional-teleporter-host/guest (PIDs 41560/40616 at capture).
  Normal terminal use deployed the guest into Chill Out pool 7, BSP 0.
  Both logs agree the guest boarded Ghost e83a05cb (native row 233) and
  drove off (-116.033, 245.086, -15.702) to ~(-114.67, 245.91, -15.80)
  through tick 10710. On foot the host transferred 0→12 at tick 19933.
  With that foreground held, the guest used Chill Out teleporter 190→191
  within BSP 0. Both logs agree at tick 20640 on (-122.334, 237.737, -14.329),
  full health/shields, and report foregrounds 12/0 at tick 20700. This
  verifies authoritative movement from another BSP and client arrival.
  The subsequent Win64 build
  01baf2b427eb9a895a1a03708df578af345ca12ba0942751ef2639b6522c6404
  reuses the existing teleport sound and flash for a same-BSP correction
  matching both authored endpoints. Native feedback verification remains open.
  The live guest crouched through Chill Out's lower aisle and took stock
  portal 186→187. Both logs match at tick 38400 with host BSP 12 and guest
  BSP 0. The guest then walked the stage 6 connector to the Rat Race mouth
  at (-71.649, 166.605, -14.731), full health/shields at tick 46800.
  The guest then passed Rat Race, Timberland, Sidewinder, and the Blood
  Gulch connector with ordinary controls. Tick 88350 held full health and
  shields near Beaver Creek at (356.806, -36.444, -18.658). Next reach the
  Beaver Creek connector, then continue toward the Covenant field call,
  base return and bank. Route surveys remain in the live guest folder.
  Retained Chiron routes are in full-pools-peer-exit-guest/route.
  A fresh two-process private LAN on `7d25057b` and exact
  `fd7a49fa` / `868a8adf` used the normal Extraction host lobby,
  harness-assisted guest discovery and normal team/input controls.
  From the south hub start, Covenant took the east and north outer
  corridors, west doorway and stock west ladder, then used Deploy.
  The host issued the session stash and deployed pool 7/BSP 0;
  the guest displayed the corresponding notice. The guest jumped
  the raised Chill Out threshold, crouched through the lower aisle
  and used stock portal 186→187. The client rendered the green flash
  (`guest/window55340.bmp`); both logs agree at tick 14160 on
  (-111.353, 238.670, -14.731), with both players healthy. Audio was
  disabled. Both processes exited at the staging timeout before the
  field call. Receipt, inputs and logs:
  `build/regional-covenant-lan-fd7a-7d25`. Resume beyond portal 187
  toward the stage 6 connector in a longer-lived run.
- **Compact world.** The 919fbcce infantry round trip via Carousel's stock
  teleporter remains accepted. Spark isolated f5a4ca22's missing wall to
  authored winding. Separate d05638dd ramp and e55f3851 opacity builds
  passed Spark's compiled checks. Combined b5178c77 loaded normally in
  the isolated compact-native-diagnostics run, PID 37812 at capture.
  Reproduced the old Ice Fields collision stop at (928.481, 183.101, -15.650),
  yaw -92, pitch 0, BSP 11, OpenGL 800×600. The corrected wall now visibly
  occludes the exterior in screens/window16560.bmp near tick 4350. From the
  lower base the player walked around a visible boulder and reached the Ice
  Fields seam on the surveyed route in collision-readback/ice-fields-lower-route.json.
  Switches 21/20 passed on foot at ticks 24751/25300. Without a teleporter,
  the player then crossed 11→10→3 (25858/28746), descended the new Carousel
  ramp to (787.092, -21.746, -31.305), and walked uphill through 3→10
  (31201), then back to Ice Fields 10→11 (34320). The native log records
  the same Elite root e6a00431 throughout, with full health and shields on return.
  Broader visual review, Warthog crossings and the sealed pool merge remain open.
  A separate fixed-camera Win64 OpenGL 800×600 comparison at
  (928.481,183.101,-15.1), yaw -92, pitch 0, used Latest DEACA69B and exact
  caches f5a4ca22 and c5bb94da. Both still show the exterior at this view.
  BSP 11's sampled render/vertex-normal disagreements decreased from
  177/315 to 52/315. Disabling optional structure culling also left the
  wall absent on c5bb94da. The debug camera and BSP were positioned by
  the existing test cues, with the player outside the tested view.
  Evidence: build/ice-fields-opacity-c5bb94da/{f5a4ca22,c5bb94da}/window00360.bmp
  and c5bb94da-no-structure-culling/window00240.bmp. The verified c5bb94da
  mode receipt is 1c52f0c9. The independently hashed render readback is
  04173bc0. The comparison used Slayer without a mode receipt.

  A follow-up moved the live unit to the saved camera within foreground
  BSP 11. At tick 240 it stood at (928.474,183.096,-15.650) at full vitality
  and shields. From the same detached camera the wall was still absent
  with the unit now present in the frame. Evidence:
  build/ice-fields-occupied-view-c5bb94da/c5bb94da/window00360.bmp and
  debug.log. This was controlled placement. Ordinary first-person and
  known-opaque comparisons remain open, and this map stays private.
  Spark's compiled readback found wall surface 5283 is absent from all
  subcluster memberships on c5bb94da. Keep the authoring defect separate.

- **Split-screen camera fallback.** Win64 59F49869 on stock Blood Gulch
  50FE5240 ran with two local views. After the first view moved to the
  out-of-BSP bookmark at tick 91, both players were healthy through tick
  300 and the second view still drew the base and HUD. Capture and logs
  are in build/split-camera-leaf-59f49869-two-views. The focused compiled
  check covered per-window leaf fallback and invalidation on BSP, player
  and map changes. This was a scripted local smoke, with regional
  split-screen, VR and ordinary menu acceptance still open.
- **Reusable runtime diagnostics.** The private 2beae96a executable
  compiled, advertised playtest.regional_transition_log.v1 in discovery,
  and admitted b5178c77 from ordinary menus. The native transition log
  implementation preserves crossing validation. A focused compiled probe verified
  context fields, per-player throttling and immediate success output. Normal
  gameplay also emitted successful transfer records for both directions at
  both repaired seams in the compact-native-diagnostics log. Spark source
  0751058f resolved all six retained transfers in an exact map/log check.
  Its desktop compile passed. Live creator workflow acceptance remains open. The older BSP fixture is stale against
  current residency interfaces. The earlier denied discard of those two
  edited fixture files remains deferred. Both edits remain in the worktree.
- **Loose item recovered in LAN.** On 7709b08b/fd7a49fa the host picked up
  pooled pistol slot 1107, carried it 0→12 at tick 77767 and dropped it on
  death. During the BSP 0 respawn and return approach all 38 samples from
  ticks 80550–86190 show slot 1107 loose at (38.93, 36.41, -21.08). The
  host re-entered BSP 12 at tick 86224, received action 7 on 1107 at 87600
  and held the same pistol slot on the new body at 87750. This is native
  persistence across an unoccupied region. Physical cache eviction was
  not measured.
- **Other gameplay gates.** Destroy row 229 in private 4719a713 and return
  to the same wreck. Verify synchronized kills/objective credit on bf748855.
  Both hunts spawning and dealing damage are already recorded. The sealed
  bf748855 / 796c12cf pair remains available. Spark's matching hunt source
  records completion in the two gs_hunt_*_cleared globals and has no squad
  ready-group output. Use it for native kill and script-state checks. A
  ready-group-authored candidate is needed to accept gated evacuation.
  Windows candidate DB4C98A9 passed the focused host guidance harness: an
  authored signal reveals the call marker, notifies only its squad and clears
  on revocation. Native LAN validation and promotion are still open. Retain
  separate candidates until the compact vehicle route and merged pools pass.

No promotion or push occurred.

## Product Completion V2.1 Windows release

The prior Win64 `eecbbd645b46986dc23b11383a2a8c54d5fc95efca74668a4fea83e4ca21a035`
opened campaign and a normal-menu two-player Zombie Survival LAN match. The
local Ragdolls choice rendered in Gameplay settings. Earlier focused checks
below cover actual Flood get-up replication and third-person aim. The prior
executable is in Previous. The released MegaWorld map, mode receipt, Survivor
map and user configuration passed exact checksum readback after promotion.
The experimental camera inside Extraction exposed a clipped spawn view in an
isolated trial and is outside this release.

## Enhanced Zombie Apocalypse original pistol over LAN

Win64 f0b51b57 used Spark's exact MCC13 3de182c7 / ef1ce906
original-pistol pair on Easy through Firefight → Authored Encounter.
The OpenGL host and D3D11 guest played on a private loopback LAN. The
compiled HaloScript ran the match with the native runtime wave director off.

Both logs from that LAN session show both players dead at tick 870 of round
five, with one death each. The host used the ordinary pause-menu restart.
Round six reset the clock on both peers and started both players at full
vitality, zero deaths and 12 rounds loaded plus 84 in reserve. The successful
attempt used the longer floor lane and ordinary pistol fire, grenade and
movement input. Both peers
saw one then two original Standard Zombies and victory. Both objective
panels showed a team wave-clear score of 400, with both players alive.
The original pistol's first-wave shots spent native magazine rounds and
reduced the first actor's vitality. No diagnostic command created or
damaged any actor.

The existing actor comparison passed 251 snapshots and 114 actor pairs
with a maximum paired position difference of 0.196 world units and no
persistent divergence. All three shared actor identities moved, took
damage and died. One wave-two actor had no nonlethal damage sample before
its death on either peer. Receipts, comparisons and victory and score
captures are under build/zombie-enhanced-original-lan.

This covers the exact enhanced derivative. The legacy carrier-driven
baseline and authored resupply retain their own gates. The separate
kit-pistol playtest is recorded below.

On the exact original-pistol pair, Win64 f0b51b57 recorded ordinary
F melee. Both peers saw original zombie e2740002 alive at tick 360 and
dead at tick 375, with the player’s 12:84 rounds unchanged. Invader
read back pain2 in the compiled repaired Flood pain tag. The native
capture recorded pistol_melee_2 at frame 576480 and pain2 at 583200.
The device-bound 48 kHz mix peaked at 0.361 in the retained melee
excerpt. Both the WAV and readback are in D:/Spark Private Playtests.
Readback SHA-256 is 46e5952e19e7b7d7270a5a013298dae047f5e4d79c249115261c3b14bbc5581a.

## Enhanced Zombie Apocalypse with authored resupply

Win64 f0b51b57 tested Spark’s exact 4f916e2b / 710d7ada pair on two
independent local MCC co-op clients. Extra Enemies None retained the
one-then-two authored Standard zombies. The three named weapons were
hidden at start and appeared after the first wave. Both clients recorded
each original pistol pickup consumed once. Only the collecting player
rose from 83 to 191 total rounds. The guest also equipped the original
shotgun through ordinary Action. Restart Level restored both starting
profiles and hid the weapon placements. Exact private resupply readback
SHA-256 is 78c7db800a0cc3468048783886fbc394cbd3680844e8c599fff8e5765ce6db10.

A separate run of the same cache matched all three death samples at
ticks 360, 495 and 585. Both peers displayed Victory and score 400.
Ordinary post-Victory restart showed the initial wave and loadout again.
The victory, score and reset captures are beside the cache. Victory
readback SHA-256 is 81163a09b098cd281ff7d3a9567656c7c028b9c09652ed6e7d324d331576debf.

Forerunner independently verified defeat and restart on the same full
hash pair and Win64. The OpenGL host and D3D11 guest fought the first
Standard Zombie and then used ordinary frag grenades for a controlled
team wipe. Both logs reported both players dead at tick 2820, and both
screens showed Defeat. After the host's normal Restart Level, both
logs agreed at the new tick 150 on zero deaths, full health and shields,
84 total pistol rounds and two frag grenades per player. Logs, inputs
and captures are in `build/zombie-enhanced-resupply-defeat-lan`.

## Enhanced Zombie Apocalypse kit pistol over LAN

Win64 f0b51b57 ran the exact private Spark cache b482f817 / mode a9fc75d5
through native MCC campaign co-op on two independent local LAN processes.
The existing harness hosted and joined. Extra Enemies None kept the
map’s authored counts of one zombie followed by two, and the built-in
Firefight director stayed off. The host walked around the ramp and cleared
both waves with the stock pistol. The guest moved independently and saw
the same waves. All movement, firing and reloads used ordinary input.

Both clients saw native zombies e2740002, e28a0004 and e2890002 alive and
dead. The first dead samples matched at ticks 480, 1350 and 1680. Both
HUDs displayed Victory and both Mission Objectives showed team wave-clear
score 400. The private readback and six HUD captures are beside the map in
D:/Spark Private Playtests. Readback SHA-256 is 84f14796c9aa6d6c7affd8a0d6878d778581ddab806ba22a8bb19a042e000ef2.
The separate original-pistol map has its own two-peer evidence above.

Invader readback of the exact 3de182c7 and b482f817 compiled scenarios
found zero equipment, weapon and netgame-equipment placements, and one
starting profile in each. The ammunition restored on restart came from
that profile. Inter-wave resupply remains open on both handoffs. The
placement readback is in
`build/zombie-enhanced-original-lan/resupply-placement-readback.json`.

## Original Zombie Apocalypse native checks

An Invader comparison of Demo b38f3550 and shipped MCC 12649191 independently
confirmed that the three carrier tags and their three spawner weapon tags lost
the Demo's sniper ammunition collision reference. The standard carrier uses
the recovery animation graph. A separate shotgun-equipped Evolved variant is
absent, while the unarmed Evolved variant used by the existing spawner survives.
The absent variant's gameplay role is still unproven. The extracted comparison
confirmed tag differences and made no changes to either original cache. Invader
could not fully extract the original Demo scenario. Keep this separate from
prior native gameplay acceptance and from the independent collision control.

On master `2ea35f7eee`, private Windows LAN play opened the same `12649191`
MCC13 map through the Zombies menu with two peers. Their readback agreed on
519 live AI units, 371 moving units, 185 damaged units and 148 enemy deaths.
It also showed 180 shared living carrier exits and 32 recoveries from apparent
death. The strict snapshot check flagged 30 position differences, all on
unparented bodies already dead on both peers. Neither peer entered postgame
before the test timed out. Demo-equivalent infection and target choice remain
unverified because the original version-6 Demo cache cannot load in this
runtime. The previously accepted ten-minute round below still applies to its
pinned build. See `build/zombie-lan-verified-b6172c81/current-original-parity-round.json`.

Win64 `8f1adfb7` (master `c2187220b`) kept the private LAN server alive
when opening Game Type from Server Setup. Previously opening the rules
picker disposed the server and left Start Game unusable. Two local LAN
players entered the installed `12649191` MCC13 map through the menus with
the native PC vehicle roster and a ten-minute Slayer limit. They fought the
map's zombies with its authored weapons, took damage, died, and respawned.
Both entered native postgame at the timer and displayed the same death
totals (20 and 21). Shared samples covered 168 living carrier exits, 219
enemy deaths, and 25 recoveries after apparent death. Both clients opened
stereo output and converted all 852 audio permutations. Individual cues
and the separate version-6 Demo were outside this round.

Latest now uses that exact executable. The original map and its mode receipt
matched before and after promotion. Compact evidence is in
`build/zombie-lan-verified-b6172c81/original-fixed-round.json` and
`original-fixed-postgame.png`.


Latest Win64 3BC670B63399BA354F16FFB1B2B927275592E0E5D4EE6A742A88F00CC04C9EB5
includes the full Host Zombie Apocalypse focus outline (4a5bc9fa4).
Normal keyboard navigation showed the full label and all sides of the
highlight. Frame: build/zombies-menu-wide-3bc670b6/screens/window02105.bmp.
Previous is the carrier recovery runtime C339CC2D described below.

A private LAN trial on C339CC2D started the guest before completing the
host's map selection. The guest joined the provisional lobby, then the
switch to MCC cache 12649191 changed the negotiated version from 45 to 44
and disconnected it with version-too-old and an expired identity window.
Both copies stopped and scratch was retired. No remote gameplay was sampled.
Logs: build/zombie-lan-c339cc2d. Multiplayer carrier verification needs a
join after the final MCC lobby is ready.

The Win64 carrier-recovery release C339CC2D9B972FA4DBE7AD41FF45EE5FC7293D78D03D0DBF564B82A0B1E3E3F2
contains the validated AI rollover recovery from d6a19efa5. Its previous
build at promotion was 18E298F5. The two Zombie map/receipt pairs and the Be Native and MegaWorld
pairs matched their pre-release hashes.

The trace on native cache 12649191 found that clear-pose candidates were
rejected by an object in the sightline to the carrier center. For e36d00fc
the center-based search rejected twelve poses during fit and fifteen on the
outbound sightline to e2aa003b. e3730102 had the same counts with e29d002e.
The fallback excludes scenery only from the sightline checks for living AI
at a grounded rollover. It retains the full standing pill, carrier hull,
terrain and actor checks. Normal Zombies Play Solo on 12649191 and 05A4268A
reduced initial failures from fourteen to zero by tick 540. Both actors
traversed on foot and later lost vitality. Logs: build/zombie-seat-trace-543e410e,
build/zombie-seat-scenery-c339cc2d and build/zombie-seat-compare-c339cc2d.
The original Demo run, a full match and remote-peer play remain open.

On released Win64 18E298F5, ordinary Zombies Play Solo on Spark's comparison
cache 05A4268A reproduced blocked carrier exits. The first 540 ticks contained
14 placement failures and distinct living groups: dormant riders still in
their seats, and active, unparented actors at full vitality that stayed at
the same world coordinates. Private Win64 D5D00E32 tied three such actors
(e36d00fc, e3730102, e3750104) to failed exits on carriers e35700e6 and
e35900e8 at ticks 1, 29 and 27. A bounded floor fallback left those actors
stuck and was removed. The exit diagnostic retains the unit, carrier and
tick for native correlation. Preserve both exact cache variants. Logs:
build/zombie-seat-18e298f5 and build/zombie-seat-d5d00e32. Near-player damage
response and the original Demo comparison remain open.
The installed original-content MCC conversion 12649191 also produced 14
failures by tick 540 with the two matching unparented, stationary actor
handles e36d00fc and e3730102. e3750104 moved to ground on that cache.
See build/zombie-seat-original-18e298f5. The shared failure occurs in local
host simulation on both caches.

Windows Latest `eecbbd645b46986dc23b11383a2a8c54d5fc95efca74668a4fea83e4ca21a035`
loaded installed MCC13 `12649191` and Spark's collider candidate `05a4268a`
through the ordinary Survival menu. The map-authored vehicle preset placed
both Undead Demolishers in both runs, with their attached turrets. The
world pickup at (40.17, -75.32, 0.11) was the exact authored custom weapon.
Isolated checks of the existing weapon-selection code preserved the stock
Xbox fallback and explicit weapon-set remaps. Normal Slayer defaults and
the authored placement flags retain their prior values.

Both maps showed living seated Evolved actors. The opening sample through
tick 3600 did not capture an Alpha or Evolved live transition from seat
to foot. Spark's separate `7a0672ff` Hiding Marine diagnostic removed
the Marine from its spawn, and the separate Play Solo run saw Standard
riders leave through the native path. The installed-map and collider runs
used LAN, so this does not establish the effect of the Marine on release.
A finer native Play Solo trace on released `f9907675` resolved the Alpha
outcome. On exact `12649191`, the three automatic spawner sites produced
living on-foot Alpha actors by tick 2 and three new living actors by
tick 1804. Spark's exact `05a4268a` collider comparison showed the same
two waves by ticks 7 and 1813. Both used normal Survival menus and no
player fire. No sampled frame captured the same Alpha in a seat. The
result verifies automatic Alpha delivery in the converted maps. The
physical seat-to-foot transition and original Demo comparison remain open.

The same exact controls also showed a living, unparented Evolved variant
near the authored row-9 automatic spawner (86.29, -99.15, 6.28), by tick 2 on
`12649191` and by tick 7 on `05a4268a`. A second normal-menu launch on the
installed cache reproduced it by tick 2. Another living Evolved actor stayed
seated at the row-10 carrier. These samples establish on-foot Evolved
delivery at one automatic spawner and preserve the other as a separate
case. A normal-input run found the moving row-9 weapon on the ground at
(88.00, -169.46, 0.08), but the Survivor died while trying to leave the base.
The native debug file from the second installed-cache launch records the
physical transition. Carrier `e3530085` invoked grounded rollover at tick 1,
with up.z -0.026. Its exact riders `e36100f0`, `e36300f2` and `e36400f3`
were alive and on foot at tick 2. It also recorded all three Alpha exits at
tick 1 and the refreshed three at tick 1801, with the same refreshed riders
alive on foot by tick 1806. The run enabled existing rollover logging only.
Handheld pickup, firing and the original Demo comparison remain open.

The diagnostic's 30-second mixer captured the map music, Slayer and nearby
effects. Normal input collected and threw an authored grenade. These
checks do not establish original flame appearance or the complete audio mix.

A private Windows candidate
`b8430b21deedf845451022ff70114661cfb38cf6e1412e4648cef762e0bb74a6`
lets local-only games apply native tag-authored healing without the
multiplayer wire cap. Focused checks covered local and shared healing,
and Play Solo booted the exact installed map through normal menus. With
two local split-screen profiles on `12649191`, the first player collected
and threw an authored grenade. The second player's normalized vitality rose
from 1.00 to 166666.02 at tick 1350, matching the original tag's healing
amount. The thrower stayed at 1.00. This run used no remote client. A native
original Demo comparison and full original match remain open.

Latest Win64 `f99076756e2251cb57a2b917a7343e53d112557eda5e1667c2de52a3952fef5c`
uses the previously released runtime sources plus the `42fab1256` local
healing change. A second normal-menu split-screen run on exact `12649191`
reproduced the same heal at tick 1380. The stock Xbox fallback, CE and MCC
weapon selection, and local/shared healing decisions passed a focused
rule check. Only the executable was promoted. MegaWorld and Zombie maps,
mode receipts, and the installed configuration matched their pre-promotion
hashes. Previous holds `eecbbd64`.

## Private neighboring BSP rendering candidate

Win64 `f2e4d85ee1613d18ad6f010825c27241b61a8c844ddc2b23a0c292293309fe10`
opened the released MegaWorld ground preview `fcfe9d44` via normal menus
and spawned in its UNSC hub. The renderer can draw two already-resident
neighbors using their own lightmaps and a shared 4,096-surface cap. A
focused check exercised two neighbors, an invisible second neighbor,
allocation failure, mirror exclusion and low remaining budget. Native
junction visuals and matched frame times remain open.

## V2.1 private Forge and ragdoll candidate

The Win64 candidate `1df2ab6ce735d49eaf82aaad744582dcfe890f42fad1e446e10ed7e8b9a7071e`
built with the upstream HMV 16 validator and the revised ragdoll constraints.
The Windows-compatible portion of Chupathingy's validator tests passed,
including legacy round trips, new record validation and malformed inputs.
The native placement backend still refuses unsupported records as one batch.
Focused C checks passed for reversed knees, excess flexion, crossed and
coincident limb points, and separated limbs. Silent Cartographer launched
through its normal menu and ran the beach firefight with ragdolls enabled
and no runtime exception. Its original frame-time trace is diagnostic. A follow-up replay used
Win64 `f2e4d85e` and stock B30 `a6e2ae62` with the same saved settings and
normal movement, shots and grenades, first with the revised ragdolls on
and then off. Both began the input at tick 1230. In the 18-second
beach firefight window, capped frame times were 16.67 ms median in both
runs, 17.49/17.58 ms at the 95th percentile and 45.21/41.64 ms at the
99th (on/off). Both had 21 dead bipeds at tick 2205. The live combat
paths diverged slightly and the trace measures whole frames, so the
tail difference does not isolate solver cost. Custom rigs, contact during
full falls and solver performance at the current corpse budget remain
open. Latest retains the released build.

The existing engine profiler now records a separate `ragdoll_step` section
around awake-corpse updates, including collision gathering, both substeps,
pose reconstruction and the sleep decision. The Win64 candidate
`e64c7fbee` compiled successfully. Direct scope timing at the corpse cap,
custom skeleton acceptance and release validation remain open.

On exact stock CE609 Rat Race `03a483b5`, Forge Tools failed before the CE
name fix and opened afterward on Win64 `b7f811e0`. Normal Local Forge import
and save preserved a native spotlight record and its credited metadata.
Native HMV readback gave one `lifi` record at (16.669445, 0.421251, 0.123938)
and a byte-identical save `9240fb81`. The title and operation are local-only.
This checks the shared placement transaction, not every HMV 16 record kind.

Latest Win64 `963313f2` includes the CE name fix, bounded HMV reader, local
light fixtures and the right-side Forge Tools panel adapted from Chupathingy.
On the exact Rat Race fixture, normal menu input opened the panel with a
complete selection border and a clear reticle. The match tick advanced
while a held movement key left the editing player in place. The layout
page imported and saved the same `9240fb81` bytes. The match and original
profile data were untouched by installation. Previous is `f9907675`.
The Backquote control hid the reticle, ammo and vitals while preserving
the viewmodel and motion tracker in the private Win64 panel test.

Private Win64 `132534c8` compiled two speculative BSP previews in the
existing warm-slot budget. Each viewport's requests are considered before a
single load attempt. The focused check covered filling both slots, preserving
visible and ordinary warm entries, replacement throttling, failure suppression
and one-slot fallback. Actual multi-neighbor junction rendering and foreground
selection for split-screen terrain remain open. The existing
`scenario_illumination_at_point` is an unused constant-output placeholder.

## Imported Covenant Elite ragdoll in LAN

Win64 9fbcb622 and Spark Ice Fields cache 36d29660 / 6325113e supplied
the existing imported `elite_gs_player_covenant` biped e7e70673. The private
stage 8e01cd18 / a7925dad pins the eight existing Covenant starts to native
row 1189. Byte comparison limits changes to the starts and CRC, with zero
Invader CRC mismatches, protection flags or stubs. The test used the
untouched biped, model, animations and BSP collision.

A normal plasma grenade killed the D3D11 guest in BSP 11. Both peers first
sampled one death at tick 300 and agreed on the same respawn body e8bb00a6
by tick 930. The OpenGL host stayed in BSP 0 with ragdolls Off. The guest's
native `stand airborne-dead` clip transferred from frame 7 of 42 to an
18-body Jolt rig 10 ticks after death. The rig settled after 48 solver
ticks. After respawn, ordinary movement logged two local pushes against the
old body, which settled again. The host reported zero collision-reference
allocation failures. This covers the imported Elite in the guest's
foreground BSP. It leaves other rigs and regional corpse persistence open.

Exact scope, local pose readback and a settled frame are under
`build/ragdoll-imported-elite-1189-lan`.

## Chupathingy Jolt ragdolls

Win64 `e68b94702b66c5ea2d983b075eaddd0a33f5fa9abad38425f69258c676deecad`
shows Gameplay > Ragdolls Off by default. Switching to On saves
`game.ragdolls`. In normal Silent Cartographer `a6e2ae62` gameplay, six
14-body Grunt rigs took over from their death animations and came to rest.
The local Blood Gulch pair with the host Off and the guest On agreed on
native kills and deaths. The guest's 16-body multiplayer rigs came to rest
while the host stayed on classic poses. That pair used the existing
network test death trigger. Co-op, custom rigs and nonforeground regional
ragdolls are outside this check.

Evidence is in `build/ragdolls-{gameplay,beach,network-native}-e68b9470`.
Latest has the tested executable. Previous holds `54ace638`. Both released
mod maps, the campaign map and owner settings retained their checksums.

## Product Completion V3 — Live Machinima

The exact Win64 camera build `e15ab1455839a1426e6525132d35eb05efa41c9e5bd12c11891e09f7849ca81b`
loaded Zombie Apocalypse `12649191` through the ordinary Play Solo menu.
Keyboard controls drove the HUD-free native camera. The player remained
at (97.170,-159.023,-0.287) while the view reached (94.0,-159.8,0.6).
After parking, the player moved to (98.271,-158.463,-0.287) while the view
held. The saved private bookmark was recalled after moving the camera again.
When a second local process connected, before its player joined, the host's
camera returned to the player (render samples at ticks 2280 and 2310).
The earlier private candidate also rendered voluntary exit with the classic
weapon and reticle and saved a rolled pose and a widened 90-degree FOV.
Existing map-script restrictions on bookmark access passed focused checks.

Live flight reuses native director and collision controls and adapts easing
from thelinkin3000's SlipstreamCE `75dd78a44c53` under AGPL-3.0-or-later.
The isolated Windows delivery excludes the pending two-neighbor work.
Promoted the exact tested executable to Latest. Previous is `963313f2`.
The installed MegaWorld ground preview, Zombie Apocalypse and saved
configuration matched their prior hashes.
Controller chords, separate simultaneous devices, campaign-native acceptance,
regional camera ownership, HREC tracks and the Theater player remain open.

Win64 `97a90a99b416319c1cbdb13b1ab4dbe66175efc05f1b0ae6c6eb1ff0a93a9f96`
captured its private Machinima view during an ordinary Zombie Apocalypse
Play Solo session with Record My Games enabled. The HREC retained its
ordinary player and object tracks. It also held 360 consecutive camera
samples at ticks 198–557 and a stop at 558. The captured up vector changed
with roll and the projection changed with the lens input. Leave Game
closed the recording. The public filter removed both kinds of camera record
and preserved neighboring game records. Its injected-fault control failed
when the filter was deliberately removed.

The existing local browser viewer opened the actual native HREC, selected
Machinima, scrubbed, stepped backward and forward by one frame, advanced
nine ticks over 1.2 seconds at quarter speed, and downloaded a 282208-byte
WebM through Record video. The custom Zombie map displayed via the viewer's
collision-wall fallback. Native Theater, native campaign recording and
full native map presentation in playback remain open. Promoted the
validated native writer to Latest with Previous `e15ab145`. Installed maps
and configuration matched their prior hashes.

### Regional live camera

Win64 `552fb6e56ff59ff2d7971c8aed99ab8684e64c4568014b761799888e206063ca`
opened the installed MegaWorld `fcfe9d44` / receipt `d7c07e86` through Extraction
Play Solo. Native flight crossed from BSP 0 to 12 and back with the player
stationary in BSP 0. With collision on, descent in BSP 12 stopped at Z -20.9.
The separate normal-menu run verified bookmark recall, character movement
under a parked view, and exit to first person. Evidence is in the
`build/regional-machinima-{native,crossing}-552fb6e5` folders.
Latest also includes the verified rebindable HUD toggle. Previous holds
`deaca69b`, and the map, receipt and settings hashes stayed the same.
Native regional recording review remains unavailable.

### Live camera in a hosted LAN game

Win64 `b6172c81f84c6d705a4c2a7c1380c39e9a0d68403fac9efed907e9d06988d264`
loaded original Zombie Apocalypse `12649191` through Multiplayer > Create
Game > LAN. The host flew from X 94.6 to 97.3 and returned to the view of
the stationary player. Focused host policy checks covered default access for
a solo host, explicit authorization with guests, and refusal for public
lobbies and guests. Evidence is in `build/zombie-lan-verified-b6172c81`.
Latest carries the tested runtime. Previous holds `552fb6e5`. Maps, receipts
and owner settings retained their checksums.

### Live camera as a guest

Win64 `54ace63814d71d80c79da3101dca55daf728bfaabc0fbe83cee937fbead600ff`
removed the hosting requirement for live camera controls. A joined Blood Gulch
LAN client flew with Alt+M, moved its character with the camera parked after
Alt+C, and returned to first person while host ticks advanced and the host
view stayed independent. Private evidence is in
`build/guest-camera-native-54ace638`. Public online gameplay was not separately
tested. Latest carries the exact tested runtime and Previous holds `b6172c81`.

### Free-camera speed and wall traversal

Win64 Latest `bc417dbd` verified Alt+M flight in stock Chill Out with
Path Tracing and FSR Quality at 2560×1080 on RTX 4070 Ti. Matched one-second
flights covered 4.75 units at normal speed, 11.48 after four up notches,
4.69 after four down notches, and 13.78 holding Shift. Releasing Shift
restored 4.74. Alt+X collision stopped the boosted flight after 6.62 units.
With collision off, the same input flew 13.93 units. Frame times during the
session had a 19.25 ms 95th percentile and one frame above 25 ms, a 152 ms
spike between test segments. Saved poses, hashes and frame times are in
`build/machinima-flight-qa/path`. Previous holds `85d8da5f`.

## Native camera review

Win64 `ff104636916a076663a558e2094ccdc9582a547aff8d5b25e0b62d49c6b633b7`
loaded the installed Zombie Apocalypse map through the normal Play Solo
menus. Native review skipped a recent film with no camera frames and found
the completed private run for map SHA-256 `126491917a68c50e14a9465a8b066c40f56a9cd3eb933b66f5ee188f36ebedb1`.
It rendered the first and last camera poses with stock geometry and no
first-person weapon overlay. The native controls stepped from frame 240 to
239 and back, sought to the first frame, and played at quarter speed to
frame 16. Simulation ticks resumed after exiting review. The test log and
rendered frames are under `build/machinima-native/native-review-release`.
The installed executable matches the tested hash. Previous holds `97a90a99`,
and the ground Extraction map, its mode receipt, the Zombie map and
configuration match the pre-promotion hashes. This review plays camera
motion over the current native scene. Native match replay remains open.

## Main-menu emblem and installed MegaWorld check

Win64 `4ed9dcfee28458e8cb36a5e193b4f888a8be3c89d769946d978a33581cf5cdd2`
renders the existing Forerunner emblem beside the wordmark below the original
Halo logo. The checked native window showed the selection outline and tagline.
The same executable, launched from Latest with isolated profiles, opened
`fcfe9d44` from the normal Extraction menus and spawned in the UNSC hub.
Previous holds `ff104636`. The released map, its mode receipt, Apocalypse,
and the installed configuration retained their hashes. Evidence is under
`build/megaworld-ground-preview/latest-v3-emblem-installed`.

## MegaWorld menu and regional death camera

Win64 `ab43d580f0ea7d37937843dfb1344712b3167c667ec66201bf65857f3c283b98`
launched the released `fcfe9d44` map through both Extraction > Play Solo and
Extraction > Choose Map & Host from Latest. The native map identity matched,
and each route spawned a healthy UNSC player in the Extraction hub. The LAN
check used the full installed map catalog. With only the CE cache available,
Play Solo showed Be Native in the campaign chooser. These runs are under
`build/megaworld-ground-preview/v3-latest-{solo,lan,ce-fallback}`.

On a private LAN match with the same executable and retained combat variant
`bf748855`, native Flood killed the deployed UNSC host. The camera stayed
near the body through the full countdown and the player respawned at the UNSC
hub. The Covenant guest stayed healthy at their own hub with an independent
camera. The failed operation settled and displayed the redeploy prompt. This
test covers a regional death and settlement, with durable gear and concurrent
combat in multiple regions still open. Logs are in the `v3-death-fixed-host`
and `v3-death-fixed-guest` runs under
`build/regional-native-trial/megaworld-hunt-bf748855`.

## Regional drop persistence

On the installed MegaWorld map `fcfe9d44`, a private Win64 run `370bae30`
used Play Solo and normal movement through the Infinity entrance. A grenade
death in BSP 12 dropped assault rifle 927. The player respawned in BSP 0 at
tick 16980. The same ground item was still present at tick 21450, over two
minutes later. The return to BSP 12 at tick 21600 raised the player's rifle
ammo from 240 to 600 and consumed the ground item. The plasma cannon from
the same death stopped appearing at tick 17400. Its drop ownership is open.

The component check covers valid regional ownership, rejected and retried
spatial registration, recycled handles, and preserving the remaining
lifetime of parked gear. Native evidence is under
`build/megaworld-ground-preview/v3-loot-native`. The promoted build `6fa0c1e3`
retains the existing projectile activation rule and passed a native map-launch
smoke before promotion. Destroyed and transported vehicles and independent
guest loot recovery have separate acceptance gates.

### Carried drops after crossing

The retained MegaWorld fixture `fcfe9d44` reproduced the lost cannon with a
parked-and-restored BSP 0 pickup followed by a carry into BSP 12. Probe
`159a5bc2` logged the cannon leaving the inventory with no live BSP and a
stale recorded BSP 0. Probe `94957bed` used the same fixture and showed both
the rifle and cannon assigned to BSP 12 at release. The cannon settled,
then was still present at tick 1530 after the respawn in BSP 0. Probe logs
are under `build/megaworld-ground-preview/v3-drop-stale-{base,fixed}`.

Release `2757225e` used the same map with ordinary input from Play Solo. After
a BSP 0→12→0 trip, the player acquired stock cannon 953, carried it into BSP
12, and died there. Cannon 953 was still on the ground at tick 14550 after
the return to BSP 12. Its remaining active lifetime expired during the
pickup approach. Same-item re-equipping and multiplayer recovery remain open.
The exact release run is in `build/megaworld-ground-preview/v3-drop-natural`.

## Native camera review controls

Win64 `45bb9869953e96e84138cfe88188e0b3c2b2867f51edaa954928be86773e0153`
opened Camera Review from the ordinary Solo pause menu on Zombie Apocalypse.
The match made a 204-frame camera take and finished it through Leave Game.
The next Solo session opened that take, scrubbed to frame 114, switched to
the older 240-frame take and then back to the new one. The controller D-pad
stepped to frame 2 and selected half speed. The panel hid for a clean view,
and the mouse Close action restored gameplay and resumed simulation ticks.
The private fixture and native logs are under
`build/machinima-native/theater-controls-native`. Playback still uses the
loaded scene for camera review. Historical actors and effects require match
replay.

### Regional private Camera Review

On the retained MegaWorld preview `fcfe9d44` with mode `d7c07e86`, the
normal free camera flew BSP 0 to 12 with the player stationary in BSP 0.
Leaving through the native menu completed HREC `e6de4709` with 2,020
poses and one private BSP record per pose. The first review run reached
BSP 12 with an invalid leaf because visibility still used the live eye.
Win64 `bb5a2932` applied the recorded view to both visibility and drawing.
It reopened the exact take, sought to BSP 12 at leaf 2/cluster 0, sought
back to BSP 0 and returned control with the player still in BSP 0.
The live match stayed paused during review. Existing HREC camera records
remain readable. Thirty-three focused privacy and camera checks passed.
Evidence is under `build/regional-camera-review-final` and
`build/regional-camera-review-verified`.

## Product Completion V2 Windows checkpoint

- Win64 `63e69238ddb4ec1f590c24a30fa20a0cf0b389fbe82813b30c5f3518ec96e1d8`
  hosted Zombie Apocalypse through the normal LAN menu on exact MCC13
  `126491917a68c50e14a9465a8b066c40f56a9cd3eb933b66f5ee188f36ebedb1`.
  Two observed Flood recoveries from feigned death matched on host and guest.
  A late-joining third machine received matching common actor movement,
  vitality, seating and deaths. The baseline showed a recovered Flood alive
  on the host while both guests still rendered its corpse. See
  `build/zombie-survival-sync/fixed-actor-comparison.json` and
  `fixed-late-actor-comparison.json`. Original Demo fidelity and online
  Survival remain separate acceptance gates.
- The same Win64 candidate launched the released MegaWorld ground preview
  `fcfe9d449aed9683421e22ed80c412e74ebb05fdcb121ae988b13b3ea5e7f01f`
  from the normal Offline Extraction menu. Ordinary controls confirmed UNSC
  deployment, firing and an authored Plasma Pistol pickup. The revised neighbor
  rendering still needs a rendered cross-BSP seam check, a vehicle crossing and
  independent multiplayer occupancy. Latest retains the existing released pair.
- Private Win64
  `ec2bf1438219b2faf5cb4cb3ad6da95eb667d22a0e573c545e39993233ec48ad`
  exposed distance, shoulder and height in Camera & Viewmodels. The settings
  saved at 800×600. Ordinary controls in Silent Cartographer verified firing
  with the adjusted reticle. The existing camera mode restrictions remain.

## Windows solo Extraction

### Solo Blood Gulch transport replay

On Win64 `c289a2ecfe5a7960ef3bb52fa7440ebca423687266f793a8aa47467620e47ef2`,
the normal Extraction → Play Solo menu loaded CE609 Be Native `d113e9db`,
whose native BSP is `levels\test\bloodgulch\bloodgulch`. Normal movement
and E deployed and entered Pelican side seat 4. After powered flight the
native contact solver reported ground, landed and rest at (78.154, -124.854,
1.588), with zero measured motion. The Marine moved from seat 2 at tick 2640
to the field alive at tick 2670. The player exited on E after tick 3510 and
the AI pilot lifted off at tick 3540. No debug movement or seat changes were
used. Repeated insertion, Spirit and multiplayer acceptance remain open.

An earlier run on the installed executable suffered one native grenade death,
respawned as a Cyborg, and moved on both axes using W+A and S+D afterward.
The reported Grunt respawn was not reproduced on this exact cache.

The installed Win64 executable SHA-256 is
`cf6a00e01c2a7f586c2c39e3852961e0d0a9caa9c6ea2f21a148de16cf4917dd`.
Normal menu input created a local profile, opened Extraction → Play Solo,
selected Be Native [CE], and launched the unchanged Black Echo cache at
`d113e9dbec1bae9554e7d4df3843ecc2bb6d40b4ee2c7cdf5f81831fc7b29b09`.
The native hub admitted the local player with OpenCE protocol selected,
Delta and public discovery off, and the saved host Firefight setting on.
The deployed binary retains the prior recovery build as
`halo.before-solo-menu.exe`. 18 focused menu checks passed.

A follow-up through the same installed executable and map used ordinary walking,
mouse aim and E with passive native logging. At (40.308, -110.355, 1.441), E
activated the authored deployment control and issued the local starter kit.
Walking to (53.625, -103.680, 0.025) showed the Pelican side-seat prompt.
E boarded, the occupied Pelican flew the field insertion, and E disembarked
at (77.740, -125.738, 0.518) at full health. No forced placement or seating
was used. The low blue deployment control was difficult to see from spawn.
Covenant insertion, field combat and objectives, evacuation, banking and private
LAN guest persistence remain open on this build.

A subsequent Windows candidate
(`9bfaac5c26f123cba3401c50fdb85adc7d6f754453d4c1eb6c97fc67e880b866`)
used the same map and disposable local profile. Clicking the difficulty OK
button on the previous-good executable and the first candidate attempted to
read the world snapshot after confirmation. The fixed button reached the hub
without that read, and both scratch save files remained byte-identical. The
fixture slot was empty, so this comparison does not establish recovery from
a populated checkpoint or durable banking. Twelve focused menu checks passed.

On the fixed candidate, normal movement and E activated the hub control,
displayed the new boarding guidance, entered the native Pelican side seat,
received the landing cue, and disembarked at (77.740, -125.738, 0.518) with
full health. The direct approach met the parked Pelican near (56.8, -99.9).
An on-foot eastern detour reached (59.373, -94.567, 0.432) and
(61.668, -86.158, 0.314); turning west met the Spirit at
(59.493, -85.117, 0.093). Facility objectives were not reached on this run.
The installed map and executable hashes were unchanged.

The native pause panel on the same pinned map rendered the entire opening
objective over three lines at 900 × 675 with Windows candidate
`e846c57912cbbcd3aa5feabda89381b01bc6eb7f65abc73e90c402e19908b4b1`.
The stock inherited pause panel had clipped the sentence after “Disembark.”
The map’s original text and HUD art were untouched. The screenshot is under
`build/windows64/screenshots/black-echo-objective-wrapped.png`. Two existing
text-fit checks passed; other display modes and the oversized authored HUD
art remain separate acceptance checks.

## Windows playtest recovery

The Windows x64 testing executable at `build/windows64/halo.exe` used SHA-256
`35b85de487e621b8f353f203ce845133e61164678e034c9ae2307dfbaa9169f1`.
The exact delivered executable was retained as `halo.before-menu-repair.exe`.
Both it and the earlier XR baseline reproduced missing Vulkan menu artwork.
The GL-only readiness gates blocked PNG artwork and the font atlas before either
could reach Vulkan. Valid CE scenarios in the main maps folder had also reached
the misplaced-cache dialog before the menu could open.

Visible Win64 menus exercised using native input and disposable saves loaded stock
A10 and Blood Gulch, spawned in the staged Zombie Apocalypse and fourteen-region
MegaWorld maps, and started wave 1 on stock B40 with the OpenCE protocol selected.
The installed executable listed and loaded the unchanged Black Echo CE609 cache
(`d113e9dbec1bae9554e7d4df3843ecc2bb6d40b4ee2c7cdf5f81831fc7b29b09`) under
a disposable new filename in `maps` and reached its native Extraction hub with
Delta disabled. The map picker issued no startup warning. 81 focused checks passed.
The retained runtime data, maps, previous binaries and user saves were preserved.
The test does not cover LAN guest stash ownership, a complete Black Echo run,
physical terminal and boarding acceptance, or consumption of Spark's new export
mode receipt. Monitor grab compiled and existing Forge regressions passed without
a full native placement session.

Staged Win64 inventory, rehashed on 25 November. The installed executable is
`cf6a00e01c2a7f586c2c39e3852961e0d0a9caa9c6ea2f21a148de16cf4917dd`.

| Menu/playtest | Staged file and SHA-256 | Last applicable native result |
|---|---|---|
| Extraction | `maps_ce/be_native.map` · `d113e9dbec1bae9554e7d4df3843ecc2bb6d40b4ee2c7cdf5f81831fc7b29b09` | Installed executable, local profile, normal menus through ground deployment, UNSC boarding and field egress. |
| Zombies | `mcc_maps/fonzie's zombie apocalypse.map` · `126491917a68c50e14a9465a8b066c40f56a9cd3eb933b66f5ee188f36ebedb1` | Installed executable, Internet play off, normal Zombies menu through local Slayer lobby and armed spawn. Survival completion was outside this smoke. |
| MegaWorld | `mcc_maps/gsmegaroad.map` · `71fc164876cafcece4de49c2b0563c79c6f772abfff308c7dc61d5a411b79e2b` | Fourteen-region baseline. Native menu spawn on the earlier recovery executable. Private later-region tests use separate maps. |
| Firefight | `maps/b40.map` · `0a7b26d6d828e7b773d36d9d5c798b9bf4b143332301a0c0e7a3d685782eab48` | Stock-map wave 1 via the earlier recovery executable and OpenCE protocol; no authored evacuation on B40. |

Repeat the applicable visible Windows menu and basic gameplay checks before
updating the testing installation at each major checkpoint and every ten
meaningful local commits. Keep the previous tested binary and map available.


15 November 2026. Source inspection, compilation, automated native simulation,
rendered gameplay, human play and cross-platform acceptance are distinct here.
Bounded native multiplayer, rendering and read-only Spark discovery are verified;
full gameplay, Firefight, Extraction, VR, editing and MegaWorld acceptance remain open.

The owner's later Development & Verification Directive now authorizes focused
compilation/automated tests and targeted isolated native smoke/synchronization
checks. Earlier source-only entries remain unverified until actual results are
recorded. Full gameplay, stress, VR hardware, MegaWorld and release acceptance
remain separate final-phase gates. Current work prioritizes native operations
gameplay, authoritative gear, revival and co-op stability.

15 November, exact Spark candidate and transport source (base `71b761be02`):
Spark revision `ac3f1440fad9d7a854f1627202efeb481b2b996c` records CE609 candidate
`08389ed43814960ddfdfcb401746f277f6a038e2e413e2a26ac8339703cec514` (106,368,008B).
Existing Invader tools reproduce it exactly inside Forerunner, including Spark's
Flood-start correction and three-second defense preparation. Independent scenario
and recovered-HSC SHA-256 match Spark's `032e9462...`/`93fe5527...` readbacks.
`build/spark-black-echo-native/provenance.json` retains exact inputs and hashes.

PASS: `build/native-spark-black-echo/result.json` verifies two bound Delta accounts
starting with fresh private gear records, actual spawning/equipment, control-driven
deployment, AI combat, Marine navigation/rescue, native technology pickup, optional
Flood containment, defense, both native ten-second activations and physical hub
returns, durable banking and the authored settlement/completion callback. Fresh
processes redeploy the same four unique serialized saved items, with both native
views reading equipment. The unchanged comparators pass: 139 player seconds,
AI damage/state comparisons and 144 item snapshots; all 12 new host items appear
on the client, zero item mismatches, no native exception. Native starter-ammo
pickups can change live ammunition after grant; saved item records match exactly.
No console objective setters or forced mission success. Original identity files
are unchanged; runtime/map copies and private invites are removed. Six lossless
PNGs remain; 191,694,906B of BMP scratch and 143,509,738B of build-input scratch
were removed. The existing owned regression cache and exact Spark candidate remain.

FAILURES: no engine/gameplay failure in that operation. Setup initially asserted
a guessed SDK particle-tag count and then assumed MP globals were absent; both
assumptions were rejected before mutation. Native CE extraction already supplied
valid globals/particle sources, and the native rebuild reproduced the known
`91151b1a...` baseline before applying Spark's two edits. No speculative engine
patch was made for setup assumptions. A transient diagnostic script variable
error affected its summary print only, not successful dependency readback.

UNVERIFIED: human acceptance, rescue-failure/alternate branches, revival in this
session, repeated mission objectives after redeployment, faction UI/bipeds,
dropship insertion/boarding/flight/cinematics, independent squads and other targets.
This candidate derives from the earlier owned fixture through Spark's actual
native editing/build workflow; it is not the complete expanded Black Echo vision.
Its native vehicle and vehicle-palette counts are both zero.

Transport implementation then adds optional native named-vehicle boarding to
`extraction.c`, reusing the existing run, gear escrow and native callback. No
packet/save-format change. MSVC passes 89 connected Extraction/gear/medical and
transport workflows, including both native factions, invalid/duplicate bindings,
bad seats, stale handles, wrong/missing faction transports, destroyed ships,
disembarkation, changed allegiance/replaced ships, in-flight/local coordinates,
cinematic delay and exactly-once recovery. Removing the cinematic gate is detected.
Windows64 passes (`build/native-dropship-build.log`), SHA-256
`f77c5958dadef144165780d75090519df0787573de9d77e960028b19af96aada`.
The actual Spark operation above used the prior native-tested `1fcc7563...` binary;
do not claim that it exercised these new aircraft gates. No actual dropship
gameplay acceptance, new renderer or replacement test framework is claimed.

15 November, native co-op allegiance handoff (base `1b5bbaaa67`):
`network_objects.c` uses the existing reliable object description for changed
native teams, including the same salted handle; replay now applies that field.
`players.c::network_player_reconcile_coop_team` requires matching full owner/body
links and a native campaign team. Attachment and native `actors.c` team/attach
callers use the same reconciliation. Classic MP assignment remains separate.
The existing replica harness passes 76 replica/allegiance cases, related focused
inventory/drop cases and three controls restoring the original send/replay/attach
defects. Incremental Windows64 passes (`build/native-allegiance-build.log`),
executable SHA-256 `1fcc7563e10c713cdf36d77fed9be494b3970b912f83267f4b4e6cb9e60e5f7a`.

`build/native-delta-allegiance-rejoin/result.json` verifies actual native player
and unit teams on both peers after ordinary host HaloScript `ai_attach` and
`ai_set_team` commands: network slots 0/1 are Covenant/Human at tick 300, then
Human/Covenant at 360. The guest disconnects/rejoins the same host; the host's
body/allegiance survive, the new guest initially has the ordinary player team,
native reassignment matches on both peers at 1290 and both return to player
team at 1380. Three bound account proofs cover the two distinct accounts and
rejoin. No native exception; original identity hashes unchanged; owned runtime,
copied credentials, map staging and invite removed. Compact evidence remains.
The unchanged player comparator passes the first leg. The reconnect leg has no
player divergences but is shorter than its 10-second acceptance window; do not
call that a movement-comparison pass. Item comparisons pass on both legs (13/7
snapshots, zero mismatches). `build/native-delta-allegiance` retains the initial
driver failure: it incorrectly equated HaloScript list order with network slots;
host/client actually agreed on the reversed assignment. No engine patch was
needed for that driver correction. This smoke does not prove combat allegiance,
revival/radio policy, persistent faction selection, distinct biped/loadout assets,
dropship missions, independent squads, other platforms or mixed-version peers.

15 November, authenticated native death/loot/bank (base `f9b6d8dc5f`):
`build/native-delta-death-loot` uses normal controller grenade inputs and observes
real death, loss, hub respawn/new deployment and survivor pickup. Its input driver
initially mistakes an unparented holstered weapon for a ground item, then the
bounded run stops before the second bank. Player/AI comparison passes, but the
unchanged item checker fails: at tick 360, held technology item 5 appears 100.2
world units apart because the old log prints scene parent NONE for both copies
and compares their meaningless stowed positions. This is retained failure evidence.

`network_test.c::network_test_item_holder` now reads the actual native inventory
for holstered weapons, requiring attached/nonworld state, matching player ownership
and a unique carrier. A readied weapon without its scene attachment remains unheld;
ground items, stale full-owner handles and ambiguous claims are not normalized away.
No gameplay state, comparison tolerance, packet or protocol version changes.
The existing replica harness passes 35 related cases including nine holder cases;
old-parent-only and hidden-readied-orphan fault controls both fail as required.
Incremental Windows64 passes (`build/native-item-holder-build.log`), executable
SHA-256 `ebe2064750c43173b3126c18b44e3215e833a3cc304b6259743a5ad5af09ef65`.

`build/native-delta-death-bank/result.json` then verifies two distinct bound Delta
accounts through controller-caused death at tick 1110, authored hub respawn at
1200, explicit new deployment and survivor ownership of the original dropped
object at 1530. The original failed run is lost; both new/current runs physically
activate extraction, return, bank and wake the native settled-survivor callback.
The original technology item's saved ID occurs once under the survivor's different
account and nowhere in the former owner's bank. Fresh engine processes reserve the
same four unique serialized item records; both native views show both equipped
living players with matching ammo after the grants. Comparison passes unchanged:
103 player seconds, 108 actor snapshots/510 unit comparisons, 107 item snapshots,
zero item mismatches, 17/19 new host items sampled; no native exception. Original
identity files remain unchanged. Runtime/map copies and 595.3 MiB of BMP scratch
from both runs are removed, retaining six exact PNGs and compact logs/records.
This seeds previously banked disposable fixture records and uses a bankable empty
technology weapon placeholder. It does not certify fresh Spark quest collection,
revival, opposing PvPvE/factions, broad crash recovery or other platforms/VR.

15 November, Extraction live rejoin (base `37bdd12f3a`):
`build/native-delta-live-reconnect` proves hub-disconnect bank preservation and
authenticated live rejoin, but its movement driver is blocked by the host's body.
Moving the host aside in `build/native-delta-live-return` exposes the actual
first-life spawn defect: the returning client appears beside the field host at
y=-91, away from the authored hub/terminal at y=-87.472. Death/wipe hub handling
already exists; the first-spawn path was still applying campaign relocation.
`players.c` now retains authored Extraction starts and exempts an admitted hub
from teammate-room waiting, while preserving intro/cinematic and ordinary campaign
gates. The added behavior case in existing `tools/test_death_timing.py` fails on
the old helper. The repaired suite passes its 15–1,000 FPS timing/camera/respawn
checks plus hub/campaign/cinematic policy. Incremental Windows64 passes
(`build/native-hub-rejoin-build.log`), executable SHA-256
`17828536829ce3f42731b8c926da674e8700c834e6f25f5f09bf67b9dfa0bab1`.

`build/native-delta-hub-reconnect/result.json` passes the real two-account live
continuation with previously banked native records copied into disposable saves.
The same host advances from tick 210 to 1950 without restart: hub departure keeps
both records byte-identical; rejoin places the client at 48.845,-87.472,0.078 while
the host remains at 48.444,-91.270,0.426; deployment preserves the saved pair's
item bytes; departing while deployed settles phase idle/counts 0/0/0/outcome lost;
a third signed-in connection grants no refund and preserves the host's stash.
There are three fresh bound test-account proofs, two equipped living players in
both final native views, no native halt, and unchanged original identity files.
Owned processes/runtime/map copies are disposed. This is live reconnect/loss and
authored-start verification, not a new escape/bank run, true-death proof, Spark map
acceptance, Linux/VR verification or a general reconnect certification.

15 November, authenticated host ownership (base `25767db94e`): original
`extraction_owner` selects a local-profile stash even for a verified Delta host,
while that same account joining remotely selects an account stash. The connected
real-code reproduction fails before the fix. Delta hosts now use the same bound
account lookup as remote players, and missing/unbound proofs cannot fall back to
profile ownership. Offline/local profile records retain their existing owner.
All 77 connected Extraction cases pass, including host/account identity,
unbound-host refusal and host recovery followed by remote redeployment with the
exact same recovered item ID. Existing refund, pending-death, transfer, survival,
medical and completion cases pass unchanged. Windows64 builds incrementally
(`build/native-account-owner-build.log`), SHA-256
`9543508eced47d7237d69310915f4f78344b248b83686c7e2cafe82ba9e6b17b`.
The identity proof/transport is a fixture boundary here. Read-only installed
Chupathingy metadata confirms existing device key/certificate files and original
runtime account/Steam-link log entries; no private contents were printed or
credentials copied. Actual authenticated Delta banking/restart remains open.

15 November, actual Delta deployment and NPC ownership (base `839a1a7962`):
`build/native-delta-two-account-linked` enrolls the owner's confirmed ForerunnerTest
device through the inherited service and joins the original authorized account by
private native invite. Host readback has two distinct verified bound player cards.
Each process has its own saves and local handoff secret; no account IDs, issuer
roots or identity safeguards are substituted. Original identity-file hashes remain
unchanged. Copied original credentials, invites and runtime/map payloads are removed;
the new account's recovery material remains in owner-only ignored storage. No Steam
token is copied or second Steam linkage claimed.

`build/native-delta-extraction` then reproduces a real deployment refusal despite
successful authentication. `distributed_host_tick` populates the player-machine
lookup from remote clients only; the old Extraction fixture incorrectly supplied
a host entry. The corrected boundary reproduces that refusal. The host now uses
`player->network_player_data.machine_index` while remote players retain their
distributed lookup; both still require `identity.bound`. All 77 connected cases
pass, including a nonzero host machine/controller, unbound refusal and role changes.
Windows64 incremental build: `build/native-host-machine-build.log`, executable
SHA-256 `b31e104f53c9e128a13e71f19cdc80a75454c602a405af6d46254f693db95822`.

`build/native-delta-extraction-membership` reaches authored combat/rescue/technology/
Flood/defense and banks the host's pair, but the input driver fails to complete the
second player's control interaction. Its unchanged player/AI/item comparisons pass;
it is not a complete multiplayer banking pass. The next ordinary-controller run,
`build/native-delta-extraction-inputs`, physically returns and banks both players,
wakes the settled-survivor HaloScript callback, then stops/restarts both processes
and deploys the same four unique item records. Each native owner record goes from
generation 4 idle 2/0/0 to generation 6 deployed 0/2/0, with identical serialized
item identities/cache/quantities. Unchanged comparisons pass: 100 item snapshots,
zero items out of step, all 14 new host items observed; player/AI checks pass and
no native exception occurs. Its final grant precedes the last periodic equipment
sample, so final client equipment readback is a separate continuation, not inferred
from the record bytes. Actual death/reconnect/power-loss, faction dropships and the
Spark-authored mission remain separate acceptance gates.

`build/native-delta-extraction-readback` closes that sampling gap: after banking
both accounts and restarting both processes, the driver waits three additional
native seconds after both saved grants. Both clients then observe both living
players carrying the same redeployed weapon types and matching ammo. The four
unique saved item records remain byte-identical in reservations; neither owner
retains another stash/escrow copy. This run also observes a refused host confirmation
write: existing revoke/refund/retry succeeds, ending at host generation 8 / client
6 instead of 6/6. No identity fallback or second reward is used. Native pickup of
dropped starter ammo can increase carried ammo after the grant; it does not change
the serialized reserved quantities, and byte-identical live ammo is not claimed.
Player/AI/item comparisons pass unchanged: 127 item snapshots, zero out of step,
all 12 new host items observed, no native exception. Original account files remain
unchanged and disposable runtimes/maps are removed. This proves the bounded real
Delta bank/process-restart/redeployment path; it does not certify arbitrary I/O
failures, live reconnect/true-death recovery, all Extraction gameplay or Spark's map.

The larger encounter's NPC ownership repair suppresses autonomous replica NPC
weapon drops and reuses `distributed_client_release_item` for validated host world
states, restricted to dead tracked nonplayer bipeds. Native player-owned equipment,
living NPCs, vehicles, local-only objects and hosts retain their existing behavior.
A retain-only attempt (`build/native-six-operation-npc-drop`) failed with 15 item
mismatches and is retained as failure evidence. The complete release path passes
26 related native helper cases, eight retry cases, both drop fault controls and
Windows64 compilation. `build/native-six-operation-world-drop/results.json` then
passes all five independent clients: 111 player seconds; 116 actor snapshots /
1,025 unit comparisons each; 115 item snapshots with zero items out of step and
40/40 new host items observed each. Actual combat reaches rescue, technology
collection, Flood containment, defense and extraction availability. No comparison
tolerance, packet, protocol version or authoring interface changes. This is one
host/five clients in an owned regression encounter, not six authenticated banks or
independent squad objectives. Original failed-run logs remain; bulky runtime/map
copies are removed and selected native pixels retained as lossless PNGs.

15 November, independent native peers and CE unload (base `4564360a48`):
`build/native-six-instances` runs one host and five distinct clients, one local
player each, on isolated loopback endpoints. All five pass unchanged player
comparison for 41 seconds and item comparison for 45 snapshots, zero out of step,
10/10 new items seen; each process has 41 snapshots of six living equipped bodies.
`build/native-six-operation` reaches extraction availability after real authored
combat/rescue/collection/Flood/defense, with all five player/item comparisons
passing. Clients 4/5 then halt on host-disconnect map unload: `ce_models.c:929`
passes NULL to Halo's debug allocator when no dual-use bitmap copies exist.
Original source reproduces in the existing native harness; the guarded release
passes empty, populated, repeated and later-map cleanup, releasing all nine
fixture allocations exactly once. Windows64 incremental compilation passes.

`build/native-six-operation-unload` removes the assertion and all five clients
return to the native menu. Player/item checks pass, but AI checks fail on host
readback ticks 3304/3335 versus client 3300/3330: interval scheduling accumulates
late-frame offsets. The real-code delayed-frame case reproduces that defect.
`network_test_log_actors` now anchors intervals to simulation tick buckets and
still logs actual observed ticks. Eleven existing native diagnostic cases pass;
its stale harness boundaries are updated for existing weapon/control readback.
Neither gameplay nor comparator tolerances changed. Final binary SHA-256
`bec5db33f28371a98b73a352ad76a445e36952202652fa1fbafc02a676c87582`.

`build/native-six-operation-cadence` reaches the same authored extraction-ready
stage and passes player/AI checks against every client: 111 compared player
seconds, maximum separation 0.1205; AI 116 snapshots/1007 unit comparisons per
client. No native unload exception remains. Item checks pass for four clients,
but FAIL for client 2: rifle 42 is already detached at 1470 and 1500 while host
NPC 41 retains it until its death/drop delay ends by 1530. Host/client AI death
states agree; the earlier weapon detachment is still a real ownership/presentation
finding. All peers see 37/39 new items across 115 snapshots. Keep the failed run
and strict check; this is not accepted complete six-client gameplay, authenticated
banking, Spark Black Echo, independent squads, dropship or cross-machine acceptance.
All owned peers/staging are removed; compact logs and lossless captures remain.

15 November, combat reserve/death-loot repair (base `c7f7a61ce4`): the existing
per-local-player inventory record now tracks reserve changes/reloads separately
from loaded shots. The host's absolute reserve updates can arrive during sustained
fire without refunding predicted loaded rounds or undoing a reload. Original code
reproduces the withheld pickup. Native `unit_drop_grenades` now clears a replica's
counts without allocating loot; `mcc_grenades_drop_extra` likewise drains extra
types without creating client-only equipment. Original client death allocation
also reproduces. Eighteen related real-code native harness cases pass, including
reload grace, a second local player, repeated inventory/death, host drops, base/
extended grenade counts, stowed ownership and checkpoint inventory. Four fault
controls detect lost reload/loaded-round/death authority guards. No new harness,
wire format, pickup message or persistence format was added.

Windows64 incremental builds pass (`build/native-reserve-pickup-build.log`,
`build/native-death-loot-build.log`); final binary SHA-256
`94b29b5f7ed7c8a0f549a43eebba83e8d1ba2abc83cfc3054ffd0030070fec23`.
The intermediate `build/native-coop-six-reserve` passes native player/AI checks
and exercises the reserve pickup within one round, but FAILS items with six extra
client grenade objects. Those failures drove the drop-only authority repair.
Final `build/native-coop-six-loot` passes the unchanged player comparator for
137 seconds, mean/max separation 0.002/0.051, maximum aim difference one degree,
zero of 11733 divergent prediction ticks and 84 corrections. One transient alive
mismatch remains below the existing persistence threshold; no tolerance changed.
AI passes 142 snapshots/1353 unit comparisons, max separation 0.1898, twelve
common live/damaged units and eleven common moved/dead units. Items pass 141
snapshots, zero out of step, 37/39 new host items observed. Both peers record over
120 snapshots with six living equipped players. Player 0 gains 180 rifle rounds
at tick 2610 with equal totals on both peers; maximum rifle ammo difference is one.
Native authored stages again reach extraction availability after deployment,
Covenant combat, physical rescue, technology collection, Flood and defense.
This is three local players per peer, not six independent clients/squads; remote
banking, full mission completion, split-screen HUD, Linux/MCC native gameplay and
hardware VR remain unaccepted. Compact logs and lossless native captures are
retained; disposable runtime copies and bulky BMPs are removed after jobs stop.

15 November, larger native co-op (base `448650a8e8`, unchanged compiled engine):
`build/native-coop-three-player` passes player comparison for 37 seconds,
mean/max separation 0.013/0.041, no mismatched seconds, no divergent prediction
ticks or corrections. Both peers have 37 snapshots with three living equipped
players. Items pass 41 snapshots, zero out of step, 4/4 new items seen.
`build/native-coop-six-player` similarly passes 37 seconds, separation
0.013/0.067, no mismatched seconds, 51/3324 divergent prediction ticks,
maximum drift 0.000488 and zero corrections. Both peers have 37 snapshots with
six living equipped players; items pass 41 snapshots, zero out of step, 10/10
new items. Existing local-player and virtual-controller inputs are reused.

The tracked owned fixture now scans one native player-list entry per tick for
actual technology ownership, including crews beyond its former two entries.
Invader compiles four scripts/four globals and builds candidate CRC E52C2E4E.
`build/native-coop-six-operation` uses three local players per peer. Native
console stages reach deployment, Covenant elimination, physical Marine rescue,
technology pickup, Flood containment, defense and extraction availability.
Host and client identify network player 3 holding the unique technology weapon;
`be_collector_index=3` and `gs_manual_4_done=true` confirm the authored scan ran.
The extra unit_has_weapon console probes used doubled path separators and all
returned false; those probes are not ownership evidence. Actual item/player
snapshots and the native objective transition establish the pickup instead.
Both peers record over 100 snapshots with six living equipped players.

This combat run FAILS synchronization and is retained without tolerance changes:
137 compared seconds, separation mean/max 0.003/0.060, 74 corrections,
22 ammunition-mismatched seconds, one aim and one alive mismatch. Player 0
automatically picks up 180 reserve rifle rounds on the host while continuing to
fire locally; the existing inventory grace defers them until tick 2550.
`network_objects.c::distributed_client_note_own_inventory` refreshes use time
while firing/reloading; `distributed_client_apply_inventory` waits for settled
ownership before applying ammo. A safe repair must preserve prediction and avoid
duplicating pickups through reordered inventory/pickup events. Items FAIL on
plasma pistol 61 (tick 2100, client still held/host dropped) and extra client
plasma grenade 4100 (tick 2130), 36/37 new items seen across 141 snapshots.
AI FAILS because host tick 1111 has no nearby client snapshot; 35 snapshots and
16 units compare, maximum separation 0.0753, four common damaged/dead units.
Do not turn these findings into relaxed comparators or a full gameplay claim.
Native split-screen captures also expose overlapping HUD placement. Six separate
clients, independent squad quests, remote banking and complete operations remain
unaccepted. Owned runtime copies and bulky captures are cleaned after peers stop.

15 November, stowed inventory refresh (base `638dd8b1d9`): the actual old
`distributed_client_apply_inventory` forgets/re-adds a legitimately parentless
holstered player item, resetting pending desired weapon and last-use time. The
new connected real-helper case reproduces that failure before the source fix.
The fast path now admits only a non-readied slot with native attached/player
flags, the full player owner and no world connection. Readied orphans, changed
owners, ground objects and nonplayer ambiguity retain their existing repair;
ammunition synchronization still runs. Twenty-three distinct related replica/
checkpoint/Flood cases pass across the focused runs. Three new owner/slot/ground
fault controls and the three existing orphan/transfer controls detect bypasses.
No duplicate ownership manager, object, protocol or storage format was added.
Windows64 builds incrementally (`build/native-stowed-refresh-build.log`), SHA-256
`9144a81aa93ec173613a6f5ad680b2d6975373091a76487e5dc6db20a2c392b9`.

`build/native-stowed-refresh-switches`: existing isolated native co-op driver
requests 14 ordinary keyboard switches per player at independent offsets, without
deploying the authored encounters or enabling Extraction. Actual rifle/pistol
captures are retained. Player comparison passes 37 seconds, mean/max separation
0.013/0.086, no mismatched seconds, 2/370 divergent prediction ticks, mean/max
drift 0.000001/0.000222 and zero corrections. Unchanged item check passes 41
snapshots, zero items out of step, 2/2 new items seen. This is native switching/
ownership regression coverage; the exact pending-choice/history fault is proven
in the source-coupled fixture, not injected into the native client. Other platforms,
larger squads and complete authenticated multiplayer banking remain unaccepted.
Owned peers/staging are disposed by the existing runner; bulky BMPs are removed,
with compact native logs and lossless rifle/pistol captures retained.

15 November, native local results UI (base `e370889f4e`):
`source/interface/hud_messaging.c` now measures and wraps plain transient text
inside the existing physical row budget. Short-line spacing and item/icon paths
remain; the existing wrap flags are shared through `draw_string.h`. First native
capture (`build/native-extraction-hud/captures-operation/wrapped-but-truncated.png`)
exposes the second limit: `hud_message_definition.text[63]` had already truncated
the notice. Its ABI/save size remains unchanged. `extraction_local_notice` now
publishes bounded word-sized records in reverse enqueue order so the headline
draws first. Existing remote notice transport and persistence are unchanged.

All 74 connected Extraction workflows pass with the actual 62-character record
limit enforced at the HUD adapter, including stash/report/next-run content and
the existing ownership/refund/death/settlement controls. A deliberately dropped
report tail is detected. Three existing native Unicode parser cases pass after
sharing the wrap constants. Windows64 compiles incrementally in
`build/native-extraction-notice-build.log`, binary SHA-256
`16da2d098205ace79404c0646ba03a53c7dc8b98c497e12099e4471407a9a594`.

The real hidden-OpenGL local mission with an owned saved profile repeats native
deployment, combat, rescue, technology pickup, Flood/defense clearance, signal,
physical return and durable bank/completion (`native-notice-complete-operation.json`).
`captures-complete/complete-bank-report.png` visibly shows the complete report:
stash 2/32 weapons, 2 frag, 1 plasma, followed by next-run readiness, in order
without clipping/overlap. `complete-activation-notice.png` preserves all activation
instructions; the inherited wrapper still splits "Leaving" across rows. The
fixture's SDK action label is still a placeholder. No broad typography, remote,
split-screen, VR or final Spark UI acceptance is claimed. The old partial result
is retained. After both native processes exited normally, 2,659,723,770 bytes of
owned runtime/save-cache/BMP data were removed; compact captures/logs/receipt and
the small banked test record remain. The reusable accepted mission cache is untouched.

15 November, Flood feigned-death replication (base `761de4e44f`): existing
`network_objects.c` object states add an optional feigned bit; only for a dead
nonplayer biped with a positive native feign timer/body, `time` holds the existing
16-bit packed vitality. Vehicle prediction and player bodies keep their original
semantics. The client reuses quiet native death, retains the host's vitality and
clears its own wake timer; existing living actor states still resurrect it. A
later ordinary dead state removes positive feigned vitality. Layout remains
0x2C bytes; no advertised version, actor packet or checker tolerance changes.
Eighteen connected replica/legacy/player/vehicle/invalid/checkpoint/damage cases
pass, as do three deliberately broken encoding/restore/player-guard controls.
The actual previous receiver helper ignores the new optional bit/time and keeps
its grace period; it fails the new feigned-state expectation. This is a source-
coupled legacy check, not mixed-fork native acceptance. Windows64 compiles in
`build/native-flood-feign-build.log`, SHA-256
`5563ddc136eee88a6c61a640ac3b2f77afcbd15a2c466a917f034871af730421`.

`build/native-flood-feign-repair`: actual two-player native mission reaches
extraction availability, passing 102 compared seconds, mean/max player separation
0.019/0.057, zero/3060 divergent prediction ticks and 109 corrections. Unchanged
AI checker passes 107 snapshots/364 comparisons, maximum position difference
0.089222. Full item check passes 106 snapshots, zero out-of-step items and 13/13
new items seen. This run had no sampled positive corpse and alone does NOT prove
the feigned lifecycle. Two short attempts are retained: the first shot hits the
teammate; unobstructed shots then damage Flood, but native 40% spawn eligibility
does not exercise feigning. Their player checker ERRORs on insufficient on-foot
prediction samples; do not present either as synchronization acceptance.

`build/native-flood-feign-controlled/receipt.json` records a separate owned CE
cache with ONLY `characters/floodcombat_human/floodcombat_human.biped` feign chance
changed 0.4 to 1.0; threshold 0.3, native time 2.5s, damage and original accepted
cache remain unchanged. Ordinary sidestep/pistol/two clicks then no fire produce
two actual positive corpses at 0.625 on BOTH peers, with identical sampled wakes
at ticks 420 and 480 (`native-reanimation.json`). Unchanged AI checker passes
32 snapshots/50 comparisons, maximum difference 0.102736; no corpse normalization
is used. Full items pass 31 snapshots, zero out of step, 6/6 new items seen.
Player comparison passes 27 seconds, mean/max separation 0.015/0.041, 28/810
divergent prediction ticks, mean/max drift 0.000345/0.020852 and six corrections.
This targeted native repair is proven; mission completion/banking, human visual,
mixed-fork, other-platform and stress acceptance are distinct. All owned processes
are terminal before disposal of controlled cache/tags, peer payloads and bulk BMPs;
compact original failures, receipts, native logs and lossless captures remain.

15 November, native local operation/gear milestone (base `f036b81913`):
`game_modes_inventory_capture` previously refused a legitimate stowed weapon
whose native model parent is NONE. It now accepts that state only with native
attached-to-unit/player-item flags, the full player owner and no world connection;
another parent remains refused. The existing connected Extraction harness passes
73 workflows, including stowed capture, deployment, bank, redeploy and reopen,
plus wrong-owner/ground/unmarked/nonplayer/other-parent refusal. The old capture
fails the stowed loop. Deliberately bypassed player-owner and parent guards are
both detected. Existing transfer negative-control mutation is updated, not removed.
Windows64 compiles incrementally (`build/native-authored-aim-build.log`), binary
SHA-256 `86fc08ec8a56ef89cbd6463164a45433ba02c0bbecea5ada91e3e76fc6b7a02c`.

Actual hidden-OpenGL native evidence in `build/native-extraction-profile`:
native Settings creates a disposable saved profile; old binary refuses CE startup
with passive `debug.network_test=log`. The repaired existing startup path loads
`be_native@ce` with the profile and admits Extraction's controls; competing session/
server guards remain. `deployment.log` reproduces real stowed-ownership refusal;
the corrected build deploys. The inherited aim helper now targets AI in local solo
as in co-op, with no ammunition replenishment in either encounter mode. An early
external input-driver file-open race and the unaimed solo combat failure are
retained; neither is gameplay success. The fixture's 15-tick positive spawn wait
missed a short-lived defender; one-tick observation preserves the nonzero gate.

`native-escape-spawn-operation.json`, its native log and console show deployment,
real Covenant/Flood/defense combat, physical rescue, actual technology-placeholder
ownership, extraction activation at tick 1170, ten-second signal wait, physical
return and durable bank/completion. Gear was consumed from the native body.
`restart-operation.json` then proves a new engine process reopens two stashed
weapons and ordinary deployment issues them. `native-bank-redeploy.json` compares
the existing record bytes: version 1, generation 10 idle counts 2/0/0 to generation
12 deployed counts 0/2/0; the exact two item records (identity, cache, quantities)
are identical. Recovered items are the empty technology pistol placeholder and a
normal pistol, not Spark's final technology assets. This verifies local native
banking/callback/restart/redeployment, NOT remote banking or the full multiplayer
Deploy/Fight/Loot/Revive/Extract acceptance. Readable HUD/results UX remains open.

Two-player `build/native-black-echo-flood-defense/results.json` passes 102 compared
seconds, mean/max player separation 0.014/0.059, zero/2883 divergent prediction
ticks, 101 corrections and one sampled alive disagreement within the existing
player checker. Actual authored script reaches extraction availability. Full
item check passes 106 snapshots, zero out-of-step items, 16/18 new items seen.
However unchanged `actors.json` is FAIL: tick 2280, Flood full handle e3470012,
host dead body 0.625 versus client dead body -1.9375. Both are alive at tick 2310
with matching 0.625 health. Native `units.c` feigns death with positive vitality;
the existing object-state fallback quiet-kills the client, while `network_actors.c`
sends living control states and later resurrects it. No checker weakening, packet
or gameplay replay patch was included at that checkpoint. The repair above keeps
this original failure and adds direct native positive-corpse/reanimation evidence.
The earlier bad Flood spawn fell outside the world; the owned fixture now uses
the proven Covenant XY, z=1, and encounter-scoped force-active/no-dormancy commands.
Compiled fixture provenance remains in its existing `receipt.json`; no original
map or SDK changed. Disposable peer/runtime/cache/BMP payloads are cleaned after
terminal processes; compact evidence and one reusable compiled fixture remain.

15 November, client inventory attachment (base `bfa9c0c56e`): the existing
same-slot fast path now checks the weapon's full native parent. A fresh host
inventory repairs a detached item or stale claim by another unit through the
existing forget/release/attach operations, without creating a weapon. The actual
old source fails both added cases in `coop_checkpoint_recovery.c`, which extracts
real replica, datum, inventory and unit-network helpers. Both pass after repair,
along with 11 related recovery cases and all eight existing retried-inventory
cases. Two deliberately broken fast-path controls are detected. World graph,
renderer and transport remain fixture boundaries. Windows64 compiles in
`build/native-inventory-attachment-repair-build.log`, binary SHA-256
`f2097fc200190a53d9d65f5a371affd4eb3ae203ddbd0afc7b2e8494db89b61b`.

The opt-in existing AI readback now also samples dormant world bipeds and their
actual inventory slots. `build/native-flood-owner-census` reproduces loose
rifles while confirming Flood bodies exist at matching host/client positions;
`native-flood-inventory-census` later has matching attachments without a gameplay
patch, establishing that the earlier failure is intermittent. The stale-slot
repair is proven by the connected old/new source cases; the initiating native
ordering race is not claimed fully explained or eliminated.

Actual corrected-engine hidden OpenGL co-op:
`build/native-inventory-attachment-repair/results.json` passes 87 compared seconds,
mean/max player separation 0.018/0.057, no mismatched seconds, 0/2610 divergent
prediction ticks and 76 client corrections. Existing broader item comparison
passes 91 snapshots, zero items out of step and 8/8 new items seen (`items.txt`).
Full-world actor comparison passes 92 snapshots/241 unit comparisons, maximum
separation 0.099239; dormant Flood bodies are included rather than omitted.
Native walking, terminal activation, combat, Marine rescue and technology pickup
repeat. The controlled client `objects_detach` attempt is REFUSED by the existing
"host decides the game" guard (`client-console.txt`); no orphan was injected and
that attempt is NOT native repair acceptance. Guard remains unchanged. Outbreak
completion, extraction/banking, reconnect/restart gameplay and other-platform
acceptance remain OPEN. Disposable peers, map staging and bulky captures are
removed; compact original failures and one reusable owned fixture remain.

15 November, authored-operation handoff (base `06f474a05d`): optional dormant-void
`forerunner_extraction_complete` wakes once per fresh map only after all living
owned survivors return and finish durable equipment settlement. Existing native
`hs_wake_by_name` and Survival return checks are reused. The connected MSVC world
passes the existing 66 workflows plus the added return-type case: partial-team
return, pending writes/death, wrong signatures, restored worlds and redeployment
cannot produce premature/repeated completion. A deliberately broken survivor
gate is detected. HS execution/identity/OS adapters remain fixtures. The existing
death-timing test also passes 15-1000 FPS timing, co-op blocking and spectator
ownership after restoring its current mode adapters. No new test framework.

Windows64 compiles incrementally (`build/native-mission-final-build.log`), SHA-256
`aa76e05b254918f08ab783d3346c13f0e4a5fe0975aca34c6e08d7fee8106d17`.
Spark read-only revision d50b6fa records a Black Echo MCC13 compilation, but its
cache was disposed. The owned HCEEK subset produced one CE609 native fixture,
`tools/fixtures/black_echo_native.hsc`, ordinary controls/volumes/encounters and
a distinct pistol-definition technology placeholder. Original SDK archive hash
remains `6c9c156237c78ab1b983080495fdcff698a3f15fe0baaadb1c663654d27f7bd4`.
The retained final cache hash is
`0dce8f4a570c76349d64ea745c733ed09d5cf624409fe066cac9731d71b88010`;
source/readback provenance is `build/native-black-echo-fixture/receipt.json`.
No proprietary map/tag payload is committed. Initial fixture trials corrected
angle units, cliff/terminal placement, missing player-human allegiance and the
native rescue squad route. Original behavior/interaction reach were preserved.

Actual hidden OpenGL two-player CE co-op, existing director OFF:
`build/native-black-echo-native-loot/results.json` passes 117 compared seconds,
mean/max player separation 0.014/0.055, aim 0 degrees, no mismatched seconds,
0/3507 divergent prediction ticks and 6 client corrections at unchanged limits.
Real native Action deploys, HaloScript places hostile/friendly actors, actual
weapon fire clears Covenant, `ai_migrate` walks Marines to the rescue volume,
and actual technology weapon ownership completes objective 4. The script then
reaches optional Flood activation; outbreak completion is NOT verified. Native
actor checker passes 122 snapshots/271 unit comparisons, maximum separation
0.046945, common movement/damage/death. This covers its tracked units only.

The broader existing item checker FAILS (`items.txt`): at tick 1770, Flood rifles
18/20 have host parents 17/19 while the client shows them loose. Do not interpret
the tracked-actor PASS as complete Flood/body/inventory synchronization. Native
technology pickup and later drop are observed separately on both peers; no bank
transaction or reward is demonstrated. Earlier placement/input runs and runs
with insufficient prediction samples retain their compact PASS/ERROR evidence.
`build/native-black-echo-live-approach` passes 47 compared seconds and its actual
terminal capture reports missing saved-profile refusal. Remote persistent owners
still require existing verified host-bound Delta proofs; no fixture identity or
LAN-security bypass was added. Native callback, extraction, full mission, larger
squads, other platforms and hardware acceptance remain OPEN. SDK/map originals
rehash unchanged. Peer/runtime staging, SDK subset and bulky BMPs are removed;
one reusable 106 MB fixture and compact native evidence remain.

15 November, co-op spectator recovery (base `50a24056c2`): the existing
`tools/test_coop_spectate.py` now compiles actual selection, input-edge,
body-delay and HUD functions together. Its MSVC x86 `/O2 /W3 /WX` workflow
passes sole-survivor wrap, two-survivor cycling/held keys, quit players, stale
body/player handles, changed ownership, native dead flags, HUD departure races,
three-second own-body delay, respawn and invalid local slots. Three deliberately
broken versions detect missing wrap, departure and ownership checks. World and
HUD adapters remain fixtures. No replacement spectator manager or protocol.

Windows64 builds: `build/native-spectator-recovery-build.log` and final caption
compile `build/native-spectator-recovery-final-build.log`; final executable
SHA-256 `6f20bf7ee666fcdd3d93ebbc8d6ef6f250ff35f17d82c4954b73052df1931c84`.
Native hidden OpenGL zero-lives/endless B40 Firefight:
`build/native-spectator-elimination/results.json` passes 66 compared seconds at
unchanged limits, mean/max position separation 0.029958/1.349904, aim 0 degrees,
one position-boundary mismatch; drift 61/398 samples, mean/max
0.000319121/0.006441, 144 client corrections. Script kills the joining player at
1306, dead state is observed at 1320, and two existing next-key inputs follow at
1440. Visually inspected `captures/spectating-before-next.png` and
`captures/spectating-after-next.png` retain the same `SPECTATING Player 2` view.
An initial ordinary-co-op run (`build/native-spectator-recovery`) passes 67
compared seconds but respawns before the helper's delayed input; its stimulus
remains ERROR, not cycling acceptance. Existing zero-life rules supplied the
corrected spectator window; gameplay respawn timing was not altered.
The final non-promissory waiting caption is compiled, not recaptured; retained
images show the old text. Native disconnect/last-target fallback, large squads,
other platforms, human and VR acceptance remain open. Pixel identity was checked
on PNG conversion; owned BMPs/maps/peer payloads/input replay are removed and
original map hashes remain unchanged. No unrelated engine suite was repeated.

15 November, native forced-death ownership (base `a9c8551a0c`): the actual prior
functions in the existing C fixture reproduce pending-death equipment capture,
silent-death medical guidance and revival by a doomed healer. The repair passes
62 connected workflows under MSVC x86 `/O2 /W3 /WX`; three broken controls detect
missing inventory admission, missing silent/no-statistics handling and missing
final-tick healer recheck. Cases cover all three native kill requests, refused
deployment/escape without a stash write, legitimate retry after a request clears,
native death followed by survivor recovery of the same item identity, and
late treatment interruption. Native drops/identity/storage in this fixture are
adapters, not full multiplayer inventory acceptance.

Windows64 incremental build: `build/native-pending-death-build.log`, executable
SHA-256 `4ba14da262106cd78d86aa344308a0fe41336eb8e66a98b8f819ea12b0844be4`.
Actual hidden OpenGL B40 co-op: `build/native-medical-forced-death/results.json`
passes 77 compared seconds with unchanged limits: mean/max position separation
0.020791/1.349904, one position and one alive-boundary mismatch, aim 0 degrees;
drift 65/623 samples, mean/max 0.000206058/0.006441, 201 client corrections.
The casualty downs at tick 1200; held-Action treatment starts at 1500. HaloScript
`unit_kill_silent` at 1576 kills the healer (network player 1), both peers show
that death at 1590/1650, and no revival completes. Rifle object 238 moves from
holder 228 at 1560 to world parent -1 at 1590 on both peers. The casualty later
dies by native bleedout (2130). An initial helper incorrectly expected network
player 0 to die because it assumed HaloScript list order matched network order;
its final assertion failed despite the native comparator passing. Corrected
readback checks both completed logs and the exact rifle transition without a
rerun; the initial error and corrected acceptance are retained in `guidance.json`.
Maps/peer copies/input replay and compile scratch are removed. This verifies a
bounded desktop interruption/drop path, not native death-loot banking, authored
Extraction, physical VR, WAN or other-platform acceptance. No wire/save change.

15 November, prepared native grant recovery (base `614d2db342`): compilation of
the actual prior committed `gear.c`, `extraction.c` and `game_modes.c` in the
existing connected fixture reproduces lost ungranted equipment after a refund
outage survives disconnect. No old checkout or full baseline build was needed.
The current production functions pass 45 connected inventory workflows and 18
direct record cases with MSVC x86 `/O2 /W3 /WX`. Added cases cover outage through
disconnect/recycled slot/map exit, uncertain preparation publication, failure
after native application, rollback of only new grenades/objects, compatible
retry, confirmed loss, crash reopen, exact item identities and published-confirm
retry without a second commit. Three broken integrations detect missing reopen
refund, missing native rollback and wrongful revocation after published intent.
Game/identity/OS-failure adapters in these checks are fixtures.

The existing native-file test now also compiles the actual gear codec/state
machine with the existing Windows file backend. The exact process-death test
body from `tools/test_gear_files.py` runs against that MSVC x86 driver:

- Kill the owned process after durable prepared phase 3: a second opener is
  refused while the lock is held; after termination, the same two weapons,
  quantities and grenades return to the stash. Reopening again preserves them.
- Kill after confirmed phase 1: the same exclusion holds, but reopening loses
  issued gear and awards nothing. Repeated reopening cannot refund it.

These are actual Windows files, locking, atomic replacement and process
termination; gameplay/tag lookup still uses bounded adapters. They do not prove
physical power loss or native authored-map deployment. No actual Halo map, user
profile or saved inventory was opened. Prepared rollback may leave previous
carried equipment as existing native world drops, as on the old grant-failure
path; it does not promise an atomic swap of every preexisting carried object.

Windows64 final incremental build: `build/native-prepared-grant-final-build.log`,
SHA-256 `c85193fe30fb7e39b0c7033dc2f07a151dc3f444504edf7c33b848f7713b4d41`.
Version-1 binary layout is unchanged; phase 3 is additive. Older readers reject
an in-flight prepared record without modifying it; this updated runtime must
finish/refund it. Existing phase-1 records retain their prior loss semantics,
so this is not a retrospective refund of ambiguous legacy runs. Protocol and
native saved-world layouts are unchanged. Child processes, test records and
compile scratch are removed. Other platforms and full native gear acceptance
remain open; unrelated gameplay/hardware checks were not repeated.

15 November, connected native revival guidance (base `6a0d131f7e`): the existing
Extraction C harness compiles/passes 35 workflows with MSVC x86 `/O2 /W3 /WX`.
New cases exercise the actual medical eligibility and native HUD selection/draw
helper: friendly/hostile/self/dead/pending-death/quit/ownership gates, invalid
local views, body salt and epoch changes, client receive/recovery, zero-quantized
living health, four nearest of seven casualties, native occlusion/interpolation,
missing-arrow/bitmap fallback, private five-second reminders/final one-second
urgency, and recovery/restore cleanup. Five broken controls detect the captured
positive-health regression, enemy leakage, unbounded draws/traces, disconnected
native drawing and reminder spam. Existing inventory, evacuation and medical
cases remain passing. OS, identity, collision, HUD draw and vitality transport
adapters are fixtures; these checks are not native multiplayer acceptance.

Native Windows64/bgfx/OpenXR compilation uses the existing cache. Rendered
acceptance uses existing `net_compare.py --window`, B40/co-op, seconds 75, skip 5,
start 8, timeout 130, hidden OpenGL windows and XR explicitly false. Both copies
stand still using `HALO_TEST_INPUT=menu:wait`; only the host enables `HALO_REVIVE`.
Existing native cues wait for two bodies, pause AI, and prepare low vitality;
the existing 40-second shot simulator produces one casualty. An event watcher
uses the existing input-file interface for screenshots and nine seconds of held
E starting at tick 1500. No new engine probe or testing framework. On both host-
and client-healer runs, logs show incapacitation at tick 1200, treatment from
1500 and completion at 1650; both peers show the same body's 0.25 health and
native medical epoch 1 entry/exit. Input comes from replay, not a human player.

- `build/native-medical-guidance-revival/results.json`: **PASS**, host healer,
  77 compared seconds, tick offset 0, mean/max position separation 0.018023/1.349904,
  aim max 0 degrees, one position boundary mismatch within unchanged limits.
  Drift 61/815 samples, mean/max 0.000155817/0.006441; 216 corrections. Native
  captures show the blue casualty arrow and its disappearance after treatment:
  `captures/downed-ally.png` and `captures/revived-ally.png`. This binary predates
  the message shortening and client eligibility correction.
- `build/native-medical-guidance-client-healer/results.json`: synchronization
  **PASS**, 77 seconds, but client HUD presentation **FAIL**. A living healer's
  tiny positive health rounds to zero in existing native vitality encoding;
  requiring positive health hid its ally marker. The missing-marker PNG and
  original logs remain. Native client treatment itself succeeds; that does not
  establish a correct client HUD. No vitality encoding or damage rule changed.
- `build/native-medical-guidance-client-fixed/results.json`: **PASS**, joining
  player heals host, 77 seconds, tick offset 0, mean/max separation
  0.011057/1.349904, aim max 3 degrees, one position boundary mismatch. Drift
  23/1607 samples, mean/max 0.000025348/0.003364; 223 corrections. Actual inspected
  `client-downed-ally.png` shows the corrected native arrow; the matching
  `client-revived-ally.png` shows completed treatment and marker removal.
  `casualty-entry.png` preserves the host warning and its remaining text clipping.
  The final source shortens that casualty caption further; it compiles but is
  not recaptured. Both successful native verdicts use unmodified judging limits.

Failed preparation is preserved separately: `native-medical-guidance-rendered`
passes ordinary synchronization for 37 seconds but never reaches its injury
cues after B40's delayed second-body spawn; it is not casualty proof.
`native-medical-guidance-casualty` passes 77 seconds but its stimulus assertion
**ERRORs** because shields recharged before the shot. After those two approaches,
exact native ticks/shield samples and native shield-depletion source established
the cause. Preparation at cue offset 4.4 (native tick 1198) immediately before
the tick-1200 shot produces the accepted casualty. No speculative engine damage
patch, relaxed gate or relabeled failed presentation was used.

`build/native-medical-guidance-client-fix-build.log` compiled the final native
client acceptance binary, SHA-256
`629fbd277f1fa6020fdd080129191f642eea95d012b2c5183336ae9df3bc22d5`.
Final text-only casualty shortening compiles in
`build/native-medical-guidance-caption-build.log`, SHA-256
`1254fc986a3425966864fe21c5a6b50a63925796b33e2c8bd760d558a8c73dd5`.
Compact PNG conversions preserve identical pixels. Bulk BMPs, copied maps, peer
data and compile scratch are removed; protected ui/B40/carousel hashes match
`build/native-firefight-pursuit-inputs.json`. Existing native HUD resources,
medical metadata and private notices are reused; scripted nav-point slots and
saved layouts are untouched. Native dense/multiple casualties, hostile PvPvE,
other platforms, full operations and VR hardware remain unverified.

15 November, native-body loadout admission (base `016dbc727a`): the existing
connected Extraction/gear C harness passes 23 MSVC x86 `/O2 /W3 /WX` workflows.
Three new flows reject an unusable first weapon, unusable second weapon and a
Survival loadout before any carried object is dropped. They check both saved
identities are refunded, provisional objects do not remain, current/desired
weapon selection stays unchanged, and a compatible retry deploys and recovers
the same pair through existing settlement. Removing the new native admission
call reproduces carried-equipment displacement in all three flows. Existing
transfer, grant failure, disconnect, native controls, pending escrow, refund,
initial ammo, finite Survival and evacuation checks remain passing.

The production call reuses `source/units/units.c::unit_can_use_weapon`, including
native seat/weapon-label admission and `game_engine_allow_pick_up`; no duplicate
biped compatibility table. OS, identity, biped animation and pickup calls are
bounded adapters in the harness. This proves the real transaction's ordering,
not native alternate-biped or authored-hub gameplay. A subsequent unexpected
attachment refusal can still drop the previous equipment as existing world loot;
the change prevents known native incompatibility from causing that displacement.
Inspection also established that ordinary `object_delete` is deferred; no
speculative dangling-pointer/deletion patch was made.

Incremental Windows64 build passes: `build/native-biped-loadout-build.log`,
SHA-256 `76c471d688c4fe739a72cb98bb1878c5a8caaa17babd96ff02a3df6352afdf8c`.
Actual alternate-biped deployment, authored hub and other-platform acceptance
remain open. Unrelated runtime components were not retested, no maps or profiles
were opened for writes, and repository-local compile scratch is removed.

15 November, rendered co-op host-hitch recovery (base `633b5ea92f`): the existing
`tick_fraction_held` harness compiles actual clock/pacing functions with MSVC
x86 `/O2 /W3 /WX`. Ten cases pass: local interpolation, held/released frames,
ahead hold/recovery, latency bounds/invalid values, stale evidence, receipt-time
wrap, local/host/menu isolation and existing behind-client catch-up. Four broken
controls detect missing pacing, stale-host freezing and both original frame
interpolation faults. Native source is used; socket/time adapters are fixtures.

Root cause: the existing native frame cap discards excess elapsed time after a
host stall; joining clients had behind-clock recovery but no ahead-clock pacing.
The opt-in native logger now includes the already validated host tick, without
changing position sampling, comparison pairing or limits. Fresh host evidence
paces client ticks, never rewinds them. Existing two-second freshness and
15-tick latency bounds are reused. No new packet, version, save or setting.

`build/native-render-clock-diagnostic` passes an unforced hidden OpenGL A30
session before the fix; this timing-sensitive pass is not a repair claim.
Two attempted pause monitors (`native-render-clock-hitch-before` and
`native-render-clock-hitch-before-applied`) failed to apply the stimulus because
of the log expression and then an incorrect staged executable path. Both are
monitor ERRORs, not controlled-hitch passes. Inspection of the existing runner
established its actual `A/bin/halo.exe` path before the valid comparison.

Existing `net_compare.py --window`: A30/co-op, seconds 35, skip 5, start 8,
timeout 100, OpenGL both peers, XR false, Extraction false. A bounded watcher
suspends only the exact owned staged host process after logged tick 180, resumes
it in `finally`, and records `hitch.json`; no engine hitch hook or test framework
was added. Same comparator, settings and camera/input script before and after:

- `build/native-render-clock-hitch-control/results.json`: **FAIL**, applied
  2.188-second pause, 36 compared seconds, mean/max separation 1.230/2.823 world
  units. The client stays 39 ticks ahead for the remaining session; original
  position/ammunition mismatches and result remain intact.
- `build/native-render-clock-hitch-fixed/results.json`: **PASS**, applied
  2.203-second pause, 36 compared seconds, mean/max separation 0.044519/0.115970,
  maximum aim difference 1 degree. The client returns to two ticks ahead instead
  of retaining its stall lead. Drift 52/827 samples, mean 0.000063486, maximum
  0.008118 world units. One transient round and grenade mismatch remains within
  unchanged limits. Both recorded resume statuses are zero; owned jobs exited.

Windows64 compiles in the existing non-LTO/bgfx/OpenXR cache:
`build/native-render-clock-fix-build.log`, executable SHA-256
`e53db69f4da8f62f2de8c35f6855b0a1c121b5df0b3298a4387b7a9d345125a9`.
Known Expat import warnings remain unrelated. Native logs sample actual object
positions; no tolerance, camera interpolation or judge changes were made. This
is bounded rendered desktop co-op/hitch proof, not WAN/loss, long-session,
large-squad, other-platform or VR hardware acceptance. Original map hashes match
`build/native-gameplay-inputs.json`; copied maps/A/B folders and compile scratch
are removed. Compact evidence and one pre-change binary remain for recovery.

15 November, OpenH1 dominant-hand source integration (base `4bde81ed08`):
existing `openxr_input` harness passes 14 MSVC x86 `/O2 /W3 /WX` cases, including
the actual controller roles, native facing/convergence, selected-hand model
camera, lateral calibration, two-eye node reflection and draw-cull scope. Default
input, menu roles, physical PTT, pause, invalid axes and neutral rebinding pass.
Wrong-hand input, wrong-hand native firing and leaked mirror winding are each
detected by a broken-integration control. World/math/XR adapters are fixtures;
they are not native hardware, GPU appearance or haptic acceptance.

Native Windows64 builds pass in the existing non-LTO/bgfx/OpenXR cache, including
`build/native-xr-handedness-final-build.log`. Final help-string-only compile is
`build/native-xr-handedness-checkpoint-build.log`; executable SHA-256
`b68dbb8071c439455f8f768a262c230b318680c01cdcd25ab12c3e945bec6ceb`.
Hidden rendered native A30/co-op
uses the existing `net_compare.py --window`, OpenGL both peers, 35 seconds,
skip 5/start 8/timeout 100, XR explicitly disabled, host left/client right hand
preferences. `build/native-xr-handedness-flat-smoke/results.json`: **FAIL**,
37 compared seconds, mean/max position separation 0.671228/1.553354, aim max 4
degrees, drift max 0.005742. Native NVIDIA/OpenGL startup succeeds; player
position/ammunition agreement does not. This run preceded the small Guide-only
XR ownership correction, which is compiled afterward and not exercised with
XR disabled. No rendered multiplayer acceptance is inferred from compilation.

Regression control: owned edits were preserved in a named stash/recovery patch,
then the actual committed `4bde81ed08` source was built in the existing cache.
`build/windows64/halo.xr-baseline.exe` SHA-256:
`4f889fb2dbadb690e23407a2605e1539201f404f129853cdfec6a77ba593e78e`.
Same hidden rendered scenario: `build/native-xr-handedness-prechange-gl` **FAIL**,
37 seconds, mean/max position separation 1.580735/3.389448, aim max 113 degrees,
drift max 0.010665. All limits/results are unchanged; these observations establish
a preexisting rendered agreement failure, not its cause or a VR hardware result.
The logger reads raw native object positions. Preserve both sessions' logs and
the one baseline executable for the next networking investigation; do not repeat
the old protocol/revival or missing authored-map investigations without cause.
Restored VR patch SHA-256 matches its pre-control copy exactly. Original map
hashes are unchanged, copied maps/A/B folders and fixture scratch are removed.
No XR loader/headset/microphone access was requested. Headset/driver/stereo
mirroring, rumble, Linux/other targets and mixed VR/desktop acceptance remain open.

15 November, shared Survival evacuation: existing connected Extraction/gear C
harness passes 20 MSVC x86 `/O2 /W3 /WX` cases. Seven new workflows cover escape,
redeployment without changing item IDs, another player's continuing run, delayed
bank writes, physical return/full native ownership, missing/invalid hub bindings,
finite victory/defeat during activation and zero survivors. Existing finite gear,
restore, death/respawn, transfer, failure, native controls, refund and ammo cases
remain passing. Early-result and missing-hub admission faults are detected.
The fixture compiles the actual director evacuation decision and shared recovery
code; OS/packets/native authored map behavior are not simulated by those checks.

Windows64: `build/native-survival-evacuation-build.log`, existing non-LTO/bgfx/XR
cache; SHA-256 `8f2e4c32d8f22df2a4ca5e35bf461ca2e2909ad16d103f0828a0150f752946c3`.
Existing native `net_compare.py`: B40/co-op, 75 seconds, skip 3, start 8, timeout
100; `HALO_NET_FIREFIGHT_ENCOUNTER=true`, wave limit 0, initial enemies 1, gear
true, normal aim 1 and actor snapshots 1 on both, `HALO_EXTRACTION=false`.
`build/native-survival-endless-guard/results.json`: PASS, 77 compared seconds,
mean/max player separation 0.041/1.282994, max aim 11 degrees, drift max 0.046678.
Single-second position/grenade/ammo differences stay within the unchanged
persistence judge. Host logs show two wave clears, 200 team points and wave 3
spawning; no victory/evacuation or early lobby. Existing AI checker with
`--require-damage`: PASS, 50 snapshots/376 unit comparisons, position max 0.626841,
10 common movers, 4 damaged units, 2 deaths. Existing corpse normalization and
all limits are unchanged; raw corpse differences remain in `actor-agreement.json`.
Original B40/ui/carousel input hashes are preserved in the existing provenance.
Staged inputs, A/B runtime copies and compiler scratch are removed. Stock B40
lacks the required evacuation hub: this proves bounded native endless combat,
not actual authored escape/stash/lobby acceptance, a Flood outbreak or other
platforms. Those acceptance gates remain open with the exact existing markers.

15 November, authored co-op script policy: existing `coop_gate` and
`coop_script_players` fixtures pass 15 + 12 cases with MSVC `/O2 /W3 /WX`.
Six-player fixtures exercise exact ALL/subset gates without gathering, scoped
object/flag visibility, individual teleport/suspend/exit/board/equipment actions,
native save safety and map-latched policy changes. Default campaign gate/action
coverage also passes. Ignoring the option makes `native-lists` and `native-actions`
fail. Existing explicit teleport placement retains its host-only authority;
empty-player wait protection is exercised with adaptations disabled.

Final Windows64 build: `build/native-script-policy-latched-build.log`; SHA-256
`545415731e599d1d6bf5785fe398bade4b59caedbcee42695d573bc8f3c42dad`.
Existing non-LTO bgfx/OpenXR environment/dependencies reused. Actual engine smoke:
existing `tools/net_compare.py`, A30/co-op, 35 seconds, skip 5, start 8, timeout
100, existing actor snapshots; `HALO_EXTRACTION=false` on both peers and
`HALO_NET_COOP_SCRIPT_ADAPTATIONS=false` only on A/host. B retains the default.
`build/native-script-policy-latched-smoke/results.json`: PASS, 37 seconds compared,
position mean/max 0.015/0.068513, aim max 1 degree, drift max 0.026215; five
nonpersistent grenade mismatches stay within the existing unchanged judge.
The prior pre-latch run is retained in `build/native-authored-script-policy-smoke`
(PASS/37 seconds); lifecycle review justified the final run. No simulation,
transport or comparison limits changed. Original three input hashes match;
staging and A/B copies plus fixture scratch are removed, compact logs remain.
This proves bounded native co-op with the option, not authored independent-squad
quests, a complete campaign, cutscene/restore acceptance, Linux or other targets.

15 November, Extraction departure/ammo handoff: the existing connected C harness
passes MSVC `/O2 /W3 /WX`: `initial-ammo`, `refund-disconnect`, `refund-recycled`,
`refund-map-exit`, `refund-retry`, `loop`, `transfer`, `disconnect`, `grant-failure`,
`shared-cache`, `shared-cache-reject`, `shared-cache-failure`, `authority`,
`native-controls`, `survival-win`, `survival-loss`, `survival-retry`, `pending`.
The initial-ammo case rejects reserve above both native limits, then preserves
the admitted ammunition and item ID through redeployment and another escape.
Refund cases inject partial-attachment failure followed by a failed refund write,
restore storage before departure/cleanup, reopen, redeploy and recover exactly
the two reserved items. Deployed disconnect still loses gear. Restoring the old
ammo bound or unconditional departure-loss call fails its corresponding case.
Windows64 incremental build: `build/native-inventory-handoff-build.log`; retained
non-LTO configuration/dependencies, no new launcher or test framework. Scratch
is removed; no maps or peer runtimes were staged. No native authored Extraction
launch was attempted: stock co-op smoke would not exercise these transactions.
Actual authored-map/remote synchronization remains unverified. Continued storage
failure at close and abrupt crashes retain the existing conservative loss policy;
this fix does not promise refunds during an unwritable-storage outage.

Historical local evidence below originally used the external owned directory
`C:\Users\patri\AppData\Local\Temp\forerunner-20261114`.

Artifact availability after cleanup, 15 November: that external staging tree and
`frn-verify-002` were already absent when the cleanup guard checked their paths;
this agent's deletion command stopped before removing anything. The historical
raw logs/binaries named below can no longer be reopened there. Their live
observations remain recorded here and in the chat; source checkpoints remain
committed in the root repository. Do not mistake the recorded results for
currently retained build artifacts.

The existing `tools/net_compare.py` now removes only newly created peer folders
after completion, interruption or partial setup failure, retaining run logs.
Preexisting folders remain owned by their caller. `--keep` retains logs;
`--keep-runtime` explicitly retains full disposable copies. Staging inside the
input runtime or game-data folder is refused before creation. Direct
standard-library checks use tiny fixtures inside this repository and remove
their scratch directory afterward: **7 passed**, including handled interruption,
explicit retention, preexisting-file preservation and both nested input paths.
Python syntax and CLI help also pass; no builds or game launches were needed.
The full pytest suite is not rerun because the prior temporary pytest/toolchain
installation is gone. Earlier native acceptance limits remain unchanged.

## Toolchain and inputs

- Current inventory verification uses the retained, digest-checked compiler with
  installed MSVC **14.52.37025** and SDK **10.0.26100.0**. Earlier entries below
  describe their original toolchains, not the currently installed MSVC revision.
- Python 3.12.14; Ninja 1.13.0; LLVM-MinGW 20261104, clang 23.1.5.
- Compiler archive SHA-256:
  `552191b5754c49a5a20723276a6fc56541ea1922c4c50b7b669022333fc1b40f`.
  Origin and download digest are recorded in `toolchain/llvm-download.json`.
- Installed MSVC 14.51.36231 and Windows SDK 10.0.26100.0, x86 libraries.
  Explicit INCLUDE/LIB paths are necessary with this portable compiler.
  Its COFF linker is the same `ld.lld.exe` copied under `lld-link.exe` in the
  disposable toolchain; no system tool installation was changed.
- Pinned Python packages: `tools/forerunner-build-requirements.txt`.
- Xbox maps copied under the user's authorization; input hashes are in
  `data/inputs.json` and `multiplayer-data/inputs.json`. No game data is tracked.

## Candidate compilation and native smoke checks

Native co-op voice context, base `193196a0ac`, 15 November:

- The native co-op predicate requires **no** multiplayer engine. The former
  Chupathingy voice gate required an engine and therefore always classified
  co-op as lobby voice. `network_game_client_in_game` now owns the native session
  phase; both voice providers reuse it. Current owned-unit, live/type and valid-
  coordinate checks protect host routing and local placement. No packet, codec,
  capture policy, host setting or microphone permission change.
- **17 connected MSVC x86 cases pass**, compiling the actual phase/co-op helpers,
  both voice classifiers, host world/position handoff and actual Delta router with
  its native headers. Cases include near/far co-op, radio, postgame/lobby, missing
  session/world/player data, dead/stale/invalid units, vehicles, enemy proximity
  and disabled channels. Restoring either the engine-pointer gate or unowned-unit
  positioning is detected. World/platform adapters remain fixtures.
- Windows64/bgfx/OpenXR builds incrementally in the retained non-LTO environment
  (`build/native-voice-context-build.log`). Binary SHA-256:
  `409c06edcd91557bbf257ff827d77b540236e271ef1af061ec69bc626eb36bea`.
  Existing private A30 runner, `HALO_VOICE_TEST=tone`,
  `HALO_VOICE_CHAT=push_to_talk`, `HALO_VOICE_CHANNEL=proximity`,
  `HALO_NET_VOICE_LOBBY=false`, dummy SDL audio: **PASS**, 37 matched gameplay
  seconds, mean/max player distance 0.039/0.078; no persistent divergence.
- Both peers log synthetic input in place of the microphone, Opus encoding,
  private relay and decoded proximity playback (route/channel **2/2**). Host/client
  have 27/28 voice reports, zero reported lost/late frames, mono 48 kHz 16-bit
  decoded WAVs with 1,333,440 / 1,336,320 samples, RMS **0.175643 / 0.175644**.
  The inherited tone bypasses physical capture and held-PTT input; no microphone
  opened. This proves synthetic native transport/placement/decoding, not physical
  microphones, controller PTT, audible 3D/stereo/obstruction or headset behavior.
- Compact evidence: `build/native-voice-context-smoke/` logs/results; existing
  A30 input provenance `build/native-gameplay-inputs.json` is reused. Original
  hashes remain unchanged. Peer runtimes/maps and measured synthetic WAVs are
  removed. Linux/other targets, party bridging, cross-region audio and actual
  OpenCE/Delta voice interoperability remain unverified.

Firefight pursuit ownership/allegiance, base `b80ee6b437`, 15 November:

- Actual `firefight_pursue` now filters by native actor hostility, live owned
  player handle and quit state before applying Faber's enemy/sight/path effects.
  Native allegiance/prop handlers still own team changes. **10 MSVC x86 focused
  cases pass**, including ally-nearest, all-allied, native team change, stale
  full-handle ownership, departure, missing/dead body, swarm and inactive actor.
  Removing hostility or ownership protection fails the corresponding regression.
  These adapters do not prove native alliance-change behavior.
- Windows64/bgfx/OpenXR **compiles**, existing non-LTO cache, only dependent
  objects/link (`build/native-firefight-pursuit-build.log`). Binary SHA-256:
  `b2abdb2b892503617c2cda5e2e046b786ed60bd047c563f5b2056bc7ca2260cf`.
- Existing private `net_compare.py` B40/co-op runner, one finite wave/one initial
  enemy, normal aiming/fire input, native actor readback once a second. The first
  35-second run passes synchronization but stops at preparation and is not pursuit
  acceptance. The longer run reaches a genuine **wave clear, 100 points, victory,
  postgame and pregame on both peers**. Tracked handle `e4c900e7` has three live
  samples per peer, horizontal movement **1.301527 host / 1.344849 client** world
  units, observed normal damage and death on both. No scripted damage/kill, new
  comparison tolerance, rendered capture or hardware claim. Gear/medical policies
  remain off; this does not reopen their existing acceptance investigations.
- Existing `forerunner_actor_check.py --require-damage`: **PASS**, 22 snapshots /
  153 unit comparisons, maximum position difference 0.095915, nine common movers,
  three damaged units and one common death. Existing corpse-body normalization
  stays unchanged, with raw differences retained in its JSON. Player comparison
  records 49 matched seconds with no persistent divergence, mean/max position
  0.053/1.272, drift max 0.045668. **The original timed-run verdict is ERROR**:
  the completed encounter supplies 50 seconds against the requested 90; it does
  not meet that run's duration/sample requirement. No threshold was relaxed and
  no follow-up run was manufactured to replace that result.
- Evidence: `build/native-firefight-pursuit-wave/` (raw logs, original result and
  `actor-agreement.json`), preparation-only `build/native-firefight-pursuit-smoke/`,
  input provenance `build/native-firefight-pursuit-inputs.json`. Authorized source
  hashes are unchanged; both attempts' copied maps, saves and peer runtimes are
  removed. Native ally/faction-change scenarios, defeated/lives paths, authored
  Zombie candidate, VR, rendering and non-Windows play remain unaccepted.

Shared native-cache equipment, base `8f315791c1`, 15 November:

- Optional default-off `game.shared_gear` reuses native loaded-weapon admission
  for selected/discarded cross-cache gear. The existing loadout validator shares
  that same implementation; target map/checksum validation of snapshots remains.
  Version-1 codec, file backend, ownership, escrow and wire formats are unchanged.
- **15 gear-source and 12 connected Extraction/Survival workflows pass**, MSVC
  14.52.37025 x86 `/O2 /W3 /WX`. Coverage includes rebuilt-cache opt-in, strict
  default/per-cache choice preservation, target loaded-tag/flag/magazine rejection
  without stash mutation, exact ammo/age and persistent item identity, cross-map
  native grants/refunds, confirmed foreign-cache discard, escape and finite-
  Survival recovery. Bypassing native admission is detected; the existing
  uncertain-choice negative control is updated and still detects its regression.
  These use bounded world/filesystem adapters, not played maps or real save files.
- `ninja windows64 -j6`: **PASS** with existing non-LTO/bgfx/OpenXR configuration
  and cached dependencies. Logs: `build/native-shared-gear-build.log` and
  `build/native-shared-gear-final-build.log`. Only dependent native units/link
  rebuild; no new dependency preparation or renderer changes. Source scratch is
  removed. Actual shared-cache gameplay, Linux/other-target execution and hardware
  acceptance remain open. The preceding A30 native result belongs to its earlier
  executable; it is not new-feature acceptance. Existing missing authored-hub
  acceptance and protocol/revival evidence are not investigated again here.

Native Extraction control handoff, base `6c702d327d`, 15 November:

- `extraction_control_touched` now preserves native control state/effects only
  after successful deployment or accepted activation, and rechecks native power,
  usability and one-use locks on the host. The existing connected Extraction
  harness includes the actual `device_can_change_position`, `control_touched`
  and `control_toggle`. Six MSVC x86 `/O2 /W3 /WX` workflows pass: native controls,
  loop, grant-failure, authority, binding and pending settlement. Restoring the
  original swallowed deployment signal fails the native-controls case. OS/world
  adapters remain fixtures; this is not authored-map or native persistence proof.
- Restored one root-local toolchain/cache. The existing downloader verifies the
  same pinned bx/bimg/bgfx archive hashes, retains licenses and applies all nine
  existing patches without initializing nested repositories. Installed MSVC
  14.52.37025 and SDK 10.0.26100.0, LLVM-MinGW 20261104 (digest above), Ninja 1.13.0.
  `configure.py --portable --without-ffmpeg --with-openxr --lto=off`, then
  `ninja windows64 -j6`: **PASS**. bgfx/OpenXR are included; rendering/stereo are
  not exercised. Expat emits LNK4217 local-import warnings; native menu/lobby
  startup below works. Full LTO was stopped after excessive optimization time;
  a link-only LTO=0/codegen=0 attempt failed on an existing credits-string symbol.
  No credits/source workaround was applied. Optimized full-LTO linking remains
  unresolved; use the established non-LTO verification mode until revisiting it
  is necessary. Logs: `build/native-gameplay-nonlto-{config,build}.log`.
- Existing `tools/net_compare.py`, same freshly compiled executable on both
  peers, `--maps a30 --variant coop --seconds 35 --skip 5 --start 8 --timeout 100`,
  with `HALO_EXTRACTION=true` and `HALO_NETWORK_TEST_ACTORS=5` on both:
  **PASS**, 37 seconds compared, unchanged tolerances, position mean 0.042 / max
  0.118347 world units, aim max 1 degree; drift max 0.013139 across 802 samples.
  Three grenade and one ammunition mismatched seconds stay within the existing
  tolerances; 14 client corrections. Native logs show co-op snapshot traffic,
  both players moving, weapon/grenade changes and no observed assertion.
  Actor telemetry stays zero in this bounded opening section: do not claim AI
  encounter progression, authored Extraction acceptance, rendering or human play.
- First staging attempt omitted the stock lobby prerequisite `carousel.map` and
  timed out in the menu with an explicit missing-map log. Correcting the inputs
  to only `ui.map`, `a30.map`, `carousel.map` passes without another engine build.
  Authorized originals were read-only, copied/verified by SHA-256, and rechecked
  unchanged afterward. Both peers use isolated saves and local gameplay, with
  public lobby/sharing/downloads disabled; ordinary startup still refreshes
  public metadata. Runtime/map copies are removed after both attempts.
  Compact logs/results: `build/native-operations-smoke-complete-inputs/`; the
  failed run's logs remain in `build/native-operations-smoke/`. Input provenance:
  `build/native-gameplay-inputs.json`. Compiled executable SHA-256:
  `c9403a652b789e1e392df27664542ea9cf32265a319918390f0ea4b644cc7852`.

Connected AA regression repairs, base `861a6497ce`:

- The previous FXAA fixture injected a mode and missed the native reader's old
  FXAA-to-MSAA remap. The fixture now compiles the actual native choice table,
  reader, selector and bgfx pass together. Saved FXAA fails before the production
  repair and passes after it. **10 MSVC x86 workflows pass**, including switching
  FXAA/MSAA/off, unchanged SMAA/SSAA fallback, preserved stored preferences,
  OpenGL SMAA/SSAA and returning to cached FXAA shaders.
- The OpenXR pipeline fixture now also compiles `bg_target_find`. It reproduces
  material reads bypassing the owned MSAA eye target before the repair. After
  routing reads to the active draw target, **9 MSVC x64 workflows pass**, retaining
  existing eye, sample, resource failure and queue/release checks. The two defects
  are preserved as negative controls. Installed MSVC 14.52.37025 / SDK 10.0.26100.0,
  `/O2 /W3 /WX`; all disposable repository-local output removed.
- These strengthen compiled source evidence; GPU/runtime calls remain fixtures.
  No actual driver compilation, rendered comparison, headset, timing, full-engine
  build, gameplay acceptance, user assets/save mutation, external staging or push.
  The earlier isolated pass tests did not prove these settings/material paths.

Inherited model Light effects on bgfx, base `1a1dfcac9b`:

- Installed MSVC 14.52.37025 x64 / SDK 10.0.26100.0, `/O2 /W3 /WX`
  compiles real shader selection, optional startup/retirement, native texture
  binding, shader preparation/collection and shared GLSL emit/rewrite functions.
  **15 workflows pass**: vertex/per-pixel variants; pending vertex/pixel jobs,
  failed links and full native fallback; capability limits and partial startup
  cleanup; missing/failed/invalid-volume fields; selected-slot/view changes;
  Vulkan/Metal/D3D11 source rewrites; recorded/pending shader preparation.
  The first compile caught implicit boolean-to-float initialization warnings;
  explicit float values fixed production source before these passing results.
- **10 existing model-lighting source regressions** recompile/pass on MSVC x86,
  including Classic, async/link fallback and shared FXAA rewrites. Three broken
  controls are detected: a conflicting texture binding, admitting a non-volume
  field and retaining an effect mask after shader fallback. Native draw ordering
  and preparation connections are inspected; both existing Video menu styles
  regenerate/parse and changed Python syntax passes.
- GPU/compiler-job/OpenXR APIs are fixtures. Backend rewrites are not GPU shader
  compilation. No full engine build, rendered model/field, native map transition,
  hardware stereo, screenshots or measured GPU/CPU costs are claimed. Existing
  native volume creation/cache/dirty-page ownership is reused; no second field
  generator, texture cache, simulation or packet change. World/ray-query AO and
  OpenH1 enhanced-lighting parity remain OPEN. Disposable check outputs are
  removed; no original map/save, Spark/upstream file, push or release.

Individual inherited Light effects, base `485fa43a12`:

- MSVC 14.52.37025 x64 / SDK 10.0.26100.0, `/O2 /W3 /WX` compiles the
  actual `lighting_config.c` through the existing harness. **5 workflows pass**:
  unchanged Off/Low/High/Auto and software/weak-device policy, each custom part
  independently, saved-choice reload across mode switches, no per-frame setting
  rereads, and unknown-mode/unrelated-setting fallback. Three additional
  compilations with Android, GL ES and server guards keep Custom disabled.
- MSVC x86 compiles/passes **6 native-menu workflows**, including custom Light
  effects preview, Cancel, existing writer save and reopen. Both generated Video
  styles parse; all twelve desktop-only rows match registered boolean settings
  and existing effect consumers. Changed Python syntax passes. No new writer,
  storage format, gameplay packet or visual implementation is introduced.
- Pinned Faber/Forge/GulchCE settings files were inspected read-only through
  GitHub, without creating a checkout. Exact pins/blob identities and remaining
  options are in `UPSTREAM_FEATURE_MATRIX.md`. These are declaration/consumer
  comparisons and compiled fixtures, not proof of rendered visual parity.
  Real menu navigation/effects, stereo and dense-encounter cost remain OPEN.
  No live GPU, game, microphone/headset, original saves/assets or other repository
  was touched. All repository-local compile scratch was removed.

OpenXR MSAA through the existing renderer, base `6465f3b2a4`:

- Installed MSVC 14.52.37025 x64 / SDK 10.0.26100.0, `/O2 /W3 /WX`
  compile the actual eye acquisition, target/sample selection, framebuffer cache,
  resolve, frame submission and alpha-test shader-preparation functions using
  the existing source-extracting harness. **9 workflows pass**: stereo handoff,
  BGRA/RGBA/depth/intermediate capabilities including disjoint masks, reuse/
  resize retirement, off/menu, allocation and framebuffer failure, failed resolve,
  invalid/reused image contracts and logical viewport changes. Allocation failure
  remains cached rather than retrying every frame. Runtime images are not freed.
- Three broken controls are detected: mismatched depth/intermediate samples,
  skipped resolve and allocation per frame. The **9 existing FXAA source cases**
  recompile/pass on MSVC x86; **5 existing format checks** pass. Existing Video XML
  is regenerated/parsed; changed Python syntax passes. Test scratch is removed.
- GPU/OpenXR calls are fixtures, not a live runtime or driver. No headset, game
  launch, full-engine build, GPU shader compile, actual screenshots, performance
  measurements or target/hardware acceptance is claimed. World/ray-query AO,
  bgfx HDR and enhanced Light effects remain unfinished. No assets, saved data,
  packets, upstream/Spark files, branches or remotes are changed; no push.

Shared pre-HUD FXAA, base `f84773a792`:

- Installed MSVC 14.52.37025 x86 / SDK 10.0.26100.0, `/O2 /W3 /WX` compile
  the actual bgfx pass, view/copy helpers, target rectangle and release code
  through the existing source-extracting harness. **9 cases pass**: clipping,
  split/eye view ordering, same-size reuse/resize retirement, off, pending
  shaders, failed link, texture/framebuffer allocation failures and view/uniform/
  target limits. The source copy and filter share the window scissor; GPU API
  calls are a fixture, not a driver or headset. An initial fixture compile lacked
  DWORD/C boolean declarations; correcting that fixture resolved it.
- Three source mutations are detected: writing destination alpha, dropping
  resize retirement and breaking outer texel-centre clamping. Shader pointers
  are cached after their first request; repeated passes/resizes do not rewrite
  or hash their source again. Allocation failures do not loop every frame.
- The existing shader-rewrite fixture compiles/passes for Vulkan, Metal and
  D3D11 with the actual shared FXAA source, metrics/bounds and sampler binding.
  OpenGL's program builder calls the same source getter. Native hook ordering
  remains before HUD and after tone mapping, inside the primary view.
- These are direct compiled fixtures, not a pytest suite, GPU shader compile,
  full engine build or rendered acceptance. Current root checkout still lacks
  a usable full native toolchain/dependency cache and runtime data. Visual
  parity, real stereo/linear encoding, map/resize transitions and GPU costs
  remain OPEN. No external staging, nested repository, game launch, asset/save
  mutation or push. All `.pytest_cache/gear-check-*` scratch was removed.

Shared graphics lighting and native presets, base `32e88a25f7`:

- Installed MSVC 14.52.37025 x86, SDK 10.0.26100.0, `/O2 /W3 /WX` compile
  real-source functions extracted by the existing fixtures. **10 graphics
  cases pass**: Classic, point/distant lights, unrecognized programs, compiler
  readiness in either stage, failed link, immediate/streamed cache separation
  and GLSL rewrites for Vulkan/Metal/D3D11. The real native light-register
  uploader supplies all twelve registers and skips extra uploads for Classic.
- **5 native-menu workflows pass**: prior account-action cases plus graphics
  preview/Cancel, manual Custom and OK/reopen. The existing source combiner's
  MCC/legacy test passes. Disabling lighting, removing shader fallback, writing
  during preview and suppressing Custom reporting each fail their controls.
- Existing Video generators produced CE XML and the Xbox-style page's shared
  preset row. XML parsing, generator equality and Python syntax pass. A fixture
  lookup initially assumed an unsized array, then omitted a required constant;
  both fixture issues were corrected without changing engine behavior. The
  Xbox-style page references CE help/widgets rather than repeating their text;
  verification follows those references. No substitute test framework was added.
- This is direct fixture compilation/execution, not a pytest run, full engine
  build, GPU shader compilation or rendered acceptance. Metal/D3D11 here describe
  rewritten shader source, not execution on those APIs. No owned usable engine
  build, toolchain/dependency cache or map data remains inside this checkout for
  the required native smoke/screenshots. Do not revive the removed external
  staging or create a nested project/repository copy to work around that gap.
- World/ray-query AO, compatible-GPU execution, unsupported-GPU fallback,
  map transitions, stereo effects, identical-camera Classic/Enhanced captures,
  dense encounter GPU costs and target-specific acceptance remain OPEN. The old
  shadow comparison's sample shortfall is unchanged. Scratch was local and removed;
  no maps, saves or other repository files were modified, and nothing was pushed.

Confirmed stash discard, base `e08f85816`:

- Existing actual-source gear fixture: **14 cases pass**, including a full
  32-item stash, exact-item removal, client/cache/generation refusal, reopen,
  active-reservation protection and failed/unconfirmed write retries.
- Existing connected Extraction fixture: **25 workflows pass**, including
  preview/confirmation delay, Cancel, published-save retry while standing,
  expiry, hub exit, new native body, vehicle entry, changed/revoked owner and
  incapacitation. Prior Extraction, finite Survival and medical cases still pass.
- Installed MSVC 14.52.37025 x86, SDK 10.0.26100.0, `/O2 /W3 /WX`. These are
  direct compiled fixture runs, not a pytest run, full engine build or native
  gameplay. The generation negative control was detected during development.
  OS locking/replacement is unchanged and not re-proven by the fake filesystem.
- Generated includes, objects and executables used repository-local disposable
  `.pytest_cache/gear-check-*` scratch, removed after each run. No game assets,
  personal inventories, other repositories or headset devices were accessed.

Durable native loadout choice, base `2ecf1877d`:

- Installed MSVC **14.52.37025**, Windows SDK **10.0.26100.0**, x86 C11 `/O2 /W3
  /WX` compile the existing actual-source gear and connected Extraction fixtures.
  Generated includes came from the existing harness generators; no engine copy,
  replacement harness or new toolchain was created. Pytest itself remains absent;
  these are direct compiled fixture executions, not a claimed pytest run.
- **11 gear cases pass**: existing authority, escape/reopen, loss, uncertain
  write, corruption and cache protections; durable choices across reopening,
  failed/unconfirmed writes, failed-grant refunds, recovery/ammo and independent
  cache preferences. Disabling the pending-choice guard fails `choice-failure`
  as expected. The disk codec/version/size, item identities and writer are kept.
- **21 connected source workflows pass**, including the new terminal choice,
  prior Extraction/shared-loot/death/restore/pending cases, finite Survival and
  medical cases. The saved-choice case exercises an uncertain terminal write,
  retry without a second cycle, record reopen, native equipment grant, recovery,
  redeployment and finite-Survival reuse of the same chosen primary with three
  recovered rounds. Its final cross-mode extension was recompiled and passed.
- The first connected MSVC compile caught an inherited long-to-short local-player
  iterator conversion; its local variable now matches the native short API.
  Warnings remain errors. No comparison tolerance or acceptance gate changed.
- Generated headers, objects and test executables stayed in one tiny disposable
  `.pytest_cache/gear-check-*` area inside Forerunner and were removed afterward.
  No original saves, game data, Spark files, headset devices or external staging
  were accessed. Existing native OS-lock/atomic-replacement code is unchanged and
  not re-proven by its fake filesystem. A full engine build, actual terminal
  gameplay, native multiplayer persistence and Linux/VR execution remain open.

Faber shadow-budget graphics reuse, base `d13303555`:

- `verification-87521711b-001/graphics-shadow-menu-final-configured.log`:
  **10 passed**. Existing harness compiles the real native shadow helpers/map
  lifecycle: stock behavior, ranked fading, shared same-frame stereo decisions,
  independent windows, bounded history, cinematic sentinel and map reset. Removing
  the frame-sharing guard fails the negative control. Generated menu content,
  spinner values and runtime setting are connected; existing text-fit checks pass.
  Initial fixture macro/compiler-environment failures are retained in the earlier
  `graphics-shadow-menu*.log` files. They were corrected in the fixture/environment.
- Disposable Windows64/OpenXR/bgfx compilation passed, snapshot
  `a7335cc6769343d5230afb89b8d130685ce9058adf821a28ea593aeb6885092a`;
  executable SHA-256
  `f4508e336f1ebcea93fa3c1a8660040056a0a519c3ea56ae1cda419c3c532046`.
  Log: `frn-verify-002/compile-openxr-graphics-shadow.log`.
- `native-graphics-shadow/`: hidden rendered B40 co-op with native shadow budget
  **8 versus 0**, VR/microphones off, isolated copied data. Both peers started
  bgfx Vulkan on the NVIDIA GeForce RTX 4070 Ti. Captured `frames/frame05200.bmp`
  was visually inspected: native first-person weapon/HUD, structure, effects and
  world rendering are present. No user desktop input or headset was used.
- Native synchronization result is **ERROR / insufficient evidence**, not PASS:
  **47 seconds compared**, offsets 0/1, position mean/max **0.044/0.204** world
  units, aim maximum **1 degree**, three grenade-boundary mismatches, prediction
  drift **77/288 ticks**, mean/max **0.000134/0.006119**, **187** corrections.
  Only **288** eligible on-foot samples were available, below the existing **300**
  minimum. No tolerance or coverage requirement was relaxed. Longer isolated
  coverage remains open; this run establishes rendered startup and bounded state
  observations, not accepted multiplayer graphics parity or measured GPU savings.
- All owned jobs above completed before the owner's renewed directory restriction.
  Further file operations remain inside `D:\Project Forerunner`; external staging
  and upstream checkouts are left untouched. Hardware VR, Linux execution, large
  crowds and OpenH1 AO/lighting integration remain acceptance requirements.

Native living incapacitation and held-Action biofoam, base `8d2cbb07f`:

- `verification-87521711b-001/medical-held-action-workflows.log`: **45 passed**
  in the existing connected Extraction/gear/resupply/co-op harnesses. Real source
  covers host authority, unsupported peers (including missing object sync),
  actual-death refusal, held treatment, final-tick combat/range/wall/faction
  interruption, bleedout, restore quarantine and gear loss only at actual death.
  `medical-final-controls.log`: **23 passed**, adding the native distinction
  between a one-tick Action press and its continuous long-hold gesture. These
  fake-world checks do not reproduce rendering, real packets or verified identity.
- `medical-checkpoint-configured.log`: **9 passed**, including the actual public
  epoch getter with both native-header and learned-layout epochs. Initial
  `medical-epoch-actions*.log` failures were missing Windows SDK headers/linker,
  followed by a run with the installed SDK and native linker; no production
  workaround or tolerance change was used.
- `medical-delta.log`: **2 passed**, three unrelated cases deselected. Existing
  C89 codec/session checks cover negotiated medical bytes, legacy zero reserved
  bytes, malformed schema/epoch/vitality and 5,000 random inputs. The three
  focused source/layout join checks also pass; packet sizes remain unchanged.
- Disposable Windows64/OpenXR/bgfx compilation succeeded at source snapshot
  `e68eb15a12578cb936e588283120c4870896aa5c5abe43fbf04b635d23eccd81`;
  executable SHA-256
  `cebdb17bac1364ce79fb384d112e1aaf7fe36bb5d1733f45f074e682476b7991`.
  Log: `frn-verify-002/compile-openxr-medical-held-action.log`.
  The later config description, regression assertion and checkpoint prose do
  not change gameplay behavior in this measured binary.
- `native-medical-held-action/`: **PASS**, two private copies of that binary,
  Xbox B40 co-op, synthetic held Action on the healer and held W+Action on the
  casualty. Host medical on, client local medical setting off. Native AI is
  paused; the existing single-shot simulator injures the critical player.
  Actual engine logs show living incapacitation, five-second continuous biofoam,
  the same body returning to 0.25 health on both peers, matching down-state entry
  and exit metadata at native epoch 1, and suppressed downed movement. **66
  seconds compared**, offset 0, sampled position mean/max **0.026/1.350** world
  units, one position and one alive boundary mismatch; prediction drift
  **63/1066 ticks**, mean/max **0.000120/0.006441**, **193** client corrections.
  Existing comparison tolerances were unchanged. Native scripted death later
  kills the other player; it does not prove corpse revival refusal for the
  treated casualty, which remains a focused-source check.
- Failed probes are retained: `native-medical-interaction` scheduled cues past
  its end; `native-medical-interaction-fixed` supplied default Slayer on a solo
  map and invalid cue separators; `native-medical-treatment` used parenthesized
  script expressions instead of console lines; `native-medical-treatment-console`
  exposed `damage_object` accepting a missing scenario tag (NONE), now guarded in
  both native script damage helpers. `native-medical-native-shot` reset health
  too early and the shield recharged. The subsequent timed probe and diagnosis
  found real client divergence: the public epoch getter returned the unbound
  learned-layout epoch instead of the active native snapshot epoch. The epoch
  repair restores synchronization. Treatment still stopped after one tick
  because native queues latch Action. Reusing the existing unlatched long-hold
  gesture fixes that cause; temporary diagnostics have been removed.
- `native-medical-legacy-fixed/` passed **2/2**, retained x86 version 44 and x64
  version 45 in swapped hosting directions, medical off. The earlier
  `native-medical-legacy/` failed admission before the explicit bounded 44/45
  bridge; that failure remains recorded. Final compatibility after the epoch
  getter repair, `native-medical-final-legacy/`, also passes **2/2** swapped-host
  games: **34 seconds** each, offset 0, sampled position mean/max
  **0.042/1.287** and **0.045/1.349**, one position boundary mismatch each;
  prediction maximum **0.032693/0.007611**, **141/140** client corrections.

This proves a bounded native medical interaction, not human acceptance, Black
Echo, independent squads, actual PvPvE death looting, recovered rewards, hardware
VR, Linux execution or connected-region gameplay. Original maps, Spark, personal
profiles and save records were not modified.

Finite Survival/shared gear, base `0f8bf79f3` plus the connected mode changes:

- `verification-87521711b-001/survival-gear-workflow.log`: **37 passed** using the
  existing asset-free harness. The actual Extraction/session/gear/equipment code
  and native director outcome getters cover finite success, failure/abort, live
  owner admission, death/paid native respawn, pending escrow and lobby wait,
  checkpoint quarantine, unchanged recovered ammo and same-cache Survival-to-
  Extraction reuse. Forcing failed phase-4 outcomes to success fails the negative
  control. Existing resupply, gear and co-op wipe checks also pass. Native actor
  spawning, physical player behavior and real verified identity are not simulated.
- The first paid-respawn fixture reused the dead body's stale parented weapons;
  capture correctly refused them. The fixture now models a new native biped's
  fresh inventory. No production ownership guard was weakened to make it pass.
- Existing Windows64/OpenXR/bgfx export builds incrementally:
  `frn-verify-002/compile-openxr-survival-gear.log`. Snapshot
  `8b28d8749a9be951d0499a3e771f8540cc3a580216d7c52a9bce6d4711e62c3f`,
  binary `dad2038465913a13c08a2b23fc8808dd7d3053d38080684f2a4895e1fee14931`.
  Later changes only add checks/docs and clarify the source header comment.
- One private x64 host/x86 peer B40 co-op smoke with finite Firefight/shared gear
  requested passed: 34 matched seconds, tick offset 0; mean/max sampled separation
  0.040/1.350 units, one isolated position mismatch; predicted error 63/360 ticks,
  mean/max 0.000431/0.006691 units. Tolerances unchanged. Evidence is in
  `verification-87521711b-001/native-survival-gear`; the host reached native
  director preparation/shared-life notice. No `.gear` records or successful
  finite-victory banking were observed with these synthetic test players.
  This is bounded native compatibility/preparation, not successful Survival,
  persistent-owner admission, native reward recovery or gameplay acceptance.
- Shared lives, native respawns and authored HaloScript/director ownership remain
  with existing systems. Default-off finite gear policy shares the same sessions,
  lock/codec/escrow and native object operations; zero-limit endless runs do not
  reserve gear without a recovery path. No new packets, editor, storage writer,
  framework, global pool limit or original asset/profile/save change.
- The later full Persistent Spartan Operations directive is preserved under
  `docs/forerunner/`. Spark `e472e79` was inspected read-only: native logic/encounter
  authoring exists; no reviewed Black Echo/per-squad quest export was found in
  the inspected source. Its required map/mission/event/region/audio handoff is
  recorded in the existing contract. No quest, six-member squad, revive or
  multi-region gameplay support is claimed from these gear results.

CI publication safeguards after the Extraction milestone:

- Existing `tools/test_build_workflow.py` reused: **5 passed**, 32 deselected,
  `verification-87521711b-001/ci-publication-guards.log`. Draft conditions are
  evaluated with approved/default inputs, push/PR/schedule events, own/upstream
  repositories, master/main/unreviewed/tag refs and failed/skipped dependencies.
  Automatic Forerunner updater identity stays off even with inherited release/
  nightly input values. No destructive release mutation remains in those jobs.
- Three previously ungated native-workflow jobs now wait for the existing source
  gate; its master/main/release-* admission was extended without admitting other
  `ma*` branches. The missing selected source ref in its web package job was fixed.
  Additional existing shell-gate fixture cases cover master/maintenance, but cannot
  run here without a POSIX shell and remain unverified. No shell/install framework
  was added. Windows collection now skips the existing sh/jq probe when sh is absent.
- Broader static checks exposed inherited self-saving/unguarded Android cache
  policy differences. Both assertions also fail against unmodified `87f988317`,
  confirmed read-only in `ci-inherited-baseline.log`. They were not hidden or
  rewritten; this is not a claim that the whole inherited workflow suite passes.
- Existing native/browser artifacts and supported platform package paths remain;
  only explicit manual requests in `LeftoverProductionsTeam/Project-Forerunner`
  may prepare new draft tags/assets. Old releases/tags are neither deleted nor
  overwritten; public publication, signing and update activation remain separate.
  Map-index publishing is disabled; the inherited container publishing job already
  excludes this repository. Spark CI was inspected read-only. No GitHub workflow,
  draft, release, push, tag, registry upload or updater activation was executed.
  Actual CI execution and Windows/Linux/macOS package acceptance remain open.

Connected Extraction/shared gear, base `143c02c40` plus the owner-approved record
implementation and connected gameplay source:

- One per-owner version-1 record uses native stable-file exclusion and flushed
  atomic replacement. Existing pytest/asset-free harnesses are reused. No database,
  extra launcher, inventory wire messages, new framework or Spark dependency.
- `extraction-workflow-checks.log`: **29 passed**. Nine connected Extraction checks
  execute the actual mode, gear codec/transactions and native equipment helpers
  against bounded world/identity/file adapters. They cover separate local/remote
  stashes, preserved ammo/battery/grenades, transferred recovered-item identity,
  stale-owner refusal, death/disconnect/recycled-handle loss, failed native grant
  cleanup/refund, timerless ready state, optional markers, restore quarantine and
  published-but-uncertain escrow retry. Removing native parent ownership makes
  the transfer negative control fail. Seven gear checks include failed-run and
  codec/corruption recovery; nine existing co-op wipe checks remain passing.
- Four of those 29 checks compile/run the real Windows native file backend:
  bounded binary reads/replacement, competing process exclusion, lock release on
  killed owned process, abandoned staging recovery and hard-link refusal before
  truncation. They do not establish sudden power-loss durability or game-network
  identity correctness. POSIX source is implemented but not compiled/run here.
- Incremental existing Windows64 OpenXR/bgfx build succeeds with all connected
  runtime code. Final export snapshot
  `c01ee9a8054f663c0f9a7833ef587645a2c4c45e8fc23ba76d34cfcf9d5494a6`,
  binary `62695b1188cf70900c6865e2a064231e8ae740af69fe6e49ec827bf583ef1f64`;
  log `frn-verify-002/compile-openxr-extraction-workflow.log` (sibling of the
  evidence root). No unrelated engine rebuilds. The earlier functional build
  used for native smoke has snapshot
  `1fe6d85185dfb0cd8be99603e9088a36d9d57ac7c585184de8a3c124b71ee102`,
  binary `ef09e200c08a35b456145db18d1791586577e0e65a71a02eda2ba5b4b23d2505`.
  Subsequent runtime changes only update setting help/header comments; fixture
  additions and milestone documentation do not change gameplay behavior.
- `verification-87521711b-001/native-extraction-compatibility`: private loopback
  B40 co-op, new x64 host versus retained x86 peer, disposable maps/config/saves,
  microphones/public networking/downloads/updates off. **PASS**, 34 matched seconds,
  tick offset 0; mean/max sampled position 0.040/1.350 units; one isolated position
  mismatch at tick 960, identical weapons/ammo/health there. Predicted local-player
  error 63/360 ticks, mean 0.000431/max 0.006691 units. Existing scripted hits run
  every four seconds after the host sample, so that boundary is a plausible cause
  of the isolated mismatch, not a proven simulation defect. No tolerance changed.
  The prior `native-extraction-gate` run was **insufficient**, despite zero sampled
  differences: campaign transport/death supplied only 231 required on-foot ticks.
  Both outcomes/logs remain retained. No `.gear` records were created on this
  non-Extraction stock map with Extraction requested on the host.
- This is compiled/automated implementation plus bounded native compatibility,
  NOT a native multiplayer Extraction, Survival, headset or gameplay acceptance
  claim. Real authored hub/terminal use, late-join/death placement, native gear
  transfer/escape/reopen/redeployment and host-bound identity still require an
  isolated compiled-map session. Spark read-only review at `e472e79` confirms all
  hub starts are checked, but its current runtime pin/cache deployment needs the
  handoff described in `SPARK_INTEGRATION_CONTRACT.md`. No original assets,
  personal profile/identity/save data, Spark files or remote state were changed.

Windows64 OpenXR/Vulkan integration, base `3d5f28dcc` plus tracked repairs:

- Existing configure/Ninja path built with `--with-openxr`, bgfx enabled, optional
  FFmpeg omitted. Pinned bx/bimg/bgfx and digest-checked OpenXR 1.1.63 headers were
  obtained only in the owned export; unchanged third-party licenses remain there.
  Initial x64 compilation exposed a native script address passed as a host pointer
  and missing declarations in Extraction, MCC skulls and native actor readback.
  Repairs reuse `xbox_pointer` and existing declarations; no ABI or protocol changed.
  All enabled VR input, rendering, menus, Vulkan interop and patched bgfx units link.
- Final compiled snapshot:
  `786d6058e89500c80a8749f1049f839c4f6fa04b87585c20c3635e29aadfe061`;
  binary SHA-256:
  `d87150b7a5db734f72d522f875b4710b7bf4ce0a72453f580c7948608e2a3a45`.
  Existing export: `C:\Users\patri\AppData\Local\Temp\frn-verify-002\source`.
  Target manifest beside it: `forerunner-openxr-build.json`; configure/compile logs
  `*-openxr*.log` preserve failures and incremental repairs. Earlier x86 manifest
  and failed-pass snapshots remain intact; no duplicate build system was added.
- Focused real-source checks: **24 campaign/script tests**, **8 shared XR input
  tests**, **12 comparator tests** pass. Encoded script arguments replace the old
  fixture's host-pointer shortcut. Controller checks cover native face/grip/stick/
  trigger mappings, focus/disconnect, pause priority, PTT release/rearm, tracking,
  menus/reference changes, privacy and axis conversion; they simulate located
  actions, not a headset/runtime. Logs under `verification-87521711b-001`:
  `openxr-script-addresses.log`, `openxr-input.log`, `openxr-comparison-coverage.log`.
- Initial Vulkan/x86 combat run matched only one second because native log cadence
  retained a slow first-render tick offset. Its original PASS is **insufficient**:
  rejudging now returns ERROR for inadequate matched coverage. The first invocation
  also used an unknown `HALO_VR_ENABLED` variable, so it covered VR-off rendering.
  Logs/rejudged report: `native-openxr-desktop-smoke*`. Native sampling now follows
  absolute simulation seconds and judging requires at least 75% of requested
  seconds to match; existing distance/time/drift tolerances are unchanged.
- Corrected `HALO_VR=true` run used the same owned map copies, hidden real Vulkan
  rendering, existing x86 peer and scripted combat/death inputs. `XR_RUNTIME_JSON`
  named an absent isolated file to prevent headset activation; the actual branch
  reported **installed loader unavailable**, then continued flat-screen Vulkan.
  **PASS: 32 matched seconds**, offsets 0/1 tick, sampled position mean/max
  **0.432/22.766**, aim max 1 degree, five shield and one position mismatches,
  one client correction. Predicted drift: **141/848 samples apart**, mean
  **0.000188**, max **0.021676** world units. The 22.766-unit sample is host tick
  330/client 331: the host logs before `network_test_gather`, the client after its
  scripted relocation; positions agree next second. Shield samples similarly
  straddle the post-log scripted hits at 120/360/480/720/960. This supports bounded
  compatibility, not exact lockstep or a new defect claim. Report/logs:
  `native-openxr-fallback-smoke.json`, `native-openxr-fallback-smoke/runs/`.
  Thirteen native framebuffer captures; `openxr-fallback-frames/frame02700.bmp`
  visually confirms world, native weapon and HUD. Both owned peers exited.
- Existing Spark reference client accepts the x64 binary's contract-1 discovery
  (`openxr-spark-discovery.log`); advertised/native protocol remain 44. No editing
  operation, new launcher, microphone capture, original asset/save write, publish
  or hardware session occurred. Stereo, physical interactions, physical devices,
  full matches and Linux/macOS acceptance remain open. Deferred inventory settlement
  is not supplied by this build milestone.

Firefight shared-equipment follow-up on `c6f9255c2`:

- The new focused check first reproduces `firefight_resupply_players` modifying
  reserve ammunition through a stale slot whose weapon belongs to a different
  unit. The repair compares the native parent to the player's full unit handle.
  **6 passed in 0.57 seconds**: owned ballistic reserve, transferred/detached gear,
  owned/foreign batteries, ineligible players and an ownership negative control.
  Existing harness compiles the actual production function; this is not physics,
  network transfer or persistence simulation. Logs under
  `verification-87521711b-001`: `resupply-ownership-{repro,fix}.log`.
- The same disposable Windows x86 build resumed with six build steps (changed
  gameplay object, existing build identity dependents and link). Source snapshot:
  `ff3c55854e939cf26257d3292dda56579eb7b557ff6ad268155d7bf7add13b1a`;
  binary SHA-256:
  `8d909af34044a1f95e98c8e86710e6b3c6d60d5c0c3f8d7bfe84f9431c4f5196`.
  Manifest: `C:\Users\patri\AppData\Local\Temp\frn-verify-002\forerunner-build.json`;
  link log beside it: `compile-resupply-ownership.log`. Prior manifest preserved
  as `forerunner-build.before-resupply-ownership.json`.
- Existing `net_compare.py`, same binary both peers, B40 `coop`, stationary native
  aiming/fire, host encounter/resupply enabled, no scripted hits/deaths:
  **PASS**, 62 seconds compared, tick offset 0. Wave one records two final enemy
  deaths and score 200; both peers receive its clear, ammunition resupply and
  reinforcements notices, then wave two starts. Null renderer, private loopback,
  copied data/saves/config, microphone/public networking/downloads off.
  Player position mean/max difference **0.015/1.350**, transient mismatches in
  one position second and one kills second, **153 client corrections**.
  Per-tick drift **57/1130** apart, mean **0.000106**, max **0.006441** world units.
  Existing tolerances unchanged. Report/logs under `verification-87521711b-001`:
  `native-resupply-smoke.json`, `native-resupply-smoke/runs/b40.AB.1/`.
  Both owned processes exited; original B40/UI hashes match
  (`resupply-source-map-hashes.{before,after}.json`).
- This verifies ordinary native resupply/synchronization through one wave and
  into the next, not a full three-wave encounter, forced stale-ownership transfer,
  recovered loot, durable settlement or Linux/VR/human acceptance. No save writer,
  protocol, renderer or second director was added.

Inventory checkpoint, base `87521711b` plus tracked repairs:

- Actual deferred-transfer reproducer failed before the fix: an older partial
  inventory reclaimed a weapon assigned to a different unit. Existing real-source
  harness now covers immediate/late recipients and recovery of the remaining
  equipment through a fresh host update. Removing the invalidation call remains
  a failing negative control. Initial focused integration also found eight co-op
  fixture compile failures from missing campaign/Extraction dependencies; the
  fixture now extracts the real pending-map clear and checks Extraction loss
  dispatch/retry without claiming to simulate native spawning or settlement.
- Final focused group: **58 passed in 6.55 seconds** across
  `test_retried_inventories`, `test_coop_wipe`, `test_coop_watch_host`,
  `test_hs_map_name_context` and `test_script_level_resolve`.
  Logs: `verification-87521711b-001/{inventory-ownership-repro,
  focused-foundations,focused-wipe-repair,focused-foundations-final}.log`.
- Windows x86 compilation succeeds from disposable export
  `C:\Users\patri\AppData\Local\Temp\frn-verify-002\source`.
  Two pre-existing source-only integration errors were repaired: the listener
  header lacked `real_math.h`, and menu network getters were declared after
  their first use. Only changed files were refreshed and the same build resumed.
  Final source snapshot SHA-256:
  `cf19f5ebfb17a34c3c25156e7e9c770719a7c799f71aafdfa3d9b1741b4919b5`.
  Binary SHA-256:
  `cdc78c86fc77b759dfda5c05739e440e2ea647b5a17057115625f4af41d17a56`.
  Identity/result: `frn-verify-002/forerunner-build.json`; final link log:
  `frn-verify-002/compile-menu-declarations.log` (both outside the evidence root).
  Optional FFmpeg/bgfx omitted; this does not compile the optional OpenXR path.
- Existing `net_compare.py` ran the same binary as both peers on private loopback,
  copied data/config/saves, hidden null renderer, microphone off, public networking
  and data downloads disabled. Blood Gulch with scripted shoot/death events:
  **PASS**, 26 compared seconds, tick offset 0, maximum sampled player-position
  difference **0.177**, maximum aim difference **1 degree**, one transient grenade
  mismatch, two client corrections. Per-tick drift: **151/516 samples apart**,
  mean **0.171423**, maximum **88.195320** world units. Existing tolerances were
  unchanged. Report/logs: `verification-87521711b-001/native-inventory-smoke.json`
  and `native-inventory-smoke/runs/bloodgulch.AB.1/{host,client}.log` under that
  verification directory. Both owned game processes exited. Before/after hashes
  for original Spark `bloodgulch.map`/`ui.map` match (`smoke-source-map-hashes.*.json`).
- This proves bounded native baseline synchronization, not a forced delayed-item
  transfer, durable rewards, rendered/human gameplay, native Linux, VR compilation
  or headset acceptance. Persistent inventory and remote-owner settlement remain
  open requirements; no stash or original save was written.

| Candidate / revision | Result | Evidence |
| --- | --- | --- |
| OpenCE `1519c65facbb068e44b956da2769198a83a17847` | Windows x86 compiled, exit 0 | `opence-build.log`; `opence/build/windows/halo.exe` |
| Fractum `eae91445333bc8ebfb1604e08fcedffbd5c3a558` | Windows x86 compiled, exit 0; optional FFmpeg omitted | `fractum-build.log`; `review-fractum/build/windows/halo.exe` |
| Both candidates, `--version` | Exit 0, advertised network version 44 | `smoke-opence/version.log`, `smoke-fractum/version.log` |
| Both candidates, dedicated server without maps | Correct exit 2 and missing-data diagnostic | `smoke-*/server-without-data.log` |
| Both candidates, local Blood Gulch | Native headless map load, real player movement and simulation ticks, clean timed exit | `smoke-*/local-bloodgulch.log` |

The first Fractum 12-second smoke ended in its default 15-second lobby. The
corrected test used an explicit 4-second countdown and 20-second lifetime, logging
player ticks through 390. Neither smoke establishes visible rendering or human play.
Candidate links emit inherited Expat LNK4217 warnings; linking succeeded.

## Automated source/tool checks

- Unchanged Fractum: `test_network_rules`, `test_network_test_startup`, `test_delta`,
  `test_delta_compat`, `test_map_families`: **119 passed, 73 skipped**.
  `fractum-baseline-tests.log`. Skipped cases are not acceptance evidence.
- Windows comparison tool: **30 passed, 4 skipped**. Native tests exercise private
  copies, wrapper descendants, failed startup and forced tool death; POSIX-only
  checks are skipped on Windows.
- Isolated source-build helper: **15 passed, 1 skipped**; the skipped case requires
  Windows file-symlink permission. Real disposable Git fixtures exercise preservation,
  path boundaries, source identity, concurrent edits and excluded data.
- Workshop suite was blanket-skipped upstream. Restoring its actual production
  dependencies exposed Windows test assumptions and a real disabled-folder scan
  regression. After repairing them: **135 passed, 8 skipped**. Actual parser,
  filesystem and safe-path code is compiled by the suite. With Steam folders
  disabled, the game retains its own downloaded maps without querying the registry;
  explicit base-resource discovery remains available. `forerunner-workshop-tests.log`.

## Real peer sessions

These launch compiled engines and play actual maps with scripted player input.
They are not mocked gameplay, physical multi-machine tests or human acceptance.
No tolerance was lowered to turn a failure into a pass.

| Run | Actual result | Evidence |
| --- | --- | --- |
| Initial mixed peers, minimal map fixture | ERROR: lobby setup needs stock `carousel.map` before selecting Blood Gulch | `native-crossplay.json`, run debug logs |
| Mixed peers, complete stock multiplayer fixture, 4-second countdown | FAIL both hosting directions: clients have no live players/items; zero drift samples | `native-crossplay-complete-maps.json` |
| Mixed peers, complete fixture, normal 15-second countdown | FAIL: same dead-player/object divergence; excludes short countdown as sole cause | `native-crossplay-lobby15.json` |
| OpenCE-to-OpenCE control, 18 seconds | State comparisons agree, but ERROR: only 276 of required 300 drift samples | `native-opence-control.json` |
| OpenCE-to-OpenCE control, 30 seconds, 15-second lobby | **PASS**: 32 seconds compared; mean position difference 0.043, maximum 0.098; 0 of 960 drift samples apart; no mismatched seconds | `native-opence-control30.json` |

Mixed-peer logs showed protocol-44 metadata applying an extra checkpoint-epoch
header to a native header that already contains it, followed by dropped distributed
messages. The repair separates the native-layout floor (44) from Delta's historical
wire ledger (43), preventing known native fields from being applied twice. It
preserves announced protocol 44. Real C tests reproduce published table facts, and
an old-guard negative control fails. The signed-loader-specific Python case is
platform-skipped here; future version-45+ adaptation is unit-tested, not accepted
through native peers.

## Integrated snapshot and repair evidence

- Isolated source export: `integrated-build-001/forerunner-build.json`.
  Snapshot SHA-256: `2142b3e098b1f0ff07bcbc2ed6e79d17b8b7ad21e0267a61408627bcd1e1ecf0`.
  Based on `b2bd604329c71f06c1109c632ff19ea4c29e4027` plus identified working edits.
- Portable Windows x86 debug build: **compiled, exit 0**.
  Executable SHA-256: `9861e1a45f496b16eb80fab0fd13d1b82a4e5028174411e175299f1120c09e18`.
  Logs: `integrated-build-001/configure.log`, `integrated-build-001/compile.log`.
- Combined root regression suite: **301 passed, 87 skipped**, exit 0, 56.77 seconds.
  `forerunner-regression.log`. It includes native-layout, Delta, startup, map-family,
  process ownership, source-export and restored Workshop checks.
- Repaired native mixed peer test, same maps/countdown/tolerances:
  OpenCE host / Forerunner client **PASS**, 32 seconds compared, no mismatched
  seconds, mean position difference 0.062 and maximum 0.143; 112 of 393 drift
  samples apart (28.5%, below unchanged 60% threshold). Reverse hosting remains
  **ERROR**: live host state arrives but the OpenCE client has no local player;
  zero drift samples. `native-crossplay-fixed.json`. This is partial acceptance.
- Hidden-window OpenGL run: **FAIL**, access violation `0xC0000005` after fixed
  vertex-shader compilation errors. Actual driver: OpenGL 4.5, NVIDIA RTX 4070 Ti.
  Only a startup frame was captured; it is not rendering acceptance.
  `native-render/render.log`, `native-render/result.json`. Source diagnosis is open.

An equal advertised protocol number is not proof of interoperability.

## Subsequent repairs and latest verified snapshot

The earlier failures above are historical, not the current outcome. Local commits:

| Commit | Verified change |
| --- | --- |
| `4abc536a` | Native protocol-44 layout floor; historical Delta wire ledger unchanged |
| `cbae5069` | Queue valid player additions crossing the loading transition |
| `f4959670` | Native test readiness waits for authoritative membership and requested lobby delay |
| `5a6daa2c` | Desktop fixed-function GLSL version and immediate draw declaration safety |
| `95a9a8ad` | Workshop tests and disabled Steam-folder discovery |
| `45ce45e0` | Isolated native build, process ownership, repeatable render checker |
| `9cd38e48` | Read-only versioned Spark discovery and reference client |

`integrated-build-004/forerunner-build.json` identifies the latest compiled
source snapshot, including per-file/tool hashes and commands. Source SHA-256:
`6ffae2f1afa6945c90fe19e8f1beb6387d97136c5cbbca5e6c34b705e0366b05`.
Executable SHA-256:
`0834644353aeb7040aec4da457a57b9fd8642cc1e513260eee19308185d490e9`.
Compilation exits 0. Portable debug, PGO/LTO off, FFmpeg/bgfx omitted. The export
was taken before the local implementation commits; its manifest identifies actual
working source bytes, rather than pretending those bytes were the base commit.

Latest combined regression: **390 passed, 87 skipped**, exit 0, 93.23 seconds,
`forerunner-regression-ready.log`. This covers native layout/Delta, membership and
loading regressions, map families, owned process cleanup, source isolation,
Workshop paths, real shader generation and compiled-engine Spark discovery.
New C harness cases execute production source and include old-behavior negative
controls. The skipped platform cases remain unverified.

### Native movement: latest binary versus unchanged OpenCE

`native-crossplay-ready.json`: **4/4 PASS**, each with 32 seconds compared,
30-second requested play, 15-second lobby, unchanged tolerances. AB means OpenCE
hosts; BA means Forerunner hosts. Position values are world units.

| Map / direction | Mean / maximum position difference | Apart / drift samples | Largest drift | Transient mismatched seconds |
| --- | --- | --- | --- | --- |
| Blood Gulch AB | 0.044 / 0.098 | 91 / 893 | 0.000720 | None |
| Blood Gulch BA | 0.047 / 0.102 | 0 / 960 | 0 | None |
| Beaver Creek AB | 0.034 / 0.085 | 72 / 616 | 0.032841 | Grenades 3 |
| Beaver Creek BA | 0.013 / 0.074 | 120 / 859 | 0.008004 | Grenades 4; alive/score/deaths/friendly-fire 1 each |

No sustained divergence exceeded the existing criteria. This does not mean zero
transient differences or bit-identical simulation. Each direction has at least
300 drift samples. Raw engine/debug logs are under `native-crossplay-ready/runs/`.

### Native scripted combat

`native-crossplay-queued-events.json`: **2/2 PASS**, 47 seconds compared in each
direction with damage, death, score and respawn scripting. Tested snapshot 002
predates the later readiness/second renderer fix. AB: mean/max position
0.045/0.105, 299/1410 drift samples apart, largest drift 0.02142. BA:
0.047/0.099, 338/1203 apart, largest drift **100.795601** during scripted
teleports, with two transient grenade mismatches. These debug teleports are
logged through fair-play diagnostics; they are not ordinary on-foot physics
measurements. A full finite match and repeat on the latest binary remain open.

### Native OpenGL rendering

The first shader fix removed GLSL errors but exposed an access violation in
`vertex_shader_get` during immediate loading-progress draws. The declaration is
absent for immediate draws; the second fix avoids dereferencing it and retains
the active declaration's packed mask for streamed draws. A distinct program-mask
negative control protects that ownership rule. Shader tests: **15 pass**.

`native-render-reproducible/result.json`: latest binary exits **0**, real native
player ticks recorded, **13 framebuffer captures** through frame 2880 using
`tools/forerunner_render_check.py`. OpenGL 4.5, NVIDIA RTX 4070 Ti, driver 616.92.
Earlier snapshot 003's captured Blood Gulch frame was visually inspected: map,
weapon and plasma projectile are present. Latest captures are native artifacts,
not generated artwork. Hidden/occluded presentation stalls occurred in an earlier
cold run; there is no performance or audible-audio acceptance claim.

### Spark discovery

Contract v1 advertises only `runtime.discover`. **10 compiled-engine tests pass**:
version/schema, unsupported-version refusal, no map/display requirement, no
config/filesystem mutation, no server launch, reference-client negotiation and
safe rejection of unsupported operations. The client also refuses unchanged
OpenCE before invoking the unknown flag (`spark-legacy-refusal.log`). Live
editing, transactions, standalone server/mobile/browser adapters are unverified.

## Required but not yet demonstrated

Human gameplay; full matches and campaign/co-op completion; many-player load;
non-Windows builds/peers; Firefight/Extraction/Zombies; physical VR; live Spark
editing; connected-world traversal; clean-machine release acceptance.

## Campaign-host repair and bounded native AI readback

Snapshot 005 source SHA-256:
`51bf2e7a13df5e9dfeeaa9b585c3f7e5c417b24424f53abcd1705d3e8218890e`;
executable SHA-256:
`12b60dfe75fc3d0fbf55f1e0f578b8d1106f08135bec434995702a2a7056ffdc`.
It compiles successfully in `integrated-build-005`. The campaign host assertion
was stale Slayer state: `network_game_create_game_objects` skipped co-op's
zero-valued authoritative variant. The fix always applies that variant/options.
Nine real-source harness cases pass, including two old-condition controls.

`native-coop-b40-fixed.json`: **2/2 PASS**, 92 seconds compared each direction
against unchanged OpenCE. AB mean/max position 0.046/1.287, drift 218/1553,
largest 0.046305; BA 0.035/0.102, drift 81/1112, largest 0.164551. Transient
differences: AB position 1 second/grenades 6; BA grenades 7. No tolerances lowered.
`native-mp-after-coop-fix.json`: Blood Gulch **2/2 PASS**, 32 seconds each,
zero drift in 960 samples each and no mismatched seconds.

`native-coop-ai-b40.json`: native Forerunner/Forerunner player comparison passes.
Actual world actor logs contain 65 common non-cinematic snapshots/672 unit
comparisons, nine common living/moving actors, seven damaged actors and six
death transitions. `native-coop-ai-b40-actors-semantic.json`: **PASS**. Largest
position difference 1.373198 was transient, below persistence criteria.
The first raw comparison failed only on negative corpse overkill versus zero.
Source confirms dead units leave actor control and kill replay uses zero;
the narrow rule equates nonpositive bodies only when both are confirmed dead.
147 normalized samples/raw maximum 5.166667 remain reported. Live/positive body,
death, shield, identity, seat and position checks remain active. The raw failure
is retained as `native-coop-ai-b40-actors.json`; no gameplay health was altered.

`native-coop-a10-fixed.json`: no startup assertion, but **ERROR** after 112
seconds of opening state with zero on-foot samples; not campaign acceptance.
Original failed A10/B40 host assertions and symbolization remain preserved.
Campaign fixture copies match original authorized hashes; B40:
`0A7B26D6D828E7B773D36D9D5C798B9BF4B143332301A0C0E7A3D685782EAB48`.

Focused regression: **431 passed, 87 skipped** (`forerunner-campaign-regression.log`),
plus **10 compiled-engine Spark tests passed** on snapshot 005. Final actor
semantic tool checks: **30 passed** (`actor-semantic-tests.log`, overlapping
21 earlier checks). Actor logger real-source cases/controls: 20 passed within
the regression. No full campaign, Firefight match or non-Windows build claimed.

## First finite Firefight encounter

Gameplay commit `21a809b004a057548b641d023df24a613cf14f47`, local `master`.
Existing `coop_enemies.c` adapts Faber's actor construction, pursuit and
clear-all-wave progression; existing co-op packets carry actors, damage and notices.
Host setting `network.firefight_encounter` is off by default. This bounded
encounter awards 100 shared team points per confirmed wave-enemy death.

`firefight-build-002` compiled successfully. Source snapshot SHA-256:
`d990a0d29b1913bb58dd2ed3977c73b91b5ab3fcfbb7b490447b94f8a4d4a275`;
executable SHA-256:
`fb8d204f21e57a4db6ed44f078338a02023c49a3998b6a437e1f4d1d8f8fa4b7`.
`native-firefight-001` spawned enemies but stalled in wave 1: missing pursuit.
The second attempt reused Faber's pursuit/perception/path code instead of
teleporting units or injecting damage. Both attempts remain preserved.

`native-firefight-002/result.json`: **three waves completed**, two hidden
OpenGL Windows clients on B40, automated aiming/fire input, normal projectiles
and finite ammunition, no scripted kill/damage injection. All six spawned
handles were observed alive, moving and dead on both peers
(`wave-unit-evidence.json`). Host movement per wave unit: 1.63 to 2.60 world units;
client movement: 1.52 to 2.46. Both receive wave scores **200/400/600** and victory;
both private debug logs record postgame then pregame. Processes were stopped by
their owning test after that transition; this is not a clean-exit benchmark.

Existing player comparator: **PASS**, 88 seconds compared, mean/max position
0.040/0.420, drift 349/901 (38.7%), largest 0.011993, two transient grenade
seconds and one alive mismatch. Actor comparator with damage required: **PASS**,
61 snapshots/443 unit comparisons, maximum position difference 0.992687,
12 common movers including ambient units, seven damaged units, six deaths.
Raw corpse overkill remains visible under the previously documented semantic rule.
No tolerances lowered. `player-agreement.json`, `actor-agreement.json`.

56 framebuffer captures per peer. Visual inspection confirms first-person weapon,
HUD, wave notices, real enemy combat and return to menus. Representative capture:
`native-firefight-002/observed-client-5400.png`; the original BMP is retained.
Focused existing co-op checks: **83 passed**, `firefight-focused-regression.log`.
An initial invocation used an absent test path, ran no tests, and was corrected.

This accepts one bounded automated encounter, not the full Faber feature set or
human gameplay. Full HUD/lives/settings, individual kill credit/medals, defeat,
late join/reconnect, creator-map and non-Windows acceptance remain open.

## Subsequent source-only work: not runtime evidence

The owner deferred tests, builds, runtime queries and game launches. Shared-life
source `c8196f81` and the subsequent loaded-actor/native-spawn increment have not
been compiled or executed. Historical B40 results above do not cover these edits.
The new source retains native faction/swarm attachment, requires valid placement
and excludes feigned Flood deaths from wave credit; it does not establish Zombie
gameplay, carrier-child accounting, an authored-rules importer or MP-map support.

The requested companion check-in read Spark at `1f16760` and its unfinished
Firefight source edits. Its registration/discovery consumer and prepared-round
export are implemented source, not a tested Spark-to-Forerunner loop. The existing
integration contract records the concrete OpenCE build and shared-folder launch
guards. No Spark file, original map, runtime or installation was changed; no test,
build, capability query, game launch, fetch or push was performed in this increment.

Source checkpoint `1e791b589` replaces wave-death polling with a final `unit_died`
notification, retaining exact handles and one award before destruction can remove
the body. It also fixes `actors_spawn_from_unit` using the ordinary actor binding
after selecting a swarm binding. Static source review only: no tests, build or game
was run. Carrier child spawning/accounting and the recorded physics crash remain
open; these changes are not Zombie gameplay acceptance.

The subsequent source-only carrier increment adapts Faber's tracked-unit table
(32 slots) and Outbreak encounterless-child gate. Only tracked Firefight parents
get that gate; their real native children join pursuit, final-death credit and wave
completion. A pending carrier spawn holds the wave open; partial/unsupported or
over-capacity creation aborts. No tests/builds/native runs were performed. Normal
object deletion was confirmed deferred by source inspection, so the apparent
destruction-order issue was not patched or claimed as the Zombie crash's cause.

The next source-only increment adds a one-time host Firefight summary to the
existing reliable new-client-ready branch, plus terminal outcome replay. Repeated
object-resync requests do not trigger that branch. It shares the carrier-pending
calculation with wave completion and changes no message layout or discovery
operation. No tests/builds/native runs were performed; text replay does not accept
late-join actors, reconnects or a full Firefight HUD.

The next source-only lifecycle repair clears the whole finite encounter on a
full world revert, restoring the original map-start lives and clearing score,
wave/timers and old handles. The existing respawn-only wipe path does not invoke
this reset. Preparation retires restored pending hostile carrier bursts before
new waves. No tests/builds/native runs were performed; saved mid-wave continuation
and complete restart/reconnect gameplay acceptance remain open.

The next source-only increment adds optional one-shot desktop startup of an
installed CE solo map through the existing menu/campaign/profile/loader path.
It uses `game.start_map` / `HALO_START_MAP`, existing resource checks, and the
existing persistent-checkpoint opt-out for fresh authored playback. It does not
create a profile, host a session or import rules; refusal leaves normal menus.
No tests, builds, capability queries or game launches were run. Accepted binaries
predate this setting; authored revision loading and complete combat remain open.

The next source-only increment adds individual kill credit for the finite
director's exact tracked AI bodies, adapting Faber's final-kill notification to
the native replicated player counter. It retains the actual last damage owner,
clears attribution for AI/environmental/no-statistics damage and awards only once
on final death, with departed/reused handles refused and short-counter saturation.
Source review only; no tests/builds/queries/games ran. This is not accepted kill
agreement, full individual scoring, assists, medals or a Firefight HUD.

The next source-only increment permits one network co-op host to start the finite
director. It retains the existing zero-player, cinematic and all-present-players
alive/on-foot checks. No tests/builds/queries/games ran; neither solo acceptance nor
new two-peer acceptance is claimed. Historical Zombie crash source review did not
prove a cause, and no speculative physics/lifetime patch was applied.

The next source-only increment sends changed combat counts through the existing
host HUD/reliable client notice path, bounded to once per second. It shares the
late-join formatter and resets its text/timer cache at map start/full revert.
No tests/builds/queries/games ran. This is transient feedback source, not accepted
visual/peer agreement or a persistent Firefight HUD.

The next source-only repair reserves the respawn paid for by each available
shared life, including the final one at zero. Grants use full player handles,
survive failed native spawns, clear after a live owned spawn and are included in
team-wipe/defeat decisions. All-dead spawn failures reuse the existing death timer.
No tests/builds/queries/games ran. Final-life, simultaneous deaths, failure retry,
quit/slot reuse and exhausted defeat remain unaccepted gameplay gates.

The next source-only repair keeps a dead tracked carrier off the garbage list
until the existing native spawn attempt finishes, then restores the normal
garbage policy. Direct destruction and zero-child outcomes remain native.
No tests/builds/queries/games ran. Collection under memory pressure, actual child
combat/peer agreement and the historical Zombie crash remain unaccepted.

The next source-only repair checks a child variant's required actor/unit
references before native getters/placement, adapting Faber's existing spawn check.
An incomplete variant warns and fails; a tracked Firefight request also aborts.
No tests/builds/queries/games ran. The retired raw C47 QA files were not recovered;
its retained nearest-symbol receipt does not prove the old physics-crash cause.

The next source-only increment adds optional carried-weapon resupply between
finite waves, adapting Faber's reserve refill and using existing reserve/battery
inventory snapshots. It is off by default and preserves magazine/reload state.
No tests/builds/queries/games ran. Ballistic reserve and battery replenishment,
reload timing, excluded dead/dropped inventory and real owner-client agreement
remain unaccepted.

The next source-only transition repair places the existing Firefight arena return
before MCC package and Xbox/CE campaign completion. This avoids the source path
through MCC progress/next-mission handling for finite victory, defeat or abort.
No tests/builds/queries/games or profile writes ran. Result/lobby behavior and
campaign progress protection still require native validation.

The companion milestone read Spark `3e47ad0` and its unfinished append count/grid
changes. Its source-backed encounter append still enters through an MCC-only
working-tag route; no CE recovered Firefight/controller or Forerunner launch pass
was established. The existing contract records the source boundary and next work.
No tests/builds/queries/games or Spark modifications ran in this review.

Authored-solo source audit confirmed the existing CE campaign/profile guards and
fresh-start checkpoint opt-out. Restart Level resets loaded state; a revised cache
needs a fresh process. Spark's current terminal/score globals do not establish
visible HUD/outcome/replay behavior. No tests/builds/queries/games or profile writes
ran; source inspection is not authored-round gameplay acceptance.

Source-only menu increment adds finite Firefight OFF/ON to existing Co-op Options
through the current generator and setting binding. Only server-settings XML was
regenerated; init/save/cancel and row fitting reuse existing code. No tests/builds/
queries/games ran. Native layout/input, persistence/cancel and hosting behavior
remain unverified; historical B40 gameplay does not cover this menu control.

Source-only transition repair prevents the existing clear/preparation countdowns
from advancing during a pending unfunded team wipe. In particular, final-wave
victory cannot overtake the later three-second elimination deadline. Existing
alive/paid-respawn checks release the hold; existing defeat/return handles expiry.
No tests/builds/queries/games ran. Fatal final-wave timing, funded respawns and
normal progression require native acceptance; prior B40 results do not cover this.

Resumed source-only handoff increment retains a validated CE solo startup request
while the user creates a native engine profile in an empty private save folder.
It starts once in the same process without old-checkpoint loading; existing
session rejection remains. Discovery adds optional desktop `startup_map` metadata,
not a new operation or map-loaded acknowledgement. Spark read-only source review
reached `3329a4a`; owned receipt staging now exists but uses the older menu-only
binary. No tests/builds/queries/games ran. Cold/existing profile behavior, malformed
input, session conflicts, revised cache loading and authored gameplay remain open.

Source-only shared-life repair skips eliminated players in network respawn
iteration and retry scheduling using the existing host eligibility predicate.
Paid grants/funded failures retain retries; ordinary co-op is not restricted.
No tests/builds/queries/games ran. Mixed paid/unpaid deaths, zero-life late join,
failed placement, quit/slot reuse and victory/defeat return remain native gates.

Independent source increment adds opt-in `game.solo_skulls` for native local solo
maps through the existing skull parser/effects, with native start/restart/disposal
hooks and Bandanna's existing ammo helper. Network sessions, multiplayer scenarios,
editors and MCC-owned state are excluded; unsupported names warn and are skipped.
No tests/builds/queries/games ran. Effect fidelity, map transitions, restart and
checkpoint behavior, empty defaults and unchanged MCC/network behavior remain
unverified. No multiplayer, scoring, menu or Spark-rules acceptance is implied.

Independent Forge source increment adds console-only `forge_clone` using existing
native creation and host/quota gates, adapting Faber's placement recipe. Old table
indices stay fixed; map admission forbids the new function. Unsupported classes,
attached/dead objects, objective weapons and scaled network copies are refused.
No tests/builds/queries/games ran. Native handle composition, placement/appearance,
allocation/quota failure, client/public-host refusal, late join, platform/script
table compatibility and unchanged native gameplay remain unverified. No persistent
layout, AI cloning, full Forge UI or Spark write operation is claimed.

Independent co-op source repair credits all non-quit host-local participants for
the actual network campaign mission through the existing bounded profile writer.
Solo callers keep their wrapper; finite Firefight/MCC paths remain separate and
unknown CE missions cannot set stock flags. No tests/builds/queries/games or
profile writes ran. Stale solo selection, split-screen/dead/quit/absent profiles,
difficulty flags and normal solo behavior remain unverified. Remote-client
progression still needs an explicit authoritative completion interface.

Native creation excludes dynamic scenery; `forge_clone` now refuses host scenery
copies before allocation/quota changes. Local scenery and existing shared classes
retain their paths. No tests/builds/queries/games ran; refusal, quota preservation
and peer geometry agreement remain unverified. No new transport was added.

Approved Windows64 VR source checkpoint: optional OpenXR/Vulkan bootstrap,
runtime device/GPU selection through the existing bgfx renderer, shared
Touch/Index actions, session/frame lifecycle and eye-image ownership APIs are
present in source. Reuses OpenH1 `baed77571d53abe32b27434b4ba869f11db00fe9`
with attribution. No configure/header download, build, tests, runtime query,
game launch or hardware validation ran. The frame APIs are not yet called by
the game loop; stereo renderer import/synchronization, camera/FOV and gameplay
input wiring and physical interactions remain open. Neither headset is claimed
supported in practice, and no performance comparison has been measured.

The subsequent source-only renderer adapter uses bgfx's existing borrowed-image
support for acquired OpenXR textures, existing logical target scaling and the
same Vulkan submission queue. A scoped queue patch avoids transitioning cached
images outside application ownership and leaves released eyes in the required
color-attachment layout. Source also supplies a right-eye desktop mirror and
headset-session pacing exclusions. The earlier device patch now uses exact raw
pinned source context. No patch application, compilation, tests or runtime/
hardware validation ran. Stereo game cameras/FOV, menus, input, color-space
appearance, failure recovery, image lifetime and actual GPU scheduling remain
unverified; the game-side caller is still unfinished. No performance result or
playable VR support is claimed.

The next source checkpoint connects the OpenH1-derived eye pose/scale and
asymmetric FOV adapter to one existing native frame traversal, retaining native
local-player indices. Native camera layouts, simulated player count, tick rate
and wire protocol are unchanged. Local-reference/session re-anchoring and XR
cadence bypasses are source only. A skipped-submit Vulkan hook flushes pending
resource commands before releasing eyes and submits no projection for skipped
views. No patch application, builds, tests, launches, runtime queries or headset
runs occurred. Both headset targets, pose/projection accuracy, resize/loss,
render caches/occlusion, color, wall collision, menus, native game controls and
physical interactions remain unverified or unfinished. No full-VR or measured
performance acceptance is claimed.

Basic Touch/Index input and rumble are now connected in source through native
Xbox input. Focus/stale/tracking neutralization, a reserved-button-free Index
pause combination and combined controller hints are present; input reuses
located poses and freshly synchronizes actions. XR focus does not bypass SDL's
remapper gate. No tests, builds, native queries, launches or hardware sessions
ran. Button/axis signs and layout behavior, menu/chat/guide ownership, fallback,
focus loss/recovery, haptics and both controller families remain unverified.
Tracked weapon aim, physical interactions and headset menu display are unfinished.

Headset menu display now has UNVERIFIED source: existing native menus/overlay
compose once into the left-eye image and submit as a VIEW-space quad, with the
same completed canvas mirrored to the desktop. Menu ownership suppresses stereo
preparation for that frame; gameplay keeps the existing stereo path. Only source
and diffs were read. No builds, tests, patch application, runtime queries, game
launches or hardware validation ran. Image orientation/color, clipping, focus,
mouse/controller transitions, hidden-window presentation, resize/loss and comfort
remain unverified. Tracked pointers, weapon aim and physical interactions remain
unfinished; no full-VR acceptance is claimed.

UNVERIFIED replay source now follows non-player bipeds, corpse/death state and
world-space attached objects in the existing HREC object stream. The browser
viewer can display these tracks with existing local-map models or a labeled
placeholder. Source/diffs only; no parser tests, builds, recordings, browser
launches or native runs were executed. AI animation/action fidelity is open.

UNVERIFIED Extraction interaction/state source uses native controls and a named
zone, with no raid timer, cancellable ten-second activation, death/identity checks
and checkpoint-rewind invalidation. Only source/diffs read; no tests, builds,
launches or Spark changes. This is not a complete deploy/loot/escape/persistence
loop. The second flagship single-map acceptance and 19-region MegaWorld stages
remain open, alongside VR/Firefight. No region streaming or traversal is accepted.

UNVERIFIED native voice privacy repair fails closed for unavailable named
microphones and applies mode/device changes by closing capture and discarding
queued/codec history. Source/diffs and existing declarations were read only; no
audio device enumeration, microphone access, tests, builds or game/headset runs.
The source audit is in UPSTREAM_FEATURE_MATRIX.md. Cross-session party transport,
OpenCE voice bridging, VR listener tracking and region/portal occlusion remain
open; inherited source wiring is not a functional audio acceptance claim.

UNVERIFIED shared native equipment capture is connected to Extraction return
reports/redeployment and Firefight wave-clear summaries. Source/diffs only; no
tests, builds, launches or gameplay. Physical hub/activation routing, vehicle
traversal, exact ammo/battery/ownership handling and both native Linux/Windows
builds remain unverified. No durable stash, crash-safe award, cross-cache item
admission, large-session performance or complete flagship acceptance is claimed.

UNVERIFIED positional audio now uses Halo's listener-space transform for native
proximity voice. Unlocated proximity is silent; team/party radio stays 2D.
Optional XR builds supply the centered eye-camera pose to the existing listener
and run sound once after camera preparation. Native acoustic location is queried
for the moved head; invalid/stale poses use native fallback. Source/diffs only:
no builds, tests, audio-device access, launches or hardware sessions. Direction,
gain, latency and head/underwater/boundary transitions remain unverified; no voice
portal occlusion, MegaWorld acoustics or full-VR acceptance is claimed.

UNVERIFIED Firefight source restores general host HaloScript updates and disables
the finite director for recognized Spark compiled round scripts. A narrow result
guard prevents unrelated campaign wins from ending an active finite round early.
Only source, caller/dependency paths and diffs were read. No builds, tests or game
launches; prior B40 results predate these semantics. Doors/triggers/objectives,
single director selection, native authored rounds and finite outcome timing all
need authorized gameplay validation. The AGENTS full-roadmap update preserves the
source-only/safety rules and is not an acceptance claim.

UNVERIFIED Extraction safeguards bind the local saved profile, explicitly reset
outside-image run state in native before-load callbacks, and require successful
native equipment capture before completing a return. The capture-failure message
is bounded to one per attempt/run; no gear or reward is granted. Source/dependency
review only, including pinned Faber's stats writer; no tests, builds, launches or
personal-save access. Same-clock restores, profile switching, capture recovery
and eventual durable/duplicate-resistant settlement remain unverified.

UNVERIFIED optional controller-facing source adapts pinned OpenH1 body heading,
ray convergence and collision queries into Forerunner's existing OpenXR adapter.
Native input carries facing/throttle; cached tracking is read without another
pose/action sync or XR frame owner. Default stick aiming is preserved. Map and
restore hooks clear tracked unit state. Source/caller and diff review only:
no builds, tests, game launches, microphone/device queries or headset runs.
Menu/focus/tracking loss, recentering, locomotion, firing convergence, networking
and restore behavior all require later authorized validation. Tracked gun models,
correct VR reticles, physical interactions and vehicle aiming remain unfinished.

UNVERIFIED Extraction outcome gate: source review traces HaloScript game_won
through HS_EVALUATE_NO_ARGUMENTS into main_won_map and its deferred transition.
Both gates consult the existing admitted Extraction state; first-tick script
ordering requires the deferred recheck. No scripts are suppressed and no stash
reward is granted. No builds, tests or launches. Ordinary campaign completion,
map binding failure, early scripted wins, escape and redeployment need later
native validation; death recovery and durable settlement remain open.

UNVERIFIED optional voice obstruction reuses compute_sound_obstruction,
native dsound obstruction/occlusion conversions and the existing I3DL2 mixer.
All private mixer callers were reviewed. Speaker/environment state is local;
radio routes clear/ignore it, unlocated/unreachable proximity stays silent, and
the setting defaults off. Native query-cache BSP keys and clear hooks prevent
geometry/restore reuse. Source/diff review only; no tests, builds, launches,
audio enumeration or microphone/headset runs. Audible attenuation, clear paths,
wall/door/tunnel transitions, map/restore cache behavior, radio and Linux/Windows
parity all await authorization. XR-origin and multi-region audio remain open.

UNVERIFIED local Extraction recovery source shares native player_spawn/equipment
and all-dead handling with the existing checkpoint respawn API. All callers were
read: ordinary/co-op/finite Firefight calls retain checkpoint relocation; the
Extraction loss path chooses authored starts without checkpoint/teammate moves.
The run result is cleared; allocation failure retains native timed retry, and
scripted failures with living players retain campaign handling. No tests,
builds, launches or save/profile access. Real death, repeated wipes, allocation
failure, authored hub starts, equipment, world/AI/loot continuity and ordinary
respawns all need later native validation. Persistence and multiplayer remain
unfinished; source presence is not proof of safe respawn or loss acceptance.

UNVERIFIED controller weapon posing adapts pinned OpenH1's weapon camera and
grip-offset defaults into existing native first-person node construction. Source
review follows render_window through first_person_weapon_render_update/node
matrices and interpolation, then world rendering with the restored head camera.
Both eyes reuse one pose; viewmodel projection begin/end keeps balanced nesting
while skipping flat-screen FOV changes during stereo eye passes. Invalid offset
text/non-finite/out-of-range values use upstream defaults. No tests, builds,
launches or hardware access. Pose/grip alignment, animated weapon effects,
both-eye consistency, near-depth/projection, tracking loss, recentering, model
visibility and native flat/Linux parity all require later authorized validation.
Correct VR reticles and physical interaction acceptance remain open.

UNVERIFIED VR reticle source follows native pre-spread ray/autoaim preview,
finite projectile collision and per-eye native world-to-screen projection.
The same cached target serves both eye HUD passes; only is_crosshair_bitmap
pieces inside crosshairs_draw are moved/hidden. Scope images and CE warnings
retain existing flags/placement. Shared HUD function retains the original FOV
expression outside the XR scope. Native body-camera gamepad weapon posing now
follows pinned OpenH1. Source/callers/diffs only; no tests, builds, launches,
headset access or native validation. Hit/spread references, both-eye consistency,
FOV/viewport changes, HUD warnings, tracking loss, aiming transitions, recenter,
world/fog rendering, Linux/flat parity and comfort need authorized validation.
This is not ballistic prediction, a physical scope or hardware acceptance.

UNVERIFIED settings flush repair: pinned SDL header and source flow reviewed;
failed flush now prevents replacement. No tests, builds, launches or settings/
save access. Fault behavior and platform parity await authorized validation.

UNVERIFIED profile-directory guard: native enumeration/path-copy bounds and
Extraction deployment/return/reset paths were read. Same-slot/different-directory
returns are refused; unavailable lookups remain pending with bounded cadence.
No tests, builds, launches or personal settings/save access. Re-enumeration,
missing/read-only profiles, transient lookup failure, clock resets and normal
returns need later native validation. This is local ownership evidence only,
not durable identity, authenticated networking or a stash persistence claim.

UNVERIFIED host wave-limit/count source: inspected all wave/score readers,
initialization/revert paths, native spread indices and shared child capacity.
Defaults retain three waves/two initial enemies and the existing victory text.
Zero-limit progression reuses Faber's set_limit policy; native scripts still
disable this producer. Placement excludes dead bipeds and refuses full occupancy
queries. No tests, builds, launches or native validation. Default/custom/endless
outcomes, resource pressure, corpse clearance, carrier children, late joins,
lives/reverts/resupply and platform parity require later validation. Wave/score
saturation is source-reviewed, not a duration or population performance claim.

UNVERIFIED headset obstruction source follows pinned OpenH1's applied-head
query and eye/head clearance into existing native listener/mixer and BSP queries.
Published origin/cluster is taken after matrix application and rejected across
BSP mismatch. Both cache levels now key geometry/mode and clear on map/restore;
source geometry fallback retains head orientation without observer mutation.
Reviewed native/server source inclusion and non-OpenXR guards only. No tests,
builds, launches, audio enumeration or hardware access. Leaning/blocked heads,
doors/tunnels/underwater, tracking expiry, mode/BSP/restore changes, cache cadence,
radio/proximity and Linux/Windows parity require later authorized validation.

UNVERIFIED snap-turn source: reviewed pinned OpenH1's vr.c latch/thresholds,
native player-control call ownership, cached XR tracking, body heading and
world/menu reset paths. Added optional controller-only snap mode with native
smooth default, neutral rearming and bounded angle fallback. No new XR action
sync, renderer, packets or simulation rate. No tests, builds, launches or
hardware access. Threshold/held-stick behavior, turning direction, focus/menu
resume, recenter/restore, native mixed controls, vehicles, Touch/Index bindings
and Linux/non-OpenXR parity need later authorized validation.

UNVERIFIED Extraction marker admission: inspected Spark f8213a5 native logic
source, native scenario name/index structures, control_touched trigger mode and
runtime outcome/reset callers. Binding now requires unique names and distinct
touched-by-player native terminals, with representable short-index counts.
No tests, builds, launches or assets/saves accessed. Missing/duplicate/aliased
markers, wrong control modes, ordinary campaign fallback, valid solo deployment,
all hub starts, death recovery and redeployment need later authorized validation.

UNVERIFIED bounded survival growth: reviewed existing Faber capped roster/count
policy, host wave progression, native spawn/child tracking, map-start settings
and full-revert paths. The optional growth rule uses the same producer and
bounds the wave-derived multiplier before arithmetic. Zero default preserves
fixed size, and authored scripts still disable this director. No tests, builds,
launches or hardware/save access. Default/invalid/custom/endless sizes, saturation,
reverts, carrier capacity, placement pressure and peer replication remain native
validation gates; this is not measured large-horde or Zombie-mode acceptance.

UNVERIFIED upstream map-transfer reuse: compared OpenCE-Forge 2467e708..91099ce3
and cherry-picked ebfa05b7/796df195 with authorship/provenance. Inspected request
array bounds, host/peer selection, allowance/rate widths, owned serving streams
versus borrowed download streams, frame cleanup and upload setting consumers.
Forerunner-specific private-join status now shares download_rate with log/overlay.
No tests, builds, generators, launches, assets/saves or publication were run.
The generator and its committed menu output came together unchanged. Transfer
rates, concurrent peers, partial seeding, disconnect/restore cleanup, payload
hashes and Linux/Windows/web/guest parity require later authorized validation.
Upstream's commit messages describe upstream evidence, not Forerunner acceptance.

UNVERIFIED upstream campaign/co-op source adoption: reviewed original commits
and merge differences in native director/observer, co-op presentation, owning
HS thread checks, CE/MCC destination lookup, outcomes and restore callbacks.
Preserved existing downloaded-map filtering, trusted menus, Stubbs, MCC order
and host local-profile credit; CE uses actual map-family APIs and format checks.
Pending destinations clear through existing lifecycle/restore paths, and reduced
MCC/CE configurations retain guards. Original upstream fixture sources came with
their commits; the CE fixture was adapted, but no tests were run or generated.
No builds, launches, hardware or save access. Dedicated/P2P cutscenes, old-host
fallback, package/CE bounds, first-tick mode ownership, menu/Stubbs selection,
death/restart/restore, progress credit and platform parity require later native
validation. Original commit test reports remain upstream-only evidence.

UNVERIFIED XR PTT source: reviewed existing Touch/Index actions, cached tracking
and native input/Guide/chat/capture ownership plus every halo_keyboard_actions
consumer (gameplay, both chats, votes and voice). The optional binding emits only
the existing PTT bit, reserves its gameplay button through tracking gaps, and
requires release after ownership/focus/reference/binding changes. Native pause,
voice modes/device/host restrictions remain owners; no voice protocol changed.
No tests, builds, launches, audio/device enumeration or hardware/save access.
Selected/unknown/off bindings, held-button resume, pause/Guide/chat/capture,
hand tracking, recenter, microphone permission/device/mode changes, voting and
Quest 2/Index plus Linux/non-XR parity require later authorized validation.

## Hosted Forge editing and flight

Two Win64 clients joined stock Blood Gulch through Forge Create Session and the
LAN browser. Before the flight change, the guest selected a stock Warthog,
placed a copy, selected and rotated that copy, then moved it from the same
selection. Both peers matched the moved copy and tracked a second copy through
deletion. The host saved the survivor with the normal Layouts action. Spark's
editor import and export functions reopened the exact HMV with one fixed
Warthog at (42.421, -89.656, 0.708), then exported it byte-identically and reopened
it again. HMV SHA-256
`e46ddc8dbff2b1a3b89789ad06123770a8af1f2f6cc8f1041aff84d4c1025cb9`.

The flight build (`2184e9f2`) passed a second normal LAN session. M switched the
host into flight, Space raised the camera from 0.6 to 5.6 while the player stayed
parked, and the weapon catalog closed after placement. Both peers reported the
placed rifle at (89.90, -155.03, 0.10), and flight resumed to 10.6 before M
returned to the player. Stock Blood Gulch fell back to the flight camera.
Guest flight and a visible Monitor avatar remain open release gates. Spark's
desktop UI was outside this import/export check.

## Silent Cartographer LAN checkpoint and restart

Win64 f0b51b57 ran exact stock Xbox Silent Cartographer a6e2ae62 through
normal local LAN menus. The baseline ad6960b2 exposed both host-only rows
on the guest. A direct upstream-handler port still exposed them.
Readback from the unchanged Xbox cache found that the rows open one
confirmation widget containing the native functions 11 and 12.

The final candidate hides Revert to Saved and Restart Level on the D3D11
guest. The OpenGL host retains both. Ordinary movement and fire changed
both players' positions and rifle totals from 285 to 270 rounds. The host
confirmed Revert to Saved. The native log recorded a 972-tick restore
while the network clock stayed at tick 5567. At tick 5610 both peers
reported the saved positions and 285 rounds for each player again.
Both machines returned to the same lobby after the host confirmed Restart
Level. Starting again replayed the Pelican insertion and put both players
back on the beach with 300 rifle rounds. Both moved after disembarking.

The incremental Windows64 build and all 39 focused checkpoint and
cinematic tests passed. The suite again exercises the current regional
object cache and production effect classifier, including the existing
negative controls. The stock widget graph and test logs are in
build/campaign-checkpoint-lan-ad6960b2. Captures, input and native readback are
in build/campaign-checkpoint-lan-final. Scope is the stock Xbox campaign
pause menu and one two-peer recovery sequence. MCC-owned menus and full
campaign progression remain open.

## Silent Cartographer LAN co-op, opening and exterior

Private Windows x64 baseline 2184e9f2, Xbox Silent Cartographer cache
a6e2ae62, Easy. The host chose the campaign map from Create Game > LAN and
the guest used Join Game > LAN. Both rode the scripted Pelican at tick 120,
landed, and saw live Marines and Covenant exchange fire on the beach. Both
views showed the fallen Elite and received "Find the entrance to the map
room." The host displayed the first checkpoint. The scripted Warthog appeared
on both peers, the guest entered its driver's seat using Action, and both
peers reported the same rider and vehicle position. Player damage, deaths and
partner respawns were visible to both peers during exterior combat.

The bounded run ended on the exterior approach before the map-room sequence
or mission exit. Shared checkpoint restoration, the later objectives and
cinematics, and the transition into Assault on the Control Room remain open.
No runtime defect was confirmed within these checks. Latest was untouched.

## Private LAN LiveLink runtime

Win64 `ee96b443`, stock Xbox Blood Gulch `50fe5240`, and Spark codec from
`36f2a317`. The host created a normal Forge session, the guest joined over LAN
and the host opened a one-Warthog HMV through Load Layout. Spark's production
codec moved the fixed copy from (42.421, -89.656, 0.708) to
(43.921, -88.406, 2.108). Both peers reported the same object and position.
A terrain-blocked move and a stale revision left the accepted snapshot intact.
The host's normal Undo and Redo actions returned exact poses on both peers and
advanced the editor readback to revisions 5 and 6. Save Layout produced HMV
`cd356bb235ae2284a3d33ecf1143d6f85df8cffb485707b47e23b8c35567e81f`, which
Spark's editor import and export functions reopened and round-tripped
byte-identically. This run exercised the real game and Spark HMV codec through
the existing file exchange. The compiled Spark desktop launcher was outside
this run.

## Spark desktop LiveLink launch

The existing private Spark desktop build 3ea94be6 reviewed the Forerunner
capabilities, authored a fixed Blood Gulch Warthog, staged the one-record HMV
and started the registered engine through Start private LAN Live Link. The
previous runtime ee96b443 treated Spark's comment-only starter profile as a
legacy settings file. Win64 eb0f19f8 reached the Forerunner main menu without
that migration prompt, and Spark's Stop Live Link closed the game and released
its profile. The Windows control run preserved an existing 800x600 window
setting and still offered migration for that profile. The stock map hash
matched throughout. This desktop test covers launch and stop. The two-player
editing and layout readback evidence above used Spark's production HMV codec.

## 10 December - Classic black terrain recovery (blocked pending a usable original-runtime reference)

Recovered clean local `master` at `69ace29ea69e99921f7a001589b7adbadb77097f`.
Ragdoll/holster commits and the Vulkan allocation revert are present; both
existing deferred stashes remain intact. No prior native/compiler job or
storage reservation was active. Incremental Windows64 build passed after
restoring the installed MSVC include/x64 library environment; log:
`build/classic-terrain-recovery-build.log`. Latest was not promoted.

Private hidden-window Classic/OpenGL captures used restored cache SHA-256
`941c55ae6bee6bfd506c1b40bce25aee59b347e5b3e03f6214162d92f8d037ff`,
camera position `(94,-144,4)`, forward `(0,.992876838,-.119145221)`,
up `(0,.119145221,.992876838)`, FOV `1.04719755`, and 960x540 output
(852x480 scene). Saved camera readback confirms the settled pose. Both the
rebuilt Forerunner baseline and retained Chupathingy 0.9.2c/`23a3d432`
reproduce nearly black ground. Four unobscured full-render ground probes
match exactly: RGB `(13,9,3)`, `(13,9,4)`, `(12,7,3)`, `(8,6,2)`.

Raw inspection finds one owning BSP, populated incident directions and valid
lightmap UV ranges. Ground uses RGB565 page 1 (64x128) of
`levels\test\bloodgulch\bloodgulch_doomsky_nosun`, material color `(1,1,1)`
and the default flat bump. Diagnostic T2 at two unobscured ground pixels is
`(16,16,8)`, matching authored `0x1081`; post-combiner T0 is `(255,255,255)`.
Particle/transparent draws obscure other diagnostic pixels. These captures
isolate the existing stages; they are not a proposed lighting workaround.

Refreshed read-only upstream/main to `ca96c4478f`; inspected affected
Classic environment, texture and shader changes. OpenSauce extensions and
MCC scenery CPU-lighting changes do not establish a terrain correction.
The first *incorrect* value remains unproven: upstream reproduces the
symptom and the sampled dark bake survives to the GPU. A verified original
game reference/lighting contract is needed to distinguish authored darkness
from a shared port defect before changing brightness, sampling or combiners.
No engine source, assets, lighting defaults, rollback payload or multiplayer
contract changed. Spartan reflections remain independently unverified;
stock/other-mode regression acceptance is not claimed. Owned jobs stopped,
reservations released and disposable runtime/map copies removed. Compact
receipts, shader excerpts and four frames: `build/classic-terrain-recovery/`.

The original-game follow-up found a pinned CE609 derivative (SHA-256
0a677fbc48e268daa99ef0a32a37e2518d8dab08882c332b6f250a180241a2be).
Original Halo CE 1.10 reached an exception before producing a map frame or
camera readback in the isolated run. The original Demo bundle contains its
Demo v6 source, with no verified matching debug-camera route. Installed MCC
has no registered package for the exact restored MCC13 cache. Original game
files were preserved. No original-game appearance claim or terrain engine
change follows. Launch evidence: build/classic-terrain-recovery/original-ce/.

## 10 December - Stock CE Spartan reflection smoke

The existing reflection patch and OpenGL control rendered stock CE Blood
Gulch (81764a45) with Classic lighting and the same recorded player input.
The same Windows64 executable (2d2e0bfe) ran on OpenGL, D3D11 and Vulkan.
All runs exited normally. Player position matched at (105.026, -162.209,
0.021), with camera readback agreeing within 0.0001 across runs. The stock
Spartan had the same red armor tint and visible highlight pattern. Over
8,065 red armor pixels, the median largest RGB channel difference from
OpenGL was 1/255 for D3D11 and 0/255 for Vulkan. This checks the stock
third-person armor at the recorded pose. Other visor angles, first-person
arms and custom Spartan materials remain unverified. The PC mask order in
the patch matches the upstream shader contract. Frames and numeric readback:
build/spartan-reflection-check/matched-result.json.

## 10 December - Local ragdoll contact and stock weapon stow

Windows64 omitted the existing ragdoll console dispatch because the build
did not define HALO_PORT_RAGDOLLS for hs.c. Stock Blood Gulch rejected the
fixture commands before the change. With the restored hook, the same
native game accepted the existing local fixture, and a 16-body Spartan
settled. Ordinary crouch and melee input woke it and displaced its resting
center by 1.62 world units. Subsequent forward movement logged three
player pushes and a second wake. The fixture creates the target and lets
it settle, while native input drives contact. It does not establish a
multiplayer or custom rig result.

On the same stock map, a separate native third-person run showed the
pistol on the thigh, the rifle on the back after switching to the pistol,
and the pistol on the thigh again after walking and switching back. This
covers the existing stock mounts and normal key binding. The incremental
Windows64 build passed. Focused build checks passed 15 with one skip.
Runnable identity 56d0e9f1 and map identity 50fe5240 are pinned in the
receipts under build/ragdoll-contact-check/. Latest was not promoted.

The first performance follow-up used the same native fixture and timed
crouch, melee, walk, grenade and fire inputs with ragdolls on and off.
Startup took 180.2 ms on and 173.0 ms off, mostly in rendering and present.
With ragdolls on, 176 busy ragdoll ticks averaged 0.249 ms and peaked at
0.922 ms. Its largest post-startup hitches were 103–106 ms during combat,
split mainly between the game tick and render stages. The off run had no
post-startup hitch above the 25 ms logging threshold. Corpse positions and
combat events can diverge across the two runs, so the results do not
attribute those combat hitches to Jolt. Repeated, tick-matched combat
profiling is the next performance gate. Raw logs: profile-on and profile-off
under build/ragdoll-contact-check/.

## 10 December - Full-size weapon holster placement

Windows64 `745e2bd39c` seats stock weapons using the animated spine/thigh,
the weapon grip in its native model coordinates, and different clearances
for long receivers and wide sidearms. Authored body sockets can pair with a
weapon_holster marker. Existing body-only sockets retain their origin
convention. The inventory, switch animation and ownership paths are unchanged.

D3D11 Blood Gulch `50fe5240` captures show the pistol and Needler on the
thigh and the assault rifle, sniper and rocket launcher on the back across
standing, moving, crouching or switching samples. The native test spawned
additional stock weapons for setup; ordinary controls picked them up and
switched them. The visual record and native frames are in
`build/holster-release-smoke/holster-gameplay.jpg` and `frame-01.png` through
`frame-06.png`. The native swap has no verified hand-to-mount retrieval.
Other weapon classes, custom sockets and custom rigs need visual coverage.

The installed executable SHA-256 is
`23d0c31fe85d481a8e3540fba969c466d89d9cb9b64f5825bd26ebb9e194f62a`.
It passed an incremental Windows64 build and a D3D11 stock render and
control check. Private OpenCE LAN logged both players crouching and moving
on D3D11 host and OpenGL guest. Build and network startup checks passed 17
cases with one skip. The extra unit-owner test fails to compile because it
lacks stubs for two existing calls in players.c. That source and harness
match `1f1975f643`. Managed promotion verified the installed hash.

The supplied reference prompted a higher, steeper assault-rifle carry and a
closer stock pistol fit. Windows64 `b11c49b6e7` passed the same stock map in
D3D11 with movement, crouch, and switch-back input and exited normally.
`build/holster-release-smoke/holster-reference-fit.jpg` and `reference-01.png`
through `reference-03.png` are from that exact build. Latest was promoted with
SHA-256 `5119aa166310a116e9f1128d7b80d977ca7902b1238047906fe06874b0b82947`.

The follow-up reference correction flipped the stock assault rifle 180 degrees
around the barrel axis. Its grip projects toward the spine and its muzzle
points down. Win64 `66c7f3651d` passed matched rear-camera D3D11 Blood Gulch
standing, moving, crouching and weapon switching, with a clean process exit.
The comparison is in `build/holster-release-smoke/rifle-holster-flip.jpg`.
The build, network startup and actor-evidence checks passed 47 with one skip.
Latest was promoted with SHA-256
`990044f64d081bc5f623b1de0eb0384ce3cf818cb005f827ae643cc3504f5d27`.

Win64 `a7b37e0003` matches the supplied placement landmarks on the stock
models: a near-vertical rifle close to the back with its grip high and inward,
and a pistol seated along the outside of the left thigh plate. An actual
Alt+M free-camera session in D3D11 Blood Gulch captured both mounts from the
rear and side with pose readback. Crouch, movement and switch-back ran after
returning to gameplay. Both isolated sessions exited normally. Evidence:
`build/holster-release-smoke/alt-m-holster-inspection.jpg` and the poses and
receipts under `build/ragdoll-contact-check/holster-alt-m-{release,profile}/`.
The incremental build and 47 focused checks passed with one skip. Latest was
promoted with SHA-256
`7cb2875c520faf9e009694a15a697daabb4834661260b26e37e06feec3eefc34`.

## 10 December - Spark-authored Firefight in native co-op

Win64 `b11c49b6e7` ran the retained Spark CE609 facing/HUD fixture
`87b6401da8afb785437dea16682acb9e6b02417ddb63b311178b1b0e6e327dd1`.
Its compiled gs_firefight owned the waves, and the runtime suppressed the
built-in director. The default per-player co-op policy produced two opening
actors. With Extra Enemies None, the existing fixed-count policy, the
controller spawned one Grunt and then two. D3D11 host and OpenGL guest walked
the native floor and fired finite pistol ammunition through gameplay input.
Both displayed Victory. No test command created, damaged or killed actors.

The existing actor comparator passed 36 snapshot pairs and 19 per-unit
comparisons. Maximum paired position difference was 0.089 world units.
At the one-second sampling cadence, two actors were seen alive, damaged and
dead on both peers and one had a shared live movement sample. All three final
deaths were visible on both. The quicker second-wave kill fell between
the guest's living samples. See the logs, actor-agreement.json, and captured
host/guest Victory screens in `build/spark-authored-ai-fired/`.

## 10 December - GoatH1 flashlight placement in Ray and Path Tracing

Win64 `e6a008cd14` adapts the flashlight emitter clearance from GoatH1
`c59aecdfd2`. The existing first-person native light supplies the cone. Two
read-only collision queries keep the traced emitter on the camera's side of
an obstruction and aim it at the visible surface under the crosshair.
Classic uses the original light submission.

The incremental build passed. Existing build, lighting configuration and
structure visibility checks passed 24 with one skip. The extracted production
pose function passed open, blocked and near-contact clearance cases. Native
Chill Out `81819e9d` ran Classic, direct Ray Tracing and Path Tracing on
Vulkan. The traced runs imported and composited OpenRemix frames, turned on
the flashlight with Q, walked and crouched near a wall, and exited cleanly.
Both traced release checks used the installed OpenRemix DLL `08ae81ce`.
The paired receipts and captures are in
`build/ragdoll-contact-check/goat-{ray,path}-installed-provider/` and the
Classic receipt is in `goat-classic-release/`. Latest was promoted with
SHA-256 `9e41644b04f58ae0dcfb87b622b5fd5e69ffb0d3b2fe4bae5b877dab547d029f`.

## 10 December - Timberland authored mip levels

Win64 `d693578188` adapts [Chupathingy `a36253f0`](https://github.com/ChupathingyCE/chupathingyce/commit/a36253f0c8).
The stock Custom Edition Timberland cache was
`69d539409004bde866e3fb510d43fa9e155fb8dd0525fe6e2ffe1efe3664e0ea`.
Alt+M and the existing saved north/east poses from `tools/picture_check_poses.txt`
matched the view across Vulkan and D3D11 before and after, and OpenGL as the
reference. All runs used the RTX 4070 Ti at 960x540 with tracing off.
In the same east-view tree crop (82,345 to 177,530), mean absolute RGB error
from the OpenGL reference fell from 1.898 to 0.201 on Vulkan and 1.936 to 0.184
on D3D11, in 8-bit channel values. The initial Windows `vulkan` alias resolved to
OpenGL and those images were excluded from the Vulkan pair. Backend logs,
receipts and comparison sheets are in `build/timberland-mips/`.

The incremental build passed and focused checks reported 22 passed, one skipped.
Latest was promoted at executable SHA-256
`ae64d531307c1ee4641f00fc2dd1a217c05cdda4f25e2a7eaf5c5c87395c4127`.
The promotion receipt verifies the installed provider, config, MegaWorld map,
and rollback executable hashes.

## 10 December - GoatH1 invalid encounter iterator

Win64 `95ea06a208` takes [GoatH1 `14e17c4a`](https://github.com/OpenH1/goath1/commit/14e17c4af0)
with upstream attribution. The native iterator starts empty for a missing
or invalid encounter. An exact-source check passed invalid indices, unknown
reference types, an uninitialized map, valid encounter/squad/platoon traversal,
and iterator reuse. Its pre-fix control read a stale actor slot. Thirty
existing encounter regressions and the incremental Windows64 build passed.

The stock runtime loaded the exact retained Spark-authored CE609 Firefight
fixture `87b6401da8afb785437dea16682acb9e6b02417ddb63b311178b1b0e6e327dd1`
under D3D11. In native HaloScript, `ai_allow_charge none true` returned
successfully. The compiled encounter `gs_w01_g01` returned one live actor
before and after the native walk and fire input. The first lookup used the
wave label and was rejected. The compiled encounter name passed. This run
exercised solo gameplay. The earlier two-peer acceptance remains in its own
receipt.

Latest subsequently received the combined build at SHA-256
`834c6befca0c23fdc927d2b8ce984e248afe329649ca2a3349074058a183f871`.
The console transcript, gameplay captures and promotion receipt are in
`build/goath1-invalid-encounter-verified/`.

## 10 December - Library Monitor cross-BSP order

Win64 `cb3e645b45` adapts [GoatH1 `7552d9e5`](https://github.com/OpenH1/goath1/commit/7552d9e5ef).
The patched host retries the same pending order against the actor's navigation
BSP and checked residency. The incremental Windows64 build and 171 focused
encounter, actor readback and co-op BSP cases passed. The foreground-only
negative control failed as expected when actor ownership differed.

Two local peers used unmodified Xbox Library cache
`6560cd88af4c5b4e2f02f14017085a7b47e9a9622198c30f36b03d3d3943d6b8`.
The stock `bsp2_monitor` encounter was placed and forced active through
HaloScript. Both builds received `monitor3_1` once while BSP 1 owned the
actor. The previous build rejected it and the Monitor stayed at its spawn.
The patched build recorded the wait, then reported the order running after
both peers loaded BSP 2. No order was reissued. The existing actor comparator
checked 30 paired snapshots and found no persistent disagreement. There
was a one-sample offset around the authored teleport. Final host and guest
positions were 0.031 world units apart. All peer processes exited cleanly.

This was a controlled script-driven crossing. Logs, movement comparison and
the Latest receipt for SHA-256
`322fdbb8410327804cd59aa6482a3ff01bee5a464257c69531af327734360c44`
are under `build/goath1-cross-bsp-patrol/`.

## 10 December - Wide-view near-plane clipping

Win64 `4fed274d1c` adapts [GoatH1 `561a0ebd`](https://github.com/OpenH1/goath1/commit/561a0ebd15).
The shared frusta limit the wide camera's near-plane reach using the full
viewport before tiling. The existing weapon and OpenXR eye paths keep their
own projection. The focused geometry check passed stock, wide, offset,
already-short and zero near distances. The incremental Windows64 build
passed, with 22 existing regressions passed and one skipped.

Stock Chill Out cache
`81819e9d7037a6b6c4e9a7472a431ebb53ed25ea00d8af634ac8384f1fe13d8b`
ran D3D11 at 1280x540 with matched inputs at the 150-degree setting.
The ledge's lower-left corner was clipped on the previous build and filled
in on the new build. Mean absolute RGB change in the room-center crop was
under 0.01 on the 8-bit scale. Four stock-FOV frames averaged less than 0.37
per channel of run-to-run difference. The same candidate ran direct ray and
path tracing with the installed OpenRemix DLL and composited shared frames
before the HUD. Both traced runs exited cleanly.

Latest uses SHA-256
`999178dd5ece3ddbe4f3caf43a98dd389a38da2afdc727466aef54fdffe092f3`.
The image comparison, test receipts and protected release checksums are in
`build/goath1-wide-fov/`.

## PC server browser and co-op device reads, Win64 5298634eef

- 75799cef64 adapted Chupathingy CE resource guidance. Twelve targeted tests passed. Actual damaged downloads remain a separate issue.
- 4637f25d10 sampled 20,000 seeded co-op device scenarios with identical entries and indices. Runtime group reads fell from 21,462,395 to 17,831,673 (16.9% in this harness).
- 5298634eef removes the Online Games confirmation. Thirteen compiled join-selection cases passed with simulated services. Password, account, admission and download checks remain. No live public join tested.

Local Vulkan RTX 4070 Ti, 1280x720 uncapped hidden single-host Slayer, seed 7, muted. Same 600 simulation ticks per pair on 522de775b and 5298634eef. Frame stats exclude ticks 0-119. CPU core equivalents, peak working set and sampled system GPU load include startup. Local traces under build/upstream-performance-522de.

| Trace | FPS | 1% low | median / p95 / p99 / max ms | CPU cores | MiB | GPU % |
|---|---:|---:|---|---:|---:|---:|
| Blood Gulch repeat before | 362.25 | 36.32 | 1.881 / 8.924 / 19.750 / 75.439 | 0.87 | 528 | 29 |
| Blood Gulch repeat after | 73.18 | 15.46 | 10.584 / 31.910 / 48.026 / 115.838 | 0.41 | 432 | 24 |
| Blood Gulch final before | 143.45 | 31.48 | 4.904 / 18.213 / 27.337 / 50.078 | 0.71 | 431 | 28 |
| Blood Gulch final after | 335.50 | 63.11 | 2.607 / 5.847 / 10.280 / 40.084 | 0.93 | 434 | 29 |
| MegaWorld repeat before | 187.40 | 28.85 | 3.045 / 17.466 / 28.668 / 71.364 | 0.87 | 835 | 20 |
| MegaWorld repeat after | 465.51 | 206.72 | 2.031 / 2.931 / 3.514 / 22.384 | 0.91 | 836 | 20 |

Tick hashes matched per map. The stock comparison reversed across runs during shared workstation activity. No reliable frame-rate gain or regression established. These runs cannot establish multiplayer throughput, VR, LT2 or cross-region hitch acceptance.

Managed Win64 verification passed installed MegaWorld and restored Zombie Apocalypse startup and simulation (30.89 and 30.83 seconds). Only Latest/halo.exe replaced, config hash unchanged. The private launcher accepted c0837526 / 3ebc17a6, loaded megaworld_19_extraction_supply on bgfx-vulkan via automated menu input and exited cleanly (private-extraction-vncjubvr). Catalogs matched Latest. This checks launch, not mission completion.

## Windows desktop c34cd3e03

- Installed browser change. The browser no longer queues the menu failure after a map approval miss. The shared text reports a missing approved match. The approval check is unchanged. Bigass.v3.map is in the installed list with checksum 54C6BCA9. The compiled fixture allowed that checksum and rejected synthetic 54C6BCA8, cleared rejoin and reported the ID in the browser. No live host checksum or public join was established.
- The two native composite functions at 64ddd60bb produced incorrect data for levels 2 and 3 using authored mask 0x5. Both copied four levels on a single-level edit. At 5fab8e2ae the simulated driver tests cover all eight 4-level masks containing level zero, cache reuse and injected bgfx failure. A single edited level of four rendered levels required one copy. No driver-level material parity claim.
- Silent Cartographer b30 opening, local co-op host, seed 7, RTX 4070 Ti, 1280x720, uncapped hidden window, ticks 120–599 for frame stats. All 600 ticks matched hash stream 4de72d9ac50e26bc8158097be981c4aac895c0e4c04dd68d926ad29d3b7f1fd1. Median/p95/p99/max ms from build/upstream-performance-522de/water-* were Vulkan baseline 11.723/37.977/69.701/93.976, Vulkan revised 2.129/5.547/13.730/48.028, GL revised 3.572/19.217/31.073/80.146 and D3D11 revised 1.741/3.173/4.760/8.743. The baseline recording itself varied from replay (191 versus 63 FPS). No reliable performance delta or sustained multiplayer result.
- 32 tests passed across discovery, map approval, native Conquest outputs and render-target mips. Conquest group publication used simulated device storage and fresh state, not a live network join.
- MegaWorld and restored Zombie Apocalypse startup passed. Both Latest executable names match 11567e9e2508c6d2d5ed21356e8a2dabc5b31b414e468cda63aff80f75f817f9. Private and installed Spark catalogs matched. Settings hash preserved.

## Restored forest and enhanced kit, PC local multiplayer

Two guarded Win64 Vulkan processes on one PC, 640×480, capped at 60,
audio disabled. Private QA used copies of the installed map and hash-bound
mode with isolated settings and saves. No independent-machine or WAN claim.

Restored forest 941c55ae / 10ff8461, network Slayer bots 1 and 2, half-second
actor snapshots. Same setup, different combat outcomes. The original Latest
6fd93e55 had three persistent position divergences by tick 5820. With faster
updates for unseated actors crossing the blend distance, 87c627c5 passed
34,754 comparisons. Ten Standard actors stayed within 0.1 horizontal units of
spawn. AI control showed active charge, no path and zero throttle. Added
native reachable-frontier pursuit only for forced encounterless Standard
zombies when a full path fails. No packet layout, actor cap or attack range change.

Vulkan map frames 601–3600. 1% low uses the mean duration of the slowest
30 frames. These are capped gameplay samples, with no overall speedup claim.

| Binary and role | FPS | 1% low | median ms | p95 | p99 | max |
|---|---:|---:|---:|---:|---:|---:|
| 6fd93e55 host | 60.00 | 51.12 | 16.67 | 16.75 | 18.26 | 23.94 |
| 6fd93e55 guest | 60.00 | 57.31 | 16.67 | 16.67 | 16.89 | 29.54 |
| 13e452fc host | 60.00 | 48.48 | 16.67 | 16.70 | 19.68 | 25.39 |
| 13e452fc guest | 60.00 | 58.81 | 16.67 | 16.67 | 16.86 | 17.20 |

Enhanced kit 4f916e2b / 710d7ada, c55e69d2 before the forest-only path
change. Co-op with scripted inputs and aim assistance. One then two enemies,
Victory HUD captured. Both peers recorded three moving actors, three damaged
and three dead across 92 snapshots. The two experiences use different rules.

Forest 13e452fc at tick 5820 passed the unchanged actor checker with damage
required. 390 snapshots, 32,311 pairs, 43 damaged and 38 dead on both sides.
Peak transient position difference 1.690 world units. All 137 Standard actors
moved horizontally over 0.1 units on both peers, 86 descended over 1 unit.
Desktop VRAM peak delta 763 MiB. Host sent counter rose from 46,484 to 50,332.
The load and outcome varied. Higher host tail time and send count need further
profiling. This covers neither round completion nor attribution of player kills.

Stock Carousel Slayer on 13e452fc showed the automatic scoreboard for Always
and manual HUD for Off in the same match using separate profile files.
The on-death transition and interactive profile save still need live checks.
The setting follows Milenko's ChupathingyCE PR 2886, commit 4defe37b3c.
Private receipts are under playtest-data/za-{restored,enhanced_kit,scoreboard}-*.

## PC co-op setup and restored Survival scoring, Win64 7343d7ba

Both Firefight pages opened from Multiplayer > Create Game > LAN > Singleplayer
> Assault on the Control Room > Normal > Server Setup. In Co-op Options choose
Gameplay = Firefight for host waves. Classic runs authored controllers.
Firefight Enemies > Scripted Extras defaults to Off. The UI showed all 11 wave
and 4 enemy rows. See playtest-data/create-ff-7343d7ba-1797620638/window08289.bmp,
window08962.bmp and window09202.bmp. 99 focused checks passed including native
kill eligibility, menu wiring, wave progression, actor replication and late join.

Private 941c55ae / 10ff8461 forest sessions. Automated aim at visible enemies
and repeated trigger presses, native ammo and damage. Separate clients on one
PC, RTX 4070 Ti, 640x480, muted, cap 60. Both peers reached the same game over
and individual kills matched individual scores. No change to the spawn effects.
Listed frames 121–1080 after map load. Same controls and setup, different AI
outcomes. 1% low is 1000 divided by mean of slowest ten frame durations.

| API | host/guest final scores (player 0, player 1) | FPS | 1% low | p95 ms | p99 ms | max ms | desktop VRAM delta MiB |
|---|---|---|---|---|---|---|---|
| Vulkan | 6,15 | 60/60 | 56.99/55.77 | 16.85/16.67 | 17.23/16.75 | 18.53/26.12 | 689 |
| D3D11 | 15,8 | 60/60 | 58.63/58.79 | 16.67/16.67 | 16.86/16.84 | 17.54/17.21 | 269 |
| OpenGL | 12,15 | 60/60 | 58.31/55.53 | 16.68/17.04 | 16.97/17.45 | 17.58/21.95 | 342 |

The unchanged actor checker passed Vulkan and GL. D3D11 matched 37 deaths
but failed position for dead e3780105 at 750–780 during an aerial impulse.
Height agreed within 0.05 by tick 795. No evidence this is backend-specific.
No performance gain claimed. See playtest-data/score-*-restored-7343d7ba-*.

Three-client local Vulkan recovery trial, 45 FPS cap. The resident, late and
returning connections passed 13,034, 1,006 and 4,980 paired actor comparisons
during their respective windows. The returning profile started with zero
instead of four points. Native Slayer resets recycled player slots. No
authenticated identity proof in this private LAN run. No claim of Internet
acceptance, kill restoration, exact animation parity or cross-machine testing.
See playtest-data/recover-vulkan-restored-7343d7ba-1797620740/.

The 960-frame samples exclude initial load. First host frame intervals were
155.4 ms Vulkan, 267.5 ms D3D11 and 358.2 ms OpenGL. The corresponding loops
were 53.3, 165.6 and 156.1 ms. D3D11 enumerated six fog permutations in 72 ms
and spent 90.6 ms in present. Vulkan recorded 53 ms on the next frame.
No shader warming was disabled. These are cold entry observations, separate
from regional crossings. OpenCE main f723d52350 lobby chat uses IDs 108-110
that overlap this fork's Forge and regional messages, so no wire IDs were
reassigned. Existing gameplay compatibility does not prove lobby parity.

Native Create Game profile playtest-data/create-ff-7343d7ba-1797621098/qa.toml
saved wave limit 2, initial enemies 3 and mix 1, leaving scripted extras false.
The previous wave completion evidence is separate from this UI save check.

D3D11 follow-up playtest-data/score-d3d11-restored-85ea7676-1797621771
kept loading shader preparation and skipped the hidden first-frame fog sweep.
Same setup. Host/guest entry 267.5/303.3 -> 135.8/147.3 ms. Render portion
73.5/73.5 -> 15.0/17.6 ms. One comparison, no cache flush. No second >30 ms
forest frame logged. UI return still recorded 371.5 ms on guest.
960 frames as above, 60/60 FPS, lows 57.91/58.98, p95 16.68/16.80,
p99 17.02/16.88, max 17.61/17.14 ms. Peak desktop VRAM delta 226 MiB.
Both peers finished 15–14 at tick 1590. All 54 deaths matched. Position
check failed for four airborne dead units at ticks 930, 1545, 1605, 1725.
Full synchronization remains open. No sustained performance gain claimed.

## Vulkan model-light pipeline replay (PC development dd479333)

ChupathingyCE b33fd7970b (Milenko) identified an invalid 2D image bound
to volume samplers during pipeline warm-up. Forerunner previously excluded
the variants entirely. Use our model bindings with a zero field mask and
preserve the vertex flag separately from per-pixel lighting. Skip missing
volume and cube placeholders. No wire, lighting preset or map changes.

Private restored forest local LAN, two 640x480 clients capped at 60, muted,
RTX 4070 Ti, Light Effects High, per-pixel lighting on. First run recorded
110/108 pipeline recipes, no naturally sampled plasma model draws. Seeded
the same two QA-only variants of real two-light b203a797c8a77c42 in each
temporary profile for both subsequent runs. Fresh application caches except
the keys, no driver reset. Results under playtest-data/model-light-vulkan-restored-*

| Run | Submitted host/guest | FPS | 1% low | p95 ms | p99 ms | worst ms |
|---|---|---|---|---|---|---|
| dd479333-1797622693 learning | no map list | 59.61/59.64 | 35.70/37.62 | 16.77/16.67 | 17.13/17.00 | 59.79/69.50 |
| eaaa0205-1797623192 previous with list | 110/112, 108/110 | 60/60 | 58.35/58.20 | 16.80/16.70 | 17.09/17.11 | 17.19/17.30 |
| dd479333-1797622793 new with list | 112/112, 110/110 | 60/60 | 54.72/57.54 | 16.67/16.82 | 16.91/17.13 | 27.57/17.85 |

Same 960-frame window as previous evidence. Outcomes and CPU contention varied.
Improved preparation coverage only. No sustained speedup or visual acceptance
claim. New run entry 160.5/127.7 ms. Both development runs passed the paired
actor check (2795 and 3039 comparisons). First run finished 7–15. Second
stopped in progress with 28 common deaths and a last-sample score discrepancy
(host 14 each, guest 13 each). Previous build recorded a position difference
at tick 825. No WAN or independent-machine claim.

## PC menu construction during Vulkan multiplayer loads

Timed the menu build with HALO_FRAME_HITCHES. Replaced the per-widget linear
name scan with a temporary sorted index, preserving original definition order,
first duplicate diagnostics and the old lookup if the index cannot be allocated.
Grow the existing ownership and address range tables in batches. Discarded a
separate font cache experiment because it did not materially improve map setup.

Two Win64 clients on one RTX 4070 Ti, restored forest 941c55ae / 10ff8461,
high light effects, per-pixel lighting, cap 60 at 640x480, audio muted. Same
shader recipes (110/108), scripted inputs and isolated profiles. Both clients'
menu dumps were byte-identical across the change (2904 host and 5806 guest
records, including guest return). Baseline and candidate are diagnostic builds.
See playtest-data/menu-cost-vulkan-restored-dc14e60e-1797623968 and
playtest-data/menu-cost-vulkan-restored-58f63c11-1797624064.

| Phase, ms (host/guest) | Baseline | Indexed and batched |
|---|---|---|
| UI menu creation | 177/178 | 142/141 |
| Forest menu creation | 63/64 | 26/26 |
| First interval labelled forest (spans load) | 126.20/119.97 | 48.06/55.60 |
| Following interval | 128.03/163.07 | 130.27/129.36 |

The remaining entry hitch is not fixed. 960 frames per client starting at
121, same reporting window as above, 60 FPS both. Host/guest p99 went from
17.01/17.07 to 16.87/17.15 ms. 1% lows 56.42/58.18 to 58.43/57.97 FPS.
No sustained FPS claim. Actor check passed both runs, 2992/3038 comparisons
respectively and 27/24 matched deaths. Different combat outcomes. At tick
1110 candidate guest showed 8 points for 9 kills on player zero while host
showed 9 points. Run stopped in progress, no final score or WAN claim.
39 menu checks passed and six expected MCC downloads navigation failures.

Installed 97c64cd0fcef60f9a1286558321b9cabb5a3056352e47744d2b05d984c357fc2
playtest-data/menu-cost-vulkan-restored-97c64cd0-1797624404. Same workload,
menu dumps identical to baseline. UI construction 144/138 ms, forest 26/26.
First intervals 57.02/58.14 ms, then 126.92/298.03 ms. Guest gameplay loop
29.5 ms including a present of 14.8 ms. The interval outside this loop is
not explained by the recorded 7.7 ms in vkAllocateMemory. In combat 60/60
FPS, 1% lows 57.64/58.55, p95 16.89/16.67 ms and p99 17.16/16.80 ms,
max 17.50/17.45 ms in the same 960 frames. 3035 paired actor checks passed,
28 common deaths. Scores matched 13 each at tick 1110, still in progress.

### PC listen-host pacing and OpenCE gameplay features

OpenCE (AGPL-3.0) chestahh f79a0320cd140c48cccf317c7a89a8985f7dd06a
adapted to Forerunner particle sorting, projection and depth ranges. Detached
casings can use scene depth when this view actually submitted solid legs.
Attached weapon particles retain weapon depth. Guven ce78401a28, f79cf64518,
4a07c98d2c4c3600fefd8b799c076ae4081a8aef adapted to existing host notices
for multi-kills and streaks, with filtered player names and existing chat
visibility. No new network packet. 24 particle checks and 18 chat checks
passed. The AI workload does not establish PvP announcement delivery or visual
acceptance of each weapon.

Local two-process Vulkan, RTX 4070 Ti, 640x480, 60 cap, forest restored
941c55ae / 10ff8461, legs on, 105/72 FOV. Same scripted workload with
varying combat. Frames 121-1080, host/guest. Baseline 37cf582b:
1064/3362 passes in 101.6/102.2 ms waiting for tick 3, 157.3/162.1 ms
first logged hitch. 60/60 FPS, slowest 1% mean converted to FPS 57.30/58.68,
p95 16.87/16.67 ms, p99 17.34/16.82, worst 17.88/17.83. Baseline
failed the position comparison at tick 915 despite 29 shared deaths.
Rejected sleeping both peers (397e413e and 133eb7d8) after 135.0 and
167.6 ms guest waits. Retained the three-tick rule. Only the interpolated
desktop listen host yields on idle startup passes. No dedicated or XR change.

Host yielding during handshake (848dc624) also had variable entry times
101.7/168.0 ms and failed dead actor positions. Kept handshake polling.
Excluded maintenance-interrupted 9623c893-1797626578. Final 9623c893-1797626701:
788/2836 passes in 102.2/101.1 ms, 133.8/130.9 ms first logged hitch,
60/60 FPS, 1% lows 58.50/57.75, p95 16.76/16.72, p99 17.07/17.14,
worst 17.14/17.53 ms. Peak free VRAM delta 744 MiB vs 746 baseline.
PASS 3079 comparisons, 29 shared deaths, both finished 15-13 tick 1110.
Reduced idle work, no sustained FPS gain claimed. Not independent machines,
online acceptance or proof that intermittent corpse drift or cold hitches
are resolved. See playtest-data/leg-depth-vulkan-restored-* host/guest logs.

### PC resource lookup and match display, local 717b9589

Compared ChupathingyCE main 09bd8f7377, in particular Milenko's 4defe37b3c
and 2f3ecc82c1. Implemented the remaining local display behavior using
Forerunner's frame memory, camera policy and generated menus. Auto Scoreboard
was already present. Video Setup > HUD & Scoreboard and pause Settings >
Multiplayer HUD expose FFA Opponents Red (off) and Death Camera (Default or
Body). Follow Camera has priority. No player state or wire changes. OpenCE
f723d52350 and GoatH1 6a9a51f56e unchanged. No foreign renderer or game port.

Retained the offset search and strict package rules. Added an optional
per-bank sorted name index, removed the second successful reference walk
and initialized the candidate probe's shared pointer. Win64 clang -O2,
installed MCC bitmaps.map, 1818 entries, one direct and one grouped lookup
per entry, all 3636 resolved before and after. Median of 10 warm iterations
after one warm-up. Opening 0.1403 to 0.4548 ms, reference checks 18.8586 to
0.4180 ms, 29088 bytes for this bank's extra index, freed on close. No
whole-map load speedup inferred. 17 resource, 6 display/settings and 27
network readiness/rotation checks passed.

MCC Blood Gulch 1b712ba7 still needs matching sounds.map. Excluded Carousel
fallback and missing staging runs. Fixed automated host reporting and checked
pc-bg-vulkan-bloodgulch-717b9589-1797628452 exited 2 with the resource reason
before starting the wrong map. Ordinary lobby recovery unchanged.

pc-colors-vulkan-restored-717b9589-1797628484, Vulkan LAN RTX 4070 Ti,
640x480, 60 cap, same workload as 9623c893 above but new display options on
host only. Both logged loaded mcc_maps/zombie_apocalypse_restored. 3076 actor
comparisons PASS, 22 shared deaths, 7-13 on both at tick 1110 (in progress).
960 combat frames each: 60/60 FPS, 1% lows 58.21/57.29, p95 16.67/16.75 ms,
p99 16.94/17.14, max 18.26/18.00. First logged hitch 131.4/163.4 ms.
744 MiB desktop VRAM delta. No sustained FPS or online acceptance claim.
Display tests cover the actual C branches and generated controls, not visual
confirmation of the 15-second cycle or color under every shader.

## Windows PC custom maps and host pickup timing (2026-12-18)

Local master 2c28dda399 plus working changes. Win64 SHA-256
576c961d904595e78dca7e9e3617efd469f251909b572fb6795afaa6e4828760.
ChupathingyCE b1495c409e (Milenko) informed the item timing feature.
Independent integration in Forerunner's host setup and regional spawn path.
Game Setup → Host Rules → Item Respawn, also Server Setup → Host Options.
Map Default = 0. Config network.item_respawn takes 1–600 seconds.
Preserves Extraction equipment pool rules. No protocol change. Focused checks
passed for generated settings, regional equipment timing and limits, CE path
lookup and versioned shader cache names. Menu check was structural, no manual
controller or mouse acceptance claimed.

Native lookup workload (optimized C, medians, same ordered path queries and
index checksums against installed CE banks). Sounds 752 rows 3.363 → 0.069 ms,
bitmaps 1706 rows 6.473 → 0.167 ms, loc 176 rows 0.184 → 0.025 ms.
0.187 ms one-time index creation, 21,072 bytes. This measures lookups only.

Private playtest-data/ce-{path,replay,boundary}-vulkan-[H2]_Ivory_Tower-*
with map SHA-256 3c1780871e57b388883cbc5289b79456480aba3a76ca75263d8ee97f4d9c68ff.
Two Win64 clients, same PC, Vulkan 640x480 60 FPS cap, no audio, bot Slayer.
Per-client 2160 gameplay frames after 120 initial frames. Host/guest columns.
1% low is 1000 divided by the mean of the slowest 1% of frame durations.

| Receipt suffix | FPS | 1% low | p95 ms | p99 ms | max ms | first gameplay hitch ms |
| --- | --- | --- | --- | --- | --- | --- |
| 1797628764 prior 717b9589 first | 59.96/59.95 | 50.60/52.98 | 16.68/16.68 | 16.98/17.10 | 38.34/43.97 | 316.0/333.0 |
| 1797628893 prior repeat, empty keys | 60/60 | 58.07/58.15 | 16.68/16.68 | 17.05/17.04 | 17.61/17.53 | 127.2/101.3 |
| 1797629765 current empty keys | 60/60 | 59.43/57.65 | 16.68/16.82 | 16.69/17.10 | 17.12/18.05 | 293.4/163.2 |
| 1797629869 current saved keys, 5 s | 60/60 | 58.01/56.81 | 16.68/17.01 | 17.00/17.42 | 20.64/17.93 | 74.8/30.3 |
| 1797629996 current saved keys, default | 60/60 | 58.97/58.96 | 16.68/16.68 | 16.78/16.81 | 17.45/17.19 | 90.3/101.5 |

Default new run had 759 MiB desktop VRAM delta. Guest at local tick 900
had already received host 901, momentarily 44 vs 35 items, matched by 930.
At 1200 guest had host 1201, +2 at last sample. Extended replay (832 MiB)
submitted 70/70 and 57/57 saved pipelines, same counts across both boundaries
and at 1560 (+48 -11, 33 ground), no create failures. Five-second host override
with guest default (795 MiB) submitted 98/98 and 105/105, both +284 -245
and 35 ground items by tick 1200. No failed creates. Cache state, spawn and
combat varied. No overall frame speedup or internet acceptance inferred.
Cold pipeline creation still stalls at entry (276.3 ms present on the new host).

## OpenXR controller fit (Windows PC)

Built on local master 2c28dda399 plus working changes. Latest forerunner.exe
and halo.exe SHA-256 d524a9882a1eaad0cd39378f76fff8fabbed0a2ed432fd2ec419ec4a1e0c9459.
Behavior comparison only with LivingFray/HaloCEVR 18603218f96e9c31f887c069c1a112fe1edb943a,
Game.cpp settings. Independent implementation in the existing OpenXR pose path.
234 focused input, render and settings tests passed including physical hand
selection, two-eye pose consistency, unarmed palm isolation, local paired aim,
3DOF profile overrides, invalid values and handedness negative controls.
Native Vulkan 800x600 menu session playtest-data/vr-fit-menu-d524a988-1797630886
entered Virtual Reality / Hands / Controller Fit, selected right pitch +1,
saved just that change in isolated config and returned to Hands. Menu screenshots
window00380.bmp and window00470.bmp reviewed. Desktop VRAM delta 290 MiB.
Latest update verified three Vulkan load/simulation checks (MegaWorld supply,
restored and enhanced Zombie), previous/config and four save hashes.
Physical controller alignment, comfort and headset display remain unverified.

## Windows PC guest entry and the separate menu audio fade

Local Vulkan, restored forest 941c55ae / 10ff8461, two Win64 clients on one
machine, bot Slayer, high effects, per-pixel lighting, 640x480, 60 Hz cap.
Same prior saved keys (110 host, 108 guest), audio disabled for matched pair.
QA builds d524a988 and 062b47c1, private playtest-data/forest-entry-vulkan-restored-*
suffixes 1797631213 and 1797632878. Host / guest in each cell.

| Measurement | Before | After |
| --- | --- | --- |
| Worst UI interval in 5 s before loaded (ms) | 314.0 / 313.0 | 69.2 / 72.0 |
| Final loading draw interval (ms) | 64.2 / 55.7 | 89.9 / 55.1 |
| Longest interval from final loading draw to first world frame (ms) | 164.4 / 131.0 | 33.2 / 34.1 |
| Loaded event to first world frame (ms) | 171 / 138 | 244 / 109 |
| First trace event to first world frame incl. lobby (s) | 16.726 / 15.866 | 15.945 / 15.053 |
| Gameplay FPS and 1% low | 60, 57.66 / 60, 58.45 | 60, 58.34 / 60, 58.34 |
| Gameplay p95, p99, worst (ms) | 16.67, 16.93, 19.35 / 16.75, 17.07, 17.16 | 16.69, 17.09, 17.21 / 16.67, 17.03, 17.32 |

960 frames per peer after excluding loading draws and initial 119 world frames.
1% low uses mean duration of slowest 10. Native actor check with damage passed
3,035 and 3,075 comparisons. Final run desktop VRAM delta 833 MiB. Single
paired observation, no sustained speedup inferred. The host finished loading
earlier and waited longer for the guest. Loading and waiting still cost time.

Historical 298.026 ms guest gap reproduced at 299.366 ms on d524a988
(forest-skew suffix 1797631510, host finished ~150 ms later, guest spent
267.8 ms without a present before tick 3). Peer order varies. Forced slower host
(forest-delayed suffix 1797632811, host minimum 3.45 s) on 062b47c1 gave
181.9 ms actual guest clock hold, 14 loading presents, 26.2 ms maximum gap
through first world frame, 266 ms loaded to world. Audio enabled at zero
volume (forest-audio suffix 1797632765) gave 65.8 ms guest UI peak and
34.6 ms guest entry interval. Both passed 1,067 unit comparisons with damage.
Earlier cold guest visual check 847faea9 suffix 1797632346 showed loading
followed by the player view, 91 loading presents during 1.52 s before view.
Loading presents count separately in map start diagnostics. No shortened
network wait, simulated ticks or altered replication. No remote WAN, VR or
other backend acceptance inferred. Some conversion and first-draw stalls remain.

## PC Vulkan model shader state and loading batches

A guest on 7b7d7ed1 logged a 77.6 ms pipeline creation in an 80.8 ms
gameplay frame despite warming 108 pipelines (forest-installed-vulkan-
restored-7b7d7ed1-1797633118). Its saved list included a model key with
the HUD meter's fourth alpha operation. The driver trace lacks a key hash,
so the exact slow pipeline remains unidentified. The model bind now starts
clean. Inactive stages no longer change shader identity in live draws, list
preparation or the writer's duplicate check. No on-disk migration.

Vulkan uses existing present timing to size pipeline preparation against
the 25 ms budget after a small initial sample, retaining the 12-submit cap
and the loading deadline. The last multiplayer scenario pulse can present
at the same 16 ms interval as the subsequent join wait.

Paired 45 s Win64 loopback runs, 640x480 Vulkan, 60 FPS cap, no vsync or
audio, high effects, per-pixel lighting, first-person legs, automated combat
on restored forest 941c55ae / 10ff8461. Both start with copies of the same
110 host and 108 guest pipeline lists from dd479333-1797622693. Driver
cache left intact. Evidence in playtest-data/forest-combiner-vulkan-restored-
with suffixes 7b7d7ed1-1797633776 and d7bcfd09-1797634404. Both submitted
all listed pipelines. Post-entry sample of 960 frames starting two seconds
after player view. Low is 1000 divided by the mean of the ten slowest ms.

| Build / player | Peak prep present ms | Prep presents >30 ms | New duplicate keys | First view ms | FPS | 1% low | P95 ms | P99 ms | Worst sampled ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Prior host | 52.4 | 9 | 9 | 37.270 | 59.86 | 47.28 | 16.754 | 17.020 | 53.020 |
| Fixed host | 29.4 | 0 | 0 | 31.581 | 60.00 | 57.59 | 16.723 | 17.176 | 17.666 |
| Prior guest | 43.6 | 9 | 13 | 30.103 | 59.92 | 50.46 | 16.734 | 17.112 | 38.725 |
| Fixed guest | 28.8 | 0 | 0 | 33.752 | 60.00 | 57.41 | 16.730 | 17.086 | 17.763 |

The paired control did not reproduce the original 80.8 ms spike. No sustained
FPS or load speed gain inferred. Time from first traced frame through view
including lobby was 16.27/15.37 s before and 16.48/15.58 s after. Guest
loading interval across the map change was 105.245 then 54.037 ms. Guest
first view still had 125 device allocations taking 9.3 ms. Both runs passed
actor comparisons with damage (2341 and 2338). The guard stopped an earlier
intermediate build during GPU contention, excluded here.

Old-cache check forest-cache-reuse-vulkan-restored-d7bcfd09-1797634464
reused the original hitch run's lists. 130/131 records became 113 unique
submissions per peer, original bytes preserved, one new host recipe and
zero new guest recipes. Peak prep presents 29.7/45.6 ms, 1026 actor
comparisons with damage passed. No guarantee against individual slow
driver calls. 37 focused checks passed, four other-target checks skipped.

## PC OpenGL multiplayer handoff

Same host/guest, copied shader lists and renderer settings except GL and
29 s process lifetime. In forest-combiner-opengl-restored-d7bcfd09-1797634635
the guest had no presentations during 755.7 ms waiting for host. The next
frame interval was 957.502 ms, with shader preparation still running in play.
The Win64 GL path now starts the existing program queue before conversion
and retains the original front-buffer effect through the join wait. No new
wait, timer adjustment, frame interpolation or simulation changes.

In forest-combiner-opengl-restored-deecf076-1797635084 both shader queues
completed during loading in 0.2 s with zero failures. The guest had 59 loading
presents during a 914.6 ms host wait. Peak handoff interval through first
view was 18.9 ms, then a 38.743 ms early frame. Control and candidate
both had repeated ~67 ms host frames near entry. An intermediate GL run
was stopped before gameplay by the GPU guard. Audio enabled at volume zero
in forest-combiner-gl-restored-deecf076-1797635142 had 30 guest loading
presents during 430.4 ms of host wait and a 68.168 ms first view. All
three completed GL runs passed 1026 actor comparisons with damage each.
Driver caches were not reset. Local PC automation only, no WAN or VR claim.

## Win64 entry, combat and regional traversal on 9a24a32125 plus local changes

Two isolated local processes, fresh per-client cache directories, separate save roots,
loopback and the shared QA guard. Existing desktop load varied between runs.
Driver caches were left intact. No installed package or owner profile changes.

### MegaWorld entry and simulation

Installed Extraction c0837526 / 3ebc17a6. The null renderer isolates CPU work.
These are load-spanning loop intervals and steady loop times in milliseconds,
not rendered FPS or timings of the entire join flow. Steady samples cover seconds
5 through 30 from the first map sample. Each run used the same bot settings.
Native spawn assignments varied.

| SHA-256 prefix | Peer | Entry | Median | P95 | P99 | Worst steady | Peak working set MiB |
|---|---|---:|---:|---:|---:|---:|---:|
| 09ee928e baseline | Host | 7836.9 | 0.925 | 1.773 | 2.850 | 50.403 | 670.4 |
| 09ee928e baseline | Guest | 7950.2 | 0.973 | 1.706 | 2.441 | 37.343 | 662.0 |
| 81a76b27 identity and audio | Host | 5133.8 | 0.821 | 1.408 | 2.274 | 7.437 | 670.3 |
| 81a76b27 identity and audio | Guest | 5227.9 | 0.658 | 1.080 | 1.702 | 4.727 | 661.6 |

The identity-only build 835e05f6 took 7217.9 / 7329.6 ms. Guest P99
was 7.44 ms on that run, so steady-state gains need more paired samples.
Timed build ad581a43 spent 5612 / 5643 ms in audio. The revised conversion
took 3558 / 3544 ms. Peak private bytes stayed near 2034 MiB per process.
The repeatable host spike near three seconds remains, including a 40.2 ms
simulation tick on 81a76b27 near the first BSP 11 aircraft. This is a timing
correlation. The session saw only two host AI and does not qualify dense combat.

### Separate populated combat control

On 81a76b27 the restored forest pair 941c55ae / 10ff8461 peaked at 67
actor records on each peer. At tick 1200 both reported 40 actors, scores
10 and 13 and deaths 1 and 0. The host recorded 37 dealt hits, the guest
37 received hits and zero tick drift at that sample. Null renderer P99
was 4.311 / 2.996 ms, worst steady 36.335 / 20.219 ms. Peak working sets
were 305.2 / 303.9 MiB. No changes to spawning or combat logic.

### Two-peer Death Island crossings

Private driver cache 504a21e4. Vulkan 81a76b27 with a fresh game cache per
client, 960x540, 45 FPS cap. The host walked across BSP 0 and 3 six times
at ticks 245, 382, 526, 699, 808 and 1015. The guest recorded 16 remote
samples. Both regions remained held during separation. At tick 750 the
held mask returned to 0x1 and the 646292-byte neighbor remained available
as a preview. At tick 900 the held mask was 0x9 again, using 7967292 bytes
in a 54802992-byte window.

| Peer | FPS / 1% low | P50 / P95 / P99 ms | Worst 5�30 s ms | Worst first second ms | Peak working set MiB |
|---|---|---|---:|---:|---:|
| Host | 45.0 / 41.1 | 22.22 / 22.68 / 23.19 | 30.26 | 152.81 | 793.7 |
| Guest | 45.0 / 41.6 | 22.22 / 22.77 / 23.36 | 25.67 | 227.43 | 823.0 |

Desktop VRAM free fell by up to 872 MiB. The guest entry spike included
78.3 ms rendering and 147.5 ms presenting. The Vulkan pre-submit batch
included 231 texture creates (45.4 ms) and 2332 updates (40.0 ms).
The next batch created 18 dynamic vertex buffers (34.6 ms) and issued
260 updates (20.6 ms). The immutable full-chain DXT experiment left
the reported update count unchanged and was discarded. One later replay
was stopped under sustained GPU pressure and is excluded from comparisons.
These short local runs do not establish long-session stability, rendered
pixel correctness, occupied vehicle transfer or independent-PC acceptance.

Rebuilt host 63a820c52e27101ed8beec64513fd5f35523f9a9958ff1ae53e655d0f7f62280
at eeb8a649b8 and installed guest 50ae8be858c93621a9c8d99df7db5e9bc78c5d41154bd5baa036393fa06a838c
joined the same map using the null renderer. The guest walked five transfers
including two returns before timeout. The host confirmed the same split and
reunion masks at ticks 600, 750 and 900. P99 loop times were 1.246 / 1.439 ms.
