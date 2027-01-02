# Forerunner engineering checkpoint

[Project Contamination](CONTAMINATION.md) is supplementary. Its experimental
results are excluded from the master completion counters.

## Active checkpoint

- Private Win64 dc22d1e93e (bd17ac0161e923afb59528f10ea1f9e319aeadb99e1bd327979758c92d5a3616).
  FORERUNNER_TEST_H3_MODEL=1 with Guardian graph loaded all 9,831 model triangles in native Vulkan Lockout.
  The 2-1 match took 57.97 s, peak commit 2,524 MiB, desktop VRAM delta 357 MiB.
  Tick 120 combat capture showed the posed helmet, rifle and body together. Only base colour drawn.
  Armour colour masks, normals and specular response remain open. No full Gen3 gameplay claim.

- Win64 private 5e4663e723 + 4aaf2d93b0 (SHA-256 0d5641e2999ab7eb0a917d5d22954864ebd76f9939f793a64c60ae5e706d5bce).
  Native MCC 010_jungle and sc100 scenario/BSP inspection passed. With FORERUNNER_TEST_H3_GRAPH=guardian,
  test_native_lockout_match used Guardian's 697 animation records, built 514 clips with no missing slots,
  and posed 3,426 vertices at idle and both strafe directions in a 2-1 Vulkan practice match.
  56.83 s, peak commit 2,492 MiB, desktop VRAM delta 435 MiB. Opt-in cross-title animation only.
  Full Gen3 gameplay remains external. No release promotion or title completion change.

Latest 256ee7cbf3 Win64 6b0f8427ddb48fff7d4e8265c8e361e41b2145443c249951bf6c3a37fea70d2c both names. Added native standing/crouch capsule (0.725/0.500, radius 0.175). Separate opt-in Lockout collision check decoded 3162 surfaces and landed vertical jumps at 66/66 starts (15 overhead contacts). Private aea492c578 Vulkan 960x540 Lockout native development view (no CE match or Ark child): 78 parts, 6973 triangles, 14 diffuse textures. Scripted eye Z -7.7800 to -6.6978 and back, then 1 unit forward. Central samples changed 99.86% jumping, 0% after landing and 99.81% walking. Private 4a97a9e597 drew Lockout (75 placements, 14077 triangles) and Zanzibar (62 placements, 21871 triangles) at 960x540. Lockout player hit placed geometry at tick 122 after jumping, landing and walking. Private 00f8c7ceeb bound authored MCC lighting on clusters and placements, 65 pages covering 12829/14077 triangles on Lockout and 113 covering 21317/21871 on Zanzibar. Vulkan captures inspected. Private 2914995085 rendered the first authored Zanzibar sky dome (+60 triangles) during Vulkan 960x540 jump, landing and walk. Lockout movement and collision regression passed. Private 5d3b79f362 resolved 14 Lockout weapon placements and verified grounded Needler pickup, drop and reacquisition (row 7, ticks 164/172/181) with Vulkan frame comparisons. Single-permutation collections only. Private e750b3a6bd verified six native Needler floor impacts, visible contact, 30-tick reload and ammo retention through drop and pickup on Vulkan Lockout. Private 741906627f verified native Lockout battle rifle pickup, three bursts from three trigger presses including a long hold, nine world contacts, 13-tick reload lockout and 57-tick refill. Private b7864e68ef Vulkan Lockout verified BR hits on a stationary MP Spartan practice target, shield recharge after 150 ticks, shield overflow, lethal hit at 392 and post-death removal. Private ba636d5b3a verified lateral target motion, missed shots at its previous location and tracked BR damage on native Lockout. Private Win64 037f397a1b (SHA256 2b28f0c6b3e767cdcb58f5d5ed65ddb658cf3459bf862a55707bf8eeaebed5a4) Vulkan 960x540 Lockout scripted practice verified return fire with independent BR ammo. Player survived 18 hits with 7 body and defeated opponent at tick 392. Without replying, player fell at hit 20 tick 413. Private 2d46378f5a SHA256 db928084dcd075f11e0ee4755290021e8d0c21af5d571bf3499557d17168263d played native scripted Lockout practice to two wins in one Vulkan session. Round ticks 392/413/392, confirmed score pixels 1-0, 1-1, 2-1 and fresh rifle and shields each round. Private fe13105337 SHA256 e62488de42858affc59683c8ac32cc0c76e084e3fd1f35b8c64004cb55d4fe7f entered through Select Game without a view override, Vulkan 960x540, same 2-1 final and score pixels. Upstream material decoder resolved 123 parts, 70 detailed, 28 blended. Upstream storage and inflate fixtures passed, embedded Workshop map gameplay and reference visual comparison pending. Private eb325416d9 SHA256 4c889616d4cad42c0cbb133fec15a8e376d7560a7d11efadde4282952e663c33 native Vulkan selector match 2-1 with ChupathingyCE graph 33 nodes, 605 animations, rifle idle and strafe clips 83/88/89 observed. Inspected tick 120 helmet and hand marker after rigid section fix. Other clips, sound event playback and full material parity unverified. Simple timed fire. Other weapon behavior, guidance, animation, combat AI, authoritative replication, additional sky layers, full material fidelity and matching MCC references remain open. No native multiplayer Lockout match. Native local CE Spartan Movement (Classic default). MCC Lockout bipd 22291, same Blood Gulch spawn and jump input, 210 ticks. Rise 1.086079 with Halo 2 vs 0.652616 Classic and 0.652616 network host with option enabled. Vulkan 960x540 Steam autodiscovery confirmed. Setting persisted and reset. Slope/ground hold integrated but not independently measured. MegaWorld and forest rendered simulation checks passed. Full title simulation still external. Sierra profile check stopped under GPU contention.

Prior f73888e698 Win64 100b4d7efd8696d47d7938b22ba3b4b5379ab241a0b8d7368000d95550f06b83 both names. Select Game > Halo 2 MCC Campaign with Stable and All Levels selected Cairo Station by scenario ID and reached difficulty confirmation. Nightly fresh profile retained Campaign Options. Both returned cleanly. Spark discovery matched 15 MCC scenario headers, not gameplay clearance. MegaWorld and forest rendered simulation checks passed. External Ark still handles simulation. Stable 070e322b MCC Cairo Station Normal, Vulkan 960x540. Existing SDL boarding inputs reached automatic checkpoint 2061 (39 ms). New process, All Levels off, Resume first sample exactly matched tick 2061, unit -428538874, XYZ (82.538322,-24.789396,4.000019), zero velocity, full body and shield. Body 0.018375 and shield 0 by tick 2761. Direct component test, isolated profile disposed. No full mission or co-op claim.

Prior ba531cd5c8 Win64 8ecc4837e75539bd8e46b0c1435fbc603737a063b00b8d76c7b2fd6dbe17af96 both names. Halo 2 MCC Campaign Options opened on Stable and Nightly. Stable Cairo Station level selection with All Levels enabled, Normal, restarted profile Resume via Select Game, returned cleanly with installed map layout. Empty Nightly profile stayed in Campaign Options. Stable MCC Unlocked fresh profile, Normal. Resumed 00a_introduction after process exit. Native win unlocked 2/15 and started 01a_tutorial at the same difficulty. campaign_h2.txt completed 0 to 1 and last 0 to 1. Exact checkpoint position and subsequent missions remain open. Both names expose Resume to Spark. MegaWorld and forest rendered simulation passed.

Prior 830402de12 Win64 db36845f15c214d7ba987e82609b9294b52501f4070cfd79a6d5be3a9b2bd6ba both names. MegaWorld and forest rendered simulation passed. Select Game returned from Halo 2 Stable and ODST in one session. Transitional Halo 2 Stable 273268a15d2 build 4 private Lockout Slayer dedicated join passed with original ui.map plus bloodgulch.map in disposable assets_halo/maps and observed loopback UDP 5150 (25150 override ineffective). Guest tick 720 and host 714 saw death, respawn and movement. Dedicated startup without ui.map failed before bind. Private 830402de12 (db36845f) Select Game > Halo 2 MCC > This PC passed Stable Lockout on 127.0.0.1:5150. Vulkan guest recorded network tick 301 and host tick 570 with a live player. Automatic exit returned to Select Game (0). Peak desktop VRAM delta 1615 MiB. Public joining, clipboard address entry and native simulation remain open. CE c3b4aa7364 included. Beaver Creek headless pair with events passed 22 seconds, zero mismatched seconds, 11 corrections.

Prior 3d8424e792 Win64 6c49e43b30d596e6caf1263f887c507235f5d466d2f0fd7148d734eb8df337af both names, MegaWorld and forest simulation passed. Ark 245c9bff3c restored (08797a0e). Rendered Cyclotron Slayer, Sierra 117 and Tayari Plaza. Spark edited 1aaeb752 and 9fd35370 played, blue lines and sky seam open. Private 211c03b19d defaults Classic, optional Native/Super. Select Game to Sierra 117 1080p Vulkan 60 cap fresh profiles: cold/warm Ark cache loading 8786/6786 ms, worst entry 3100/937 ms, pipeline work 237/51 ms, 50 warm hits. Prior Super handoff 3840x2160 internal reached checkpoints 55/173/340. Next isolate warm first draws and saved-profile relaunch (same-profile second run had no 010_jungle frame samples). Matched MCC reference, shader parity and full transitions pending. No visual promotion.

Earlier 6384937a48 · Win64 8a18e15dd93dd27c9723d8c37014c98cb0e94b913670a7a8e9af9838eb9122ba verified under both names. Rendered MegaWorld and forest simulation passed before promotion. OpenGL comparison below. 2d166785f7 separates load-to-frame delay from the interval spanning load. Matched 720p MSAA2x replay hashes, fresh profiles (driver cache uncontrolled), GL/D3D11/Vulkan. Blood Gulch 360 ticks: 130/54/50 ms after load. Sidewinder 450 ticks: 101/56/122 ms. All six peaks at tick 1. Sidewinder after tick 60 P99 2.06/1.93/3.06 ms, worst 6.21/6.42/15.02 ms. Next isolate first-frame preparation on Sidewinder Vulkan. Entry stalls and live Firefight transport acceptance remain open.

Latest bb9a10dd61 passed assisted B40 → C10 with matching Normal credit on separate local profiles, three paired samples through C10 tick 900 and guest frame 1ef8a71d. Private Win64 c850f178 (15dfab7c3e test changes) passed Black Echo CE bce7a0a3 Heroic save → restart with Normal default → Heroic Continue, both simulation-only and rendered (guest e721587a). Tick 184 restored, six paired samples through 360 with zero max position delta. Solo sentinel unchanged. Earlier GPU pressure resolved. Independent machines and unassisted campaign runs remain separate.

bb9a10dd61 · Latest only, both Win64 names SHA-256 1a9432570f9d97bdfa32c19dec734b36cdb844ab5908daf2ab8174dab5986717. Managed cap 20 decimal GB supersedes older 10 GB holds. Guarded build 77.25 s, incremental correction 5.72 s. Fixed local server rejecting its own completed round. Six local guests also passed scripted dedicated B30 easy → A30 hard on installed bb9a10dd61, all armed through ticks 1200 and 960 respectively, one rendered guest sampled each mission. 105.22 s, staged 7,649,399,660 bytes, VRAM delta 5,823 MiB, minimum commit headroom 5,204 MiB. Independent PCs and natural mission endings remain open. Two local clients passed dedicated B30 easy → A30 hard (28.41 s), stock host checkpoint 184 and restart through tick 360 (54.22 s, solo slot preserved). Peak staging 3,428,822,416 bytes, minimum available RAM 16,365 MiB. Black Echo CE paired checkpoint and restart passed on 4853f4ae before the rotation correction. MegaWorld and original forest passed rendered load and simulation on the final binary. Full missions and independent computers remain outside this evidence.

25a8509002 · Spark standalone CE lighting. Reproduced scenario replacement before hashing and new sidecar during discovery. Staged checks rejected both before private profile creation and removed temporary files. Admission fixtures only.

86cf00b8f2 Live baked lightmap group, table or count changes invalidate traced BSP geometry and history once. Native fallback recovery and unchanged frames passed. Win64 provider compiled. Rendered live replacement pending.

56aa84fe83 Same-index sky updates now refresh traced lighting and history once per change. Native direction, radiance, diameter, fallback and baked exposure checks passed. Win64 OpenRemix unit compiled. Rendered acceptance pending. f0a7d5196f · Vulkan tracing. Native fixture reproduced stale history on local-light return. The first traced frame after fallback now resets once, retaining history on consecutive frames. Win64 provider compiled. Next grouped live check should toggle the only light in an unbaked indoor scene with a fixed camera and compare the history epoch and image. Managed build storage gate unchanged.

75375bae01 Native reconnect regression reproduced 99 kills inherited from a rejected extra screen. Fixed result kept the prior 4-kill quit until the fresh player scored 3. Pending proof and Win64 dedicated compilation passed. Live rejoin pending. ee1e8c0577 / a389301f0b Matchmaking roster growth and expiry. Reproduced stale invite before correction. Native deadline, extension, loading and in-game transition checks passed. Win64 dedicated unit compiled. Native director reproduced acceptance of a changed minimum, then preserved both rosters and the invite on rejection and admitted a corrected offer. Live service verification pending.

c008c71aae / af7f7b2471 · Matchmaking. Guarded Win64 object compilation passed for client and dedicated game_state, coop_enemies and port_config plus dedicated server_matchmaking using dedicated.c flags and the identical client tags generation rule. Peak job commit 59.4 MiB, scratch cleaned. No link or gameplay claim. Native director withheld an undersized split-screen invite, admitted exact fit, retired a shrinking lobby and rejected a minimum above server capacity. Live service acceptance pending. Reproduced a one-player ticket retaining admission while a second player triggered removal. Native pregame retry and active split-screen settlement now release the seat immediately and retain only the owner's four kills and quit. Win64 dedicated unit compiled. Verify live service rejoin and settlement in the next admitted build.

0e088b1527 / e739a2d27b / 408f49cd8b · Co-op. Win64 --server director compiled. Native lobby preserves configured limits of 6 after deferred MCC admission and 24 on a subsequent stock selection. Live rotation and capacity unverified. Native lobby reproduced a six-player cap resetting to 16 on difficulty change, now preserves six in the outgoing update. Client and dedicated Win64 units compiled. Verify the advertised limit in the paired restart. Private offline Continue applies the selected stock or CE host checkpoint difficulty before admission. Native selection regression and Win64 network_test compile passed. Next paired restart should use a non-Normal save on the same host profile and CE wire map. Local split-screen remains session-only. Installed acceptance pending the same managed build reservation below.

f1f8849090 / 9625a9f1cc / 12753be0ae · Campaign passenger recovery. Native local and Windows host writers rejected unreadable replacements after reproducing both failures. Retained CE save reopened. Legacy duplicate seats resolved in final boarding order without altering preview state or shifting queued riders. Invalid superseded seats still rejected. Reboarding duplicated a rider before roster cleanup. Native profile round-trip now retained both distinct passengers in seats 3 and 4. Installed bb9a10dd61 B30 Continue restored tick 601 after host slot reversal. Both peers agreed on each separate Pelican and seat across ten resumed samples, on foot by 1230. Mid-drop tick 1471 survived repeated rewinds, restart and party wipe, with Ghost replacement at 1980 and no persistent actor divergence across 169 resumed samples. Shared-aircraft duplicate-seat migration remains fixture-only. Duplicate-name profile isolation passed rendered restart on installed B30 and private c850f178 Heroic Black Echo. Both resumed tick 184 through 360 with the second profile and solo sentinel unchanged.

9dcb3152b1 · Bigger Battles reuses scheduled campaign ownership. Native fixture eliminated 64 repeat searches after scheduler initialization. Authored control, local checkpoint, waiting and authority passed. Installed campaign performance pending the same build gate.

2659f5a390 / 5d67d70a30 · Desktop GL geometry reuse. OpenGL Buffers, Infection Look and Bigger Battles passed native Windows defaults, save, restart and reset checks. Menu layout and section checks passed after correcting the split game table. Win64 renderer and config compiled. Mock GL rotated three pairs for nine frames without replacing storage after setup, with allocation and fence fallback covered. 6384937a48 makes the additional 80 MiB opt-in. RTX 4070 Ti 621.40, GL Blood Gulch Slayer 1280x720 MSAA2x 600 ticks, first 90 excluded. Matched simulation, ring off/on/on/off FPS 725.8/472.8/551.4/787.4. Default bb9a10dd vs candidate, alternating order: FPS 496.1→668.0 and 495.6→632.4, P95 ms 2.61→1.93 and 2.60→2.01, P99 3.01→2.32 and 2.98→2.33. 1% lows 284.1→242.4 and 296.0→374.9. Worst gameplay 5.28→35.96 and 4.62→5.48 ms. Candidate entry-inclusive max 377.34 then 105.91 ms. Hitch not resolved. Native default, explicit opt-in across restart and reset passed.

125cf10511 and 519ae32803 — Firefight. Temporary recording exhaustion aborted boarding before correction. Simulated Pelican and Spirit approach, unloading, departure, retirement and bounded failure passed with occupied and foreign recording controls. Blocked default and mixed Flood orders can use additional starts of the same variant. Native retry, placement and quota checks passed, both Win64 director units compiled. a06e8b739f reproduced stale seat lookup after loading craft loss. Native boarding and failure cleanup controls passed for missing, dead, scripted and idle vehicles. Both Win64 director units compiled. Rendered blocked starts and dual flights require a compiled scenario with ff_pelican and ff_spirit plus both recorded legs per aircraft. Neither binding found in the installed custom caches.

f5fb0c4ef0 — Windows interrupted promotion now retains recovery data after same-byte owner swaps during notice publication. Three cases failed before correction. All 20 isolated interruption cases passed, peak commit 73.1 MiB. c0e00275b1 — native ground orders rejected stale pass-by and retry renewal, Win64 client/server compiled. Spark Marine route and installed promotion pending.

043472e22d and a36cf03441 — native dedicated admission reproduced and fixed a stale waiting invite after service settlement and a repeated offer. Unrelated acknowledgments preserved the lobby. Windows host save and offline restore passed with invalid replacement metadata rejected. Affected Win64 units compiled. Live matchmaking and paired campaign restart pending.

1d76f0036a — bgfx shader preparation. A second sweep of 64 alternating programs takes at most 128 key comparisons (previous linear algorithm requires 2,144). Native declaration, collision and table bounds fixtures passed and Win64 d3d8_gl compiled. Entry frame timing remains open until guarded native build admission.

Multiplayer 9e02afea43 — same-region body replacement between samples inherited aim history before correction. Full unit identity now gates independent combat history. Native replacement, unaffected peer, delivery and checkpoint tests passed. Both Win64 damage objects compiled. Verify respawn during live regional combat with d9ccb9b27a.

Multiplayer 1dcc75ea17 and 23074738eb. Native terrain fixture also passed an off-center projectile hit across a rotated boundary at 75% of the flight segment, with no edge-only transfer. Guided shots ignore targets outside their recorded region even when the host views the source BSP. Native tests passed separation, view changes, reacquisition across a seam and classic fallback. Client and dedicated Win64 units compiled. Live combat pending.

Multiplayer 1c586158b4 through 477d5bd0c0. Regional handoff, stationary arrivals and recovery from rejected inventory without duplicate creation passed native fixtures. Loaded peers receive reliable actor state after the object marker. Native fixtures passed region selection, sleeping vitality, suppressed persistent fire, rejected queue retries and vehicle release. Both Win64 targets compiled affected units. Live join and health divergence reproduction pending.

Multiplayer e28fe4439e. Idle AI damage counter clear survived two simulated packet losses without replaying movement. Win64 client and server units compiled. Live combat, including separate body vitality drift, remains open.

Multiplayer 7b1f7855d2 vs e58a09b797. Native paired host/client lookup comparisons in 30 warm passes at 32/128/512 stable actors fell from 31680/495360/7879680 to 1920/7680/30720. Reuse and compaction passed, both Win64 units compiled. Actor checker rejects skipped peer samples and untracked damage. Live regional combat and frame-time comparison pending.

CE patrol 90ff6af1e2 prevents early pass-by while steering is thwarted. Native regression failed at tick 11 before correction and passed with steering restored at tick 12. Win64 client and server units compiled. CE patrol 5998b01816 and ca3782dc54. Native regression caught removal of authored floor handling. Spark 414560aa Marine playback pending. Infantry on recovered or authored walkable floor with no set_radius now uses native tolerance and bounded retries. Simulated initial path rejection and arrival passed, both Win64 targets compiled affected units. Spark Marine movement on 414560aa remains unverified.

Firefight 2dca28a4dc and 6438392d26. Native dispatcher retained the wave slot after failed body placement and guest proximity rejection, then admitted one safe replacement. Blocked mixed Flood retries rotate among Flood starts without changing the queued variant or quota. Native dispatcher and transform cases passed, Win64 client and server units compiled. 788de644b6 verified two successive one-passenger trips per faction through tick 511 with native seat selection and simulated boarding, exit and recording. Live mixed-wave verification pending.

CE joining e01581c40c. Correction to a62494bef3: the unversioned helper already checked disk. Versioned joins avoid the extra lookup. Native rotation, alias refusal and owner restoration passed, Win64 affected objects compiled. Pending public download and rejoin.

Matchmaking 6330d69a30, 6224483ab8 7938dc73e7 through 7ccfb96fb9. Guide and browser fixture verified cancellation remains available and repeat searches are refused through the final outstanding check. Lost search replies permit three status checks without replaying search. Native Guide fixture verified the retry bound and owner reset, preserved queued searches through transient playlist failures and refused queued work on 404. Both Windows browser targets compiled. Live service verification pending. Native simulated first-frame cancellation preserves the active roster and recorded quit score. Pregame cancellation closes each split-screen transport once. Both failures reproduced before correction. Native simulated verified account replacement now releases the seat and excludes mixed scores. Rejoin, fresh player binding, temporary proof gaps and unlinked reservations passed. Win64 dedicated unit compiled. Pending live authenticated rejoin and result submission.

Survival c0b45f9508. Nine simulated authenticated identities rotated through two seats. Early and late reconnects restored individual points, mismatched identity was rejected and round change freed history. Both Win64 Slayer units compiled. Live account verification pending.

Extraction 103b093148. Simulated Pelican and Spirit crews disconnected during a storage outage. Each aircraft aborted once. Replacement account received no loot, both original run receipts recovered and repeat access paid nothing extra. Live authenticated restart remains open.

Extraction 91c6064957 and Survival 4fda939d87. HQ deployment and stash access require a new body after an account swap on loss. Native direct and delayed cases passed. Duplicate deployment now preserves the active objective and reports status. Reproduced same-body redeployment on account change. Native immediate loss, delayed write, normal respawn and refund cases passed. Client and server Win64 units compiled. Pending live account change through victory after build admission.

Campaign save integrity (6658c504fe through c2754052a2, 7ff4990051). Windows host writer rejected invalid and missing campaign guidance before replacement and reopened the retained CE checkpoint. Co-op Continue rejects payload corruption before host launch in the Windows fixture. Windows preview and full-image reads agree on native CRC, reject payload corruption and retain the prior checkpoint under replacement contention. Client and dedicated storage units compiled. Installed Save and Quit, restart and Continue remain open under the project storage gate.

After e0af080abd, reserved map rejoin checks the assignment before selecting a player or opening the tunnel and again before dispatch. Native simulated expiry at both boundaries, changed invites and LAN fallback passed. Win64 browser compiled. CE patrol floor recovery passed synthetic native BSP traversal, including breakable rejection. Pending guarded build under the existing 10 GB cap, then live reserved rejoin and Spark Marine route.

CE local vehicle placement (ChupathingyCE #4658, OpenCE #988): native placement and existing variant resolver fixtures passed. Client and dedicated Win64 game_engine objects compiled. Live map counts pending. Native client offer, retry, round grant and legacy fallback passed. OpenCE 45 host negotiation passed native simulated mixed, empty, late and recycled connection tests plus exhaustive join-word checks. All affected Windows units compiled. Live listen, dedicated and cross-fork sessions pending.

aefa6adf0e through dc7da36bd1: native host Continue notices, infantry facing on slopes, HUD message validation and queued objective replay passed. Seven simulated browser cases passed including conflicting stock, CE revision and Workshop notices before menu activation. Affected Win64 objects compiled. Installed campaign restart, authored patrol, live guest HUD and public map rejoin remain open.

cdd7805192 matchmaking: party follow preserves pending joins. Valid transfers restore the connection window without extending ticket expiry. Native simulated handoff passed at 29,999 ms including denied, cancelled and mismatched cases. Both Win64 objects compiled. 043127139f binds queued join results to match and full invite. Native poll replacement and Guide cases passed. Win64 Guide, browser and social compiled. e1e561f7f3 native patrol QA now uses actual tolerance (ground default 0.5, minimum 0.2) and separates ai order from ai control. Host, ground sequence, arrival and plane cases passed. Both Win64 modules compiled. 6544b2b4ba co-op Continue pins the profile directory. Native same-index switch, missing path and switch during restoration passed. Both Win64 modules compiled. a24e752350 keeps missing-directory and no-profile sessions from adopting replacement owners across transitions. Native Win64 regression and both objects passed. 18626b6c2c keeps rejected saves protected through stock restart and CE mission change. Win64 host fixture and both objects passed. Installed profile isolation pending. c06dc317ff retains host ownership through mission changes and gates completion credit. Native Continue and profile worker reopen passed, client and dedicated Win64 objects compiled. ca05b26247 pins picker directory. 50f79a13cf adds one separate CE co-op checkpoint per profile via Game Setup > Difficulty past Legendary. 97979f5f93 Windows fresh-process reopen passed with case changes, independent CE and stock files, mismatched scenario, wire, roster and checksum refusal. Native picker and ownership passed. Win64 modules compiled. Image publication and gameplay callbacks simulated. 8a50857784 fixed local @ce vs wire identity. Native family parser, chooser, Windows fresh-process reopen and Win64 module builds passed. 32d140a684 CE host discovery experimental. Native stock/CE/server JSON and Win64 module checks passed. Next run test_windows_campaign_sessions with FORERUNNER_TEST_COOP_CE=be_native on a guarded candidate, verify Spark a80d1fb9 paired restart when available, then compare Spark CE Marine patrol 414560aa and a867c588 using f5a3a0d25e order/navigation readback when a guarded candidate is available. cf822de286 cleared stale matchmaking state on player change. Simulated delayed poll and replacement passed, Windows client and server browser compiled. e42366379f releases pending seats on proof rejection. Native director passed with simulated delayed removal and retry. 8a04b13deb full-lobby delayed-ticket reconnect failed before and passed after separating attendance from live claims in the native fixture. 446dc73aef fixes stale director discovery. Win64 dedicated and matchmaking units compiled, regenerated Windows dedicated and Linux 32/64 graphs include the object. Full link pending. 1a12e4e1ec prevents reverse-time client damage evidence. f84e9f64fd reclaims retired AI slots under capacity pressure. Native replacement, vehicle release and Win64 module checks passed. 7ae42d2272 preserves health and seat updates at full live guest capacity. Native regression and both Win64 modules passed. b021ae7952 reclaims expired controls before drive. Native timeout boundary and vehicle release passed, both Win64 modules compiled. Recheck affected overlapping samples before accepting live AI damage. 9f7bc02dc6 Battle Creek palette and generated B30 campaign HMV passed native/Spark round trip including checksum and rotation rejection. Live campaign capture pending. ff2c93472c protects host saves after pre-load Continue rejection. Profile return failed before and passed after, including automatic map change and explicit fresh selection. 71fef41bad revalidates retained tickets at delayed proof. Native director rejected simulated expiry and admitted valid return after reproducing stale admission. 2a36b1f47e native director reproduced premature no_players at 45 s, then passed bounded pending proof, duplicate and occupied reservation checks. At 2a36b1f47e, Win64 client and dedicated co-op and game_state objects compiled, plus director (dedicated host flags), control_link and protocol. llvm-nm confirmed checkpoint load/store, director update, ticket and pending proof definitions. 749135c20d rejected ground patrol pass-by reproduced at tick 8 and corrected to tick 10 after route recovery. Both Win64 objects compiled. Marine gameplay pending. 69b30b3ba7 pure scenery roll failed before, passed host send/refresh/reset and replacement after. Both Win64 units compiled. Guest rendering pending. 6dc4bd3561 unnamed co-op replica lookup now resolves a mismatched salt by slot without scanning. Native marker ordering and both Win64 units passed. No gameplay timing claim. d92dab9fc0 and 8714d6f04a Continue captures the fresh scene and restores linked groups. Native host ordering, door power/position, tiny scenery moves and group 99 of 100 on first refresh and join passed without replaying activation. Win64 co-op client/server compiled. Paired restart pending. Live profile handoff and public rejoin pending. e09fb06eff co-op host save failure notification. Native file lock contention preserved prior bytes, reported failure once and allowed CE recovery. Client/server modules compiled. HUD and paired restart pending. 387076ec0d fresh host setup locks save and credit ownership before loading. Recycled slots and absent owners passed native checks. Win64 menu and both co-op units compiled. Live lobby switch pending. 286c3e9a5d invalidates traced BSP copies once per live shader/bitmap change. Native lifecycle and Win64 object passed. Rendered same-ID reload pending. Latest 63b903a0 unchanged. Managed build reserve last exceeded the 10 GB limit by 987,025,233 bytes.

- c63da98415 co-op treatment: duplicate hold leaked weapon swap before correction. Native targeting, ownership transfer at input and resolution, interruption, revival and replica checks passed. Win64 extraction compiled. Live peer hold through recovery pending.
- 31d0f98265 medical recovery: stale player links and repeated pending deaths guarded. Restore failed before correction. Native restore, checkpoint, bleedout, replica and gear passed, Win64 extraction object compiled. Live co-op recovery pending.

Co-op scoreboard recovery reproduced slot-only kill and death transfer to a replacement. Native restore now requires the original datum or a live roster repair binding. Replacement, ordinary revert, repeated late spawn, reuse after restore and machine roster fixtures passed. Win64 network_coop compiled. Live linked revert remains pending.

Latest only supersedes all older retention directives. Never recreate Previous or archive releases. Keep Git history, assets, settings, saves and transaction recovery. Clean temporary rollback data on success or verified restoration.

Host cadence after 514920d40b: same aimed target at 30 units with hidden scoped second viewer, 16 to 12 send decisions over 24 ticks, now every second tick. Visible scoped viewer required all 24. Hidden, reappearance and changed-state cases passed, Win64 host object compiled. Fixture only, no wire or frame-time claim. Base c53de3bbff. Traced normal slope fixture passed. Native CE visible player scheduling adapted from Milenko #4702 passed network_rules_test and Win64 network_distributed object compilation. Next compare LAN packet rates and remote motion at equal loss, zoom and player count, then matched-camera traced normals when build admission permits. No installed performance claim. After 1783ddeb69: native control link now queues reservations, snapshots the offer and checks tickets against the accepted roster. Win64 link syntax passed. Control test 5000 passed (39,610 checks, 12.14 s compile, 66.1 MiB peak commit), including a poll racing host acceptance, late and original tickets, and cancellation. After 2b6234dd82, #4877 ticket refresh checks the roster prefix, setup, signing key, expiry and split-screen seats before replacing the accepted roster. Native control suite 39,624 checks passed, Win64 link syntax passed, compile 12.47 s and 66.1 MiB peak commit. Host lifecycle wiring remains open. Rendering e3edeb8582 passed patch applicability and Vulkan shader compilation only, pending provider build and matched rendering. Delta Peer MATCH_TICKET transport after 2948a9f8e9 passed C89 syntax and native two-node tests with 200,000 random inputs, including ticket refresh, private Forge separation and session retirement. Compile 1.86 s, peak commit 73.9 MiB. Game adapter after ec262110cc compiled for Windows x64 client and dedicated server. Native Delta peers accepted same-grant renewal and refused changed destinations or identities, including a redirect before machine assignment. After b67ca002a9, opt-in CE playlist/search worker and ticket parser compiled as Win64 objects with cached SDL 3.4.16 headers. Native Guide data tests passed map eligibility and mismatched/oversized ticket rejection. Following 2fed4e285e, the explicit match join path binds the grant to the resolved host. Win64 browser and network objects compiled. Native tests rejected replaced invites, wrong IDs, cancellation and both expiration boundaries. After ae6e3a5087, Guide > Party > Matchmaking compiled with the Win64 client manager. Native Guide fixture passed playlist filtering, search/cancel, exact invite join reporting and delayed failure using simulated browser responses. After 3071de9def, HALO_DEDICATED_MATCHMAKING opts the native server into unlisted reservation, admission, countdown and result handling. Four Win64 server objects compiled with cached shared tags. Synthetic seats exercised ticket timeout, repeated proof deadlines, account mismatch, duplicate slot rejection, team assignment, reconnect and excess local players. Veto, bot fill and loadout overrides are declined. After a0d1d86c7a, Win64 director compiled and synthetic lobby passed live seat minimums, pending removals, countdown interruption/restart and deadline failure. After a29840a884, the native control feed and director fixture passed delayed lobby readiness, cancellation plus stale replay, invite rotation, replacement, unlink and simultaneous completion/offer. After bdf5736dbf, first-frame disconnect lost kills before the fix. Win64 director compiled and native result serialization passed immediate quit, reconnect precedence, recycled datum rejection and no-player expiry. After 47df292a24, a late offer replayed the last settled match after result timeout. Fixed and verified with Win64 director compilation and native status, unlink, wrong acknowledgment, timeout, replay rejection and simultaneous acknowledgment/replacement checks. Transport, player data and lobby inputs simulated. Same-update reconnect passed both machine-index directions in the native admission fixture, including duplicate-seat rejection. Win64 server matchmaking object compiled. After 48ce4a3e7a, the native reconnect fixture reproduced stale scores after a second quit. The newest played admission now reports nine kills instead of four through settlement, excluding recycled data. Win64 object passed. Live reconnect remains open. Managed --incremental server-windows and server-windows64 now select the matching Windows toolchain with the same guards. Win64 admission refused before Ninja: 6,692,057,937 bytes plus 4 GiB reserve exceeds the 10 GB cap by 987,025,233 bytes. No retry until capacity changes. Reserved lobby team drift reproduced and corrected. Native countdown rejected both team-to-FFA and FFA-to-team changes under the same named variant, cleared invite and released roster. Win64 module compiled. Same-index machine reuse now retires the reservation binding immediately on disconnect. Ticket-only returns preserve prior quit and score until a new player appears. Win64 director and network manager compiled, native fixture passed and both removed protections failed independently. Live transport remains open. Native status fixture reproduced zero output for 128 escaped names and large negative scores. Shared 24 KiB link limit and compact rows delivered 128 intact records (15,498 bytes including test newline). Separate 16-slot settlement passed split-screen, quit and no-show. Win64 commands and link modules compiled. No 128-client gameplay claim. Pending server link/build, rendered Guide, real profile proofs, linked lobby and end-to-end match settlement. Ark recovery: Latest 63b903a0 reports package absent. Preview 68 patches applied to f901146bd0 in disposable QA. Need exact approved nightly and companion payloads or new qualified builds. After 896a8406ba, Win64 SteamCMD regression reproduced and fixed direct-root discovery without CE maps. Manifest requirement and standard-install precedence passed. Native Workshop and launcher inventory with Latest SDL3 and configured D:/Games/SteamLibrary found H2 support files, 11 H3 campaign entries, 9 ODST missions and 10 arenas including Alpha Site. File checks only. After 533c238edf, Windows update fixtures reproduced and closed base-only incompatibility, base and child mutation, orphan notices and late child addition. Synthetic recovery rejected mismatched pins and launcher changes. Actual Windows idle check passed, both Latest names still 400da259. After 50c0e695e6, native campaign routing reproduced orphan notices silently selecting Nightly. Win64 launcher compiled and all 64 simulated package and campaign states passed using the actual companion detector. Ark binaries and gameplay remain open.

Survival a86428bb38 passed native full weapon and grenade bank cases, regular win and managed transport stash-space. Installed CE 63b903a0 unchanged. Next verify these changes in installed gameplay when build admission permits. Promotion tests: guarded replacement recovery, rollback conflict and both executable names passed.

Previous removed after preserving six unique files in playtest-data (config-20b7a857.toml and both original map packages). Measured 7,143,399,851 of 10,000,000,000 bytes. Incremental reserve 4,294,967,296 exceeds headroom by 1,438,367,147 bytes. Revisit only after material changes.

## Survival disconnect during storage failure

Native survival-refund-disconnect and survival-issued-disconnect passed with writes unavailable through disconnect. Both released the account and lobby. On a fresh inventory after recovery the failed issue restored the same weapon once with seven rounds, while confirmed deployed gear stayed lost. Fixture storage and players only. Guarded compile 2.41 s, peak commit 131.7 MiB, temporary output removed. Live authenticated reconnect remains open.

## Survival refund and reissue

ded6ab13e5 / 4564bf68ec · Windows process death and denied replacement preserved the full reservation. A synthetic account recovered all 32 weapon records in order and both grenade limits once across two reopens. Shared gear validation now rejects unrefundable preparations. Native bank reopened at exact capacity after rejecting both weapon and grenade overflow. Client and dedicated Win64 gear objects compiled. Authenticated restart remains open.

Native harness cases survival-refund-win and survival-refund-loss passed against the Firefight lobby decision and Extraction gear code. Both held the lobby through a failed refund retry, returned once after storage recovered, restored the original weapon ID and issued seven loaded rounds next match. Guarded batch 3.36 s, peak commit 131.3 MiB. Fixture storage and units only. Installed gameplay and authenticated restart remain open.

## Survival lobby settlement

Both final outcomes wait for connected players' loss and cancellation retries. A storage outage can delay automatic lobby return until recovery or disconnect. Win64 extraction compiled. Six native Survival cases passed, including failure before loss persistence, recovery without a reward, departure, normal defeat, victory retry and restore. Real online storage and lobby transitions remain open.

Extraction squad-reconnect-deferred-escrow-repeat passed in the native fixture. Two failed publications, disconnects and recoveries preserved the redeployed weapon ID, two extractions and two squad completions. Reopening the settled account retained the second receipt and exact balance. Simulated identity and storage in that fixture. Separate Windows paid settlement test reproduced abandoned .gear.new on denied replacement. After cleanup fix, two blocked settlements retained exact escrow bytes and retried across processes with one weapon, 76 credits and two completions. All 17 gear file cases passed and both Win64 file modules compiled. Live authenticated restart remains open.

## Extraction rollback into an unloaded hub

Rollback uses the same region activation and pose path as insertion, preserving the original orientation. A delayed return refreshes facing and input readiness after the pose succeeds. Win64 players and extraction compiled. Native pool-unloaded, pool-rollback, pool-replacement and regional-deployment-hold passed. The fixture refused hub activation, then allowed it and observed one restore and one gear refund. Installed multiplayer acceptance remains open.

## Extraction deployment rollback

472f1e395a HQ terminal. Reproduced stuck reservation after published write returned failure. Armed and unarmed native cases recovered the original stash after storage returned, rejected stale requests and redeployed once. Client and dedicated Win64 units compiled. Live account recovery pending.

If gear confirmation and immediate pose restoration both fail, cancellation keeps the original unit handle, region and pose. Refund and position retries can recover independently. A replacement body is never moved and occupied seats wait for disembarkation. Win64 extraction compiled. Native pool-rollback, pool-replacement, confirmation-outage and regional-pool-run passed with fixture storage and placement. Authenticated live recovery remains open.

## Extraction regional deployment

Committed pool deployment retains the host-observed destination while waiting for fresh client input in independent rooms. Shared deployments still clear the prior acknowledgement. Win64 players compiled. Native pool-deployment and shared-rider-crossing passed, including guest isolation, facing, velocity, local camera slot and acknowledgement. This exercises post-confirmation behavior only. Live deployment, return and settlement remain open.

## Passenger recovery before first destination report

11a2cea55a refreshes retained guest scenes on validated arrival and sends the stationary device correction at unchanged position. 93601be3b7 also refreshes moved switches without replay and schedules retained and foreground fracture snapshots within existing queue limits. Native input and scene fixtures passed. Win64 client and dedicated modules compiled. Live reunion pending.

A successful independent vehicle transfer now retains the destination for each live rider while awaiting input. A delayed source report cannot return a rider to the old region after body removal. Win64 players and network_coop compiled. Native shared-rider, independent-host, duplicate-rider and independent input cases passed. d9ccb9b27a reproduced stale foreground controls while a live vehicle lacked cluster references. The native crossing fixture now carries the rider through transfer, partition loss, death, removal and independent acknowledgment. Queue recovery, slot reuse and combat controls passed with simulated objects. Both Win64 co-op units compiled. Live multiplayer acceptance remains open.

## Independent vehicle handoff identity

The host passes the current iterator handle to the regional switch instead of scanning the roster for each body. Stale duplicate references cannot initiate a preview or suppress the owner. Win64 players compiled and native duplicate-rider-crossing, independent-host-crossing, overlapping-coop-routes and regional-preview-admission passed. Live scalability and frame times remain unmeasured.

## Checkpoint and regional acknowledgement reset

New games, guest checkpoint resets and recovery now clear pending regional input flags together with BSP acknowledgements through the existing reset function. Win64 network_coop compiled. Native checkpoint recovery and camera tests seeded pending flags and verified cleanup. Both guest guidance restore cases passed. No installed session or live peer recovery claim.

## Independent region recovery after body removal

A mismatched input report gates controls while retaining the host region through corpse removal. Repeated wrong reports cannot grant foreground control. A valid report reopens input at its own prediction tick and a replacement player starts without the previous region. Both changed Win64 objects compiled. Native independent-bsp-input, bsp-input, bsp-slot-reuse and scripted-selection passed. Live reconnect and reunion remain unverified.

## Cooperative campaign transition ownership

Departed and recycled player records no longer delay a shared switch. A connected owner still owes load acknowledgement during death. Only live owned bodies initiate transitions or reserve local host leadership. Replaced the queue stub with native policy. Win64 players compiled. Five native cases passed across the batch covering admission, overlapping routes, majority, independent host and preview. Final admission case includes death, host respawn, guest timeout and server cooldown. Live campaign transitions remain open.

## Patrol command sequence

1ac2de1bca · Reproduced steering completion inside the authored ground radius before path arrival refreshed. Native arrival now accepts that stop and rejects distant intermediate steps. Client and dedicated Win64 units compiled. For Spark’s stationary Marine, correlate ai order and ai control by tick and unit to distinguish missing orders, rejected paths and zero throttle. Live cause remains unverified.

Win64 action_obey compiled with the initial byte sentinel explicit. Native ground-command-sequence exercised the production dispatcher and selected command branches for radius 0.30, stop, pause 0.25 and stop. A rejected second request stayed active until simulated navigation recovered and the actor reached point two. Removing recovery in the generated test copy failed the sequence as expected. Grounded aircraft halt passed. Position and navigation were supplied by the fixture. After 159a4a318d, completed paths outside the authored radius no longer renew retries indefinitely. Win64 object compiled, three native ground-command cases passed and restoring the old condition failed recovery. Live Blood Gulch remains open.

## Ground patrol path recovery

Ground go-to commands with an explicit radius and surface retain their raw order for native navigation refresh after initial rejection. One simulation second without a path releases the failed move, with a command-list debug diagnostic. Vehicle and flying orders are excluded. Existing command storage and size assertions retained. Win64 action_obey and actor_moving objects compiled. Native ground-command-recovery, ground-command-arrival and plane-landing-arrival passed at helper level. Full Spark Blood Gulch command execution remains open pending private build.

## Authored ground patrol arrival

On-foot Obey orders with an explicit destination radius now check physical range after path clear or reported arrival. Keep-moving pass-by remains in action_obey. Win64 actor_moving object compiled and native ground-command-arrival and plane-landing-arrival passed. The ground case uses Spark's initial Blood Gulch coordinates and a synthetic second point. This isolates stale arrival only. Initial path rejection and actual second-leg progression on the Spark route remain unverified.

## Loaded MCC crossing follow-up

Native regional-source-ownership and regional-preview-admission passed with a shared MCC reference fixture. The server queued a vehicle into a resident destination despite a recycled or retiring remote rider, rejected a new vehicle contact and accepted the cleared route. This closes the fixture gap below. Collision masks are simulated. Installed multiplayer traversal and reunion remain open.

## Regional residency and crossing clearance

Regional occupancy, simulation visibility, source contact capture and crossing checks now use live biped ownership. Win64 players object compiled. Six native harness cases passed across the batch, including recycled player handles and retiring riders in regional-source-ownership. MCC occupancy and cold preflight exercised separately from queueing with classic fixture references. Loaded MCC destination collision, live reunion and installed acceptance remain open.

## Regional crossing and passenger ownership

Dedicated votes, living rider checks and independent host transfers now require live owned player bodies. Stale riders cannot invalidate another occupant's region acknowledgement. Win64 player module compiled. Six native cases passed covering ownership, overlapping majority routes, connected AI passenger, independent host crossing, source ownership and root trigger. Sustained separated-peer combat and reunion remain open.

## Co-op first spawn placement

Ordinary network first-spawn placement now checks the actual teammate's disembark timer and current BSP before teleporting. Another ready player cannot unlock an unready anchor. Existing death, recovery and BSP relocation policies remain separate. Win64 player module and native mixed-faction fixture passed including a blocked ready ally, unready ally, enemy and BSP change. Live co-op placement remains pending.

## Campaign checkpoint and late join anchor ownership

bcd895f330 Continue pins the selected header CRC through lobby and load. Native same-mission save replacement refused before callbacks, explicit reselection restored it. Windows reopen, picker, host ownership and Win64 module builds passed. Paired restart pending.

703e2a1bff CE Continue checks the selected cache header at selection and launch. Windows reopen rejected changed checksums, missing and truncated headers, then restored the same checkpoint after map replacement. Host setup and selection passed, both Win64 targets compiled affected units. Paired restart pending. c7e6ad5a3f Continue rejects version 2 sections shorter than the three-word reinforcement header. Offline restore, Windows writer and setup passed. Win64 client and server modules compiled. 4d16156757 System Link host Game Setup > Difficulty toggles Continue for a matching checkpoint. CE direct selection, fresh difficulty restoration, stock cycling and stale mission rejection passed native fixture. Win64 menu compiled. Installed 63b903a0 predates CE support 50f79a13cf. Paired restart pending.

After 94e4b724a2, stranded rescue now requires continuous time for the live owner, body and BSP. All six replacement, region, quit, dead and foreign-body cases failed on the prior source and passed with the fix. Crowded, solid and vehicle controls passed. Win64 players compiled. Live recovery pending. Co-op now binds the disembark wait to the full player and unit handles and resets elapsed eligibility on a BSP change. Checkpoint and ground sampling reject quit, foreign, dead and pending-death bodies. Win64 player object compiled. Native fixture passed same-slot replacement, 119/120 tick boundary, replacement body, pending death, foreign ownership, faction placement and wipe recovery. Live campaign transitions and six-player acceptance remain pending.

## Survival reconnect score and kill counter

406d2064a5 Verified first eligible update at tick 31 restored 32,770 points, zero repeat identity reads over 301 idle updates and a new proof check on the next kill. Native Survival fixture and Win64 client/server compilation passed. Live authenticated reconnect pending.

Reproduced loss of points on reconnect after 32,770 simulated Survival kills. Host recovery now retains native long score separately from the visible kills attributable to that account in the current slot. Two transfers preserved unrelated kills and score. Both Win64 modules compiled. Native long-recovery, recovery and survival passed with simulated peer identity. No wire changes or live account acceptance.

## Extraction kill attribution during account handoff

Reproduced a replacement account adding an NPC kill to the prior deployment before the next player update. Damage credit now checks the current gear owner and deployment body. Win64 Extraction module compiled. Five native debrief cases passed, including account swap, proof loss, body replacement and subsequent valid kill, remote, restart and statistics reset. Live authenticated account handoff remains pending.

## Firefight destroyed transport recovery

Transient banking at hover reproduced wave failure. Both simulated aircraft now wait within the existing unload deadline, unload level, depart and clear once. Grounded, inverted, occupied, timeout and wreck controls passed. Win64 director compiled. 235f552a7d simulated stalled settlement departure now retires the empty aircraft once after deadline, protecting riders and active recordings. Both Win64 director objects compiled. Rendered flight still pending.

After 571a83fe85, settlement-inbound reproduced an empty arrival stranded at match end. Native approach, departure and single cleanup passed after correction alongside the occupied and recovery controls. Win64 director compiled. Rendered acceptance pending. After 4777904b39, both settlement-flight and settlement-rider failed before and passed after the director kept empty unloading and outbound aircraft active during settlement. Win64 director compiled, flight, recovery, crash, occupied, terminal and regional regressions passed. Simulated riders and storage only. Live deployment and lobby transition pending.

Inbound and unloading wrecks release tracked AI via native seat exit. Already detached passengers keep their roster slots. The director deletes only empty wrecks and grants no synthetic kills. Occupied outbound wrecks, invalid seats, player riders and stale attached handles still fail safely. Win64 director compiled. Thirteen native fixture cases passed, including crash through final victory, detached survivors, paid returns and unsafe cleanup refusal. Seat placement, damage and remote replication require a linked gameplay test.

## Firefight director and airlift recovery

c9ffd4e4d7 Late final exit with busy recording slot reproduced wave failure. Pelican and Spirit fixtures now depart at tick 316 and retire once at 436. Native pursuit suite and Win64 client/server units passed. Rendered flight pending.

Restored director extraction after the local campaign changes and included the actual final-wave respawn gate. Thirteen native fixture cases passed including paid spawn and quit after departure loss, final slot reuse, flight recovery, scripted scaling and Flood retry. Empty outbound loss preserves the squad. Unconfirmed inbound, unloading or occupied loss still aborts. Aircraft and player state are simulated here. Rendered multiplayer acceptance remains open.

## Invite discovery and transport session selection

PC invite discovery and connection now select the same unique open advertisement. Wait through overlapping sessions on host restart instead of using a closed or ambiguous map listing. Win64 client manager compiled. Native selector fixture passed closed, unrelated, unique, overlapping and expired entries. 5b513adbd3 rechecks maps after discovery gaps and skips CE offers on incompatible or expired assignments. Native simulated rotation and reserved rejoin passed, Win64 browser compiled. 114c298f1b revalidates at transfer start. Simulated repository, peer and Workshop starts passed expiry and unrelated-selection controls. Live restart and download acceptance remain pending.

## Host rotation during connection retries

While transport waits for an address, recheck the current advertisement before retrying. Reuse the disk check only for unchanged map name and revision. Win64 browser module and native CE rotation fixture passed, including a missing listing, a changed version, another filename with the same checksum and two unchanged attempts with one disk probe. Live network acceptance remains pending.

## Map download automatic rejoin

29103fd2ab LAN and online browsers explain missing or ambiguous hosts after install. Native ownership, expiry and consent cases passed. Win64 menu compiled. Installed display and public rejoin pending.

Bound pending pre-join downloads to their originating browser mode. Require one matching host identifier before moving focus or posting Join. The Win64 menu object compiled. Native ownership and consent fixtures passed including browser change, duplicate LAN and online hosts, reordered pages, missing widgets and cancellation. 02c08e23ff corrected lost reservation identity after download. Win64 browser compiled. Native handoff passed exact invite, changed suffix, LAN, expired grant, cancellation and Workshop cases with simulated transport. 1ae728833d reproduced premature Guide failure after 30 seconds and passed native timeout and transfer checks with simulated service responses. Both Win64 objects compiled. Public transfers and live automatic rejoin remain pending.

## C-001 projectile surface identity

The companion scenery-partition trace identifies collision node, model BSP and material slot without changing scenery-impact. Win64 module compiled. Native fixture passed repeated surface numbers, damage override logging and disabled, wrong-path and stale-object filters. Pending private link and actual two-material shots. No change to acceptance totals.

## Firefight wipe recovery after failed placement

Death and checkpoint recovery now count only connected players with live owned units in Firefight. The Win64 player module compiled. Native faction and placement checks passed with forced allocation failure, quit, dead, recycled owner and stale unit cases, followed by successful retry. Classic keeps its unit-presence rule. Live wipe and retry remain unverified.

## Firefight final wave and shared lives

A surviving teammate no longer closes the spawn gate on a reserved life at the final wave deadline. Intermediate and endless waves continue. The director compiled for Win64 and three native cases passed for respawn, quit and recycled player slot, including deadline and terminal phase checks. Live multiplayer victory remains unverified.

## Survival evacuation and paid respawns

Reproduced premature victory after loss of identity proof. Return now requires the current unit and gear owner. A connected teammate with a reserved respawn holds evacuation open until respawn or departure. Both Win64 objects compiled. Five native evacuation cases (proof, account, body, paid return and quit) and eight evacuation and wipe regressions passed. Linked gameplay and live peers remain open.

## Extraction automatic retries

Reproduced stale account state on a timed bank retry without a terminal visit. Pending bank, loss and refund retries now check the persistent binding before publishing personal results. Win64 object compiled. Twelve distinct native fixture cases passed, including changed and unverified accounts with storage available or still failing, receipt isolation, original owner recovery, refund, aircraft and squad loss. Simulated accounts and storage only. Installed authenticated restarts remain pending.

## Extraction debrief account handoff

Reproduced a second account inheriting a pending escape phase on the same player slot. Close the original run before dropping its squad operation. Seven native fixture cases passed including a failed bank write, changed owner at debrief, recovery of the original item, one squad completion and no repeat on another debrief. Identity and storage were simulated. Live authenticated restart remains open.

## Dedicated game type conversion

Switching between CTF, Slayer, King, Oddball and Race exposes incompatible tables, including empty headers. Explicitly commenting out the old settings keeps them recoverable. All 29 UI logic cases passed. Native Win32 server_toml readback of 20 directed editor conversions matched the new base, engine, mode rule and retained time limit. Simulated form handlers passed conflict recovery. No installed or multiplayer claim.

## Embedded server editor mode switches

The web form respects fixed teams for Infection, Gun Game and CTF. It offers explicit removal for incompatible specialized overrides after a base change and refreshes on raw TOML edits. All 28 logic tests passed. A separate simulated document check exercised Infection to Gun Game, malformed text, recovery and removal through the actual form handlers. Installed browser session pending.

## Dedicated lobby CE revision recovery

The embedded --server director retains the admitted CE wire name and version for the once-per-second lobby check and preserves the exact rotation level for recovery. The Win64 desktop object contained the director and lobby recovery code. Seven native lobby cases and six fault controls passed, including same-name revision changes and MCC pending checks. Live multiplayer rotation remains unverified. Separate HALO_SERVER builds exclude this director.

## Dedicated rules file coverage

All 11 native Windows parser cases passed. The former every-rule fixture combined mutually exclusive Infection and Gun Game settings into a 49-rule Slayer file. Each mode now exercises its applicable keys at both bounds and the overfull combination remains a rejection check. No runtime limit changed. Live server rotation remains open.

## Host rules on disk

Windows native menu save and independent process reopen passed for Infection and Gun Game. Changing the score retained all six Infection fields, both Gun Game fields and the appropriate team-start flag in original.toml. Free-for-all Gun Game rejected forced team starts. Used real Windows filesystem and parser with profile storage and variant application stubbed. Interactive UI and live dedicated rotation still pending.

## Desktop and dedicated match rules

af0f08b2e5 restored full-length rotation readback. Native 4096-byte round trip, append and HTTP request bounds passed. Both Win64 command, HTTP and rotation targets compiled. Win64 HALO_SERVER config fixture wrote and reopened all 4096 characters in separate processes including wizard:slayer+score=50. Rotation PUT now reports disk persistence. Live-only draft retry passed in dashboard logic and console, HTTP and director compiled for desktop and dedicated Win64. Win64 config fixture forced replacement failure, preserved prior file and restart value, then retried all 4096 characters successfully. Native rotation gate rejected fallback-only, partial and truncated edits while accepting explicit Blood Gulch. Live admin and dedicated gameplay restart remain open.

a7fe49edd4 adapted Milenko, ChupathingyCE/chupathingyce e269e7b8704ceca1954ed938c8800b69aae6bbea (#1132). Native director consumed MCC refusal once and advanced past failed rotation and one-off picks. Both Win64 objects compiled. 5d4abed58b restored configured Blood Gulch fallback after late rejection with space available. 808bd6e9a6 also passed a full 64-entry rotation with byte-identical serialized configuration and preserved rejections. Eight Win64 modules compiled across both targets. Native parser/director passed disabled, missing and failed fallback cases with simulated file availability. Both Win64 objects compiled. Live package failure pending.

796a9fd8c2 native director now holds countdown on CE revision mismatch or pending MCC verification. Cooperative chooser, package completion, revision and lobby policy fixtures passed. Both director objects compiled. db824d070e dedicated countdown: reproduced start with all players downloading. Native fixture held for no ready map owner or missing regional support, resumed after negotiation and allowed late downloads alongside a ready player. Desktop and dedicated Win64 network managers compiled. Live rotation and regional peers pending.

3aade82b90 fixed bracketed CE rotation rejection. 5643d735ac retained explicit CE paths and rules through saved admin Play. UI logic and native HTTP rotation-play passed separately. Both Win64 targets compiled HTTP and rotation modules. 5c71cacbeb extended native Play through sv_map to a captured director call. CE and MCC paths and rules survived, overlong or conflicting commands refused. Both Win64 command and HTTP objects compiled. Live handoff pending. Mixed-case extension, explicit spaces and plus, malformed type, listing and resolution passed on synthetic headers with both Win64 objects compiled. 00fce9e299 rotation discovery: stock direct header opens measured 2 to 1. Direct CE also passed one open. Native case, version, kind and both listings passed. Desktop and dedicated Win64 objects compiled. Live server rotation remains open.

Win64 compiled five desktop and three dedicated units using the existing
common generated tag header. The native control fixture passed 20,225
gametype checks and 29 configuration checks. A focused Win64 parser and
variant apply/readback run matched team starts, six Infection fields and
both Gun Game fields. It supplied zeroed variant storage, so preset default
construction, interactive menu and live dedicated rotation remain open.

Native preset follow-up. Win64 game_engine.c compiled with the twelve
additional stock name bindings. All 36 built-ins matched engine and team
defaults and retained base identity, universal rules, engine rules and
options after rename, TOML formatting, parsing and rebuild. Customized
Infection and Gun Game also passed, covering all nine added controls.
The focused executable used extracted native builders and CRT string and
memory functions. No UI, disk persistence or multiplayer match was exercised.

Spark host preset discovery. The isolated Win64 JSON writer passed the
catalog checks for 36 bases, 64 profile fields, 64 dedicated fields and
nine specialized rules, including native defaults and Infection ranges.
Compiled the discovery and rotation units with cached SDL 3.4.16 headers.
The installed command and Spark UI still require a matching release.

## Explicit download failure dismissal

Win64 browser compiled. Ten native button cases passed for CE and Workshop,
including rejoin, ordinary listings and Steam Guide exits. Explicit Close
no longer queues a deferred second error. Timed failures and content
approval checks are unchanged. Live public download still pending.

C-001 supplementary evidence in CONTAMINATION.md now includes Spark's
two-client contact result. The Windows build reservation exceeds project
headroom by 4,219,325,913 bytes. No new impact-enabled executable.

## Download and rejoin ownership

Win64 menu compilation and the native Win32 single-owner fixture passed.
Accepting a second listing disarms the previous retry before the new host
advertises. A rejected listing leaves that retry intact. The fixture covered
competing transfers, partial last-page focus and unavailable LAN rows with
simulated buttons and transport. Live public download and rejoin remain open.

## Project Contamination C-001 follow-up (outside master totals)

Spark 15dcf047 evidence matched the installed runtime hash. Local visible
artwork revision and infantry blocking and clearance passed. See
CONTAMINATION.md. Win64 projectile and network test objects compiled.
Focused native fixture logged one matching impact including distinct
surface and resolved materials. Disabled, empty, wrong tag and absent
object produced no records. Peak job commit 58.7 MiB. Real mixed impacts,
exact orientation and peer contact remain open.

## Read-only discovery and config preservation

Private cached Win64 e5ddfe3f8a0fc189203b7e8a560866ecb03b83be106eceafe3b9313a80d35422
preserved explicit config.toml, debug.txt and halo.log snapshots on Spark
capabilities and authoring queries and missing CE, campaign and H2 inputs.
Peak commit 634.2 MiB. Win32 config harness passed answer-only and caught
both deliberate write and reset guard removals. Used existing QA folder
and redirected stderr. Does not reproduce or explain the earlier 647b2ad3
snapshot failure. Full current executable and detached startup still open.

## Spark native campaign routing

Native server_mode.c compatibility output with server_json.c passed 64 combinations across Halo 3 and ODST. Mocked package presence, verification, selected build, solo/four-player and missing scenario inputs. Checked route choice, party limits, per-mission rejection reasons and Firefight package eligibility. Installed discovery and playable sessions remain open.

## Direct MCC inventory verification

Current working tree at base 7427127368. Native cache identity, menu level headers and direct inventory fixtures passed. Win64 launcher, server_mode, xbox_files and sdl_platform compiled individually against existing SDL 3.4.16 headers (51.3 MiB maximum job commit). Scratch files removed. This does not cover linking, installed selection or gameplay.

## Windows dependency recovery and storage admission

Offline SDL cache recovery passed missing and empty inputs, timeout, checksum and extraction checks. Win64 menu_files.c compiled with static Expat declarations using existing server SDL 3.4.16 headers (45.1 MiB peak job commit). No linked executable. Build statistics matched guarded rejection at 9,925,217,674 project bytes with 4,220,184,970 bytes short for the incremental reservation.

## Windows update source identity

Verified the source fingerprint against the live checkout and a focused fixture covering server edits, new patch changes and removal, contributor edits, license line endings and missing credits. Includes 49 notice dependencies and root LICENSE. Installed replacement remains untested under the project storage limit.

## Ark staged source 0076 through 0081

The six existing adaptations and focused fixtures are now tracked with
their original commit and contributor records. All six parsed as patches.
The generated credits check covered the full series. Win32 extracted aim
logic passed measured and fallback views, four independent player values,
override and bounds. Peak job commit 10.5 MiB. Reuse prior object and
receiver evidence below. Preview 68 remains the qualified package.
No new link, rendering or multiplayer claim.

Latest plus Previous measured 5,896,543,787 bytes. Even without other
files the 4 GiB build reservation would exceed 10 GB by 191,511,083 bytes.
No cleanup of generated files alone can satisfy this admission gate.

## Ark package and attribution handoff

Installed Win64 63b903a0 discovery and package readback matched
ChupathingyCE 0b53ca82180a, SDL, Preview 68 and its notices. The old
catalog omits nightly document hashes. Independent file hashes matched
both new ark_component.h pins. Win64 server_mode.c compiled. The Python
fixture in two existing folders distinguished unpinned from verified
documents, rejected partial pins, changed notices, orphan ODST notices
and inconsistent Preview metadata. No new gameplay or installed catalog
claim. Discovery peak commit 632.9 MiB, compile 38.9 MiB.

## Interrupted notice publication

Executable-only updates retain verified notice links in the recovery
transaction. Six Windows child exit cases passed with the existing
five-folder mapping and simulated idle and directory operations.
Recovery finished missing notices before, between and after publication
with both executables installed, reverted a split pair, and refused an
owner edit or changed staged content. Original stage documents were
removed before recovery. Peak child commit 19.8 MiB. All folders emptied.
Full updater layout and installed promotion remain unverified.

## Windows updater interruption and license publication

At 484e974903, guarded child processes exited before either replacement,
between names, after both and during a second interruption before and
after the recovery replace. All five cases retained changed settings and
the expected matching pair. Peak child commit 19.5 MiB. Follow-up notice
transaction passed successful publication, locked notice, edited license
and injected readback failure with the expected binaries and documents.
Tests mapped install_payload and recovery to five existing empty folders,
substituting directory management and idle detection. All folders empty
afterwards. Full packaging, installed promotion and process interruption
during notice publication are still unverified.

## Interrupted executable recovery

Windows isolated recovery helper passed both split directions and four
same-byte file substitutions during restore link creation. The changed
file retained its identity and the restore was refused in each substitution.
Used real hard links with flattened paths in the existing QA folder.
Earlier interruption cases are in TEST_EVIDENCE.md. Full updater process
termination and installation remain pending. No installed files changed.

## Native campaign reader follow-up

Win64 Workshop driver with the Spark ordered fixture in the existing QA
folder preserved second → first. Six failures named chapter two and
returned zero chapters for missing, repeated or parent-relative metadata,
a parent-relative ScenarioFile, unsupported kind and duplicate map.
The latter reported the original chapter and normalized map name.
Peak compile commit 54.9 MiB. Installed CLI and gameplay remain pending.

## Installed Spark campaign admission

Latest forerunner.exe SHA-256 400da259a371fc6d0b083fcf930d63f89b12a3435cc2680d3e96c50664f90c9c
reported second then first from the synthetic ordered pair. It refused
missing, repeated and parent-relative mission references and non-solo or
absent chapter two caches without changing fixture files. Only the last
two errors named chapter two. The expanded native test requires all five
diagnostics after the next guarded build with 4efe406d6f. Peak commit
633.1 MiB. No gameplay claim.

## Spark campaign selection and recovery receipts

The playtest reader rejected ten invalid metadata variants and accepted
two valid mission forms. Six simulated log sequences covered missing or
wrong entry, checkpoint reloads, skips, restart and ordered progression.
Only the selected package advances the receipt. This verifies the reader,
not in-game chapter transitions or checkpoint restoration.

## Halo 2 campaign file selection

Win64 h2_cache.c compiled. Ten native picker checks used renamed copies
of the first 2048 bytes of five installed MCC maps and synthetic version 8
equivalents. Mainmenu, shared and single_player_shared stopped before
cache opening. 01b_spacestation and Lockout reached the open stub. All
remained recognizable to the resource loader. Full campaign loading and
the installed picker remain unverified.

## Steam discovery without CE setup

Windows Workshop unit compiled. Native search fixture using the configured D:/Games/SteamLibrary and Windows file attributes found the installed CE maps folder and nonempty Reach marker without requesting CE setup. Missing folders and directory markers failed. Repeated library paths differing by ASCII case and slash direction preserved the later distinct entry with only two slots. Marker detection does not imply playable Reach support.

## Service Record and saved gametype cards

Adapted Milenko's ChupathingyCE #4460 (CONTRIBUTORS.md). Both Windows units compiled. Native layout with simulated widths retained all words in 52 medal cases. Saved-rule fixtures covered Gun Game, Infection, King time, no score target and a short buffer. Actual glyph rendering and menu navigation remain open.

## Camera Review frame stepping

Previous from a fractional frame now selects the preceding sample. Exact single steps still advance one sample in either direction. Win64 recording compiled. Six native fixtures passed covering timing, cuts, interrupted films, regional framing, actor poses and audio records. Playback in a rendered session remains separate.

## Server departure and gametype administration

Win64 server manager compiled after removing the duplicate restart lookup. Twelve native departure cases passed. The injected stale late-join start failed slot reuse as expected. Node syntax and simulated controls passed reversed query completion, numeric bounds, choices, team dependencies and built-in locks. Live remote administration, reconnect and in-game restart remain separate.

## CE resource directory admission

Win64 map families compiled. Native directory checks with real Windows file I/O accepted Latest/maps_ce bitmaps, sounds and loc (1,706 / 752 / 176 entries). Rejected 12 malformed name and payload bounds cases. Same-process replacement of an invalid loc bank with an equal-length, newer valid fixture restored admission. Test path routing was isolated. Runtime launch and payload decoding are separate.

## Read-only discovery settings

Win64 config, startup and logging units compiled. Windows native config fixture with static pthread passed all five discovery flags, including reset, write and both defaults answers. Pending choices and exact file bytes survived. Minimal 73 FPS settings read without filling missing keys. Full executable directory snapshot and installed discovery remain open.

## Windows profile metadata identity

Reused TEST_EVIDENCE.md Windows metadata checks. Seven native reads passed including rejection of torn, embedded-NUL and overlength names. Mock creation failures preserved the original error and left unrelated files alone. The menu restart and installed owner profile were not exercised.

## Traced terrain and cutout materials

Win64 provider compiled. Native layer coverage (64 combinations), terrain mip reference (655,360 pixels) and upload planning passed. Three rows use 3,072 temporary bytes at width 1024. Spark discovery reports compile support separately from provider availability. Reused controlled OpenRemix 0014 results in TEST_EVIDENCE.md. 9721f68d5e shares the 2 MiB layer reserve across CE and MCC by trimming largest eligible base levels first. Mixed upload and native material budget fixtures passed and Win64 provider compiled. Installed terrain appearance, same-ID updates and frame pacing remain open.

## Direct join and version negotiation

The Ark launcher fixture passed mapped IPv4, normalized decimal addresses and ports, absolute DNS names, malformed labels and output bounds using Milenko's ChupathingyCE parser (see UPSTREAM_FEATURE_MATRIX.md). Four CE source checks and the Win64 packet round trip passed for network 45, 348 bytes, including 0x802d and 0xc02d. Standalone harness used CRT strnlen. No live cross-fork session or sanitizer claim.

## Guest weapon transfer and recovery

Win64 network objects compiled. Fourteen native inventory cases passed including late recipients, retained secondary weapons and pre-marker checkpoint ammunition. Four co-op ammunition cases passed including the authored 180-round secondary reserve versus the ordinary multiplayer limit of 120 in this fixture. Live peer recovery remains open.

## Windows Spark map pair diagnostics

Win64 map list, server mode and platform helpers compiled. A focused Windows executable opened Creator Test 雪.map from a wide command line, distinguished missing and malformed receipts, reached the stubbed catalog boundary with 32,767 bytes and rejected 32,768. Real JSON parser, no gameplay or installed catalog claim.

## Win64 cache file sizing

Linked the Windows file implementation and exercised a disposable file under the shared guard. Extension to 1 MiB returned zero bytes in the new region. Shrinking preserved the prefix and file position, then truncation to zero passed. No gameplay timing claim.

## Windows map queue recovery

Win64 main and both cache units compiled. Eight native mocked copy cases passed, including releasing a failed Chill Out preload and starting the queued Blood Gulch copy, deferred allocation, completion ordering and failed final writes. The CE revision verdict fixture also passed. Installed map switching and disk timing remain unverified.

## Windows core replacement and co-op scaling

Win64 core storage compiled. Real Windows file contention preserved every
byte of a 512-byte test core, then replacement succeeded after unlock.
Wrong size and excessive path length were refused. All 36 Win32 core
admission cases passed with simulated reads. Retained the native host
scaling preflight checks in TEST_EVIDENCE.md. Installed Continue and
full-world recovery across peers remain open.

Scripted recovery. Win64 main compiled. The strict Win32 recover case
used native destination resolution and loss, reset and revert handlers.
Each cancelled pending scripted travel and its win, refused a second request
during recovery, then allowed travel again for solo MCC and hosted CE.
A simulated guest could not queue travel. Live recovery remains open.

## MCC campaign handoff

Win64 test_campaign_route_states now connects catalog ordering to the
native win handler. Missing chapter two warned and returned solo to menu
or host to lobby without skipping. Guest deferred and dedicated reset
without local credit. Restoring the chapter advanced both solo and host,
then ended without wrapping. Manifest inputs, UI, network and badge writes
were simulated. See TEST_EVIDENCE.md for prior native manifest and journal
checks. Live host and guest transition and visible warning remain open.

## Late-join region ordering

Win64 network_distributed.c compiled. Four Win32 BSP cases passed, including
regional-ready-retry. The host READY handler withheld objects after a refused
region send and preserved first-load scores across a rejected baseline.
Transport, checkpoint boundary and object delivery were simulated.

## Writable editor identity

Win64 player_ui.c compiled. The Win32 editor fixture refused a different
writable directory and a missing directory for player and gametype drafts,
retained edits, accepted the original directory at a shifted index and kept
default Save As available. Storage callbacks were simulated. Installed
menu and concurrent directory changes during writes remain open.

The Win64 storage unit compiled and the native Win32 editor fixture passed with
the real directory lookup. Both draft types distinguish sibling folders below
blam.sav and blam.lst names, accept mixed-case filenames and reject extra
suffixes, unterminated paths and stale writable flags. Installed UI remains open.

## Desktop profile slot protection

Win64 saved-game code compiled. Native Win32 open and delete checks passed
for player and gametype slots with both read-only states, rejecting changes
of type or permission before storage callbacks. Storage was simulated.
Rename compiled only. Same-type writable substitutions remain unverified.

Working-tree playlist acceptance on base 94cf3207b8 (pending storage edits
required). Win32 test_playlist_rename_rollback preserved the 4096-byte
block and title on collision, refused index and refused export, then
published successfully with simulated menu and export callbacks. Win64
test_bound_playlist_rename passed both processes across restart, including
conflicting changes, title and score readback, lock refusal and deletion.
These isolated fixtures do not qualify installed menus or player renames.

Win64 storage compilation and test_profile_slot_during_lock passed. Twelve
cases exercised both record types with real Windows file locks and simulated
slot changes and publication. Changed path, type, write permission or missing
slot after locking left the original bytes intact. Refused publication restored
the original block. The pending playlist rename rollback fixture also passed
on Win64. Changes after the second lookup remain outside this check.

Integrated the playlist changes referenced above. The Win64 import fixture
with a simulated profile boundary skipped both case-colliding names, imported
the unique entry, then accepted the remaining alias after conflict removal.
Six Windows units compiled including the selected menu and file changes.
The installer, linked runtime and interactive Create Game remain unverified.

## Host checkpoint notifications

Win64 network code compiled. Three native fixtures passed repeated host
restores, selective retry using the newest checkpoint, cancellation on
successful delivery and slot removal. The transport was simulated.
Live revert with a dropped guest notification remains open.

## Guest checkpoint recovery

Win64 network and object code compiled. Ten Win32 recovery cases and eight
checkpoint cases passed. A rejected READY kept the full retry flag and
backoff. An early marker after failed allocation did not release predictions.
The fixture now advances the retry timer before simulating a repair response.
Live two-player recovery remains open.

## Standard co-op join recovery

Win64 network_objects.c and network_distributed.c compiled. Win32 empty
and batched inventory snapshots passed with simulated checkpoint, object,
second inventory batch and marker refusals. An omitted inventory was caught
by the negative control. Live READY retry and profile recovery remain open.

## Regional object recovery

Win64 network_objects.c and network_distributed.c compiled. Six Win32 BSP
cases, empty and batched inventory snapshots and the outgoing checkpoint
boundary passed. Injected create, removal, inventory and completion failures
did not prematurely release the guest. Live peer recovery remains open.

## Independent region handoff

Win64 network_distributed.c compiled. Six Win32 co-op BSP cases passed.
Simulated rejected writes retained visibility and retried crossing, same-region
READY and guest geometry acknowledgment. A stale reply while no offer was
queued was ignored. Live crossing under transport pressure remains open.

## Multiplayer score updates

Win64 dispatch compiled. All 24 Win32 game_modes cases passed. mode_envelope
injected failed, oversized and exact-fit writer results for CTF, Slayer,
Oddball, King, Race and Bomb. Stateless fallback preserved.

Win64 network_distributed.c compiled. Native checkpoint fixtures passed
failed guest-only score retry, targeted join retry, newer final result,
classic and expanded headers, snapshot boundaries and reset. Transport
writes were simulated. Live loss and reconnect remain open.

## Infection round results

Win64 infection.c compiled. All 22 Win32 game_modes cases passed, including
infection_finish with simulated players and the native kill, finish and score
callbacks. Duplicate registration retained the kill, timeout awarded humans
the win and a post-round join left the result unchanged. The follow-up
Win64 game_engine.c compile and 23 Win32 cases passed. infection_wire
covered native serialization, late first receipt, truncation, replay and
stale delivery with simulated players and no transport. Live two-peer
timeout and scoreboard delivery remain open.

## Native verification through fd5abc9b27

Latest remains 63b903a0. The last measured project size was 9,908,245,060 bytes.
The 4 GiB build reservation exceeds the 10 GB cap. No installed acceptance added.

- Gun Game [draw recovery](TEST_EVIDENCE.md#gun-game-draw-recovery), [ownership](TEST_EVIDENCE.md#gun-game-inventory-ownership) and [victory](TEST_EVIDENCE.md#gun-game-victory) passed native fixtures. Live ladder victory remains open.
- Extraction [aircraft capacity](TEST_EVIDENCE.md#aircraft-return-capacity) and [power-up settlement](TEST_EVIDENCE.md#power-up-capacity-settlement) passed simulated returns. Installed flights remain open.
- Campaign [worker fallback](TEST_EVIDENCE.md#stock-profile-worker-recovery), [disk restart](TEST_EVIDENCE.md#stock-profile-disk-restart) and [checked writes](TEST_EVIDENCE.md#checked-profile-writes) passed with synthetic profiles. Installed Continue remains open.
- [Forge import feedback](TEST_EVIDENCE.md#forge-import-feedback) and [credit retention](TEST_EVIDENCE.md#forge-credit-retention) passed native fixtures. In-game save remains open.
- Native LAN consent and cache refusal fixtures passed. [CE legacy rejoin](TEST_EVIDENCE.md#ce-legacy-rejoin) passed in simulation. Verify installed wrong-revision replacement and automatic rejoin next.
- C-001 native Play and revision passed. Spark CONTAMINATION.md (2026-12-30), private 1f1069bb and installed Forerunner SHA-256 400da259a371 verified against Latest. Zanzibar sign bac53c04 and changed artwork b20ece8c both loaded, spawned and stopped in local CE Slayer. Each compiled cache had 12 ice and 12 metal_thin triangles across 336 collision samples. Visual alignment and live surface impacts remain open. Win64 aimed material probe compiled.

[CE browser revision selection](TEST_EVIDENCE.md#ce-initial-join-and-rotation) passed focused native checks. Live download and automatic rejoin remain open.

[Per-guest retry](TEST_EVIDENCE.md#isolated-lobby-settings-retry) passed simulated transport. Include a failed guest send during the next live lobby transition.

## CE co-op checkpoint inventory

[Stock CE completion recovery](TEST_EVIDENCE.md#stock-ce-completion-recovery) passed Windows host, guest and codec checks. Next exercise a lost game-over followed by lobby transition and profile readback on two live clients.

[Campaign scaling preflight](TEST_EVIDENCE.md#co-op-campaign-scaling-preflight) passed native capture, record and on-disk Windows writer checks. Installed Continue remains open.

[Remote ammo restoration and ordered batches](TEST_EVIDENCE.md#ce-co-op-checkpoint-replica-recovery) passed in native fixtures. Live two-player revert remains open.

## MCC campaign badges

[Codec through journal restart](TEST_EVIDENCE.md#campaign-codec-through-restart) passed on Windows. Still need installed two-peer transition and profile readback.

[Delayed win rejection](TEST_EVIDENCE.md#delayed-campaign-wins) passed native simulation. Truncated frames rejected in both handlers. [Stock win round tags](TEST_EVIDENCE.md#stock-win-round-tags) passed native host, guest and codec tests. Live mixed builds still open.

[Unreadable game-over recovery](TEST_EVIDENCE.md#unreadable-game-over-recovery) passed native guest checks. Live transition remains open.

[Missed game-over recovery](TEST_EVIDENCE.md#missed-game-over-recovery) passed native handler checks. Next exercise suppressed game-over, new lobby and guest restart together on two clients.

[Interrupted replay](TEST_EVIDENCE.md#interrupted-mcc-replay) recovered on Windows. Installed guest completion and restart remain open.

[Windows journal and guest checks](TEST_EVIDENCE.md#mcc-difficulty-records) passed for additional difficulties, including at capacity. Live co-op acceptance remains separate.

[Mixed campaign preferences](TEST_EVIDENCE.md#mcc-cooperative-campaign-ordering) passed the Windows handler regression. Live host and guest transition remains open.

[Dedicated MCC rotation](TEST_EVIDENCE.md#dedicated-mcc-campaign-rotation) passed handler tests. [Guest journal tests](TEST_EVIDENCE.md#mcc-guest-journal-linkage) passed with simulated delivery. Live scheduling and guest receipt remain open.

[Campaign and join packet tests](TEST_EVIDENCE.md#windows-campaign-and-join-packet-compatibility) passed native Windows encoding and completion round trips. 0cad8fc07a reproduced and corrected premature guest transition on delayed MCC postgame switches. Win64 handler compiled. Native codec and Windows journal reopen passed with stale MCC and stock markers, truncated FR and valid recovery using CRT string and stack-probe adapters. Live delivery remains open.

## Spark campaign admission

[Windows native package checks](TEST_EVIDENCE.md#campaign-load-sequence) passed for manifest order and five chapter failures. This does not qualify mission transitions or recovery. [Staging and sequence receipts](TEST_EVIDENCE.md#spark-campaign-staging-and-sequence-receipts) passed focused tool checks. [Scripted travel cancellation](TEST_EVIDENCE.md#scripted-travel-cancellation) passed native handler checks for loss, restart and revert.

## Extraction payment recovery

[Arrival failure handling](TEST_EVIDENCE.md#arrival-debit-retry) passed both faction harnesses. Installed aircraft acceptance pending.

[Paid escrow restart](TEST_EVIDENCE.md#paid-escrow-restart) passed across four native processes using a synthetic owner. Live authentication remains open.

[Two paid cycles per faction](TEST_EVIDENCE.md#extraction-payment-confirmation-recovery) passed with simulated storage failures. Installed routes and authenticated restarts remain open.

## Installed Spark pairs

[Native admission](TEST_EVIDENCE.md#ce-current-installed-pair-admission) verified the installed MegaWorld Extraction and original forest Survival packages against the private CE candidate. This covers file identity and mode selection only.

## Halo 3 MCC selection

Explicit Play and Join now check shared cache readiness before starting Ark. The native inventory fixture passed with simulated missing or incomplete files after isolating the MCC functions from unrelated Shadowrun SDL code. Launcher and CE menu compiled for Win64. [Private Spark discovery](TEST_EVIDENCE.md#mcc-shared-cache-discovery) passed all 30 direct entries and missing-root diagnostics. [Local party selection](TEST_EVIDENCE.md#direct-mcc-party-selection) passed native discovery across 100 mission and package combinations. Installed Play and Join remain open.

[Ark menu level readiness](TEST_EVIDENCE.md#ark-menu-level-readiness) verified on private Win64 for both Halo 3 and ODST. Rendered Play and Join remain open.

## Ark Preview join compatibility

[0081 weapon ownership](TEST_EVIDENCE.md#ark-pending-weapon-transfers)
passed 48 partial-transfer cases and Win64 object compilation. CE passed 14 retry scenarios. Live peer
transfers and promotion remain open.

[Host and guest stamp exchange](TEST_EVIDENCE.md#ark-preview-stamp-exchange) passed in-process. Two-machine transport remains open.

[Win64 object checks](TEST_EVIDENCE.md#ark-windows-object-checks-through-0080) cover 0071–0075, the spatial include parent and Jolt props. [Fresh connection reset](TEST_EVIDENCE.md#ark-preview-fresh-connections) passed timer tests and both updated 0080 translation units compiled for Win64. Matching packets during pending rejection no longer change physics in the three receiver tests. Live mixed-version join and promotion remain open.

## CE peer revision matching

[Private Win64](TEST_EVIDENCE.md#ce-peer-revision-and-download-records) passed three peer revision formats against the installed catalog, rejected differing digests and recognized downloaded sibling names after restart. [Peer frame installation](TEST_EVIDENCE.md#ce-peer-frame-installation) reproduced Sneak byte for byte from injected frames. [Side-by-side restart](TEST_EVIDENCE.md#ce-peer-side-by-side-restart) passed native cache admission for all three revision forms while preserving the occupied filename. Live transfer and rejoin remain open.

## CE approved HTTP revisions

[Windows asynchronous download](TEST_EVIDENCE.md#ce-asynchronous-revision-checks) passed three revision formats and rejected a changed payload with the original header. The local resolver also accepts whole-file BLAKE2b revisions. [Secondary HTTP mirror recovery](TEST_EVIDENCE.md#ce-secondary-http-mirror-recovery) passed on loopback for locator and direct ZIP paths, including stale payloads sharing the approved header. An injected block stopped further mirror requests. Public mirrors and live peer negotiation remain open.

## CE download handoff

[Browser admission](TEST_EVIDENCE.md#ce-server-browser-revision-admission) now resolves the CE share suffix before offering an approved download. Native fixture passed.

[Hash-suffixed selection](TEST_EVIDENCE.md#ce-download-selection-by-filename-and-host-revision) passed Win64 download-start tests with simulated transport.

[Transfer ownership](TEST_EVIDENCE.md#transfer-ownership) passed focused checks for active and completed downloads. [Rotation and Back handling](TEST_EVIDENCE.md#ce-browser-rotation-and-cancellation) passed native fixtures. [Post-download host selection](TEST_EVIDENCE.md#ce-desktop-download-recovery) passed native callback checks. Live server rotation and automatic rejoin remain open. No counter change.

## CE sibling installation

[Private archive installation](TEST_EVIDENCE.md#ce-sibling-files) passed on disk. Direct HTTP placement now reads the suffix from the host name and verifies complete hashes on duplicate paths. Six Windows file cases passed, including reuse of plain-name duplicates without a host version. Live transfers remain open.

Torrent and archive completion now check both full map-share hashes before reusing an occupied hash-suffixed path. Download tracking records both the session name and installed sibling for scenario maps. Win64 map_torrents.c compiled and eight native decision cases passed in test_torrent_sibling_requires_whole_hash with simulated storage and transport (match, final-byte mismatch, unreadable and absent sibling). [On-disk archive finalization](TEST_EVIDENCE.md#ce-transfer-finalization-on-disk) passed including a same-timestamp edit. Live transfer and promotion remain open.

## CE repository cleanup

Forerunner now streams the index and mirror list into the caller's bounded buffer. This removes the process-specific staging files left on early exit. The existing signature checks, accepted cache publication and playable map download path are unchanged. Win64 map_repo_game.c compiled. Six synthetic stream cases and deadline checks passed in tools/test_http_url_rules.py. [Live repository refresh and early launcher exit](TEST_EVIDENCE.md#ce-live-map-catalog-refresh) passed on private Windows e3e078a5. [Local HTTP transfer and installation](TEST_EVIDENCE.md#ce-local-http-installation) passed with a real CE map, including refusal on hash-read failure and cancellation. Public transfer and rejoin remain open.

## CE map selection recovery

Halo PC and HaloMD now require the advertised revision when specified. Same-name native resolver checks passed for both families. Live host replacement remains open.

[Disconnect cleanup](TEST_EVIDENCE.md#ce-map-selection-after-disconnect) now clears the host revision and restores the local choice. Native regression and four Windows resolver cycles passed. Browser and peer download probes passed with installed and missing revisions in the Windows harness. Approval lookup and stock offer/message checks passed offline. Network disconnect during gameplay remains open.

## CE cache revision

[Server cache verdicts](TEST_EVIDENCE.md#server-cache-verdicts) passed focused checks. Live server replacement remains open.

[Windows slot replacement](TEST_EVIDENCE.md#ce-open-slot-revision) passed with controlled file selection and validation. The loader now keys open and refused entries by network revision and uses the existing version resolver. End-to-end host replacement remains open.

## CE peer catalog revision

CE seeders invalidate the catalog on same-name revision changes and check the map hash against the advertised version. Focused native regression passed. Live peer transfer remains open.

## CE host map offers

Host verifies the requested CE revision, retires obsolete offers and compares canonical wire names for retry timing. Refused, failed and finished transfers now ignore late progress until a new offer succeeds. All 12 native trust cases passed and three negative controls detected refusal, invalid-state and terminal-report regressions. Win64 map_share.c compiled. Live peer transfer remains open.

## CE transfer revision changes

CE peer transfer now rechecks the advertised version before completion even when the replacement is already installed. Nine native restart cases passed, including disconnect and stale replies. Private Win64 c76ed019 with a substituted current game rejected revision 11 offers and peer sources before the next frame on revision 12, retired the old transfer on frame update and retained a current request. Live replacement during transfer is still open.

## Deferred start and map identity

[Workshop origin](TEST_EVIDENCE.md#workshop-origin-through-client-admission) passed native admission and consent checks. Live host item rotation during a join remains open.

Deferred client starts now expire when an accepted map revision changes under the same filename. Private client application passed 36 cases. Live map replacement during download remains open.

## CE settings packet recovery

Version 45 in-process packet encoding, reassembly and interrupted transfer recovery passed for all 36 presets. Two Win64 processes also passed 36 native preset applications over a loopback UDP test transport after an interrupted first record. Production lobby delivery and peer gameplay remain open.

## CE host preset handoff

Private Win64 passed host option selection and stale option rejection across all 36 bases. Rendered lobby edits and live client receipt remain open.

## Ark direct map admission

[Installed map readback](TEST_EVIDENCE.md#ark-direct-map-readback) passed for all 30 campaign and arena entries through private Windows discovery. The launcher and Spark query now share file selection and validation. Promotion and editor consumption remain open.

## Ark package-aware Spark discovery

Private Windows f1d080a3 passed [companion feature flags](TEST_EVIDENCE.md#ark-companion-feature-flags) for split-screen, difficulty and solo restart across five package states for Halo 3 and ODST. No change to the gameplay counter.

[Five Windows package cases](TEST_EVIDENCE.md#ark-campaign-and-firefight-package-readback) passed selected-route and per-entry availability checks. Spark consumer UI and installed runtime acceptance remain open.

## Ark session isolation

[Child environment checks](TEST_EVIDENCE.md#ark-child-session-isolation) passed. All Ark launch paths now clear inherited CE network test commands before applying the chosen session. Pending installation.

## Ark package recovery menu

Select Game reports incomplete Ark files and retains Halo 3 solo recovery when the companion is incomplete. Private Win64 menu construction passed four simulated package states. Hidden OpenGL capture at 960x540 prompted shorter help. At 720x540 both revised repair messages fit, including Ark/odst/THIRD-PARTY-NOTICES.txt, with Halo 3 and the saved four-player control visible for a missing companion. Guarded build and capture took 18.77 s, with 41,899,111 bytes of measured build output before cleanup. Private Win64 launcher input with a simulated missing companion hid Preview-only controls, reset four players to solo and selected Nightly. Saved TOML readback passed. The same injected inputs during a Spark query left the test config byte-identical after fixing config_reset. Eight native config cases passed and removing the reset guard failed as expected. Win64 ODST route check passed all four combinations of discovered and current companion presence. Changes require restart before profile selection. Stable presence selected the verified companion, stable absence selected Nightly. The private harness substituted MCC readiness and package roots and stopped before child environment creation. Rendered switching remains open.

## Ark package readiness

Spark discovery and Ark launch now share the package checks. Missing base diagnostics and installed file verification passed privately. Spark UI consumption, installed discovery and gameplay remain open.

## Ark child settings isolation

Launcher isolates Preview menu and vehicle physics flags per child. Private Win64 SDL configuration and failure-path checks passed. Rendered title switching remains open.

## Ark solo selection recovery

MCC Campaign Players reset after removing the optional companion passed a private Win64 config restart. Menu rendering and real campaign play remain separate.

## Desktop gametype import conflicts

CE native TOML import conflict regression passed. Duplicate display names no longer overwrite the saved profile in enumeration order. Same-name desktop saves restore the previous native block under lock when a bound companion rejects publication. Private Win64 failure and retry passed. Preset deletion now returns the native result to both UI paths and checks the imported companion again after native deletion. Private Win64 49fea7c0 verified refusal, external edits and successful removal with real TOML and simulated native deletion. Create Game treats changed titles as Save As. Private Win64 30f3c608 with real TOML and simulated profile storage verified collision rejection with byte preservation, case-insensitive same-title editing, unimported file protection, full slot failure and retry. [Exclusive preset publication and two-process edit/delete contention](TEST_EVIDENCE.md#windows-preset-publication) and [native rename rollback](TEST_EVIDENCE.md#desktop-custom-game-rename-recovery) passed controlled Windows checks. Power loss between file commits and installed menu restart remain open.

## CE preset write and recovery

[Desktop preset write and recovery](TEST_EVIDENCE.md#ce-preset-write-and-recovery) passed native block replacement and forced failure for existing saves. First-save rollback and default-preset Save As retry passed with simulated directory operations. Private Win64 7c254a0b verified unchanged-name rejection, creation conflict, open, seek, write and close failures, then successful retry. Draft and options survived, the original index was closed before cleanup, and only successful creation cleared the editor. File operations and the final save callback were substituted. The three uninstrumented production units also compiled. [Indexed preset restart](TEST_EVIDENCE.md#ce-indexed-preset-restart) passed native lookup, stale type and read-only rejection, rollback, recovery and corrupt-data fallback using an isolated index. Menu, actual profile-directory lifecycle and full restart remain open.

## Ark automatic campaign discovery

Ark Steam discovery before CE data setup passed in a private Win64 probe. All 11 Halo 3 campaign entries including cinematics, 9 ODST missions and 10 ODST arenas passed installed file admission. Gameplay and promotion remain separate.

## CE custom game preset compatibility

The host editor and admin parser now include all 26 native CE presets,
seven OpenCE presets and three Bomb-family entries. Native rule parity
passed for the 33 shared presets. Desktop native file loading also passed
for dedicated TOML on all 33 bases with five invalid cases rejected. See Classic host preset parity in
TEST_EVIDENCE.md. Editable profile round trips passed 5,007 single-field
cases. Menu card formatting passed 108 native cases. Rendered menus and
installed gameplay verification remain open. Native single-read selection
and checksum recovery passed 180 simulated profile cases (051dac7a).

Native parser and variant round trip passed for seven additional OpenCE
bases using the existing game_modes.c builders. All eight Infection and Gun Game options passed in-memory playlist and
TOML round trips. Seven host rules files passed save, fresh-process reload,
edit and second reload with native and Windows line endings. Rendered menu
save, full player-profile restart and dedicated peer gameplay remain open. No release or counter change.

Pregame team changes and split-screen late-join timing passed the
[host harness](TEST_EVIDENCE.md#ce-host-lobby-changes). Peer receipt remains open.

## Ark campaign selection

The launcher now reports a missing ODST companion before map checks for ONI Alpha Site campaign and Alpha Site Firefight. Security Zone remains eligible. The campaign helper and Spark discovery share the scenario rule. Native launcher helper checks passed all 320 campaign selection combinations plus the two arena predicates. [Rendered missing-companion checks](TEST_EVIDENCE.md#odst-alpha-site-launcher) passed. Installed gameplay remains open.

[Installed MCC map and launch checks](TEST_EVIDENCE.md#ark-mcc-campaign-and-firefight-launch-selection)
passed automatic Steam lookup for 20 story entries and 10 arenas. These verify selection and
child settings only. Campaign progression and co-op remain separate.

## Installed CE provider 0014

[Win64 63b903a0](TEST_EVIDENCE.md#installed-win64-63b903a0-and-provider-0014)
passed the two installed package simulations and installed Vulkan Path
capture. Both executable names match. Historical stalls remain under
observation. This supersedes the earlier staging hold.

## CE Gun Game first peer promotion

[Carousel](TEST_EVIDENCE.md#carousel-gun-game-peer-progression) verified
one kill, score, weapon advancement and respawn across two local peers.
[Native ladder logic](TEST_EVIDENCE.md#ce-gun-game-ladder-logic) passed
765 map-availability and order combinations with simulated player data.
[Pending weapon draw](TEST_EVIDENCE.md#ce-gun-game-weapon-draw) corrected
in source and checked with simulated inventory timing. Not installed.
Native full and shortened ladders reached the host victory decision. Full multiplayer ladder victory remains open.

## Wizard timed multiplayer comparison

[Host-only rules and magazine evidence](TEST_EVIDENCE.md#ce-wizard-magazine-comparison-and-installed-map-admission)
passed the timed comparison without artificial ammo. One round differed
during fire. Wizard had no kills. See Carousel for progression.

## CE sustained Path result

[Guarded 180 s run](TEST_EVIDENCE.md#ce-sustained-vulkan-path-capture)
passed both views and frame continuity on ddf3a52f with provider 0014.
The earlier multi-second stalls remain unexplained. No release change.

## CE tracing update gate

[Explicit provider staging](TEST_EVIDENCE.md#ce-provider-staging-and-update-integrity)
passed the update checks with the new DLL and both license hashes.
The subsequent 180 s capture passed. See installed verification above.

## CE Win64 provider compatibility

[Standard build cef3d6bc](TEST_EVIDENCE.md#ce-standard-win64-tint-negotiation)
reports both bindings and rendered scalar fallback with d3cfd526.
[Matched private 0014 run](TEST_EVIDENCE.md#ce-matched-provider-and-stall-hold)
passed the floor comparison with 355bd377. Initial hold followed 9.52 and
17.61 second stalls. The second capture lacked the grazing frame and
fails the corrected check. [Frame gap follow-up](TEST_EVIDENCE.md#ce-vulkan-frame-gap-follow-up)
saw one 124.3 ms swap/pacing delay but did not isolate the multi-second
stalls. See the completed 180 s capture above.

## CE Vulkan private provider

[Fixed floor comparison](TEST_EVIDENCE.md#ce-fixed-floor-comparison)
passed on the private 0014 provider. Both Ray and Path showed channel
response at matched overhead and grazing views against the Classic
camera reference. White Path completed under guard. Release identity
and wider material parity remain open. Keep release pins unchanged.

## CE Windows verification resumed

Build tooling 0b5cbfcb6d passed 22 tests with one symlink test skipped.
3b3da34a52 resolved the Clang 23.1.5 optimizer crash in network_test_rotation.
The [optimized Win64 link and rotation discovery](TEST_EVIDENCE.md#ce-optimized-rotation-link)
passed privately. [Two-player rules handoff](TEST_EVIDENCE.md#ce-host-rotation-gameplay)
passed on local System Link. [Active cache and guest title](TEST_EVIDENCE.md#ce-team-rotation-readback)
confirmed in both games. Provider promotion remains open.

## Streaming Mode — Ark OpenGL exposure

[Patch 0075 applied to the pinned files](TEST_EVIDENCE.md#ark-gl-meter-queue).
One new compiled case exercised the queue with simulated GL responses.
Credits passed. The upstream branch also contains a separate bgfx
change. Only the desktop GL path is staged. In the grouped Ark session
compare Guardian and an ODST night scene against the prior build on
the same route. Check brightness changes, map reload, resize and
frame waits. Keep Preview 68 pinned until the component is qualified.

## Streaming Mode — CE download policy and material residency

[Eight checks passed on eb5ed8a6f34](TEST_EVIDENCE.md#ce-download-and-tracing-batch).
Four new focused cases cover the desktop preference matrix,
unattended join consent, version lookup and per-BSP composite lifetime.
The upgraded texture plan, two settings regressions, stock-map rule and
nineteen syntax checks do not add to the distinct count.

In the grouped browser session exercise a missing CE map with two
published revisions and a verified playlist. Confirm Ask, Never and
the remembered answer, then rejoin the intended revision on Always.
Use only the test profile. For Fissurefall include both material flags,
the neutral control and a region change without resizing the target.
Private BSP 0 rendering passed. Region change and installation remain pending.

## Streaming Mode — traced CE highlight color

[Native color, binding and shader checks](TEST_EVIDENCE.md#ce-traced-specular-colors)
passed for patch 0014. Three new focused cases. Linked discovery passed
on eec8513e. Matched floor colors passed. Installation remains open.

## Streaming Mode — private CE rotations

[Host and parser checks](TEST_EVIDENCE.md#ce-private-rotation-handoff)
passed for full-length lists, individual entry limits, score overrides
and host folder lookup. Four new focused cases. Linked discovery passed
on 9c0d02ac. Local host-only rotation accepted. Both peers confirmed
the actual cache, engine, title, score and vehicle rule on 81eb734f.
No installation or online claim.

## Streaming Mode — traced CE texture selection

[Native selection and upload checks](TEST_EVIDENCE.md#ce-traced-texture-budget)
passed. Count one new focused case. Include an authored CE mip chain
in the pending traced material comparison. Check that detail and
metal masks remain visible under pressure, with unmodified lightmaps.
After streaming, bcc89a4390 fixed the reproduced 0014/0015 shader conflict. CPU filter and mask exclusions passed. Seven combined Vulkan stages compiled, optimized and passed SPIR-V validation, peak commit 2582.9 MiB, scratch cleared. Private 0015 linked in 306.4 s, peak commit 4534 MiB. Provider b17d7d4ce8ff5c79a656ad5961b54b1aab3a3b00a1f0085b25601ae5c13ac3cc, client b68808b4/e5ddfe3f. Fissurefall CE fixed overhead/grazing, RGB 34583c05 and white dd1051ee, 640x480 Vulkan capped 30. Ray e5ua1lto/pr2v_mv9 and Path 8kv4ck_k/1kqf24z2 reached tick 1680 with 1 RGB mask, 14 tints, zero/one indirect bounce and identical decoded hashes for four pages. P99 33.341-33.350 ms, worst 60.987 ms. Frame 0 black at startup in ray captures. Matched 0014 Ray baseline tsr7pux6 passed against e5ua1lto with identical page hashes, camera ticks and bindings. P99 33.342 vs 33.344 ms, worst 35.577 vs 58.394 ms. Mean absolute RGB difference across central 80% of each dimension 3.86/255 overhead and 0.41/255 grazing. No speed or shimmer improvement inferred. Ray sweeps 6f87z5s5 (0014) and qnbaz7xy (0015) matched at ticks 810/870/930, camera X -4.0/-4.6/-5.2, same four pages through capture and both reached tick 1680. Two-second sampling verifies traversal only. Frame-to-frame shimmer, mip pressure and release client remain open. Private provider excluded from promotion.

## Streaming Mode — CE and Ark source checks

[24 focused checks passed](TEST_EVIDENCE.md#ce-match-state-and-ark-handoff).
Six new behavioral cases cover server turnover, offset impacts, settings
selection, the stale-reset negative control, invite dispatch and partial
audio sharing. The two upstream source assertions, expanded launcher
case and disposable probes do not add to this count. No new installed
or live-play acceptance. Preserve the Ark 70 comparison before testing
0071–0074 together on the existing private fixture. Include device
selection, refusal recovery, resource reads and the shared settings
handoff. Include back-to-back CE matches in the dedicated session.

## Streaming hold — private 0eebd4dcab5

[The Win64 client linked and Spark discovery ran](TEST_EVIDENCE.md#private-win64-0eebd4dcab5).
Dedicated syntax and an in-process machine-slot reuse check passed.
The regional test extends an existing case. Gun Game adds one
[ammunition case and a negative control](TEST_EVIDENCE.md#ce-gun-game--ammunition-boundary-and-test-input).
[Two report tests](TEST_EVIDENCE.md#ce-weapon-comparison-report)
preserve the first mismatched magazine readings. Wizard still needs a live comparison.
Installation remains at 780a339e7ca with Ark Preview 68.

[CE mode negotiation](TEST_EVIDENCE.md#ce-delta-mode-offers) passed the
packet and host-decision checks. The additional cases run inside the
existing Delta session test. No counter change or cross-fork gameplay claim.

After Streaming Mode ends, resume the pending checks under the shared guard.

* Link the dedicated target and run real CE late joins with one
  and multiple selected profiles. Check that the host waits for all
  requested players, keeps the legacy timeout for an unknown count
  and requires matching private support for independent regions.
  Measure from the first admitted player through the host start tick.
  Check a full Gun Game peer ladder win with magazine records and
  no artificial ammunition. Check SWAT, Hardcore and the combination
  with a Chupathingy host. Retain a legacy client control, verify
  host rules and ensure neither unqualified mode is advertised.
  Check Ark presentation in the launcher.
* Resume the [private Ark 70 comparisons](TEST_EVIDENCE.md#elongation-conveyor)
  on Elongation, Guardian and Sandbox with the existing baselines.
* Resume the [tracing build](TEST_EVIDENCE.md#ce-traced-materials--shader-build-stopped-by-the-memory-guard)
  with enough measured commit headroom for shader optimization.
  Compare both inputs in Classic, Ray and Path. Use the matched
  provider and [strict RGB receipt](TEST_EVIDENCE.md#ce-rgb-tracing-receipt--fixture-checks)
  with `--require-rgb-masks` on the two traced modes only.
  Keep installed files unchanged until their acceptance gates pass.

## CE late-join count — software checks

[Two independent packet readers and the compiled host decision](TEST_EVIDENCE.md#ce-late-join-count--independent-codecs)
passed. Count only the new local-player wait case. The existing
session suite and external-codec experiment add no cases. The client
link passed separately. Live split joining, dedicated linkage and
release installation remain open.

## Private 1d46218999a — Ark session transfer

The [compiled launcher case and native catalog](TEST_EVIDENCE.md#ce-client-and-ark-preferences--private-1d46218999a)
passed. One additional focused case. **Select Game → Use Forerunner
Settings in Ark** now includes motion interpolation, high-resolution
text and HUD, compatible Headphone 3D modes, reverb and Doppler.
Off by default. Child presentation and installation remain open.

## CE Delta private features — native session check

The [wire and session checks](TEST_EVIDENCE.md#ce-delta-private-feature-negotiation)
now distinguish Forerunner guest editing and regional offers from
ChupathingyCE's public bits 27–31. Legacy peers retain shared lower
features. Advanced Forge and regional sessions need matching updated
builds. Live peer and installation qualification remain open.

## CE environment reflections — 46ac9db0903

The private Win64 client passed linked Spark authoring discovery with
the RGB mask binding compiled. Patch 0013 (1b8fcfd6bf8) corrects the
outdoor lighting skip and clears temporal inputs for dark rooms.
The CPU guard test and affected Vulkan shader variants passed.
[Evidence](TEST_EVIDENCE.md#ce-traced-outdoor-lighting-and-linked-discovery).
The optimized provider, rendered comparisons and installation remain
open. Latest retains the previous provider and Ark Preview 68.

## Win64 dc13b5ebac2 — private Ark Preview 70

Scripted Halo 2 Jolt props and Halo 2/3 model shader preparation
compiled. Two new focused checks bring the scoped count to 917.
Preview 68 reproduced the Elongation conveyor defect on both peers.
Memory protection stopped the baseline and prevented the smaller
candidate run. Elongation motion and replication, Guardian and Sandbox
rendering and performance, and package promotion remain open.
[Evidence and resumption checks](TEST_EVIDENCE.md#elongation-conveyor).
Latest remains on Preview 68.

## Windows 780a339e7ca — Preview 68 installed

The first Halo 3 HUD frame on MCC Guardian improved from 1149.7 to
205.9 ms and Sandbox from 1086.2 to 176.9 ms. A separate Sandbox
comparison through tick 1800 reproduced the reduction. Rendered
guest, local dedicated server and two bots only. Shader preparation,
frame pacing, transient replication differences and wider online
qualification remain open. Both Windows executable names, approved
CE packages, credits and Spark discovery passed. The existing 915
count includes the new compiled reader check once.
[Evidence and limits](TEST_EVIDENCE.md#extended-sandbox-comparison).

## Windows 6f0f54a1b71 — Preview 66 installed

Halo 3 MCC dedicated Guardian and Sandbox matched every network tag
with a Vulkan guest through local tick 600. The Sandbox comparison
reduced host peak working set by 131.28 MiB. Entry hitches, transient
ammunition differences and prolonged online qualification remain open.
Both executable names, credits, Spark readback, approved map hashes
and rendered CE simulation checks passed. [Evidence](TEST_EVIDENCE.md).
The existing model request case now has paired gameplay evidence.
No additional focused checks counted.

## CE installed d1909f1910d — co-op facing and empty dedicated matches

The controlling guest now receives host-scripted turns. Both peers
agreed on opposing headings and completed the assisted C40 → D20
handoff. A private Blood Gulch server stayed in play with one client,
returned to lobby after the last left and started a second match.
[Windows evidence and boundaries](TEST_EVIDENCE.md).

## CE installed 6b5b71f58a7 — Keyes to The Maw

Two local peers matched both Banshee drivers, credited D20 alone
on both profiles and recorded movement of both players after D40's
opening vote. Assisted final hangar and first boarding. [Evidence](TEST_EVIDENCE.md).

## CE installed 6b5b71f58a7 — Two Betrayals to Keyes

The host walked into the final generator after assisted staging.
Stock ending, two votes, both profiles credited for C40 alone.
Both players armed and on foot in Keyes after the opening cinematic.
[Local Windows evidence](TEST_EVIDENCE.md).

## CE installed 6b5b71f58a7 — The Library to Two Betrayals

Stock Index ending after assisted setup on Windows. Both profiles
recorded only C20 on Normal. Three paired armed on-foot samples after
the C40 intro vote. The destination vote used the existing input files
during the run. [Scope and evidence](TEST_EVIDENCE.md).

## Halo 2 Preview 65 — Lockout, installed 6b5b71f58a7

Latest passed both executable identity checks, the Spark contract check,
the component and credits checks and both rendered startup gates.

Two rendered local peers matched the Spark-authored weapon swap and
the guest taking the sword. The same map failed with Preview 64.
This closes the confirmed single-weapon pickup defect. [Evidence](TEST_EVIDENCE.md).

## Windows tracing and Ark Preview 64 — installed 8198b197e7c

Both executable names, component identities, installed discovery,
authored map pairs and rendered startup/simulation checks passed.

Blood Gulch fixed-view Vulkan comparison. Near-white pixels on a sunlit
metal panel fell from 7.20% to 4.63%. Native lighting bound on all 35
opaque sections. Classic rendering unchanged. No full LT2 parity claim.

Guardian MCC matched 7583 network tag rows on both local peers.
Page skips confirmed. One ammo difference and short position and
aim mismatches. The 3709 ms entry frame remains unresolved.
[Measurements and limits](TEST_EVIDENCE.md).

## CE installed aaedfc25dc — B30 evacuation to B40

Stock script after assisted objective and boarding setup. Both peers
confirmed distinct seats on the same ship, both votes, B40 play and
Normal credit for B30 alone. Local session. [Evidence](TEST_EVIDENCE.md).

## CE installed aaedfc25dc — A50 hangar through B30 landing

Assisted setup. The stock ending credited only A50 on both Normal
profiles. Both clients observed each player on a different Pelican
through 34 paired samples. Four paired on-foot samples after landing.
Separate saves untouched. Local session only. [Evidence](TEST_EVIDENCE.md).

## Installed Win64 aaedfc25dc — Ark Preview 63

Both runtime names, notices, installed Spark discovery and protected
map pairs verified. Rendered startup and simulation advanced on both
CE fixtures. Previous preserved. No new campaign completion claim.

### Halo 2 map lookup and scripted prop recycling

One new focused case. Local dedicated Elongation compared Preview 62
with 63 on MCC maps. At tick 6300 host and guest prop slot counts went
from 39/49 to 38/38. All 11 samples agreed with 63. Scores matched at
6450. One of 577 living weapon ID comparisons failed at tick 360,
with the guest two host ticks behind. It matched again at tick 390.
A 60 FPS check included the same pickup type and matched 140/140
weapon IDs. Neither session establishes perfect synchronization.
Original Xbox-format Lockout on PC matched all 9623 nonempty strings
with the fallback path. Guardian entry stalls and Elongation belt
contact remain open. [Measurements and limits](TEST_EVIDENCE.md).

## Installed Win64 13cedb6698 — dedicated Halo 2 and 3 Preview 60

Guardian and Lockout MCC passed short private dedicated checks with
two bots and one rendered guest. Matched tag tables and weapon IDs.
Host clock differences within one tick from sample 107 on Guardian
and 60 on Lockout. Guardian dedicated peak commit fell 366 MiB in
the controlled comparison. Lockout had little memory change.
Entry stalls, temporary ammo differences, long matches and public
interoperability remain open. Both executable names, approved map
startup and Spark discovery passed. [Measurements](TEST_EVIDENCE.md).

## Halo CE campaign finale — The Maw to The Pillar of Autumn

Installed f5771198dc. Assisted escape triggered the stock ending.
Only The Maw earned Normal completion on both private profiles. Both
solo saves survived. Two local players moved after returning to A10.
No full campaign or remote claim. [Details](TEST_EVIDENCE.md).

## Installed Win64 f5771198dc — dedicated Halo 3 MCC Preview

Guardian and Sandbox generated identical host and guest object tables.
Guardian's persistent clock divergence cleared with bounded catch-up.
Local dedicated server, two bots and one rendered client. Scores agreed.
Preview 57 reports network stamp 4. Default Nightly unchanged. Both
executable names, map smoke checks, attribution and Spark discovery
passed. Cold entry stalls, transient startup differences and independent
online acceptance remain open. [Evidence](TEST_EVIDENCE.md).

## Halo CE A50 — combat and late joining after Continue

Two private Win64 runs verified ordinary host and guest weapon input
after a disk Continue, reversed lobby order and a second section rewind.
Three common Grunt deaths with the host firing. Four with guest fire,
followed by a third local process joining without reviving the dead.
Assisted setup on one computer. These checks close this stock hangar
case, not full campaign progression or online acceptance.
[Exact scopes, snapshots and costs](TEST_EVIDENCE.md).

## Installed Win64 0e7dc613eb — ChupathingyCE channels and Preview 55

Nightly 0b53ca8218 remains the default. Stable v0.9.3 compared separately.
The optional Preview adds selected development changes through #4372.
Local mixed-file Lockout on 54 and Cairo Station Vulkan shade submission
on 55 passed. The Storm passenger comparison passed on 53. Discovery,
installed credits, map startup and both executable names passed on the
release. Remaining gates include other levels, extended campaign play,
independent hardware, cold stalls and full LT2 rendering parity.
[Evidence](TEST_EVIDENCE.md) · [Credits](CONTRIBUTORS.md).

## Installed Win64 249aa8b346 — Halo CE co-op passenger recovery

The Silent Cartographer passed Continue after a fresh start in reversed
lobby order on two local Windows processes. Both players returned to
their original Pelicans and disembarked. Private gameplay, assisted
checkpoint. The release relink passed both map checks, both executable
names and Ark verification. Full campaign, other vehicles and separate
PCs remain open. [Results and limits](TEST_EVIDENCE.md).

## Installed Win64 adb308fb7c — Halo CE Continue with a changed lobby order

Stock A50, local two-process Windows. A host who returned in the
guest's former slot and the guest both recovered in the hangar.
Verified section rollback, both players' ammunition, four moving
Grunts and six cleared enemies. Assisted campaign staging, native
encounter orders. Full mission, independent hardware, live combat
damage and restores while aboard vehicles remain separate checks.
[Exact scope and results](TEST_EVIDENCE.md).

## Installed Win64 d6cf0250dc — Halo 3 campaign, Ark Preview 49

Select Game → Halo 2 + 3 Build → Preview, then Halo 3 on both
machines. Nightly remains the default. In The Storm on one PC,
two local processes recovered both passengers and their ammunition
after a host checkpoint restore. There was a one-sample positional
difference. The bitmap wait fell from 10 s to about 1.6 s.
First draw, initial clock skew, full missions and independent PCs
remain open. [Scope and measurements](TEST_EVIDENCE.md).

## Installed Win64 38212e0768 — Ark Preview 45 and Halo CE recovery

A50 passed a third local client joining after host Continue and
a second section rewind. Three clients agreed on surviving units,
cleared Grunts and the scenario sniper allowance. AI decisions were
frozen. Live combat recovery and independent PCs remain open.

Select Game → Halo 2 + 3 Build → Preview. Use the same selection on
both PCs. Nightly remains the default. Cairo Station and Delta Halo
rendered and wrote checkpoints. Delta Halo’s 2× rocket scope was
circular at 16:9. The Storm reached tick 31 about six seconds sooner
on each process in one local comparison. Both players were seated and
equipped consistently from tick 60 through 990. The initial mismatch,
long entry frames, full campaign and live online acceptance remain open.
[Measurements, source credits and limits](TEST_EVIDENCE.md).

## Installed Win64 1680086bbc — campaign recovery and Preview 37

Halo CE two-player A50 passed the assisted host checkpoint, rewind
and fresh Continue case below. Campaign starting ammunition and
subsequent troop scaling survived the restore.

Select Game → Halo 2 + 3 Build → Preview → Halo 3. MCC Arrival
followed its shot cameras and advanced to Sierra 117 with checkpoints.
Scene actors, animation and dialogue remain incomplete. No full
campaign, independent machines or new Halo 2 gameplay acceptance.
Nightly remains the default. [Test scopes and hashes](TEST_EVIDENCE.md).

## Installed Win64 da63c6c612 — Ark campaign Preview 35

Select Game → Halo 2 + 3 Build → Preview, then Halo 3. Use the
same build on both PCs. Nightly remains the default. No change to
Halo CE gameplay. [Results and hashes](TEST_EVIDENCE.md).

The Storm MCC two-process System Link opening now gives the guest
a body and a seat. Both players were alive, riding and equipped on
both peers in 32/33 matched snapshots through tick 990. The first
snapshot differed. No persistent divergence. This closes the local
network convoy opening only. Guest camera clipping, cold entry,
other timing conditions and full campaign co-op remain open.

Preview 33 also held the Floodgate door floor in a forced tour and
advanced to The Ark. No ordinary victory or checkpoint claim. The
script gaps and multi-second crossing stalls remain. Page reuse is
opt-in because it slowed this campaign workload. Prior checkpoints
below describe their own installed or private builds.

## Installed Win64 eb05ef639c — Ark campaign checkpoint, Preview 29

Latest has matching forerunner.exe and halo.exe, the unchanged default
Ark Nightly, and Preview d757d12b. Select Game → Halo 2 + 3 Build →
Preview. ODST uses the offline component. Both installed executables
returned the same catalog. Package and credits verified, and the
MegaWorld and original Zombie packages passed load and simulation.
See [the exact scope](TEST_EVIDENCE.md).

[The Storm, MCC Normal](TEST_EVIDENCE.md) now seats all four local
players and dispatches all three AI drivers to the scripted volumes.
After a forced wipe, all four recovered at tick 396 beyond the tunnel.
Matched two-player builds reduced separation on recovery from 99.7
to 7.6 units. This closes the opening convoy and local checkpoint
case only. Player two’s camera clips the tunnel edge in transit.
Unimplemented campaign calls and a cold entry over two seconds remain.
Full mission, networked convoy and campaign continuity remain open.

Private patch 27 verified the delayed Halo 2 LOOK hint and ODST ONI
Alpha Site two-player wipe recovery. Lost Platoon awarded 40 points
for four assisted kills. Full wave progression and sky fidelity remain
open. The older installed and private results below are historical.

## Halo 3 co-op falls — private Win64 328eacb3

[Patch 0027](tools/ark-patches/0027-campaign-falls.patch) fixes the
Sierra 117 ledge freeze on matching local clients. In [two forced falls
and two respawns](TEST_EVIDENCE.md), maximum paired position error fell
from 13.901 to 0.216 world units. Ordinary movement had no persistent
differences in 33 paired samples. Forced Arrival into Sierra 117 reached
990 on both peers with no persistent differences across 31 pairs.
Opening snapshots, respawn timing
and cold loading still have visible or measured differences. No full
campaign, mixed-version or online sign-off. Installed patch 12 unchanged.

## Halo 3 campaign reserve — private Win64 2da97039

[Patch 0026](tools/ark-patches/0026-campaign-reserve.patch) corrects
the guest pickup clamp for authored co-op starting ammo. [Sierra 117
on two local clients](TEST_EVIDENCE.md) matched all 37 stationary live
inventories, including both players’ 512-round rifles. After Arrival,
all 61 same-weapon pairs were within one round. Earlier ammo failures
below remain baseline evidence. First snapshot equipment still differed
in both moving runs. Direct start had persistent position drift in a
fall (7.908 units). Transition host entry reached 20.236 s. Network
campaign remains open. Installed patch 12 unchanged. No Halo 2 gameplay
credit for this change, no new full campaign or release acceptance.

## Halo 3 carry and vehicle poses — private patch 0025

[Win64 5701e1fb](TEST_EVIDENCE.md) rendered the carried machine gun on
Sierra 117, fired two bursts, moved right in third person and returned to
first person with the hammer. Switching only the aim grid reproduced the
twisted standing pose. Scripted grants, offline solo. Upward view obscured
by foliage, no stand removal, vehicle or co-op pose acceptance. Native
map checks selected the matching grid for 16 of 246 entries across
Sierra 117, Crow’s Nest and Guardian. No new automated case. The
installed Ark companion stays at 12.

## Installed Halo 2 MCC — solo mid-level Resume

[Cairo Station](TEST_EVIDENCE.md) on installed c1df9d55 restored a
requested save at tick 3633 across process exit. Position matched the
checkpoint rather than the opening or exit location. Movement resumed.
A second installed session confirmed the opening SMG and Battle Rifle
pickups, weapon switching, firing and reloading. The next run reached the first
boarding action. An automatic checkpoint at 2491 restored the objective
and restarted the fight after each of two deaths to an Elite. A separate
run credited four Grunt kills to the player with scripted aim and fire.
Campaign → Resume restored its automatic tick 2061 save in a new process
and combat resumed. No new automated case. Full mission and co-op
acceptance remain open.

## Private Halo 2 MCC — The Armory → Cairo Station

[Win64 ca3c1c4c](TEST_EVIDENCE.md) completed calibration, shields,
elevator and tram through normal inputs on Normal. Direct Armory start
with intro skips, no forced win. Cairo loaded automatically. With All
Levels off, a fresh process listed three unlocked missions. Resume
also reached Cairo after separate level selection. That run covered
only the opening. Full campaign continuity remains open. A rigid Marine
appeared above ground at the elevator exit. Patch 0024 corrected four
English instructions in native decoding. On private 5701e1fb the
assisted Armory run reached the tram and reported a win at 7275.
Station entry and switch prompts rendered. The delayed LOOK hint
was subsequently verified on private patch 27 (frame 2100).
No additional automated case.

## Installed Halo 2 Preview — new solo profile

[The Heretic → The Armory](TEST_EVIDENCE.md) passed with the fresh
MCC profile, All Levels off and no skip or forced win on c1df9d55.
A separate new profile with the intro skipped persisted completion
across process exit. The next process selected The Armory as the
second of two unlocked missions. All four calibration lights passed
with controller and mouse input. The installed build repeated LOOK
five times in the shield station hint. No Cairo unlock in that run.
These observations do not add another automated case.

## Private Halo 2 uninterrupted opening

Outskirts on Win64 44cb11c6 entered co-op gameplay without a skip.
The [longer check](TEST_EVIDENCE.md) saw the guest alive at about
85 seconds with both weapons matching through 102 paired samples.
The earlier 44-second observation ended during the opening. Guest
cinematic clipping remains unresolved.

## Private Halo 3 campaign guest equipment

[Patch 0023](tools/ark-patches/0023-h3-campaign-join-profile.patch)
on f901146bd0, Win64 44cb11c6. Crow’s Nest now grants the selected
mission profile to late unarmed guests. Both peers saw the guest
armed on every live sample through a wipe and recovery from tick 588.
Reverting to a tick 71 save that predated the guest’s first body also
restored both weapons. Life-state differences were transient.
[Evidence](TEST_EVIDENCE.md) includes the initial remote host readback
transient. This is separate from Sierra 117’s ammunition disagreement.

## Private Halo 3 campaign handoff

Patch 0021 on f901146bd0, Win64 b628f10a. Two local processes passed
the [Arrival → Sierra 117 transition](TEST_EVIDENCE.md) that stalled
on installed c1df9d55. The test forced the solo intro into co-op.
Both players moved and fired after loading. Position drift during
a fall and incorrect rifle ammo still block campaign synchronization.
Patch 0022 on top, Win64 227dfaaa, fixed the guest’s fatal stale
bitmap lookup at Tsavo Highway BSP 2. The two-second host tour then
reached The Storm on both local processes with matching spawn
positions and rifles. The tour bypasses mission scripts. Death and ammo
disagreements remain. No change to the installed component or its
solo intro restriction.

## Installed Ark Preview level 12

[MCC campaign evidence](TEST_EVIDENCE.md) on c1df9d55. Halo 2 local
split-screen Outskirts → Metropolis passed the transition and loadout
check after a test game_won command. Difficulty stayed Normal. Both
players spawned in valid leaves with rifles and HUDs. Separate loopback
System Link passed the same transition with only the host issuing the
win. Both peers agreed on both positions, weapons and ammo in Metropolis.
No saved host profile, natural objective completion or WAN credit.
Sierra 117 split-screen tour reached 33/44 stops, with a 16.303 s
frame. Player 1 was in leaf -1 at tick 340 after the tour moved only
player 0. No handoff or normal traversal credit for that run.
Crow's Nest → Tsavo Highway transferred two armed local players in the
forced tour. The second view lost terrain on forced separation. Tsavo
BSP 4 preparation blocked for 6588 ms. Without the tour, both Tsavo
views retained geometry and showed the checkpoint and chapter title
in the opening room. Combat progression remains open.

**Two-process tests.**
Outskirts restored both armed players after a forced wipe with the
opening skipped. Without input during the opening, the guest stayed
dead for 45 samples. The longer private check above reached spawn.
Crow's Nest restored both positions and script state but left the guest
unarmed on the installed build. Private 0023 passed that case. Both local split
views showed rifles and the objective. These are scoped checks only.
Outskirts joined and moved with no persistent divergence at 33 common
ticks. Sierra 117 had persistent position and ammo mismatches at 35
common ticks. With stationary players the position difference disappeared,
but 512 host rifle rounds still became 384 on the guest. Both titles
lack drift telemetry. The [one-moving-peer controls](TEST_EVIDENCE.md)
found no persistent position errors in either direction (0.364 host
and 1.050 guest maxima). Ammo still differed in all 130 live pairs.
Keep network co-op open.

Private copies ran MCC Cairo Station scripts, Vulkan Outskirts movement
and Crow's Nest early progression. With the opening cinematic disabled,
the play harness reached the cave encounter and saved at tick 1391.
See TEST_EVIDENCE.md for automation aids, timing and the separate
cinematic BSP transitions. Crow's Nest solo restored the latest checkpoint
at tick 1156 after a test death at 54 s and continued to 72 s. This covers
an in-session, same-BSP revert. A separate Crow's Nest split-screen
wipe in the opening cinematic returned both players to tick zero with
no later save. With mission scripts on and the cinematic off, a test
relocation triggered a 57 ms BSP 0 → 5 change. Reverting restored both
players to their distinct BSP 0 leaves, AI tasks and script clock 55.
A new checkpoint followed at 207. Sierra 117 split-screen restored both
players after a wipe at tick 961 and took a new checkpoint at tick 423
after the rollback to 194. Outskirts reverted to tick 388 and resumed
movement. Separate Halo 2 menu run verified Campaign → Resume after
process exit, Outskirts on Normal at tick 373. Halo 2 Campaign →
Cooperative → Outskirts passed two local views, single death, respawn
and restoration of both positions after a revert to 373. Controller
sign-in was simulated. Halo 3 retains the mission
and difficulty across restarts, with checkpoints held in memory only.
With cinematics disabled, 005_intro called game_won and handed off to
Sierra 117 solo. Encounter placement and three more checkpoints followed.
Entry peaked at 2225.286 ms. That solo run gives no combat mission win or co-op handoff credit.
Tayari Plaza verified local teammate respawn, a pre-checkpoint
wipe back to the start and subsequent saves at 162 and 1440. Its worst
frame was 467.592 ms. Sierra 117 rendered third person in a campaign
camera check. Halo 2 ended in zoom. Full campaign play, natural seam traversal, online recovery
and Forerunner camera parity remain open. No release or case count change.

## Private CE batch b922c6bd5a

Native file cursor, legacy import and private Win64 discovery passed on
d8f9fab524. PC Custom selection passed on D3D11 for Arena 37 [FILE].
Blood Gulch SWAT file override passed locally. Score 37 and two distinct
Warthogs were present. All six pending file bases ran locally on D3D11.
Gun Game used its map-derived target of 8. The five other targets matched
the authored scores. Native selection retained the active settings after
invalid and missing files and applied a repaired file. Rendered Game Setup
selection and OpenCE reload passed. Rejecting 1001 kept Arena 37 and
repairing the file loaded Arena 41 in place. Native Slayer and Gun Game
callbacks passed score progression and demotion checks. Private D3D11
Wizard Gun Game passed live eight-level weapon progression and local match
end at tick 1380. SWAT and all four Hardcore bases passed local timed
endings at tick 1830. The three objective variants ended with zero player
scores on Wizard. In the paired Battle Creek run, Hardcore Oddball
possession scoring replicated to both players through the timed ending.
CTF flag pickup replicated but no capture scored. Gun Game agreed on the
target while ammunition diverged. Score-limit wins, King scoring and
remaining guest checks stay open. These gameplay runs are outside the
scoped case count.
Keep installed CE unchanged.

Latest CE 9bc47e24d0 includes Infection combat forms and direct OpenCE
rule files. A private two-client Infection timeout completed on OpenGL.
Both installed names passed authoring readback. PC settings saved and
survived restart. Extended profile editing, other direct-play bases, shadow
and online acceptance remain open. See TEST_EVIDENCE.md.

Private ODST 20 (d8f9fab524) consolidates the previously delegated
short pursuit change. All 20 patches applied and reversed on the pinned
14-file source subset. Credits passed. The isolated native short pursuit fixture passed.
The complete private Win64 companion f6f3caae linked with Vulkan and
FFmpeg. ONI Alpha Site (sc130) restored the player on the bridge and
recovered the script checkpoint at 42 after a forced death. Both views
before and after showed the bridge, ally, weapon and HUD. This closes
the solo in-session bridge checkpoint check only.

Private ODST 19 (8afbe064eb) changes only the opt-in wave test player.
The isolated native wave route fixture passed. The combined level 20
build repeated the level 18 Chasm Ten case. Five enemies spawned but
the first wave still had not advanced at 75 simulated seconds. One
driver stall, no forced waits. Task reassignments do not verify enemy
movement. No separate progression, promotion or scoped case credit.
See [the grouped results](TEST_EVIDENCE.md).

Private ODST 18 loaded 29405 additional Chasm Ten navigation surfaces.
Actors used them, but the initial wave stalled with four survivors. No
promotion. See TEST_EVIDENCE.md for the remaining floor and player-route
failures. The focused count below excludes unsuccessful gameplay gates.

Earlier CE 2f61039a3a includes the Delta Guide, campaign audio and CE Sinc
import group. Installed discovery on both names, Ark package validation,
MegaWorld and restored forest load and simulation checks passed.
The paired A10 case used the preceding audio binary and tested mixer
events only. See TEST_EVIDENCE.md for release and storage measurements.

Earlier CE bf1964ceba restores rejoin identity, carries current invite
visibility on probe reuse and notifies hosts about timed-out connections.
Installed discovery and both flagship startup checks passed. Live Internet
acceptance and the ODST navigation failure below remain open.

Earlier CE 60b3040da5 includes Workshop single-map navigation and desktop
UDP recovery. Installed names, Ark and both rendered startup checks passed.
Live Workshop controller and Internet broker checks remain open.

Earlier CE 92d11e1670 includes controller password entry and live row
selection. Installed identities, Ark level 12 and both flagship startup
checks passed. Private companion 15 still stalled on Chasm Ten and was
not promoted. See TEST_EVIDENCE.md for per-actor route failures.

Private 3705353046 built. Controller password fixture passed. Companion 14
rendered but Chasm Ten still stalled at 70 points. No promotion.

Earlier 3849b85b81 includes companion level 12. Two ODST arenas rendered
and scored. Full clear and live bonus squad acceptance remain open.
See TEST_EVIDENCE.md for the Chasm Ten vertical routing failure.

Earlier 20ef68fac2 fixes CE cold host profile lookup before list enumeration.
Two-profile B30 recovery passed privately. Installed identities, Ark package
and both flagship startup checks passed.

Earlier 51291c2237 includes offline ODST patch level 10 and Spark arena
launch metadata. Alpha Site scored four kills. Live wave clear remains open.

Earlier c3ac0f489e includes CE co-op boarding, checkpoint and idle health
delivery, plus Ark listing isolation. Installed discovery, package identities
and both native map startup checks passed. See TEST_EVIDENCE.md for the
separate private gameplay results. These are not additional distinct cases.

### Grouped verification resumed after e21f5de207

Completion-first mode. One lead. Targeted upstream work resumed for
path tracing and Halo 2 and 3 at the owner’s request.
Keep adaptive workers, below-normal priority and the shared exclusive lease.
Historical streaming deferrals below are superseded for the cases exercised.

**Grouped verification — 948 distinct scoped cases passed across revisions.**
This counts test cases, not completed master requirements. The full
requirements include open gameplay and installation gates.
928 distinct focused cases, nineteen integrated Windows campaign cases
and one Windows dedicated rotation. Two focused cases cover magazine
evidence at the first mismatch and isolation across samples. The private tracing cases
verify provider staging and scene-specific composition checks with
fixtures. Rendered acceptance remains open. One additional compiled check covers
baked lighting inputs with and without temporal denoising. The existing
Spark catalog case adds no count. The two additional SDK cases
cover CE RGB mask selection and fallback. One test compares two CE
reflection inputs after reopening them. The shader variants and
native material probe are supporting evidence only. Two earlier cases exercise
script-created Jolt bodies and geometry coverage during shader warmup.
Additional map samples do not change the count. Patch 0067 adds one compiled check
for matching the active MCC level, fallback and reader lock order.
The 107-image comparisons on two maps and repeated notice check count
as supporting evidence only. Patch 0066 adds one compiled
server model request case. MCC asset comparisons and repeat license
checks do not increase this count. Two new focused cases cover co-op
script heading and empty dedicated ticks. The stronger C40 handoff
and existing discovery case receive no extra count.
One pilot matching check rejects pre-boarding, missing, passenger,
swapped and same-vehicle observations. This alone cannot qualify Keyes.
C20 to C40, C40 to D20 and D20 to D40 add three local handoffs.
One additional isolated Halo 2 item reference case for 0065. The
paired Spark Lockout gameplay comparison counts as supporting evidence.
Four new cases cover traced specular response, authored layer repeats,
baked outdoor exposure and compressed MCC range skips. Extended mip planning, packaging credits
and render comparisons receive no extra count.
B30 evacuation adds one negative control and one integrated transition.
A50 hangar to B30 landing adds one. The earlier mid-flight Continue
case does not include the handoff.
One new compiled Halo 2 cache and prop lifecycle case across 61–63.
Its extension for client recycling, the three existing credit checks,
discovery and private LAN comparisons receive no extra count.
One new paired walking check with negative controls and one D40 finale.
Earlier B40 credit and transition tests are not counted again.
Preview 57 adds five upstream network stamp cases. Existing credit checks,
expanded discovery and private gameplay comparisons are not counted again.
A50 added one combat comparison check with negative controls and two
local gameplay cases, host firing and guest firing with late join.
Only the new combat windows count. Earlier recovery checks remain
credited once.
The eleven new focused cases cover damage feedback, indoor casting
and all nine ChupathingyCE Halo 2 tag-map checks. The two-process
mixed-file comparison, The Storm passenger regression, Cairo Station
render, attribution and expanded clock and discovery checks add no
separate credit.
The eleventh Windows case is B30 Continue in flight after reversing lobby order.
Only this new session counts. The two expanded compiled cases and
the failed baseline earn no additional credit.
Added the swapped-start and bounded actor capture checks and one
Windows A50 live case including changed lobby order. Its unchanged
order comparison earns no second credit.
Preview 49 adds test_campaign_entry_clock, test_campaign_mcc_cube_faces
and the upstream test_every_halo2_hook_reviewed. The same two-peer
opening and the attribution checks earn no additional credit.
The ninth Windows case is the new third-machine join after A50
Continue and rewind. Recreating the save earns no additional credit.
Preview 45 adds test_campaign_object_filters and the upstream
test_a_halo3_load_starts_its_make_at_once in 0045. The expanded
camera test, notices, updated discovery test and measurements do
not count again.
Added the CE branch of test_campaign_guest_reserve, scripted shot camera
dispatch and host campaign scaling restore. FORERUNNER_TEST_COOP_HANGAR
adds the eighth Windows case. The reruns and MCC footage earn no extra credit.
The scripted first spawn, section recovery with queue ordering and
page eviction tests add three compiled cases in test_ark_campaign_handoff.
The first rider camera attachment test in the same file adds one more.
The attribution rerun and rendered comparisons add no duplicate credit.
test_campaign_driver_orders adds one compiled case. The 15 other
checks in this batch and rendered sessions add no duplicate credit.
test_campaign_fall_marker and test_campaign_clock_recovery add two
compiled cases. The private rendered comparisons do not add to the counter.
test_campaign_guest_reserve adds one compiled case for both profile slots.
The existing credits test and MCC source data checks add no cases.
The dense campaign telemetry case covers reads across block boundaries.
The expanded seventh case adds a post-Continue team wipe and vehicle
replacement. It is counted once.
The seventh, FORERUNNER_TEST_COOP_DROPSHIP, matched the B30 host's
remaining squad manifest on the original timeline, two rewinds and
a fresh Continue. All new handles reached the guest. [Evidence](TEST_EVIDENCE.md).
The solo control and overlapping renderer group add no cases.
One new actor reader case separates local checkpoint attempts. It retains
strict duplicate rejection for peer logs. B40 sessions are supporting
gameplay evidence and do not increment this counter.
test_h3_carry_pose_grids adds one native case. The existing notice
test and one-time MCC map checks do not increase the count.
The new focused case test_campaign_mcc_training_controls checks exact
alternate control lists and retention of other text. The private Armory
playthrough and launches are evidence only and add no automated cases.
The sixth, FORERUNNER_TEST_COOP_GUEST_CREDIT, verifies separate host
and guest Normal credit and intact solo saves after the assisted B40
ending and playable C10 landing. [Private Win64 evidence](TEST_EVIDENCE.md).
One new focused case exercises the late guest profile grant in Ark 0023,
including all three guest slots and already armed players.
Two focused cases compile the Ark 0021 continuation and 0022 prefetch
bounds. They check readiness, cancellation and initial bitmap ownership.
The private forced transitions remain separate gameplay evidence.
The fifth covers the stock B40 final door, host completion mask and C10
landing on two local processes. The dedicated variant is separate evidence.
The fourth integrated case is the six-guest dedicated rotation, including
three shared armed-roster samples on each mission and graceful shutdown.
The six-process listen-host check remains separate gameplay evidence.
One new comparator case keeps the guest's latest received host clock with
the position peak without changing the verdict. Seven passed in 0.27 s.
Five campaign seat cases and two negative controls passed in the 19-case
checkpoint group. Counted only these seven new cases. The B30 Pelican
runs in [campaign evidence](TEST_EVIDENCE.md) are separate gameplay evidence.
One new transient seat mismatch case verifies that the comparison retains
the largest sampled position error with player, ticks and riding states.
Six focused checks passed in 0.23 s. Existing checks counted once.
The two private B30 death-camera sessions are separate gameplay evidence.
Four network comparator cases cover an unspawned guest, an early-only
spawn, a late spawn and paired host logs. An active guest is necessary
for acceptance even when both machines agree about an empty slot.
Three new comparator cases cover four grenade slots and rejection of
malformed counts. Neither two-process campaign was counted as a pass.
New focused coverage includes multiplayer queue opt-in, vehicle precedence
and file editor routing. Three further cases cover native file cycling,
wave waypoint progress and short pursuit. One more native case covers
failed file selection and recovery. Two native cases and one negative
control cover Gun Game scoring and demotion. Two equipment cases and two
negative controls cover host replacement, grenade deferral and insertion
recovery. Existing import, attribution
and discovery cases were not counted again.
Four CE audio import cases cover the classic path, filter response,
rate and size validation, and channel conversion. The A10 rendered
guest captured opening mixer events at the later checkpoint. Full
cutscene expiry, seeking and mouth animation remain separate gates.
Four new CE sound checks cover dedicated playback expiry, its negative
control, delayed stop under full queues and a dead scripted speaker.
A10 dedicated tick 990 did not establish audible playback.
Two CE Guide cases cover pointer selection and site/voice availability.
The existing browser network policy check is counted once.
Three additional native cases cover alternate firing positions, explicit
arena floor selection and fitting complete floor sections into storage.
Three new cases check invite visibility and failed join notices. The
extended joined-host regression is counted only once.
Two port conflict cases and one single-map navigation case added.
Two new native cases cover CE live pointer rows and ODST pursuit selection.
One CE controller password case checks keyboard handoff and cancellation.
Two paired cases compare native guard retries against upstream.
Three selector cases cover upstream, live mode and non-Ark builds.
One case checks Firefight play-driver targeting.
Two paired cases cover original and corrected ODST bonus family selection.
New cases cover cold directory resolution and two-profile host recovery.
One new native case covers ODST scenario reset and bonus reinforcements.
Two new controls compare upstream and patched ODST score delivery.
One new native case covers idle AI health after a dropped update.
Three new native tests cover explicit Ark titles on CE list, broker and LAN intake.
Since 6429f7940b, two added native cases cover boarding checkpoint
boundaries and restored actor delivery. Additional private gameplay
scenarios are recorded separately and do not increase this counter.
Ark rendered starts remain separate from these scoped tests.
Counting expanded checks of existing fixtures only once. Rendered medal
checks are separate backend evidence, excluded from this count.
Co-op profile ambiguity is covered in the host lifecycle fixture. Remembered-profile
recovery passed across two fresh Win64 loopback sessions with two profile
directories. Interactive selection and independent machines remain open.
Dedicated scripted b30 to a30 rotation passed on c90caf9574. Fresh
listen-host Continue and rendered guest recovery passed on installed
33771f4389. See TEST_EVIDENCE.md for the exact limits and release hashes.

The ten outcomes in docs/forerunner/PERSISTENT_ACCEPTANCE_GOAL.md are
broader than this test count. Keep scoped evidence separate from overall
completion. Firefight already has local B40 five-wave and Spark two-wave
results. Restored Survival scoring and dedicated Infection round rollover
have local evidence. Do not count these as independent online tests.
Leave extraction settlement, region reunion, shared VR and full live
editing open pending their respective gameplay checks.

Passed native fixtures include CE sound variation, lifecycle, listener
motion, campaign co-op gates, script waits and stale references, checkpoint
storage, wipe, camera and nav points, vehicle reservation and restore,
encounter scheduling, combat, seats, boarding and Spark discovery.
Keep live AI scaling, vehicle recovery, campaign replay speech timing,
menu save/reopen, and FHJ1 peer gameplay separate from these fixtures.

### Remaining campaign acceptance and historical streaming notes

Grouped Windows evidence supersedes the streaming queue for speech,
sound history, co-op gates and stale handles. The dedicated A10 guest
on 6292f20f8d reached tick 1290 with both scripted impulses and native
mixer events on dummy output. [A10 evidence](TEST_EVIDENCE.md#ce-a10-dedicated-guest-audio-private-6292f20f8d).
Keep live jaw motion, cue expiry, script stop, private radio, mid-line
restore, seeking and human listening open. The existing scripted gate
checks do not settle A30 retreat without partner teleport, A10 tunnel
with a blocked partner or the native opt-out in gameplay.

[CE campaign fixture results](TEST_EVIDENCE.md) supersede streaming
deferrals for Keep Vehicles, host recovery, combat and service timing.
Native tests passed for rescue and gather, blocked exits and rollback,
checkpoint guidance, failed saves, restored homes, FRCOOP01/02,
combat fallback and AI service slots. Keep live checks separate.
Verify occupied rescue after falls and loading-zone gathers on both
peers, fallback and default-off behavior. Check Spark discovery and
host option save/reopen, no duplicate move or return trigger and a
failed save followed by revert. Check saved vehicle budgets and queued
passengers together. Compare service intervals and host tick cost under
load, including regional exclusions and encounter follow behavior. Campaign replay speech, look and particles remain
open.

Private B30 FHJ1 Warthog guest takeover passed through tick 1530
(TEST_EVIDENCE.md, b07bd01f). The follow-up verified ejection without
fallback and guest vault without cancellation. Visual review remains open.
Deterministic Delta sessions passed mixed-room negotiation, loss and
restoration, host disable, wire and reliable type 115 checks. Synthetic
seat recovery and interrupted vaults passed. B30 three-process loopback
97d1186c passed a non-advertising late join, loss and reconnect with
driver ownership preserved (FORERUNNER_TEST_HIJACK=late).
Previous 20b7a857 passed the same join, loss and return over loopback
with both current peers reporting the correct rule (historical).
On private 25fd6a7d a guest quit during a live vault. The host kept
the original AI driver through tick 1500 (interrupt).
B40 private 67b6516f passed guest Scorpion vault, one hatch hit with
matching driver vitality and voluntary jump (tank). Private 6eba97a0
passed repeated hits, driver death and synchronized seat takeover on
B40. Both checkpoint formats passed focused boarding reset tests.
Private 8db126f1 passed B40 mid-boarding revert with an idle driver
restored on foot at full health on both peers (restore). 9c10241f
passed the same check at 50 ms receive delay and 15% simulated loss
on both peers (restore-loss).
Keep delta_peer_local.vehicle_hijack zero in ordinary sessions until validated. For private Win64 QA only, use
`HALO_VEHICLE_HIJACK=1` on both, `HALO_NETWORK_TEST=host:<map>:coop`
and `direct:127.0.0.1:<port>` with public listing off. Still open: other forks,
mid-vault connection loss and
independent online qualification.

Deferred campaign placements. The native monitor, script wait, idle,
firing-position spacing, appearance, queue capacity and local restore
cases passed including negative controls. Still open in gameplay:
mixed heights under low ceilings, airborne and occupied starts,
a packed room, unscaled control, natural turn and return, clearance
under movement and a guest joining after the return.
[A50 after saving](TEST_EVIDENCE.md) passed on two local clients with
assisted 2 → 3 → 2 switches and fresh host Continue. The surviving
Grunts had distinct locations and unchanged handles. The six erased
Grunts stayed gone. Two-times scaling applied to new Jackals even
when the fresh lobby had scaling off. Both peers retained 68 sniper
rounds. This is a controlled placement test with AI decisions frozen.

Local campaign Bigger Battles after 2e7d116454. Installed Win64 f7dfe566,
stock B40, fresh solo profiles. At tick 15 the opening Covenant squad
had 3/6/9 actors on Normal and 3/5/6 on Legendary for Off/2x/3x.
Legendary's extra 1.5 rounded up to two. In [live combat](TEST_EVIDENCE.md)
the two Legendary squads had 8/12/16 living units on first contact and
after four in-session returns per choice. Normal 3x placed 15 after the
checkpoint and again after each of three returns. No duplicate growth.
Campaign → New Game → B40 Normal, Save and Quit, then Continue after
exit with Off restored tick 1003 and spawned the saved 3x population
at 1065 (3 + 12). Private cc4623a5, two profiles via Multiplayer →
Co-op Campaign, B40 Normal 2x showed 2 + 8 at 1065 before and after
the first return. Both views rendered the checkpoint and took damage.
Settings → Gameplay confirmed Defaults, save, reopen and Cancel.
The resulting 2x game had 2 + 8. On loopback, holding local choices
constant, host None vs 2x gave 1 + 4 vs 2 + 8. Peer actor handles
matched in 10/10 samples per rule. Latest B30 Normal Off vs 3x placed
20 vs 60 Covenant, unchanged Marine squads (4 + 5) through landing.
Latest continued Previous 20b7a857 B40 at tick 1003 with the five
existing enemies intact despite 3x. [B30 solo Continue](TEST_EVIDENCE.md)
restored a controlled 2x Spirit transport in a fresh process with Off.
Eight passengers exited and 32 reserves deployed, 41 unique Covenant
including the pilot. A partial drop restored 24 identical actors and
the same 16 remaining releases on one rewind and a fresh Continue.
Later legacy spawns, natural flight and extended network combat remain open.

Host Extra Enemies. Native script wait and monitor tests passed.
Verify live authored command completion with a moving extra and
require its death for the combat clear. Native passenger profiles,
capacity, retry timing, repeated reverts and old host records passed.
Installed f7dfe566 B30 2x saved during disembarkation. Each timeline
delivered all 16 pending units on both peers, including two scripted
rewinds, fresh Continue and automatic recovery after a team wipe.
The host retained vehicle row 21 and both peers observed the same
replacement Ghost on the saved pad in nine samples. Solo save intact.
The first replacement used scripted boarding and relocation. Ordinary
driving and the spent replacement budget across restart remain open.

CE page batching on top of 8e87b58057. The native page, cut, glow,
depth and sprite fixtures passed in the [75-case group](TEST_EVIDENCE.md)
after pressure cleared. Include an authored
effect with 56 pages and repeats on both sides of a transparent plane.
Check stable ordering, radius, culling and diagnostics under queue pressure.

CE rendered effects remain open. In one populated effects session compare the
same camera and particle load across builds for dropped groups, vertex usage
and frame times. Include two/three-marker glows, solid and camouflaged legs,
ejected casings, culled groups and split views. No new game-state pools.

Loose shader overrides passed the native fixtures and model cleanup
check. The Win64 build graph and private link map include mod_shaders.o.
In one Xbox/CE Mods session check model and ground replacements, shader-only
and shared bitmap reload, invalid edit retention, removal and unchanged impact
materials. Check MCC exclusion. No rendering or gameplay result yet.

Dithering and presentation passed 19 focused checks. During the
next OpenGL session check skies, fog, HUD, changing
brightness, HDR/scRGB bypass, MSAA, AA resolves and disabling dithering.
Compare SDR color storage and check textures after toggling. Both menu
layouts and CPU arithmetic passed. GPU acceptance remains open.

Include tools/test_vehicle_hijack.py in the grouped desktop checks.
Exercise EMP-tagged damage on a vehicle and a seated rider, repeat at
three seconds, verify steering and lift recover after expiry, and check
the gunner retains fire. Compare against default-off and a checkpoint
reload. Source checks passed for layout and hooks. No native result.

Group tools/test_weapon_inspect.py and Spark discovery with the pending
Win64 checks. During desktop gameplay verify inspect, restart, movement,
combat cancellation, missing poses, menu capture and saved binding reset.
Keyboard order, config entry, menu capacity and fixture generation passed.
No native execution or linked release yet.

For CE REGROUP include the faction placement and placement mutation
and listen-host continue in tools/test_coop_checkpoint.py plus the
coop_wipe policy, coop_gate, script_stale_objects and coop_nav_points
cases in the next guarded group. Check mission-volume order, ties,
revert and fresh disk load during the same spread-team wipe. Check the changed host, menu and config units too.
Menu generation, shipped XML, server choices and fixture generation
passed. The shared guard deferred native checks at 3,197 MiB free commit.
During the queued campaign session wipe a spread team, confirm allied
placement, unchanged world progress and correct late-join recovery.

At the next eligible grouped check run tools/test_coop_checkpoint_camera.py
and Win64 syntax for network_coop.c, players.c and player_effects.c.
Admission deferred before compilation at 3,580 MiB free commit. In the
next CE co-op session check a30's opening lifepod effects, no pre-cut
local camera flash, checkpoint replay, join without a body and return
to local visibility. Verify recovery if the host presentation is late.

Ark patch 0008 qualified for direct Heroic MCC starts on 3a20f3cb77.
ODST solo saved sc100 difficulty 2. Alpha Site used insertion 5 and
four spare lives. Sierra 117 loaded two distinct local players.
Native difficulty selection, isolated solo save and Spark discovery passed.
Interactive ODST menu cycling, Restart Solo via the menu, multiplayer
combat and progression beyond those starts remain separate checks.

With the next guarded Ark launch, check Select Game → H3 + ODST Bloom
and Exposure. Save Half and Level, restart, read the profile and Spark
frame_lighting, compare bright and shaded views, then restore Original
and Auto. Cover Halo 3 and offline ODST during existing mission checks.
No renderer or installed acceptance yet.

Combine Ally Weapon Swap with the campaign checks below. Verify the saved
toggle and Spark discovery, trade a plasma pistol and rifle with a Marine,
check firing, crouching and returned ammo, then compare host and guest
ownership and poses in the next co-op run. Include late join and a guest
with prompts off. The 64-byte inventory check, delayed delivery and
checkpoint batches passed on the final GoatH1 mask layout in 2.09 s.
For the underlying exchange and settings, 29 focused checks passed in
2.24 s (44.8 MiB peak job commit). Serial Win64 syntax passed in 1.41 s.
No linked build, rendered play or installed acceptance for these changes yet.

In the next local CE campaign run check Gameplay → Vehicle Hijack off
and on, saved choice and Spark discovery. Check a friendly seat, a moving
Ghost, Warthog gunner, hovering Banshee, tank melee and jump, blocked
landing and checkpoint recovery during the vault. Verify the Action prompt,
actual seat change and camera recovery. Keep network hijacking unavailable.

Installed CE 9bc47e24d0 passed [B30 co-op death and session rewind](TEST_EVIDENCE.md)
for each role. The surviving guest retained its view. With Co-op Eyes in
guest TOML, Vulkan showed the dead guest's body, then the stationary host's
rifle and spectator label, then the guest's own HUD and viewpoint after
revert. Both players were alive on both peers at 1620–1950. Both exe names
advertised coop_eyes via --spark-authoring 1.

B30 in-flight checkpoint restoration passed on two local processes. The
installed guest still reported a Pelican seat at the beach after host exit.
Private 30669535a2 as guest with the installed host restored both seats
after rewind, then both reported on foot at 1410. The large opening peak
was reproduced across the scripted boarding boundary at tick 60 with
the guest already hearing host tick 61. Both had the same cinematic camera.
Keep the raw mismatch visible. The earlier 227.692-unit sample had no
clock evidence. No WAN, full mission, or installed fix credit.

Private Win64 30669535a2 passed [six-process B30 campaign recovery](TEST_EVIDENCE.md).
One host and five distinct local network guests, one player each. After the
two-seat opening, all six spawned. All peers observed a player death and
all six were alive and equipped after the 390-tick rewind, with matching
weapon and ammo samples through 2460. The five actor comparisons passed.
This closes the bounded single-PC six-process checkpoint check. No public
network, six physical PCs, natural mission completion or promotion credit.

Remaining camera checks include moving teammates on foot and in a turning
Ghost, rider ejection, vehicle removal, target changes, normal respawn and
interpolation on/off. Check Death Camera → Co-op Eyes in profile and pause
menus, save and restart, aim smoothing, zoom, per-view body and marker
hiding, seated fallback, firing, reload, weapon switches and independent
owner controls and audio.

### CE co-op campaign recovery in source

Host Continue and the scripted dedicated transition are in `4f8cf0a8fa`.
A stock CE listen host can choose the saved mission and cycle Game Setup
→ Difficulty past Legendary to Continue Checkpoint. In the Gearbox menu use
Host Co-op → Singleplayer → Continue. The host profile slot is separate from
solo saves. Dedicated games follow the scheduled mission after a scripted win.
See the [Spark contract](SPARK_INTEGRATION_CONTRACT.md) and
[upstream credits](CONTRIBUTORS.md).

114 focused checks passed, including the Windows writer. [Campaign evidence](TEST_EVIDENCE.md)
records the subsequent rendered listen-host restart and dedicated win.
The six-guest Win64 dedicated extension passed on private 30669535a2.
All six original guests were alive and armed for three shared samples
on B30 Easy and A30 Heroic. Both levels rendered on a Vulkan guest, all
six received broadcast and private notices and returned on shutdown.
The win was scripted and the missions came from the configured playlist.
Installed 9bc47e24d0 also passed the [B40 final-door check](TEST_EVIDENCE.md).
The stock script ended the round and the same two guests entered C10
through the dedicated rotation. Setup skipped combat and pressed skip.
The listen host also passed the same assisted ending without a playlist.
Only B40 gained Normal credit. The solo checkpoint stayed byte-identical.
Both clients showed two armed players on foot in C10 at ticks 840, 870
and 900. Full unassisted progression remains open.

### Installed Windows x64 cde21677d3

* CE dedicated panel → Rotation → Co-op. Choose a campaign, Difficulty
  and Vehicle riding, then Add and Save. Co-op rules edits a saved entry.
  A Windows LAN guest followed b30 Easy → a30 Heroic on the same host
  and received private and broadcast notices on each. Normal host exit
  now has its own desktop message. This was an admin rotation on one PC.
  Scripted completion and independent online play remain separate.
* Play → Select Game → Halo 2 + 3 Build → Preview, Halo 3 Menus →
  Compact. After playing solo, choose Restart Solo for that profile in
  the title menu. ODST offline has its own profile. Fresh processes
  restarted Sierra 117 and ONI Alpha Site on Normal from the beginning.
  Nightly remains separate. Checkpoint recovery is outside this result.
* Both Windows names passed installed [Spark discovery](SPARK_INTEGRATION_CONTRACT.md).
  [Measurements](TEST_EVIDENCE.md) include the retained object cache,
  disposable workspace, update and guest teardown. Keep earlier map and
  multiplayer evidence. [Upstream credits](CONTRIBUTORS.md) distinguish
  changes adapted from OpenCE, GoatH1 and the optional Ark component.

### Installed Windows x64 e53904baed

* CE Video Settings → Frame Rate → Prepare Shaders is on by default.
  Verified 69 Blood Gulch Vulkan submissions from the built-in list
  and the separate config opt-out. [Paired measurements](TEST_EVIDENCE.md)
  cover the integrated Radeon and RTX 4070 Ti. Both shortened the first
  interval and the worst subsequent frame in the same recorded match.
  First-launch compilation persists. Kept Sidewinder unchanged.
* Adapted [Milenko's benchmark changes](CONTRIBUTORS.md#upstream-implementation-credits)
  for Windows replay isolation and map selection. The installed pair
  matched the candidate and exposed the [Spark setting](SPARK_INTEGRATION_CONTRACT.md).
  Reuse the prior Ark gameplay, original forest and MegaWorld evidence.
  This update verifies package identity and simulation startup for those
  maps. It does not extend multiplayer or campaign acceptance.

### Installed Windows x64 352104ffd0

* Play → Select Game → Ark Renderer. A separate Win64 preference and
  child-only Vulkan alias translation cover both Ark builds. The
  [Spark contract](SPARK_INTEGRATION_CONTRACT.md) describes the launch
  boundary, process override priority, limits and actual-backend check.
* D3D12 Nightly rendered Lockout with two local HUDs on one PC.
  Vulkan Nightly rendered Sierra 117 with three checkpoint messages.
  Both used the launcher. No online or completed campaign claim.
* Offline MCC Alpha Site reached wave 1 with thirteen enemies on Vulkan.
  One spare life, respawn, last player, defeat and menu return verified
  with scripted deaths. Keep earlier evidence for the ten openings.
  Campaign completion, natural wave clears and online service acceptance
  are separate.
* CE prioritizes visible shader stages, respects the enabled light set
  and matches GL vertex packing. See [credits](CONTRIBUTORS.md) and
  [replay, storage and release evidence](TEST_EVIDENCE.md). All 16 CE
  comparisons matched their respective 720 ticks. Throughput varied
  between paired runs and the cold entry peak remains open.

### Installed Windows x64 01828e1851

* Offline ODST has [first-wave evidence](TEST_EVIDENCE.md) for all ten
  MCC arenas across builds. Seven new isolated component runs on OpenGL
  confirmed 36 living squad placements. Reuse the three previous starts.
  CE and Ark have different Vulkan selectors. Use the child renderer
  diagnostic. The notices update 55bd00bd36 leaves both binaries intact.
* CE Settings → Display → Brightness or Video Settings → Lighting.
  Both executable names advertise the Spark desktop picture contract.
  Blood Gulch rendered at 1.0 and 1.6 on Vulkan, D3D11 and GL.
* Reused native unit lighting, browser list pacing, campaign return,
  cold vertex eviction and Firefight delivery cleanup. See the
  [implementation credits](CONTRIBUTORS.md#upstream-implementation-credits)
  and [measurements](TEST_EVIDENCE.md) for the source, test boundaries,
  build times, storage high water and installed file checks.
* The steady capped frame samples do not close entry stalls. Live
  Workshop, full campaign and aircraft sessions, physical headset
  checks and remaining Ark title-specific work stay separate. Preserve
  already accepted evidence for unchanged paths.

### Installed Windows x64 8e61db5661

* CE Launcher → Settings → Network exposes Internet Play and Lobby
  Timeout. The host default is 30 seconds, zero disables it. The rule
  frees a silent map-ready slot and leaves active downloads and loading
  alone. [Spark discovery](SPARK_INTEGRATION_CONTRACT.md) describes
  per-process settings. Both executable names and the installed Ark
  package verified.
* [Local System Link evidence](TEST_EVIDENCE.md) covers a frozen guest,
  timeout, new guest from the same address and rendered combat on one PC.
  Remote services, persistent identity and independent machines remain
  separate. The recorded initial frame peaks still need investigation.
* [Developer credits](CONTRIBUTORS.md) and [third-party notices](THIRD_PARTY_NOTICES.md)
  ship with the game and server. Check new direct references in
  tools/test_third_party_notices.py. Verify the original Git author, PR
  and license manually for any unavailable object or new upstream source.
  The author check in cb0682a333 is QA-only.

### Installed Windows x64 9e700dabca

* Credits and notices now include historical PC adaptations and pinned
  companion source. [Test evidence](TEST_EVIDENCE.md) distinguishes local
  rendering, host tests, package checks and unverified service behavior.
* CE reads uniquely named rules across ASCII case changes. Co-op waypoint
  precedence, OpenGL ACES and the Stubbs Xbox requirement have focused
  coverage. New live network and physical HDR acceptance remain open.
* Select Game > MCC Campaign Players > 2. Select a playable mission under
  Halo 3 MCC Campaign with Preview selected, or ODST MCC Campaign. Two
  views verified for Sierra 117 and ONI Alpha Site. Preview Halo 2 Turf
  ran local Slayer with three bots. Nightly stays default. Keep ODST
  offline. Horizon artifacts, campaign transitions, full controls, online
  behavior and the older outstanding requirements are still open.

### Installed Windows x64 e7b4d4a913

Both names SHA-256 6f67f9624ad766ddab1fd04a1679a3144609ab630efe25cc971cc0ca8fc75e4d.
Private CE save discovery protects existing checkpoint files. Enemy
Vehicle Entry is an opt-in saved rule with host negotiation. CE splitscreen
CTF and a two-process opposing-team seat check passed. Play > Select Game >
Halo 2 + 3 Build offers optional Preview on the existing verified Ark
component, with separate saves. Coagulation and Sierra 117 rendered
in Preview. Nightly remains default. See [evidence](TEST_EVIDENCE.md),
[credits](CONTRIBUTORS.md#upstream-implementation-credits) and
[notices](THIRD_PARTY_NOTICES.md). Cross-fork joins, online progression,
full Ark campaign and unresolved UI resources remain open.

### Installed Windows x64 324ca78b8b

Both executable names SHA-256 0d356523d7c7af9c8f3d9ce77377f0f0d86195f3cd0b1819eee719b2c72e3352.
CE internet co-op defaults to private independently of competitive play.
Co-op remembers the host's explicit choice. Local Blood Gulch peers
agreed on plasma throws and inventory. Xbox c40 reproduced an intact
scripted vehicle death diverging on the guest. Corrected peers agreed
through tick 480. Older clients may still infer damage. A combat wreck
and mixed-version play remain open. Ark ODST offline Campaign rendered
two views of ONI Alpha Site with visible skies and separate HUDs. The
horizon still has visible seams. Physical joins, additional views and
campaign continuity remain open. No online ODST or Reach play claim.
See TEST_EVIDENCE.md and SPARK_INTEGRATION_CONTRACT.md for verification
boundaries, component replacement and the two host settings.

### Installed Windows x64 7edad9884c

Both executable names SHA-256 18e16c1d41eef3c6365cf58c61b7d22ad959d9dbb0acc32831b8fdd4cdb7e9de.
Halo CE Classic remains the default. Enhanced shields and Arm Shields
are optional. Competitive hosts control permission. Local start now
waits for the roster. Split-screen Team Slayer verified Alt+H allied
name visibility. Two-process loopback verified shield loss and recovery.
Ark Halo 3 and ODST have independent optional sights. Both were checked
in offline MCC gameplay with the existing companions. OpenCE v46,
independent PCs and wider multi-title acceptance remain open.

### Installed Windows x64 498f1e08ea

Both executable names SHA-256 2e425665768fbb03b2b4038aef07f44422853e6f283533dc390e5d6057bbb692.
Blood Gulch Team Slayer passed a three-process loopback simulation on
one PC. A rendered guest saw team-grouped lobby rows, the named kill
between two other players and the correct score and death. The optional
feed defaults off. Host permission defaults on. See `multiplayer_hud`
in the Spark contract. Independent PCs, public play and multi-title
parity remain open. See TEST_EVIDENCE.md for exact acceptance limits.

### Installed Windows x64 fb089726a7

Both executable names SHA-256 c01979fa653bc28d2d85cacdccce30f5e93cfe7bc27f55541e0b50a9bc8c11e8.
Halo CE dedicated postgame voting on the default desktop menus passed a
rendered private rotation from Blood Gulch to Fissurefall. One vote from
one occupied machine closed the poll in 7.83 s of a 14 s limit. Verified
stock and custom thumbnail selection and the winning map's identity.
No change to voting by default or the wire version. The original Xbox
menu does not support the PC ballot. Long names can still share a legacy
leaf. Cross-fork extended ballots, WAN and multi-machine scale remain open.
Earlier CE, Ark and ODST acceptance boundaries remain in force.

### Installed Windows x64 ce86e2760f

Both executable names SHA-256 15ccb7476362bc4daac1ef1a55f9e39b8371cb8f25afe829d33773273fa4dafa.
Halo CE resets the co-op spectator timer across checkpoint epochs.
Desktop OpenGL exercised the additive particle shortcut in rendered
two-player Blood Gulch. Short capped runs do not establish faster
uncapped gameplay.

Play > Select Game lists nine ODST campaign missions and ten Firefight
starts. The corrected private offline component placed 13 enemies on
Alpha Site, and kept the original campaign spawn on the ONI bridge
through checkpoint save. Tayari Plaza rendered from the installed files. Preserve official Ark for other
titles. Full-wave progression, ODST mission transitions, Internet play
and hardware acceptance are open. Reach remains discovery only.
Private Win64 5ccae0c21b detected the real Steam MCC Reach marker through discovery v1 and refused three explicit launch forms. Installed promotion remains pending.
See TEST_EVIDENCE.md for exact build and acceptance boundaries.

### Installed Windows x64 313b4b9447

Both names SHA-256 b01d6e6bb5df1b436084d9a6e82ca5081cac7a796fd4c41f6f4c423132f7e7ff.
D3D11 two-player a10 skipped the intro by vote and showed independent
views after rewind. Vulkan b30 showed readable weapon counters in both
windows. Win64 Play > Select Game > ODST Firefight starts a selected
MCC arena in the pinned offline component. Security Zone placed 17
enemies. All ten explicit starts are discoverable by Spark. Leave the
internal Ark menu, Alpha Site placement, wave completion, subsequent CE
cinematics and remote acceptance open. See TEST_EVIDENCE.md.

### Installed Windows x64 3f9c0fdc12

Both executable names now provide saved game type discovery, 64 script
markers, grouped MCC13 sound validation and inherited bank checks.
This supersedes earlier installed edd7a52e7a and missing-bank notes below.
Separate packages with partial sound and bitmap companions reached
rendered two-player Blood Gulch on D3D11 using shared MCC resources. Guest admission
and runtime loading now check the same files. Both approved map pairs
passed the updater's startup and simulation checks. See TEST_EVIDENCE.md
for the exact hashes, timing and test boundaries.

Prior 32a6214e21 ran the stock map without a companion in two-player
D3D11 Slayer. Its installed forerunner.exe played Beaver Creek on Vulkan
and halo.exe played Longest on OpenGL. No independent-machine join,
public Workshop transfer, audible output or new Ark gameplay acceptance.

### Private Windows CE Workshop recovery

bfd30fef3c includes 4f6b46281d. A missing optional probe stays quiet.
A failed native resource selection can now offer CE setup even when
a different MCC game is installed. Newly arrived files trigger a
catalog rescan within the existing refresh cycle. Native resolver,
setup and map selection checks passed. D3D11 played the approved
forest package to tick 390. Stock MCC Blood Gulch still lacks a
compatible sound bank here. Live Steam installation remains unverified.
Latest edd7a52e7a and Previous were preserved.

### Private CE script guidance and co-op reversion

096868da93 adds 64 native HUD markers per viewer without changing
the base checkpoint allocation. The Silent Cartographer host and guest
showed overflow markers after a live rewind. Storage, replay, Spark
admission and medical guidance checks passed. The actual session covered
two players on one PC. The observed guest peak was 200.67 ms including
entry. Public late join, full visual density and entry pacing remain open.
Installed Latest and Previous remain separate.

### CE multiplayer HUD, co-op credit and PC recovery

Private main through 41817d7e34. Full-screen Kills and Deaths setting
saved and reset in Video Setup. Rendered Blood Gulch showed different
local preferences on host and guest. The Library on d440039f66 showed
matching 14/1 and 3/0 campaign counters. Local evidence only.
Native tests cover the driver boost, lobby and AMD GL adaptations.
The guest entry stall, live driver echo, AMD hardware comparison and
online recovery remain open. See TEST_EVIDENCE.md for the workloads.

### CE saved rules and experimental Halo 2 controls on Win64

Private 8c39b10e7f includes 4ebf38bae2. Create Game → Game Setup →
Game Type → Edit Game Type imported a generated CE preset, kept its
renamed file, and changed its score from 50 to 60. Both rendered
loopback clients confirmed 60 with the file on the host only. PC and
Mac decoding have fixture coverage. Launcher and Spark discovery now
expose Ark Halo 2 campaign list, shadows and materials. Verified
settings, reset, persistence and MCC Lockout startup into gameplay.
Ark remains experimental. See TEST_EVIDENCE.md for the measured
bounds and SPARK_INTEGRATION_CONTRACT.md for the file workflow.

Do not repeat the host-only proof for unchanged code. A local scripted
run did not resolve entry stalls. Guest entry improved once while host
entry worsened. No new claims of public networking, production LTO,
physical VR, cross-title editing or campaign progression. Latest
edd7a52e7a remains separate. ChupathingyCE 095e5b9676 is a source
comparison point, not the pinned Ark binary.

### CE desktop, LAN and Workshop on private Win64

Game Setup → Game Type → Edit Game Type saved an existing Oddball
variant on 54c486cbaa. A fresh host loaded the edited file. Both
peers reported 60 with no guest file. Spark d7232164 separately
verified a 50 limit, rendered movement and a fresh Invader cache.
The host now applies its rules before answering the first LAN test
join. On 156fb65145 the first captured guest lobby showed Blood Gulch
and Oddball. Spark 72efd3a8 later verified two-player Play, the saved
loadout, changing 50 to 60 and Stop against that exact runtime.

Private 0c08d0c0f0 retained all 240 compiled shaders after restarting
the pair within the same startup budget. Both executable names reached
gameplay through tick 540 and exposed the saved game type contract.
The primary name also checked the installed MegaWorld and original
forest map pairs. Latest still lacks file-based game type discovery.

Video Setup → Frame Rate → Menu Frame Rate saves and applies live.
The 30 FPS lobby returned to 100 FPS gameplay on both clients. Entry
still has slow frames. The cold guest also logged a 65 ms outlier. See TEST_EVIDENCE.md for the measured intervals
and exact scope. These local sessions cannot establish public network
interoperability or independent-machine combat.

The desktop Map Sharing screen retained choices on return from MCC
Downloads. Confirmed deletion left unrelated files intact. Private
Workshop updates preserve the playable install while stopped and
recover at both directory-swap interruption points in loopback tests.
Authenticated Steam acquisition, remote joins and promotion remain
open. Installed edd7a52e7a stays distinct from private results.
Spark 993b847c verified both CE tracing modes on that installation.

### Historical Windows batch

Private 3cd8a16dda verified the compiled catalog and rendered Pinned view
through a token refresh. Its zero-enemy Alpha Site result was superseded
by aeef0b5aea with the corrected ODST companion (TEST_EVIDENCE.md,
Alpha Site insertion 5, start 11, BSP 2, eight spare lives, 13 enemies
in four squads at tick 494). Full natural clears and online play remain
unverified. Manual pin controls and revised launcher prompts still need
a check.

### Windows verification cadence

Group related runtime changes before building. Use focused tests and
syntax checks while iterating. Prefer incremental Ninja and one shared
acceptance session per feature batch. Build earlier for architecture,
compatibility or regression risk. The edd7a52e7a baseline was six Win64
links in 24 hours. Target roughly two per comparable active window.
Track elapsed time and job peaks in QA output and record release batches
with unresolved verification work. No quota blocks needed builds.
Run `python tools/forerunner_build.py --link-stats` on Windows to read
the 24 hours ending at the last retained Win64 link. Compare distinct
last_link_tick values. Log compaction can remove old records. This counts
executable links only. Record packaging and promotion separately.
The guard-only change requires no runtime rebuild or package replacement.

Pending are remote CE joins and real Workshop download recovery,
Ark Halo 2 and 3 remote joins, Sierra 117 recovery and mission progression.
Keep these distinct from the accepted opening and parser checks. See
[measured resource and release evidence](TEST_EVIDENCE.md).

Product Completion V3 and the [persistent acceptance goal](docs/forerunner/PERSISTENT_ACCEPTANCE_GOAL.md) preserve the original Master Engineering Prompts #04–#28. The checkpoints below retain their requirements and verified scope. Advance campaign and co-op, Forge, Firefight, Zombie Survival, graphics and VR, Machinima and Theater, platform support, and Spark creator workflows alongside regional gameplay. Accept and deliver each track on its own working user flow. Use the [test evidence](TEST_EVIDENCE.md) for the latest proven behavior.

Creator direction applies across the ledger. Use Spark-authored Halo tags,
scripts and mode receipts as inputs. Keep flagship maps as editable regression
examples. The existing Spark contract records bindings and limits. Mission
text and shared feature admission passed focused runtime tests. Editor export
and live two-peer mission text remain open. Win64 accepts distinct custom IDs via mode.identity.v1 with a native
runtimeMode. Compile conditions, events and actions into native HaloScript.
Conquest ownership, ticket and per-team progress outputs are available.
Optional host bindings add Conquest ticket awards, Infection rescue and
last-human status, hostile AI biped credit in standard Slayer, and co-op
Runtime Waves generator defense, hold and phase signals. See the
[authoring contract](SPARK_INTEGRATION_CONTRACT.md#composing-native-gameplay-objectives-on-pc).
Native logic tests cover the transitions. Two-peer play on maps with
these new bindings, including authored Conquest, remains open.

Use [current PC playtest selection](SPARK_INTEGRATION_CONTRACT.md#current-pc-playtest-selection)
for new exports. The [private Windows handoff](SPARK_INTEGRATION_CONTRACT.md#private-runtime-handoff-for-windows-x64)
records historical tests on 061c08b43e. Those tests verified
MCC13 desktop loads on three renderers, CE609 hub admission, two-client
dedicated Slayer and CE cooperative entry on one machine. Keep checkpoint
recovery, authenticated restart, regional pacing, linked editor operations,
GPU bake provenance and physical VR open. No release promotion.

## PC compatibility and profile checkpoint

Delta Profile → Privacy → Friends → My Game on My Page controls profile-page game visibility. The service owns the value. Local tests cover parsing, partial replies, request encoding and rejection of invalid selections. Authenticated save and reread remain open.

The CE model converter now repairs invalid strip references in memory. A native C fixture covers leading and consecutive invalid references across read windows, intact strips, missing vertices and truncated data. A visual comparison on a historically affected map remains open. Neither check qualifies gameplay, rendering performance or multiplayer acceptance.

## MegaWorld 1.0 scope

The owner approved the 19 original Halo CE multiplayer maps as the complete
MegaWorld 1.0 world. Keep adjacent environments blended, space maps overhead
and enclosed maps underground. Use short native land bridges, caves and
tunnels with reliable two-way infantry, occupied vehicle and aircraft routes.
Finish Extraction, randomized native AI encounters, loot and faction bases
inside that footprint. Preserve existing MegaWorld campaign integration work
and defer further campaign map integration and all additional regions until
after 1.0. Standalone campaign and Black Echo retain their own acceptance work.

## Current integration evidence

**Windows freeze.** [Installed PC payload](TEST_EVIDENCE.md#installed-pc-payload)
records the two executable names and the only installed MCC pairs.
Evidence below applies to the named builds and routes. Local peers share
one computer. Independent hardware and authorized accounts are external
acceptance. Physical testing and further Halo 2 and Stubbs work are
owner-deferred. Preserve upstream-dependent LT2 work without claiming parity.

[Ordered MCC co-op](TEST_EVIDENCE.md#ordered-mcc-co-op-travel-from-a-fresh-install) passed two local chapters from cold profiles on f06af41847. Last-chapter replay, larger groups and separate devices remain open.

[Windows b501bfd647](TEST_EVIDENCE.md#pc-grip-steering-b501bfd647) adds
optional two-grip steering and confirms the installed regional guest walk.
Physical steering and binocular vehicle acceptance remain open.


**Windows PC 92986d2dce.** [Regional gameplay evidence](TEST_EVIDENCE.md#regional-positions-92986d2dce)
covers opt-in Delta distant coordinates, old-client fallback and same-region
reunion on the private Death Island route. Position reporting does not give
clients a foreign unit or authority over it. Animated distant players, shots
across regions, the 128-player workload and cold-frame consistency remain open.
All other scope remains as recorded below.


**PC release decision, 2026-12-13.** Installed 2fececc3 after three rendered native checks. The
[installed identity and regression record](TEST_EVIDENCE.md#pc-latest-2fececc3)
and [export launcher](SPARK_INTEGRATION_CONTRACT.md#current-pc-playtest-selection)
supersede prior launcher and selection notes. The ten capability rows below
remain scoped to their recorded builds. Historical checkpoints do not
certify the integrated runtime. The [73786afdee build and LAN review](TEST_EVIDENCE.md#pc-candidate-and-retained-regional-reunion-2026-12-13)
include a successful native build with the browser changes, installed
pair preflight and 15 eventual pedestrian reunions on earlier binaries.
One early sample lacked the remote body. Immediate visibility, combat
and current candidate gameplay remain open.
The guarded update and [installed scripted LAN session](TEST_EVIDENCE.md#pc-installed-peer-comparison-1ce51ec9c)
passed. Private export launch still needs ordinary gameplay.
The PC release gate includes frame stability, distant peer reunion,
settlement, campaign completion, creator-authored rules and editor round
trips. Keep the [external checks](KNOWN_LIMITATIONS.md#owner-verification)
separate from unfinished implementation.

PC integrated pacing and stability (TEST_EVIDENCE.md, 2026-12-13) measured
11 live regional transfers per run. Cold Vulkan crossing remains open at
92.43 ms installed vs 109.39 ms with 64 MiB preparation. Keep preparation
opt-in. Spark 8b21e2c9 single-page Longest matched on D3D11 and Vulkan.
Spark confirmed both Prisoner pages on three renderers with 84d7afae.
[Current guest traversal](TEST_EVIDENCE.md#pc-regional-guest-traversal-2fececc3)
verified 17 transfers and eight sampled reunions. Sustained visual continuity,
host cold latency, combat and final release acceptance remain open.

[Win64 998a0448f7](SPARK_INTEGRATION_CONTRACT.md#win64-creator-handoff-998a0448f7)
is a historical reference. See measured receipt verification, native
script checks, Live Link diagnostics, camera discovery and two-peer
D3D11 residency. Distant entity readback and reunion remain open.

[PC checks on 23e755228 and fc2af9b1a](SPARK_INTEGRATION_CONTRACT.md#pc-regional-inventory-and-gpu-lighting-checks)
supersede the earlier installed identity and single-page GPU status.
CE Longest matched the compiled GPU lightmap on three PC renderers.
Indoor brightness review, multiple pages and regional lighting remain open.
Stationary two-peer HQ residency and a focused inventory reunion regression
passed. Live reunion and sustained traversal remain separate gates.

**Early MCC admission.** Private Win64
`98063d5bb5636fce03c36c944689ecc7c761044770d6dab7b305ae802f5a9142`
deferred the lobby broadcast before attaching identity. On c0837526 /
3ebc17a6, `private-spark-1b8azc3a` admitted the guest before map validation
completed, sent settings after validation and reached both faction HQs.
At tick 450 the host held 0x801 and guest held 0x800. Same-PC only.
The distant host had no unit on the guest. Reunion remains open.

**Private runtime handoff.** [Windows64 workflow and receipts](SPARK_INTEGRATION_CONTRACT.md#private-spark-export-checks-on-windows64)
on 27f2119b cover the same 22 decoded HQ pages on three renderers and
same-PC LAN faction admission after lobby setup. Early join, distant
unit state, a new Spark GPU bake, sustained crossings and complete
multiplayer progression remain open. Preserve the earlier evidence below.

**Creator discovery and session admission (private Windows64).**
[Authoring contract](SPARK_INTEGRATION_CONTRACT.md#discovering-creator-controls-in-a-windows64-development-build)
exposes 373 HaloScript entries, 21 scoped requirements and 562 settings
(53 with choices) on development executable
`a58f915f8d21dade568355d2b83fb201c4f046155fc40b18518bdb6c95196110`.
18 discovery and preflight tests passed. That build predates custom stores.
[The development store implementation](SPARK_INTEGRATION_CONTRACT.md#faction-supply)
passed native order and validation tests. Live Spark-authored store delivery
to a guest remains open. On c0837526 / 3ebc17a6, menu Extraction in
`playtest-data/private-spark/c0837526cf79-3ebc17a64c9e-a58f915f8d21/private-spark-9rz_he48`
gave both local players faction HQ guidance, held mask 0x801 at tick 150
and retained full vitals at tick 330. Separate loopback host and guest
loaded the same 11,825 tags under Slayer. These are opening and load
checks only. Networked Extraction progression and cross-mode composition
remain open.

The [feature limits](KNOWN_LIMITATIONS.md#unfinished-acceptance-requirements)
and [owner checks](KNOWN_LIMITATIONS.md#owner-verification) remain the release
gates. The rows below reconcile the current branches of evidence with the
historical milestones retained in this ledger.

| Requirement | Verified scope and remaining gate |
| --- | --- |
| Classic fidelity, effects, audio and physics | Stock Timberland mip fidelity, the tested Spartan reflection pose, Ice Fields relights on their exact caches, stock positional audio and optional Elite ragdolls have native receipts. Restored Zombie terrain and directional lightmaps need their respective reference and authored fixture. Wider material, audio and custom rig parity and sustained pacing remain open. |
| Independent BSP residency and synchronized combat | Ice Fields and Death Island have exact foot and occupied vehicle receipts with another peer resident in BSP 0. Native regional actors, weapon damage, vehicles and retained equipment work on the pinned routes. The compact cache still needs its own two-way traversal and simultaneous populated-region coverage, including projectiles, animation and environmental ownership. Spark corrected the lower Carousel deck winding in 0f9b339a. Verify occupied gameplay on that exact cache. |
| Adjacent BSP frame pacing | [Remote aircraft BSP preparation](TEST_EVIDENCE.md#remote-aircraft-bsp-preparation-during-private-extraction-startup) improved the startup simulation tick from 153 to 17.9 ms on c0837526. Crossing acceptance remains separate. On Death Island 504a21e4, upload staging overflow drove the Vulkan pre-submit hitch. Reusing the native fence-owned staging buffers lowered matched first-crossing pre-submit time from 86.0 to 33.1 ms and the worst frame from 146.18 to 92.67 ms. The later 107.4 ms crossing still included 475 cold Vulkan allocations (118.17 MiB, 38.2 ms), overlapping texture and geometry creation. A later [Vulkan geometry comparison](TEST_EVIDENCE.md#vulkan-cached-geometry-at-the-death-island-seam) at a different approach reduced cold device allocations from 498 to 280 and the cold frame from 128.57 to 101.30 ms. Warm replay worsened from 20.48 to 35.92 ms. CPU rendering, cold texture allocation and consistent pacing remain open. Keep this separate from the Ice Fields host simulation spike and full compact-world acceptance. [Matched-route evidence](TEST_EVIDENCE.md#vulkan-staging-allocations-at-the-death-island-seam). |
| Geometry pressure and HUD continuity | The bgfx overflow path and native interface reserve passed a 1,500-tick MegaWorld replay. Normal Vulkan gameplay in that replay used no overflow and stayed below 25 ms after warm-up. That older constrained run dropped world draws. After 6a0be871a4, [stock B30](TEST_EVIDENCE.md#silent-cartographer-geometry-pressure) recorded zero geometry drops under pressure on D3D11 and Vulkan. The populated custom match remains unverified. Full connected-world flicker and remaining simulation hitches stay open. [Native evidence](TEST_EVIDENCE.md#megaworld-geometry-pressure-and-hud-submissions). |
| Campaign, checkpoints and recovery | Stock Silent Cartographer proves letterbox, cameras, dialogue and LAN checkpoint recovery. Black Echo 85ece60a proves insertion and post-recovery objective replay to the facility. Clean completion, the guest animation and the named successor remain open. |
| Extraction | The exact private integrated 19-map pair c0837526 / 3ebc17a6 passed normal menu identity, safe faction starts, the two mounted consoles, mission selection, starter-kit banking and unarmed deployment for both factions. Covenant boarded Spirit seat 1 and reached a grounded field stop with a disembark prompt. Ordinary UNSC travel to the Pelican, both complete loops on that pair and airborne transfers remain open. Earlier UNSC settlement and Covenant bank, gear reissue and second boarding stand on their pinned fixtures. Four-weapon loadouts and the host/guest Field Kit pass focused checks. Optional paid HQ insertion passed two native logic cycles per faction with simulated transfers. On private mode 312520ac, [Spirit](TEST_EVIDENCE.md#paid-spirit-outbound-trip-through-the-native-terminal) charged 15 and [Pelican](TEST_EVIDENCE.md#regional-passenger-egress-and-west-ridge-flight) charged 37 on arrival. [Loose ammunition](TEST_EVIDENCE.md#extraction-hq-loose-ammunition) passed bank, recovery and reissue in the host harness. Live reserve switching, networked ammo recovery, paid return settlement and authenticated restart remain unverified. [Exact Spark handoff](SPARK_INTEGRATION_CONTRACT.md#current-19-map-owner-playtest-handoff). |
| Zombie Apocalypse and Firefight | The installed original-restored 941c55ae cache passed two-peer movement, damage, deaths and living dismounts on the current Win64 candidate. Demo grouping, targeting and barricade fidelity remain open. Preserve the bounded Enhanced 4f916e2b cooperative loop. Firefight proves authored waves and stock B40 runtime waves through 12 enemies with scoring, resupply and outcomes. [Stock C20](TEST_EVIDENCE.md#the-library-native-runtime-firefight-and-desktop-test-pacing) verified two solo Flood waves, victory and restart. Blocked spawn retry has harness coverage. Firefight on stock B40 also passed fresh active-wave join, same-profile reconnect, wave clear and resupply on one PC. Larger groups and independent computers remain open. |
| Forge, Machinima and Spark | Win64 522de775b supports [custom receipt IDs](SPARK_INTEGRATION_CONTRACT.md#custom-mode-identities-on-win64) over native gameplay. Pat.Squad-Operations reached the hub on c0837526. The Spark exporter, changed rule execution and two-peer acceptance remain open. Native LAN Forge HMV placement, guest edits and restore passed on the recorded fixtures. Native Camera Review crosses regions. [Spark source](TEST_EVIDENCE.md#native-machinima-recording-to-spark-regional-timeline) imported both regional cuts and preserved them across seek and trim. [Blood Gulch](TEST_EVIDENCE.md#blood-gulch-weapon-drop-seek-and-private-export-on-windows-cb2440b411) verified historical weapon drop, seek and export. Installed editor round trip, live peer editing and full historical playback remain open. Win64 [Spark export checks](SPARK_INTEGRATION_CONTRACT.md#private-spark-export-checks-on-windows64) now reuse native receipt admission. The private launcher passed ordinary menu load through HQ on c0837526 / 3ebc17a6 with e91f4131. New exports can use the same executable. Editor invocation and complete mission acceptance remain separate. |
| Advanced character and OpenXR interaction | Stock static holsters, native ally exchange and optional ragdolls have bounded acceptance. Extended occupied-seat transfer needs a compatible authored seat and ejection fixture. Opt-in VR dual wielding has [guest sidearm reload and fire evidence](TEST_EVIDENCE.md#guest-sidearm-manual-reload-through-empty-and-next-shot). The OpenXR hand, reload and opt-in melee work has automated coverage. Physical Vive locomotion and aim have bounded evidence. Tracked scope and controller grenade pose paths exist in vr_render.c. Physical alignment remains unverified. Physical regrip, reload and vehicle controls and sustained mixed-peer pacing need hardware acceptance. |
| Dedicated play, persistence and compatibility | Windows and Linux WSL2 have native map admission and same-computer session recovery evidence, including direct-IP restart into a continuing match. Stock and Spark caches retain their native format and resource checks. Two-profile authenticated objective and inventory restart, independent computers and community-server coverage remain open. |

## Win64 owner review checkpoint

Optimized local source 608c71f700 stages the asset-free portable owner review
ZIP under build/v3-final-acceptance/final. Package startup, configuration
retention, Spark discovery, stock Classic rendering and a private CE map
download and match passed. The packaged OpenRemix provider composited traced
Chill Out. The campaign opening and exterior passed on the immediately
preceding optimized build. The co-op admission fix for paired faction Deploy
controls passes the Extraction harness; its exact authored solo-cache
gameplay remains open.

Spark Share ZIP delivery of MCC Blood Gulch 1b712ba7 preserved the cache.
Native admission still refuses it with the installed standard MCC sounds
bank 81658a8d. The current candidate now reports the missing resource in
the host's active setup flow. Two peers then played a deliberately
selected stock Derelict match in the same LAN session. The contract
retains the matching-resource gate. Restored MCC validation tests cover
cancelled work and changed files in both execution modes.

The compact world still needs the authored vehicle-clearance repairs and
native regional AI placements. The combined UNSC live-patrol loop and the
occupied Spirit departure, touchdown and banking remain open. Preserve the
verified original and Enhanced Zombie Apocalypse rounds and the bounded
Firefight configuration. The [capability limits](KNOWN_LIMITATIONS.md#unfinished-acceptance-requirements)
carry the remaining rendering, physics, animation, hardware VR, multiplayer
recovery, campaign transitions, Forge and platform gates into owner review.
The [candidate evidence](TEST_EVIDENCE.md#product-completion-v3-win64-owner-review)
pins exact scopes and resource measurements. Latest and Previous retain
their verified hashes. Final promotion remains pending.

The newer asset-free Win64 owner-review archive in
`build/v3-final-acceptance/integrated-81cce382` contains the exact
`81cce382` runtime used for the Spirit replay and private Alpine LAN.
The archive passed member verification, fresh isolated startup and
Spark discovery. It preserves the previous owner-review artifact.
[New review evidence](TEST_EVIDENCE.md#integrated-win64-owner-review-and-alpine-lan).

Win64 `ab8f7f73ea` is staged as a separate asset-free
[owner-review ZIP](TEST_EVIDENCE.md#openxr-physical-crouch-and-win64-owner-review).
It contains the dedicated CE lobby fix and the opt-in GoatH1 physical
crouch adaptation. The unpacked candidate passed stock and MegaWorld
preview play, settings retention and Spark discovery. A30 desktop co-op
passed with the new setting enabled. See the consolidated
[owner checks](KNOWN_LIMITATIONS.md#owner-verification) for hardware,
integrated authored play and external acceptance. The previous review
ZIP, Latest and Previous retain their protected hashes.

## Linux64 managed package

The Debian 11 build now accepts the physical checkout path with spaces.
The asset-free managed Classic archive passes the glibc 2.31 gate, fresh
installation, settings retention through replacement and rollback, and
Spark discovery. Its mixed Windows/WSL2 dedicated run passed exact CE
map admission, gameplay and a Windows restart into the continuing match.
[Exact package and receipts](TEST_EVIDENCE.md#managed-portable-linux64-package).
The full portable candidate also passed stock Bink playback, software
Vulkan with the existing test override, and normal OpenGL fallback.
[Full package evidence](TEST_EVIDENCE.md#full-portable-linux64-with-bgfx-and-ffmpeg).
The existing Win64 owner-review archives stay sealed. See the
[owner checks](KNOWN_LIMITATIONS.md#owner-verification) for remaining
physical hardware and external installation verification.

## Flagship acceptance

MegaWorld Extraction and original Zombie Apocalypse are the primary Spark
authoring and Forerunner multiplayer acceptance experiences. Keep Relay Foundry
and other isolated maps as regression fixtures. The original master directives
remain in scope.

- MegaWorld Extraction needs an authored combined handoff with reliable
  passenger recall, occupied return and banking for both factions. Aircraft
  transport is partially implemented for the flagship. Spark's private Airlift
  Operation `c9081b58` started the authored UNSC squad operation and passed
  normal Pelican deployment, boarding, insertion and field exit in private LAN.
  Passenger Hold `38674660` verified the grounded stop on the empty Pelican
  and an occupied Spirit insertion, recall and return flight. The Spirit
  stopped outside its home volume and retained the passenger's unbanked gear.
  A matched replay verified the south-rim route from a second spawn and
  found a Spirit departure obstruction before the home approach. Spark
  needs an occupied route with verified scenery clearance before the final
  home approach can be retested. Passenger-only `73baf6b0` verified
  occupied Pelican evacuation, durable local banking and recovered-gear
  redeployment after a LAN process restart. A private native-wait derivative
  verified synchronized remote boarding, a single UNSC session bank and
  same-match reinsertion with the reissued rifle.
  The unchanged combined map accepted the recall call at full health
  while the empty Pelican stalled on home command 5. A combined derivative
  using the native wait cleared that leg. Spark needs the wait in the
  combined export and a repeat of the field-to-pickup flow with patrols.
  The same-faction match-end fix passed a private two-UNSC run on the
  passenger derivative with an occupied return, one bank per player and
  both gear reissues. The Pelican drifted 1.615 units past the authored
  north pad edge after that bank and stayed locked for the second flight.
  Combined live-patrol banking, stable Pelican reboarding, Spirit
  clearance and settlement, and authenticated guest persistence remain open.
  Spark's northern-start revision f87024bb reached Deploy, insertion and
  recall through ordinary LAN controls. Gear interaction remains open.
  The Spirit south-pad revision f5dd39a9 passed occupied touchdown,
  one bank and disembark with the Covenant host in private LAN.
  The hull traced opposing BSP faces and a snow boulder during the
  slow p0 departure. The older persistent guest stall at
  (1330.580, 558.396, -10.904), guest seat authority and repeatability
  of the p5 approach remain open. The unchanged south-pad cache reached
  occupied seat-2 return on Win64 `81cce382`, then held grounded near
  (1327.567, 560.943, -11.424) through tick 13140. No bank or reward
  was issued. The revised authored route needs occupied hull clearance
  from that pickup before testing banking and redeployment again. Keep
  the pad and native banking criteria.
  [Repeat return evidence](TEST_EVIDENCE.md#repeat-occupied-spirit-return-from-native-seat-2).
  Spark's boulder correction `43877414` verified seat-2 occupied return,
  native southern-pad settlement, one host bank and disembark in private
  LAN. Home command 2 advanced after 54 seconds with remaining BSP
  contacts. Repeat occupied flights, guest-rider acceptance and same-match
  redeployment remain open. Spark has the recall pine and exit approach
  measurements. [Corrected cache evidence](TEST_EVIDENCE.md#boulder-corrected-spirit-occupied-return-and-bank).
  Spark `9ee424c3` found supported floor on the east doorway jog to upper
  Deploy on the same cache. A second occupied run banked and exited the
  southern apron, then stopped before the jog at (1321.689, 576.599,
  -15.037). Spark measured a 53.7% approach grade on BSP 11 face 2890.
  Gear reissue and second boarding remain open. The Ice Fields exact pair
  now verifies ordinary UNSC Deploy and regional vehicle issue. The draw
  placed row 165 and the Spartan stayed in BSP 0. Warthog row 164 boarding
  and both occupied crossings remain open.
  Spark's c202d3fe tunnel bake subsequently passed the Classic OpenGL
  matched interior and controlled two-way Ice Fields foot seam with a
  second LAN peer in BSP 0. Regenerated b2b5adf2 / 375464e6 passed
  matched and first-person D3D11 and Vulkan views and the two-way
  foot seam. Deploy drew 170 and 174 there. Private 02bf8568 / 722273a7
  then verified Spartan seat 0 and four occupied upper-route transfers.
  The last required backing off an end wall. Private 1031ad4e /
  2a32e762 then passed forward switch 20 and continued onto open ice.
  The separate lower Carousel ramp remains open.
  [Relight and foot evidence](TEST_EVIDENCE.md#ice-fields-baked-tunnel-and-two-native-foot-crossings).
  [Exact handoffs](SPARK_INTEGRATION_CONTRACT.md#boulder-corrected-spirit-return-receipt).
  The combined live-patrol operation still needs a usable pickup route and
  occupied return. See the Spark contract for map-specific gates.
- Zombie Apocalypse retains original map behavior as the target. Compare the
  owned Demo with the shipped map before changing gameplay. Preserve the working
  carrier spawning and multiplayer AI exchange.

- **Death Island vehicle traversal.** The private placement derivative
  `abc29c35` completed a two-peer Warthog round trip through
  BSP 0→3→4→3→0 on Win64 `ad6960b2`. The host stayed in BSP 0 and the
  guest held the same driver seat with full health and shields. The
  existing Spark contract records raised overlap surfaces at both mouths.
  Spark's latest apron survey measured a 27% stock-edge cross slope
  against the 25% vehicle-grade limit. Full-width clearance still needs
  an authored landing. The full compact world and the Ice
  Fields–Carousel Warthog route remain separate gates.
  The earlier d0c4c13b route passed the solo Ghost round trip from Ice
  Fields through Carousel and back. Spark's 36d29660 Ice Fields correction
  passed local foot travel both ways. A two-peer diagnosis on the exact
  cache found a host assertion in AI firing-position sight testing. The
  BSP-aware fix passed the 11→10→11 LAN foot loop on a controlled hub-start
  copy with the same route geometry. See [the replay](TEST_EVIDENCE.md#ice-fields-lan-foot-loop-and-regional-ai).
  Private stage 99627c1f / d2e0cb3a passed a continuous occupied Ghost
  round trip through BSP 11→10→3→10→11 via the upper Carousel landing.
  The host stayed in BSP 0. Both peers agreed the guest retained the
  same driver seat, equipment and full vitality. A separate lower-deck
  attempt overturned before the return switch. Spark `e5b2aeeb` confirmed
  a 1.700-unit loss of collision support on that line. A graded lower
  ramp and the Warthog with a legal Spartan driver remain open.
  See [the LAN readback](TEST_EVIDENCE.md#continuous-ice-fields-to-carousel-ghost-round-trip).
- **Earlier independent MegaWorld multiplayer checkpoint.** Use retained corridor caches to isolate
  engine failures. Final acceptance requires the Spark-authored compact
  hex-cluster map with underground interiors. Engine work now focuses on
  regional simulation, including encounters that keep running with the host
  and guest in different BSPs. The Win64 candidate routes gunfire and unit
  sounds through the source's resident BSP and restricts delivery to actors in
  that BSP. The candidate also places an authored encounter and its equipment in
  their owning BSP, deferring initial placement until that region is occupied and
  resident. The next native gate is encounter activation, AI reaction and
  synchronized combat while players occupy different compact-world regions.
- **Earlier MegaWorld Extraction checkpoint.** Use normal menus. Treat Black Echo as an
  operation in the compact world. Author native flight recordings in Spark
  and use existing recorded animation, hover, native seats and departure.
  Offer the verified ground preview through its exact Win64 LAN mode receipt.
  Keep authenticated multiplayer and the authored aircraft operation open.
- **Firefight Runtime Waves.** Implemented and verified on stock B40 with
  two Win64 LAN peers, Normal difficulty, and eight then twelve enemies.
  Native combat exercised score, casualties, paid respawns and resupply.
  An initial defeat returned both peers to the lobby. The rematch reset the
  round and ended in victory at 2,000 points. All 20 rematch actors agreed
  across peers for movement, damage and death. Larger waves, varied content
  and wider multiplayer acceptance remain open.
- **Enhanced Zombie Apocalypse.** Spark delivered private MCC13
  `b482f817` with two original-actor encounters. Forerunner Win64
  `f0b51b57` verified solo first-wave combat, timeout, defeat and restart.
  Two MCC LAN clients later verified both waves, the same three native
  actor deaths, Victory and team score 400 on b482f817.
  The newer original-pistol derivative 3de182c7 passed a complete round
  on two LAN peers with the same Win64. Both saw one then two mobile
  original Zombies, synchronized damage and deaths, and victory at 400
  team points. The same LAN session verified team defeat and normal host
  restart. Both earlier arenas have zero resupply placements. The
  repaired melee cue reached the final mix
  during an exact native LAN melee kill. The configured Enhanced cache
  4f916e2b / 710d7ada passed native pistol ammunition transfers, the
  original shotgun reward, both waves, team score 400, victory, team
  defeat and restart on two LAN clients. The exact configured cache
  passes the bounded two-player acceptance. Broader modes remain open.
  Keep that result scoped to the exact derivative. The original weapon-driven
  map remains its own compatibility baseline.

- **Campaign co-op recovery.** The native menu now follows Chupathingy's
  host-only actions through the stock Xbox confirmation widgets. Two LAN
  peers on Silent Cartographer verified menu ownership, checkpoint position
  and ammunition restoration, and the same-level restart lobby. The
  [capability limits](KNOWN_LIMITATIONS.md#unfinished-acceptance-requirements)
  track the open engine gates. Spark's earlier private Black Echo opening
  reached its named sequel. Retry cache `85ece60a` on Win64 `4c843826`
  passed private OpenCE guest Deploy, occupied insertion, natural LAN
  dialogue and camera cuts, Marine escort and synchronized facility
  objective. The guest used session gear while the host stayed in the
  hub. Controlled Marine loss restored the shared escort and replayed
  through the facility objective. Win64 `9d7f57ae` also passed host-only
  fresh restart and guest redeployment. Verify guest animation, natural
  loss and clean mission settlement.
  A named sequel requires its successor cache. Verify persistent
  ownership with an authenticated pair. [Black Echo evidence](TEST_EVIDENCE.md#black-echo-native-cinematic-and-retry-handoff)
  Stock Silent Cartographer also passed its natural co-op opening on
  Win64 5959ce3e after correcting the guest's letterbox transition.
  Both final mixers received all five opening dialogue cues and both
  players returned to normal movement. Win64 4c6c4191 repeated that
  opening and verified automatic checkpoint restore after both
  players died in ordinary gameplay. Both peers restored the saved
  player state and replayed the beach opening.
  [Cinematic evidence](TEST_EVIDENCE.md#silent-cartographer-co-op-cinematic).
  Authored dialogue, co-op mission transitions, combined insertion and
  objective progression retain their own acceptance gates.
- **Playable Covenant appearance.** Be Native bce7a0a3 / fc76140a passed
  two-peer OpenCE LAN with both players selecting the native Elite.
  The Yellow host and Red guest each appeared in the selected profile
  color on the other peer. Both peers agreed on their native movement,
  airborne and landing states. See [the LAN evidence](TEST_EVIDENCE.md#be-native-covenant-appearance-in-lan)
  for the Extraction scope and separate Delta profile prerequisite.

- **Earlier Survival and Firefight checkpoint.** Preserve original Zombie Apocalypse fidelity, then polish Survival and Firefight.
- **Unified runtime checkpoint.** Complete the remaining scope and preserve classic support.
- **Native Spark AI spawning.** Implemented and verified for the bounded
  CE609 authored Firefight on two Windows64 peers. Native actors, squads,
  placement, and host replication are the reuse path. Other supported-mode
  handoffs still need their own acceptance. See the existing Spark contract
  for fixed-count co-op launch settings and the exact evidence.

- **Independent engine acceptance.** OpenSauce/Chupathingy occupied-seat
  boarding is implemented upstream. Forerunner integration requires the
  reviewed CE609 LAN fixture with an occupied powered target seat, an
  authored boarding seat, and ejection and transfer keyframes. Resume it on
  that receipt. Native animation, weapon interaction and physics checks
  can advance on existing fixtures. The imported Covenant Elite passed
  the death-animation handoff, settling and local player contact on private
  Ice Fields LAN. [Evidence](TEST_EVIDENCE.md#imported-covenant-elite-ragdoll-in-lan).
  The [Spark contract](SPARK_INTEGRATION_CONTRACT.md#native-death-animations-and-ragdolls)
  records the supported authoring path and boarding handoff.
  In Be Native LAN, both peers saw a dropped rifle land and settle.
  Approaching it consumed the loose rifle once and transferred ammo to
  the host. [Native drop evidence](TEST_EVIDENCE.md#settled-weapon-pickup-in-be-native).
  The OpenCE weapon ownership guard now preserves dropped and transferred
  equipment when a replica readies another weapon.
  [Weapon-switch evidence](TEST_EVIDENCE.md#current-weapon-ownership-during-a-co-op-switch).
  The OpenCE rider-ejection policy now expires at client map teardown.
  Authored occupied-seat acceptance still requires its own fixture.
  [Map rule evidence](TEST_EVIDENCE.md#rider-ejection-after-leaving-a-client-map).
  Native allied weapon exchange is opt-in. On stock Silent Cartographer,
  the normal hold action exchanged two assault-rifle instances with a
  Marine when either peer initiated. Both local peers agreed on the
  resulting owners. A native host Needler-for-rifle trade also passed
  on both peers after an ordinary ground pickup and dropped-rifle
  settlement. [Gameplay and scope](TEST_EVIDENCE.md#native-allied-weapon-exchange).
  The wind-palette guard now checks which BSP produced the cached sample.
  Focused stale and missing palette cases passed, and stock D40 restored
  a checkpoint in another BSP on both peers.
  [Evidence](TEST_EVIDENCE.md#weather-palette-across-a-checkpoint-revert).
- **Vulkan warm-cache writes.** The compatible Chupathingy backport stopped
  replacing identical driver blobs. A matched Blood Gulch replay verified
  68 unchanged cache files and replacement of three stale entries. Cold
  pipeline stalls and sustained regional performance remain open.
- **Vulkan cold pipeline preparation.** The existing shader-key cache now
  carries pipeline recipes and submits them in bounded loading-screen
  batches. UI and Silent Cartographer include stock seeds. The released
  MegaWorld cache has a sustained private sample within BSP 0. Full
  regional load and VR timing remain open.
  [Pipeline and resource evidence](TEST_EVIDENCE.md#vulkan-cold-pipeline-preparation).
  [Exact cache and frame evidence](TEST_EVIDENCE.md#vulkan-warm-cache-writes).
- **Repeat regional crossings.** A vacated MCC simulation BSP can stay
  as preview-only in a spare existing slot. Both desktop Vulkan peers
  agreed on the occupied Death Island seam transfers. The repeat
  approach stayed below 25 ms in this run. First-crossing render and
  present spikes and the longer Ice Fields return remain open.
  [Evidence](TEST_EVIDENCE.md#short-death-island-seam-and-bounded-bsp-reuse).
- **MCC texture packing.** The OpenCE native swizzle backport passed
  byte-layout checks and matched Vulkan MegaWorld replays. The isolated
  packing comparison improved. Map readiness and regional traversal
  still have separate measured frame spikes.
  [Evidence](TEST_EVIDENCE.md#mcc-texture-packing-on-vulkan).
- **Spark-authored door.** Exact Owner Review Arena `08bf37bf`
  from the sealed preview.8 authoring workflow passed native two-peer
  trigger and collision. Both players crossed on the immediate approach
  and saw the timed closure from the far side. Broader Forge and LiveLink
  integration remain open.
  [Door evidence](TEST_EVIDENCE.md#owner-review-arena-authored-door-over-lan).
- **Native Linux64.** Existing managed build and native execution pass
  on Ubuntu WSL2. Both stock maps reached rendered two-peer play using
  Classic OpenGL and llvmpipe. The rendered comparison lacked sufficient
  samples. The same A30 co-op case passed headless on two native Linux
  processes. GPU-rendered synchronization, a portable package and a
  mixed-platform match remain open.
  [Linux evidence](TEST_EVIDENCE.md#native-linux64-classic-smoke).
- **SteamVR hardware.** Private Win64 5959ce3e submitted menu and stereo
  layers on a physical HTC Vive. Both Index controller profiles bound.
  User-operated stock Derelict verified basic on-foot movement, aiming
  and firing. The launch was opt-in with `--vr`.
  [Hardware evidence](TEST_EVIDENCE.md#steamvr-vive-and-index-native-play).
- **Stock VR interaction integration.** Stock A30 passed the automated
  mixed SteamVR and desktop LAN comparison. The native cinematic quad
  returned to stereo and both Index profiles bound. Independent support
  posing, finger fallback, HUD fit and native physical reload input pass
  focused checks. [Win64 81680685](TEST_EVIDENCE.md#openxr-heading-and-independent-grip)
  keeps a controller remap or interrupted tracking sample from issuing a
  stale action. Stock desktop A30 passed private GL and mixed Vulkan/GL
  comparisons. Full physical interaction and 90 Hz combat pacing
  remain open.
  [Mixed LAN and pacing evidence](TEST_EVIDENCE.md#stock-silent-cartographer-vr-interactions-and-mixed-lan).

Each acceptance result applies to its recorded map, build and player flow.
Carry forward the remaining gates in this ledger and the
[capability limits](KNOWN_LIMITATIONS.md#unfinished-acceptance-requirements).
Resume blocked MegaWorld and Extraction gates on new authored receipts
that address their recorded failures. Keep independent native capability
work moving when a map or upstream dependency is pending.

Latest runs Win64 `4fed274d1c`, SHA-256
`999178dd5ece3ddbe4f3caf43a98dd389a38da2afdc727466aef54fdffe092f3`,
with the installed Timberline ground preview `0b07627d` / `0e360646`.
`Previous` retains the `fcfe9d44` / `d7c07e86` ground preview. The wide-view near
plane restored clipped geometry in Chill Out. The stock Library Monitor
resumed its deferred route on both co-op peers. This build includes Chupathingy's
verified mip levels and GoatH1's verified empty encounter iterator. OpenRemix uses the previously verified
wall-safe flashlight. Stock holster placement was verified through movement
and switching in Blood Gulch.
A reach-and-draw animation and broader custom-rig coverage remain open. Classic terrain
still needs a usable original-runtime reference. Exact Ice Fields corridor
36d29660 reproduces the same black wall, floor and ceiling samples in
Classic OpenGL, D3D11 and Vulkan with BSP 10 resident. Spark `e5b2aeeb`
confirmed the existing pages and pinned the Halo Tool chart packing
failure. A partitioned chart and a new native bake are the next authored
gate for this cache. Reflection coverage remains
limited to the tested stock pose and backends. The private V3 candidate
adds authored match pools, recovery of regional drops, persistent AI and
host-side remote combat effects. The full Spark map `fd7a49fa` with receipt
`868a8adf` passed 19-region pool coverage. Win64 `8dcb0d7b` passed private LAN
deployment for both factions and native boarding and driving of the new
Hang 'Em High Ghost. The same LAN match verified that the consumed sniper
pickup did not regenerate and the driven Ghost kept its parked location
through a host-side BSP unload and reload. Full-world banking, loose drops
and wreck persistence, and synchronized kills and objective credit on the
separate two-hunt fixture, remain promotion gates.
See [test evidence](TEST_EVIDENCE.md).

### Interim ground Extraction on the existing world

Private Win64 `340e6ff22fc4f538c40ca596c9989b18d48210720a495ff395d4d4dc2b80153d`,
map `b4e78ff0076de61d9e0bfbeb5c73b438316b915c110b1bd8aaa8192a538a8856`,
and mode receipt `d607eb043aff17b5a6efa7db4951bd34a6ec4ca4bfa5842e7f76ba53332631d6`.
Normal desktop menus opened an offline host and joined through the private LAN
browser. The host maintained live players in BSP 0 and BSP 11 at once. Both
factions completed the ground loop through normal controls. UNSC recovered
and reissued the field plasma pistol; a solo instance also reissued it after
restarting with the same local profile. Covenant used the upper north bridge and
west ramp, recovered two plasma grenades at resupply, called evacuation and
banked one weapon and three plasma grenades. The next manual deployment
reissued the weapon and all three plasma grenades. LAN guest stashes are
session-only. Native evidence is retained under
`build/regional-native-trial/megaworld-guidance-b4e78ff0` in the
`settle-guest`, `durable-host`, `reopen-host` and
`covenant-field-browser` logs. The Covenant log shows bank at 13:17:21 and
redeploy at 13:18:53, with grenades and weapon restored at tick 17430.

The promoted cache fcfe9d449aed9683421e22ed80c412e74ebb05fdcb121ae988b13b3ea5e7f01f
and receipt d7c07e868df9f1158f023cc11b5fdcc025e853dd158b34ab5257cbb08a8366da
replace the existing catalog entry. The native LAN run on the preceding build
EA73ECAC verified both faction banks and the corrected Covenant west ramp.
The promoted executable then passed solo launch, two-machine private LAN
admission with the host's OpenCE preference, and a UNSC ground bank.
Evidence is retained under build/megaworld-ground-preview. Guest gear stays
session-only. Aircraft, synchronized hunts, authenticated play and the compact
world remain open. The Hang 'Em High overlap remains an authored repair.

## Historical checkpoints

### Prior V2 priorities and pinned evidence

Updated 26 November 2026. This records the previous V2 checkpoint.

1. **MegaWorld.** Latest still launches the 19-region playtest cache `9eb74c92`
   with Win64 `ce650ad3`. The separate portal cache `8699a81c` has 14 BSPs,
   1,302 starts, 975 pickups and 227 vehicles. Native Delta-disabled LAN
   proved separate host and guest occupancy and guest vehicle traversal in
   Death Island. Verify remaining synchronized regional combat and object
   persistence. The private `5936546a` successor passed the matched native
   Infinity lighting comparison and upper return into the connector.
   Spark owns the lower-shelf return geometry and the confirmed Danger
   Canyon baked lighting defect. Preserve both private candidates.
2. **MegaWorld Extraction.** Native private admission checks exist for the
   MCC13 mode receipt and authored bindings. The hub-only `faa8d78b` loaded
   in ordinary Delta-disabled multiplayer. Full admission and promotion
   require the authored aircraft, usable field controls and recorded flights,
   then native faction deployment, evacuation, banking and redeployment.
   Regional loot pools now leave aircraft-enabled players at base to board.
   The installed `fcfe9d44` and retained 19-region `fd7a49fa` maps still
   have deferred craft and no flight scripts or recordings. Full gameplay
   and release acceptance remain open. Keep `extraction.megaworld.v1` reserved.
3. **Original Zombie Apocalypse.** Preserve the installed `12649191` and
   tested Survival vehicle rules. Compare the exact original Demo
   `b38f35508188` against the installed map through native menus. Keep the
   weapon-driven carriers, mounted actors and grounded rollover ejection.
   The original map has no HaloScript or authored encounters. Enhanced
   Survival remains a separate configurable mode. Verify Evolved and Alpha
   release, both Demolishers, weapon effects, healing grenades and audio. Keep collider candidate `05a4268a`
   separate. The short Slayer comparison observed live standard-carrier
   release only on the installed baseline. Run matched carrier release and a
   full mixed-runtime Survival round before replacing the installed cache.
4. **Black Echo.** Verify both faction transport loops, including the reported
   Pelican scrape, delayed landing and failed exit. Exact legacy `d4ca73c8`
   passed Solo Covenant terminal use and Grunt selection. Physical technology
   pickup and authenticated mission completion remain open. Preserve the
   newer Elite path and the tested landing and departure evidence.
5. **Remaining V2 work.** Preserve the complete roadmap below, including
   campaign co-op, Firefight, upstream interoperability, OpenXR, Forge and
   Spark live editing. Promote only validated combinations in Latest and keep
   one Previous rollback.


Previous Black Echo checkpoint.
Spark's aligned UNSC export `40d2ce85` passed solo physical Pelican boarding,
field landing, voluntary disembarkation and the empty return to the hub.
Windows x64 recorded native ground/rest/landed at tick 5640, up.k 0.993.
The exact route, bounds and receipt are in the Spark contract. A follow-up
solo run on the aligned hash passed Marine rescue, facility combat, native
technology pickup, defense, the field terminal, recalled landing and seat 4
boarding. The longer runs completed loaded evacuation and banked the
rifle and technology in the verified native record. After the post-bank
settle, the player disembarked at tick 18330 and redeployed at the hub
terminal. Both recovered item IDs moved into the new reservation and the
technology returned to the player. The slow loaded approach, exact post-bank
restart and two-human trial remain open. The compiled map wakes its authored
mission only at startup, so Spark still needs an authored operation reset.
Separate engine fix: starting a native passenger exit
clears crew readiness immediately and readiness stays low through the exit
animation. The regression reproduced before the fix and all 88 focused
transport checks passed afterward. Flight with an exiting passenger, complete
settlement and authenticated human acceptance remain open.

Spark's Elite and four-start cache `04d9ccd1` passed offline hub terminal
use, Elite deployment, and physical Spirit boarding, flight, landing and
disembarkation with full health and shields. The authored Covenant rescue
and rally completed. The southern route cleared the facility guard in
native combat and the Elite physically collected the authored technology.
The keyboard switch equipped the plasma pistol after pickup. The tested
outer flank around the parked Spirit let the Elite damage the defender
to 72% health. The guard recovered its shields in cover and the Extraction
unlock stayed false. A disposable cache rendered the credited CMT Elite
arms with the starter plasma pistol.
Two authenticated people must play both faction routes with their own
account proof and inputs. Defense, evacuation, settlement, banking and
redeployment remain open on this candidate. See the Spark contract for
the route and asset handoff.

A spawned Windows x64 loopback guest used keyboard E to actuate the
authored switch and machine on both peers. A separate CE609 door fixture
verified closed collision, matching open animation transforms, and
physical guest traversal after opening. Both fixture receipts and the
power and spawn requirements are linked in the Spark contract. The full
reopened Spark desktop project-to-game workflow and human play remain open.

Stock Battle Creek c65ac17d on Win64 7baf22c6 passed local Forge
placement, native HMV save and confirmed restore of two different
equipment pickups together. Win64 18164cee also passed private same-PC
LAN guest rotation, move, removal, host save and restore of these pickups
past the multiplayer purge. Live Spark editing remains separate.
[LAN evidence](TEST_EVIDENCE.md#private-lan-forge-equipment-lifetime-and-guest-edits).
[Local evidence](TEST_EVIDENCE.md#local-forge-two-object-save-and-restore).

A remote Forge host can now undo an armed Warthog copy without treating
its factory weapon as an occupant. On stock Blood Gulch, one connected
guest and one late joiner received the host's Spark HMV Warthog and gun.
All three Windows x64 instances removed both objects after Undo Copy.
The 60 focused Forge checks passed, including rider, foreign weapon,
player-owned weapon and objective protection. The isolated session used
OpenCE protocol and loopback only. Evidence is in
`build/native-remote-forge-hmv/result.json`.

On the same Windows x64 build, a native Blood Gulch host moved the
imported armed Warthog about 6.7 world units. A connected guest observed
the same handle and all three positions through Move, Undo and Redo.
Spark read back the edited HMV, and a late joiner received the new
position. Evidence is in `build/native-remote-forge-transform/result.json`.
A separate run verified Rotate, Undo and Redo on the same native object
identity. Runtime yaw after the late join agreed to within 0.003 degrees.
Spark read the new 88.08-degree yaw and creator credits from the saved
HMV. Evidence is in `build/native-remote-forge-rotate/result.json`.

Windows x64 now uses BirchWood's ChupathingyCE fallback for omitted point-physics tags
(`b486040c04`). The focused lookup cleared 64 bytes instead of 131,072, while
retaining loaded-tag and invalid-index behavior. All 12 focused contrail and particle
checks passed. The native 343 Guilty Spark opening rendered rain and water splashes in
both builds at tick 330 with matching camera and player state. Frame rate was not
measured. Local receipt: `build/native-point-physics-c10/`.

Native HaloScript now widens a signed `short` to `long` using BirchWood's
ChupathingyCE fix at `64fbc42977`. Windows x64 built and 90 focused checks
passed. The baseline console refused both assignments and retained 42424.
The rebuilt runtime assigned 30000 and -32768 and read both back exactly.
The installed Invader CE and MCC script targets rejected this construct at
compile time, so a newer-tool compiled cache remains unverified here.
Evidence: `build/native-haloscript-short-long`.

Forge now saves and loads plain base-map `.hmv` placements using the original
Chupathingy codec and the existing host placement path. One Windows x64 host
saved a Pelican through Forge Tools, restarted, refused a timed placement
intact, and restored the Pelican. The LAN attempt stopped before the guest
reached the lobby. Spark QuickForge now imports, edits and exports HMV with
unsupported records retained. Chupathingy Windows nightly `7e2024d2` and
Forerunner exchanged a Warthog layout on identical Blood Gulch data.
Forerunner's native Forge menu also loaded Spark `7c31919`'s export and
spawned the moved Warthog at the edited position. Additional record types
and multiplayer special physics remain open. Evidence:
`build/native-hmv-chupa-forerunner-roundtrip` and `build/native-spark-hmv-forerunner`.

SparkLink's acknowledged placement export from Spark `cfe0a2c` now passes
native interchange on the identical Blood Gulch cache. Export SHA-256 begins
`1dab0542`. Forerunner placed the edited red-team Warthog, displayed the
revision title and Équipe Forge credit, and kept the metadata when saved.
Chupathingy nightly `7e2024d2` placed the same record with zero skipped
and reported team 0. The native receipts are in
`build/native-sparklink-1dab-forerunner` and `build/native-sparklink-1dab-chupa`.
Live runtime editing and client replication stay open.

Forge Tools displays the HMV title and creator on the host HUD and keeps
the title, author, description and date on save. **Load Saved (.HMV)**
reopens the local edit with the original import still in place. Windows
x64 and 57 focused checks passed. A native offline host loaded, saved,
restarted, reloaded and resaved a credited layout with one native Warthog.
Evidence: `build/native-forge-hmv-creator-credits-final/result.json`.

Forge Tools can redo the latest undone move or rotation with the existing
host clearance checks. Windows x64 and 18 focused cases passed. A native
single host selected a Pelican, stepped clear, rotated it, undid the turn
and redid it on the same object. Evidence: `build/native-forge-redo-validated/result.json`.
Two-client redo remains an acceptance check.

**Forge → Local Forge** uses the existing loopback-only Halo host and can
place normal HMV machine and control records from the exact base cache.
Windows x64 placed and saved a Danger Canyon holo control and a Wizard
alert-light machine, with all game UDP listeners on loopback. Both input
caches and imports retained their hashes. A Spark-exported Danger Canyon
HMV also completed import, byte-identical save, Undo Copy and Load Saved
in the native runtime. The native scenario switch fixture then passed host
Use twice on Windows x64. Its group and platform phase went 0.25 → 1 → 0
locally and on a connected loopback client. The stock Wizard light is a
continuous gear. The tested position-driven copy needed a positive powered
acceleration time. See the Spark contract for the authoring settings and
receipts. Guest Use and remote HMV device placement remain open.

Local Forge now loads version 7 Fixed and Phased properties. Windows x64
loaded a layout made by Spark's exporter on stock Blood Gulch. The fixed
Warthog stayed at z 6 while the normal and phased copies fell. Save and
process restart retained all three modes and the creator metadata. The
existing 55 Forge checks and focused phased collision checks passed.
Evidence is in `build/native-local-forge-hmv-physics/`. Windows x64 keyboard
input on Blood Gulch also passed through a Phased Warthog and stopped short
of a Fixed Warthog in separate Local Forge trials. The occupancy fix then
let the native Forge Tools rotate, undo and redo a solid boulder sharing
space with two Phased boulders. Spark's HMV reader confirmed 90°, 0°, 90°
and no changes to either Phased placement. Fourteen focused cases passed.
Receipts: `build/native-forge-physics-walking/result.json` and
`build/native-forge-phased-overlap/result.json`.

Windows x64 Local Forge now edits physics through **Change Physics** on
an unused copy. Spark read the three saved modes after native menu input
cycled one solid boulder through Fixed, Phased and Normal. A second native
trial kept the selected boulder Phased when an overlapping solid boulder
blocked the return to Normal. Windows x64 and 36 focused checks passed,
including independent HaloScript and Forge collision flags. Receipts are in
`build/native-forge-edit-physics/` and `build/native-forge-edit-physics-occupied/`.

Delta Forge hosts now load and save Fixed and Phased base-map placements.
Windows x64 replicated a Spark-authored pair to a connected guest and
late joiner and kept a legacy client outside the active layout before
spawn. Spark read both mode flags back from the host save. The existing
read-only discovery advertises `forge.hmv_host_physics.v1`. Twenty-seven focused
checks passed.

On Windows x64, a guest in a private Delta Forge session turned a
Spark-authored Fixed Warthog 90 degrees with host opt-in. Host Undo and
Redo replicated and a late joiner received the same object and pose. Spark
read the final angle and Fixed mode from the host save. The runtime advertises
`forge.guest_rotate.v1`. Evidence is in `build/native-guest-forge-rotate/result.json`.
Private Delta guests can also select, place, move, and remove eligible
objects. Windows x64 loopback verified matching placements and deletions,
late join, and Spark readback of the host's HMV. It also verified a guest
selection becoming stale after a replicated host undo, host redo, and
reloading the saved layout after restarting. Discovery advertises
`forge.guest_placements.v1`. See `build/native-guest-forge-placements/result.json`
and `build/native-guest-forge-recovery/result.json`.
Hosted Change Physics now also operates on eligible copies. Native Windows
verified host and guest edits, late joining, refusal beside a boulder,
restoring Normal after moving to clear ground, and HMV readback. See
`build/native-remote-forge-live-physics/result.json`.
Host Undo and Redo now restore the recorded mode and pose. Windows x64
verified guest edits across both peers and a late joiner, HMV readback,
and a blocked Undo that succeeded after clearance. See the Forge physics
history receipts in the Spark contract. Authenticated human play remains open.

Existing acceptance gates: A, two independent clients using verified Delta
identities extract/bank, disconnect, restart and redeploy without duplication or
loss; B, Spark's delivered CE609 Black Echo and real mission outcomes; C, actual
UNSC/Covenant selection, compatible equipment/allegiances/objectives, Pelican/
Spirit insertion, physical boarding/departure, fly-out, recovered gear/casualties
and next deployment; D, independent six-member squads, separate outcomes and
opposing PvPvE, then connected MegaWorld/larger targets. The regression fixture
is not the finished mission. The owner authorizes Chupathingy's existing Delta
account/Steam setup for testing. The original account and the owner's confirmed
ForerunnerTest account now authenticate as distinct, bound players in private
native sessions. Original identity files remain unchanged; credentials and new
device recovery material stay in owner-only ignored storage.

A single Use press opens the in-game gear panel at the native Loadout terminal
for a single local player. The panel lists banked weapons, ammunition and
grenades, shows credits, supports bulk and single-item deposits and withdrawals, assigns the
two deployment slots, and confirms sales. Ordinary controls in Be Native
verified deposit, secondary assignment, withdrawal and one confirmed sale.
The host-owned gear record remains authoritative. Online guests and
split-screen players open the equivalent per-player HUD workflow with one Use.
Both interfaces can launch a run with the selected loadout or keep the stash
banked. Regional multiplayer maps lacking dedicated loadout controls use the
faction terminal in each base. The Report tab also shows the last outcome and
current-session recovered or lost gear and combat totals. The HUD workflow
opens the same report from the gear-bank summary. After an authored objective
reward settles, the first ordinary bank visit opens Report on both interfaces.
The receipt shows the actual credits gained, distinguishes session gear and
survives the squad readiness reset. Deploy starts another run. The receipt
does not issue rewards. Authored Deploy controls and field calls remain
available at their existing locations.

The faction debrief now presents the same private report on foot at the
returning owner's base. Regional maps with only the gear bank direct
that owner to the existing Report action. Normal private LAN on the
retained ground cache passed Deploy, ground call, one bank, report
read and redeployment. Current MegaWorld admitted both peers and accepted UNSC Deploy.
The installed MegaWorld passed UNSC insertion and field exit. Its
authored stage 2 marker still leads to the locked evacuation call.
Spark's private 5b08b14d / 492521c5 candidate directs the squad to
Resupply and passed a complete guest UNSC operation through combat,
recall, occupied return, one session bank, report and gear reissue.
The clean replay drew regional patrol row 4, which shared starts
with authored objective row 6. Spark's combined 9772d4b5 / 7c90faf5
separates the patrol and narrows the UNSC insertion trigger. On this
candidate, the UNSC pair appeared after the Pelican landed and the
guest exited normally. The tested Covenant lower-court Bank and
Supply Store now open. The first host spawn died before deploying
in the court occupied by both vacant Squad 02 bots. After respawn,
native Deploy started the Squad 02 operation and removed its bots.
Occupied Spirit seat 2 insertion opened the field objective and
normal exit. Combat ended in a verified loss with the authored abort
and Report Ready. Spark's 9ac3ef89 / 68c2922f follow-up relocates only the vacant
Squad 02 patrol. On that exact pair the Covenant host used the
selector to claim and vacate Squad 02, opened the Gear Bank and
Supply Store with the rival patrol active, and used Deploy. After
field loss, the owner read the loss debrief and the same player began
operation 2, boarded seat 4 and flew a second occupied insertion after
the empty Spirit returned. Two later seat 2 runs cleared both
defenders and passed Squad 02 readiness and activation. One recall
stayed near home. The other stopped at command 3 against BSP 11
faces 362, 514, 3461 and a small pine. On the later private
[bc16a94d recall correction](SPARK_INTEGRATION_CONTRACT.md#covenant-recall-same-player-settlement-and-second-insertion),
the Covenant host passed seat 1 evacuation, one settlement, hub exit,
gear reissue and second boarding. Repeat insertion stalled at deploy
command 7 with hull contacts. Remote authenticated restart remains open.
[Exact contacts](TEST_EVIDENCE.md#squad-02-field-objective-and-recall). Earlier 5b08b14d western-route boarding and
field recall are confirmed. That recalled Spirit remained about
8.3 units above the player with no legal seat offer.

Native Linux64 direct-IP guest restart and same-profile rejoin passed
in the same WSL2 stock round with online play disabled. An unsigned
remote Extraction guest still gets a session-only stash. Durable
remote Extraction persistence, a second occupied insertion and
independent-computer verification remain open.
[Post-run evidence](TEST_EVIDENCE.md#extraction-post-run-report-and-ground-redeployment).
[Complete flight evidence](TEST_EVIDENCE.md#timberline-same-session-evacuation-and-gear-reissue).

Spark's dde3710e / 47d65936 supply-flight cache already verified native
overshield, Warthog and rocket launcher delivery into the owning faction's
cargo BSP. Each confirmed release charged the seeded buyer once. The
UNSC cancellation kept the wallet unchanged. Keep this acceptance scoped to
the tested private LAN flows.
[Supply evidence](TEST_EVIDENCE.md#extraction-supply-store-on-the-megaworld-aircraft-handoff).

Managed aircraft deployment checks recovery space while players can still use
the loadout terminal. It counts only the saved weapons selected for the run,
leaving room for all four native weapon slots. Windows64 and 112 focused checks
passed, including discard and a four-weapon return at exact capacity. Two
verified Delta clients with seeded 30-item test stashes confirmed that keeping
the stash untouched refused deployment without a write. Normal Use reserved
a compatible pair for one player and left the other record intact. Native
evidence: build/native-delta-transport-stash-space-native/result.json.

Managed pickup detours (17 November): a completed Extraction call survives an
approach outside the landing zone. The empty craft returns when its last
valid caller is gone. Windows64, native CE609 compilation and 83 focused
checks passed. Two authenticated clients verified an actual guest detour,
a disconnect before evacuation boarding, a saved loss with zero gear,
and a new departure with the same aircraft. Evidence:
build/native-delta-managed-pickup-detour-verified/result.json.

Abandoned dropship return (17 November): after actual field boarding, the same
living aircraft can rearm at the hub if its crew is lost or disconnects. An
outstanding connected loss still waits for settlement. Windows64, final CE609
HaloScript/map compilation and 87 focused checks passed. Two authenticated
clients verified a guest disconnect after takeoff, an abort callback with no
bank, and the same Pelican boarding and flying its next passenger. The
isolated loss record had zero items and no escrow. Evidence:
build/native-delta-pelican-aborted-after-boarding/result.json and loss-readback.json.

Two-client Pelican banking (17 November, cd022000f2): both authenticated players
deployed, boarded for insertion, disembarked, completed their call countdowns,
and physically boarded for evacuation. Both received native successful bank
notices for two stash items and the authored release fired once. Existing
synchronization comparison found zero divergences in 289 seconds. After both
banks, the observer stopped on the one-second landing sample before it recorded
hub disembarkation or read the raw saves. Restart and redeploy remain open on
this run. Evidence: build/native-delta-transport-two-banks-current/bank-and-sync.json.

Dropship pilot reservation (17 November): managed transports reserve native
driver seats for the authored pilot. A player cannot take or evict that seat
or use it for boarding and gear recovery. Windows64 and 89 focused checks
passed. Two authenticated Windows clients observed passenger boarding. The
authored Marine occupied P-driver while parked, with the player aboard, and
after insertion and disembarkation. The pilot also reached the field pickup.
The scripted foot approach stopped at (72.472, -124.673, .825) before
evacuation boarding. Return banking for this run remains unverified.
Evidence: build/native-delta-pilot-seat-roundtrip-native/result.json.

Dropship banking on disconnect (17 November): the host remembers a durable
bank for its actual landed aircraft until connected crewmates settle. Completed
escrow on disconnect follows the same receipt path. Windows64 and 82 focused
checks passed, then 12 callback checks passed on the final build with the
current-aircraft identity guard. Two authenticated native clients confirmed
boarding, pilot-driven insertion, landing and disembarkation on the final build.
The scripted input route missed the call control; native return banking for
this patch was not reached. The earlier smoke reached countdown and recall,
then stopped on a console observer. Evidence: build/native-delta-banked-arrival-telemetry/
result.json and build/native-delta-banked-arrival-release-verified/result.json.

Dropship seat admission (17 November): aircraft with an authored crew-readiness
group require a confirmed deployment at the hub and a completed extraction
countdown and squad objectives at the field landing zone. A matching landed
group also requires the native landing check. Windows64 and 86 focused
Extraction checks passed. Two verified Windows clients used the same Pelican
entrance: the undeployed player was refused, and both peers observed the
deployed player board seat 4. Evidence:
build/native-delta-transport-phase-admission/result.json. The field gate was
checked in the focused harness. Full Spark Black Echo remains pending.

PvPvE kill credit (17 November): native scoring resolves the actual
attacker's team and accepts recent damage from the start of play. An AI or
environmental finish can credit a hostile player while an authored ally remains
ineligible. Windows64 and 28 focused checks passed. Two verified Windows clients
saw the casualty after a controlled hit and ownerless native finish. The host
awarded one kill with the fixture alliance removed and zero in the allied run.
Evidence: build/native-delta-rival-finish-credit-verified/result.json and
build/native-delta-rival-finish-credit-trace/result.json. The normal-input shots
earlier in the check did not confirm damage. Temporary tracing was removed.

Extraction squad reconnect (17 November): Deploy restores the selected squad for
the same verified Delta account in the current match. The player must be at the
hub with the same faction and a free place in an idle squad. The ordinary
disconnect loss and independent operation gates still apply. Windows64 and 67
focused checks passed. Two verified native players demonstrated guest departure,
hub rejoin and redeployment without visiting the squad terminal again. Evidence:
build/native-delta-squad-choice-reconnect-ready/result.json.

VR input lifecycle repair (17 November, base `8e2ca5e0a2`): the existing OpenXR
controller bridge can resume held fire/movement after focus loss or a menu.
The retained focused reproduction fails on the original source. Reuse its existing
layout neutral-input gate for focus/render loss, disconnected/stopped sessions,
menu return and reference-space changes. Pause/menu remains available while
waiting; valid release restores native gameplay and opt-in PTT. No settings,
protocol, renderer, inventory or simulation changes. Windows64 incremental
compile/link and 62 focused existing input checks PASS, including both hands,
five resume boundaries and existing pickup/bracing/privacy regressions.
`build/native-vr-resume-fallback/result.json` PASSES the native OpenGL desktop
menu replay with grip/bracing enabled and XR explicitly disabled; final PNG
inspected. Binary `b64d2a518f38d099e255949c9ed912762c1fb9ee9433883a2584e2aa101f4807`.
This proves desktop fallback, not actual headset resume, interaction or stereo;
VR hardware/mixed-client/platform acceptance remains open.

Actual a10 mission progression attempts `native-campaign-a10-mission-approach`
and `native-campaign-a10-mission-exit` remain FAILED, not campaign acceptance.
Normal-input routes stop at cryobay geometry before weapons/combat/objectives;
the first progress observer counts jump height, the second accepts a doorway
corner too early. Neither establishes an engine defect. Stop repeating these
routes or modifying production collision to compensate. Both accounts and owned
maps unchanged; owned runtime/map copies removed. Byte-verified lossless PNGs
retain both failures; 22,587,544B BMP/duplicate PNG scratch removed across these
and the VR fallback. No live owned jobs, Spark writes, hosted jobs or push.
Spark `456fb33` documents an aircraft-only placement trial, explicitly disposed
and outside the original return volume, not a corrected delivered Black Echo.
The exact coordinated authoring dependency remains in the existing contract.

Native Forge cloning and product menu (17 November): 6abe3f8d56 connects
Faber-derived console clones to existing co-op appearance synchronization.
Native zero is the unscaled model; cloning and the existing receiver preserve
zero resets. Host/platform, scenery, attachment/objective and quota restrictions
remain. Existing vehicle checks pass (46 initially, then 14 affected final clone
cases); unchanged checks were not repeated. Windows64 compiles.
build/native-forge-scaled-clone-restore/result.json PASSES two verified Delta
accounts: both source/clone scales .500, source zero reset, a default-scale clone;
21 seconds/42 player observations agree. Binary:
13de17bf09a3486e32992d721faa66e463c323921067cafe4e94f4009b6c45ab.
Earlier bounding-center half-distance assumption remains a rejected observer,
not a runtime failure or a full Forge editor claim. Original identities unchanged.

The shared native main menu connects Campaign, Multiplayer, Extraction, Firefight
(authored/runtime waves), Zombies, Forge sessions, Spark missions, VR/settings,
profiles and Mods. Native profile creation, host/map/difficulty/setup, mode writer
and Back are reused. Exact action matching fixes an observed mode-prefix bug.
Original icon/banner and actual window/executable/About identity say Forerunner.
Upstream notices and profile/credential folders stay intact; no second launcher.
build/native-forerunner-menu-fixed/result.json PASSES actual Gearbox-style profile
creation, mode choices/exclusion, map choosers, persistence and back navigation.
Native Chupathingy-style root, setup/lobby, HWND title/icon and Windows product
metadata inspected. Twenty-one focused menu checks pass; wrapping corrected.
Menu binary bd5943287e3d094e91db1c7ab19f1b90b2459215393442b973631a2eb44521fa.
First menu run remains rejected for the fixed rule bug. Full mode/editor/VR/
platform acceptance stays separate. Owned copies/BMP scratch cleaned. No push,
hosted jobs or Spark writes. Newly retained Spark c388d3d6 is the next real Black
Echo candidate; do not repeat the older fixture as mission acceptance.

Forge placement undo (17 November): the host can remove the last unused
copy with forge_undo. Occupied, owned, named and stale objects are refused.
Map changes and save restores clear the handle. Windows64 and 27 focused
checks passed. Two authenticated clients observed the positioned copy disappear
and the original remain at (65, -80, 3.6) in build/native-forge-undo/result.json.
A separate native run confirmed Profiles opens with controller Start and the
Forerunner window title and icon load. Both isolated runtime copies were removed.

Zombies now has Host Infection beside the authored Flood Survival entry.
The native Windows path created a profile, chose Battle Creek, preselected the
built-in Infection variant, and reached the Infection lobby. Evidence:
build/native-forerunner-infection-menu-lobby/result.json and its two captures.
Windows64 and 18 focused mode/setup checks passed. Infection gameplay rules
were unchanged, so the previously accepted match was not rerun.

Extraction squad admission (17 November): a live operation now locks both
joining and leaving its roster. The focused reproduction failed on the original
runtime. Windows64 and 48 squad/objective checks pass, including sequential
deployment by existing members and membership reopening after settlement.
build/native-extraction-squad-roster-lock-live/result.json verifies two bound
clients: first squad deployed, second player received the host's SQUAD LOCKED
reply at that terminal, then joined and deployed with their own squad. 65 native
seconds and 130 player observations agree. The earlier driving attempt stopped
before terminal use. Both test sessions' disposable runtimes/maps were removed.

Forge crosshair workflow (17 November): forge_pick selects a loaded object,
forge_place copies it over clear BSP ground, and forge_undo removes that copy.
Vehicle placement uses native mass points and collision features. Windows64 and
37 focused checks passed. In build/native-forge-crosshair-copy/result.json both
authenticated clients saw the copied Pelican at rest at the same position and
saw its removal while the original remained. The slope did not meet the separate
dropship landing-attitude gate. Runtime copies and BMP scratch were removed.

Faction landing zones (17 November): authored Pelican and Spirit controls and
volumes can replace the shared Extraction route. Each side's zone drives its
call, countdown and boarding receipt. Existing shared routes remain supported.
Windows64 and 75 focused checks passed. Two verified Delta clients loaded the
same CE609 fixture and terminal placements. Native dual flights were not run.
Evidence: build/native-faction-landing-zones-verified/result.json.

Co-op campaign guest credit (17 November): the host's existing four-byte
game-over field now carries a stock mission win tied to the mission and
difficulty. Guests credit only active local profiles from a matching result.
Ordinary ends and non-stock workflows retain zero, and no packet size/version
changed. Windows64 and focused checks passed. Two independent native LAN
profiles each saved A10 Normal credit after a controlled win and both
returned to the A30 lobby. Evidence: build/native-coop-guest-campaign-award/
result.json and build/native-coop-campaign-credit-guards/result.json.

Campaign profile writes (17 November): desktop builds stage and flush the native
512-byte record before replacement using the existing whole-record writer. A
failed update no longer deletes the profile directory. Windows64 and three
focused storage checks passed. Two LAN clients reached A30 after the host's A10
Normal credit committed. Denying replacement on A30 left the committed profile
byte-for-byte intact. Evidence: build/native-campaign-profile-atomic-verified/
result.json. Original-Xbox, console and browser paths retain the legacy writer
with failed-update deletion removed.

Forge pause controls (17 November): host from Forge > Create Session and open
Forge Tools in the live pause menu to select, place, and undo a copy. Existing
authority, object restrictions, quota and replication apply. Windows64 and
seven focused permission/quota checks passed. Two independent LAN clients in
build/native-forge-menu-end-to-end/result.json saw the same Pelican copy and
removal, and the guest had no Forge Tools row. Controller and mouse actions
passed without console edits.

Forge selected removal (17 November): Remove Selected Copy uses the same native
protection and replicated deletion as Undo. Windows64 and 15 focused checks
passed. Two Windows LAN clients loaded two saved copies, removed the earlier
one through the pause menu, and saved and reloaded only the remaining copy.
The original map and both original aircraft remained intact. Evidence:
build/native-forge-selected-removal-verified/result.json.

Forge movement: Move Selected Copy uses native collision and keeps the same
object under host control. Windows64 and 30 focused checks passed. Two native
Windows LAN clients saw the same Pelican move, then restored the new position
after save, undo and reload. The original map stayed intact. Evidence:
build/native-forge-move-open-ground/result.json.

Forge Undo Move restores one prior pose through the native object setter.
Undo Copy remains available for removing the last copy. Windows64 and 34
focused checks passed. The host's collision trace identifies the map's
holo control as the obstruction at the first imported pose, including after
the guest moved away. Native clearance correctly refused that restoration.
Two Windows LAN clients then moved the same Pelican from an unobstructed
pose and used Undo Move to restore it. Both replicas kept object slot 11
and settled at (52.367, -94.261, 1.605), within .008 world units of its prior
pose. Both original aircraft and the original cache remained intact.
Evidence: build/native-forge-undo-blocker-identity/result.json and
build/native-forge-undo-native-clear/result.json.

Forge rotation: the host can turn an unused Forge copy 90 degrees from the
existing tools menu, undo the turn, and save its orientation in the existing
placement file. Rotation uses the native mass-point clearance check. A grounded
vehicle that intersects the terrain after turning can lift just enough to
clear its supporting plane. Windows64 and 37 focused checks passed.
Two Windows LAN clients saw the same Pelican turn from 0.35 to 90.35 degrees
with the same horizontal pivot at application. Both restored its old heading
with Undo, then removed and reloaded the saved placement at 89.57 degrees
after settling. The original facility map stayed intact and disposable
runtime copies were removed. Evidence: build/native-forge-rotation-floor/result.json.

Forge placement persistence (17 November): Save and Load in Forge Tools use the
OpenCE-Forge base-map placement format. Windows64 and 37 focused checks passed.
Two native Windows LAN clients saw the saved Pelican at the same resting
position after both clients restarted. A separate native import passed quota
rollback, duplicate refusal and upstream-authored file preservation. Evidence:
build/native-forge-sidecar-restored/result.json and
build/native-forge-import-verified/result.json. The existing menu also saves
removal of the last copy, while Save on a freshly opened session preserves the
previous layout. Two native LAN clients passed this path in
build/native-forge-empty-layout/result.json.

Forge scale persistence (18 November) uses an optional OBJECT_SCALE row
immediately after its existing OpenCE-Forge OBJECT row. Save and Load
retain scale through the existing native creation and co-op appearance
paths. Standard rows keep their default scale. The reviewed OpenCE-Forge
reader ignores the optional property. Windows64 built and 19 focused
clone/appearance checks passed. Two independent Windows LAN game clients
saved a .625-scale copy and a default copy, restarted both processes and
loaded both through Forge Tools with the same scales. Non-finite and
duplicate properties created no objects. The original map hash and the
saved file after reload matched. Evidence from
build/native-forge-scale-sidecar/result.json.

Campaign co-op handoff (17 November): the next round preserves the host's
friendly-fire setting across the playlist reset. The real reset test reproduced
the loss on the original code; 14 focused checks and Windows64 passed. Co-op
clients now retain the mission choice and return to the ready lobby. A controlled
A10 game_won signal exposed the host's old map picker pausing A30.
build/native-campaign-round-ready-lobby/result.json verifies both authenticated
clients returned to the A30 lobby and loaded two equipped players into A30
through Start Now. The probe used disposable temporary profiles and did not
verify completion credit or a full playthrough. Runtime copies were removed.

Stock campaign credit (17 November): mission completion uses the exact stock
cache name through the existing campaign index. Scenario paths and .map names
resolve, while similarly named maps and CE/MCC identities stay outside the
stock progress table. Windows64 and 13 focused checks passed.
build/native-campaign-exact-credit/result.json verifies ordinary LAN hosting
with a fresh profile and a controlled A10 win. The saved Normal completion flag
changed from 0 to 2 and the other nine flags stayed zero. This covers the host's
local profile. Remote profile credit and full playthrough remain open. Owned
runtime/map copies and BMP scratch were removed.

Native menu completion and Black Echo crew repair (17 November):
63db9dd330 connects the existing headset, renderer, aim/hand, turning, grip and
two-hand settings directly to the native VR page, Save/Cancel and persistence.
build/native-forerunner-vr-menu-ack/result.json PASSES native settings readback;
binary 3f51171baf57051fda6a98c1147e977a07c434633849f23ced33e3e81cfff237.
This is desktop menu evidence, not headset acceptance. Non-OpenXR builds omit
that row. Product menus have clean feature names without development labels.

Actual Spark c388d3d69219ba5b99f53729905b81d9baa43a57582eb016cd1c636f2c636649
previously lost gs_pelican_pilot and gs_pelican_trip: 24 compiled unit-to-vehicle
casts were rejected. hs_runtime.c now accepts only that CE conversion, verifying
the live vehicle type and refusing stale/wrong objects. Other casts stay strict.
52 existing script-object checks plus the new live-type negative control PASS;
Windows64 incremental compile/link PASS. Subsequent native host readback found
two pilots instead of the authored one: default 50% enemy scaling ran before
the mission establishes player/human allegiance. Main native/Extraction entries
now select the existing no-extra-enemies option; ordinary co-op stays configurable.

build/native-spark-black-echo-authored-crew/result.json PASSES two authenticated
clients on the unchanged Spark cache: pilot count 1, Marine count 1, both physical
native seats true, gs_pelican_ready true; 28 seconds/56 player observations,
zero divergences. Binary e4de3ea12160e156745b2e4f8b18815dfb391f72b20845c1fdd72711cb0179b6.
Earlier coordinated/input/crew-readback attempts remain FAILED full-operation
verdicts; their input navigation is not evidence of a collision/terminal defect.
The full candidate's human boarding, round trip, objectives/combat, settlement
and redeployment remain open. Owned accounts/maps unchanged; runtime copies and
losslessly converted BMP scratch cleaned. No Spark writes, hosted jobs or push.

Actual Black Echo insertion (17 November, base 1269d65324):
Spark Missions > Host Extraction now reaches the real CE609 c388d3d6 hub from
map/difficulty selection, setup and lobby (native-forerunner-spark-black-echo-launch).
Extraction latches native script actions regardless of the saved legacy co-op
follower setting. The focused harness verifies individual recipients, map-start
latching and legacy restoration (20 checks). Windows64 compile/link PASS.

native-spark-black-echo-native-passengers used two authenticated players and
legacy adaptations configured true. Both selected UNSC and deployed, but only
the host boarded before takeoff (tick 1560). The native Pelican landed in the
field (73.760,-125.796,2.178) at tick 2460, up .992. The host and live Marine
disembarked. The pilot flew the empty passenger cabin back to the hub and
settled at (50.660,-107.165,1.774), up .990, by tick 4350. The second player
deployed at tick 2100 and reached the returned ship after the authored script
had locked it pending evacuation. 142 seconds/284 player observations, zero
divergences. Both must deploy before boarding in the next run. Marine rescue,
combat, two-passenger insertion, extraction banking and redeployment remain open.
Full result stays failed. Source binary 97d80b9318323c8bdfdf5bf2f8b25bea9d7f9fde3cdaf02f07aa09996fdbaf60.

Native vehicle-action repair (17 November, base `5f11113156`): read-only owned
a10 tag readback confirms the cryotube and its CT-driver seat both reference the
HUD table's placeholder entry zero. Missing/empty/placeholder vehicle names now
use generic board/exit/flip prompts through the existing custom-state text and
action binding. Valid authored names, including custom entry zero, stay native.
The observed literal `%action` exposed a second integration defect: custom text
only parsed control icons while a multiplayer engine ran. Custom state text now
uses the existing parser in campaign too; authored objective/message elements
retain literal rendering. No boarding, animation, collision, simulation, packet,
map or asset edits. Windows64 incremental build and two focused checks PASS.

`build/native-campaign-a10-vehicle-prompts-markup/result.json` PASSES two bound
accounts on unchanged a10: the native HUD shows the action icon plus "to board",
ordinary E input boards at tick 1200, another press starts the native exit
animation and the player is on foot at 1590, then walks clear. Prompt and both
final PNGs inspected. Player comparison: 58 seconds/101 living observations,
no mismatches, position maximum 0.124; 62 item snapshots agree, all nine new
host items seen; non-cinematic AI comparison passes 48 snapshots/2,108 units.
Binary `cc7aca56b51f916785734508068bd6e655a8b2368db09885f0d5dd60e6819f7e`.
Earlier attempts remain rejected for UI acceptance: first captures were obscured
by the objective/animation; the next displays literal control markup. Their
physical-round-trip and synchronization evidence stays separate. Exit/flip
fallback rendering, localization, solo/platform/hardware, full campaign combat/
completion and Black Echo remain open. Original maps/accounts unchanged; owned
runtimes/maps and duplicate BMP/identical PNG scratch cleaned. Spark read-only;
no hosted jobs or push. Advance actual mission gameplay, not another prompt run.

Native cinematic repair (17 November, base `a5c0869b72`): retained a10 fighter
positions trail the host by about four ticks. The existing unsteered path adds
gameplay interpolation while the cinematic camera follows the host timeline.
Co-op cinematics now use the existing sample's host timestamp/path velocity with
bounded stale-sample return; ordinary gameplay/non-co-op retains its glide.
The first focused native run fixes the positional discrepancy but its inspected
client image exposes oversized fighters. Existing `host_send_object_looks`
wrongly assumes the first observed appearance is unchanged: same-tick creation/
script scaling is never sent. First appearance now uses the existing scale/
permutation message and periodic recovery, including reused object slots.
No new wire format, protocol, renderer, flight or synchronization subsystem.

Windows64 incremental compilation and 34 focused existing vehicle checks PASS,
covering cinematic latency, gameplay/non-co-op glide, stale/stop/teleport behavior,
first scripted appearance, refresh and recycled ownership; the old glide fails
the negative control. `build/native-campaign-a10-cinematic-appearance/result.json`
PASSES two bound accounts on unchanged owned a10 through tick 960: 32 item
snapshots agree, all 15 new host items are seen, and all 24 original-interval
fighter comparisons are within 0.421 world units (previously about 2.0–2.8).
28 player observations agree; no native exception. Both final PNGs inspected:
the formation has matching apparent scale, without a pixel-exact camera claim.
Binary `a43c05f472c7deaeb6f426fe243a96920cdb37fc26c57d484b1662941b0ab164`.
The earlier path-only run remains rejected for its observed appearance defect;
prior failed natural opening is not promoted. Full campaign/control/combat on
this binary, audible/human/VR/platform acceptance and Black Echo stay open.
Cryopod interaction strings are resolved in the scoped repair above. Originals
and identities unchanged; owned runtimes/maps and 19,661,016B of duplicate BMPs
cleaned. Spark remains read-only; no hosted jobs or push.

Native campaign co-op repair (17 November, base `a90a098c02`): untouched owned
Xbox a10, two bound Delta accounts, exposed a client halt during the opening's
bridge-to-space BSP change. Matching PDB readback identifies
`players_compute_combined_pvs` using a retained activating cluster number from
the previous BSP, then `structure_bsp_get_cluster_pvs` asserting at line 36.
The existing object-disconnect step now clears numeric cluster activation;
object-based activation survives its normal reconnect. No assertion removal,
protocol, renderer, map edit or alternate lifecycle. Separately, the common
`game_is_cooperative` now recognizes native network campaign mode instead of
only the local split-screen spawn count. This reuses the MCC adapter's existing
condition; that adapter now calls the common check. Solo and split-screen keep
their existing result. Windows64 incremental compilation and 36 focused existing
BSP/script-player checks pass, including detection of the old stale activation.

`build/native-campaign-a10-opening-fixed/result.json` PASSES the bounded native
opening with normal two-machine skip voting, both players gaining control and
normal walking/jumping observed for 1,050 ticks. Player comparison: 51 seconds,
87 living observations, no mismatches, position maximum 0.0422; 55 item snapshots
agree and all nine new host items are seen; 41 non-cinematic AI snapshots/1,800
unit comparisons agree. Both final PNGs inspected. Exact binary
`23c99f3326b3be1f07043ddcf51cc1a8ad92652114b7ca4523f945abdb44f821`, original
a10 SHA256 `f7461e5b6eaf0314c4f03a1c6e43752b06ae3e4782b70b240a8c15e5f634b3ce`.

The same binary's no-skip natural introduction traverses BSPs 0/7/1/8/0 without
the original exception and gives both players control. That separate run remains
FAIL in `build/native-campaign-a10-natural-opening/result.json`: its 260-second
bound leaves only 300 controlled ticks before the unchanged 900-tick minimum,
and its item check finds 22 moving-fighter discrepancies during the cinematic
(about 2.0–2.8 world units). All 103 new host items are seen, player comparison
has no mismatches over 244 seconds/255 living observations, and non-cinematic
AI comparison passes 16 snapshots/655 units. Do not promote this failed run or
relax the item tolerance. Both final PNGs inspected; the host's cryopod boarding
prompt has missing vehicle/seat strings and stays open for review. First crashed
run stays rejected. Full campaign combat/completion, audible audio (dummy driver),
human/platform/VR acceptance and full Spark Black Echo remain unverified. Next
campaign cinematic diagnosis is resolved in the scoped repair above; do not
repeat an unchanged full opening. Original accounts/maps unchanged; stopped-job
runtime/map copies and 117,966,096B of duplicate BMPs cleaned. Spark is read-only;
its authored pad correction is still a dependency. No hosted jobs or push.

Native Firefight setup (17 November): existing Server Setup now links a native
Firefight Options screen for wave limit/endless, initial enemies, per-wave growth,
shared lives, resupply and desktop persistent gear. It reuses the existing option
writer and director; no new mode, configuration system or protocol. KEEP CURRENT
preserves custom configured integers. Co-op-only entry visibility and shifted help
indices are wired; generated XML matches its generator. Windows64 compilation and
focused real-source/generated-menu checks pass. Native option-screen Save,
reopen, Cancel, custom 999 preservation and returning to a preset PASS in
`build/native-firefight-options-menu-config/result.json`; stable later PNGs inspected.
An initial observer failed by requiring omitted default config keys; its run stays
rejected. Initial cold-open PNGs can show briefly blank spinner values; later
frames show the correct values. Full human/other-platform UI acceptance stays open.

The saved configuration was consumed unchanged by a two-account native encounter:
two then four Flood, score 600, resupply and three initial shared lives. Both
players die once, use the native paid respawn/loss kit, and finish alive with one
weapon each. Two checksum-valid escaped records each bank that one weapon with
distinct IDs and no reservation/escrow left. This is the intended death-loss
policy, not duplicated missing secondaries. Actual evidence is retained under
`build/native-firefight-options-growth/result.json`: 45 player seconds/67 living
observations, one transient alive mismatch/no persistent divergence; 49 item
snapshots agree (18/19 new host items seen); AI comparisons pass with all six
damage/death histories common. Its overall observer remains FAIL because it
required two-weapon banks after casualties; a missing post-stop debug helper also
raised, but outer cleanup retained the raw debug logs. No harness gate was relaxed,
native outcome overridden or engine patch invented for those observer mistakes.
Original accounts/cache remain unchanged; stopped-job runtime/maps and duplicate
BMPs cleaned. This connects host setup to actual bounded wave growth and casualty
banking, not a no-death two-pair run or the original Zombie Apocalypse experience.
Black Echo's authored hub/pad correction remains with Spark; the original Zombie
Demo still requires its reviewed native conversion. Linux native execution is not
available on this machine (no installed WSL distribution); no cross-platform or
large-horde claim is made. Full engine goal remains active; no hosted work/push.

Infection and partial-install hosting (17 November): the inherited mode passes
one bounded native Longest match with two verified Delta accounts, normal walking
and skull melee, human conversion, zombie victory, real postgame/lobby return and
a fresh countdown. No role/health/position/outcome setter or mode rewrite.
`build/native-infection-longest-complete/result.json` retains separate first-round
and restarted-round comparisons: 14/6 seconds, 28/12 observations, no mismatches;
25/10 item snapshots agree. Both native victory PNGs inspected. This uses accepted
binary `6744161c…1cc09`; timeout victories, late joins, other maps/platforms and
human acceptance remain open. Earlier attempts stay rejected: omitted lobby cache,
terrain-blocked walking, then a premature check that counted stdout/debug twice.
The corrected check requires two distinct starts plus actual next-game/game-2
transitions and both peers' reset. No prior result is promoted retroactively.

The missing-cache attempt exposed a real engine hosting dependency. Native fast
setup selected absent `carousel` before its caller could choose installed Beaver
Creek. `game_engine_playlist_next` now uses the existing native multiplayer list
only when the implicit desktop default is absent; installed classic defaults,
explicit choices/refusals and dedicated rotations stay unchanged. Windows64
incremental build, two focused checks and the exact host-only native reproduction
pass without carousel (Beaver Creek reaches tick 900). Binary `7413fc2b…59a36`;
evidence `build/native-host-default-map-fixed/result.json`. No Infection rerun or
broader multiplayer acceptance is attributed to this later binary. Original maps/
identities preserved and stopped-job runtime copies removed. Black Echo was
revisited immediately: Spark `17d6349` still retains the same `31505afb…3ebab`
cache. The existing contract now gives its exact blocked body/control/hull
coordinates, native landing thresholds and required clear spawn/pad/boarding
geometry, plus the crash's full offending datum and fixed runtime review boundary.
Full authored flight/objectives/audio/rewards/redeployment still awaits corrected
Spark content. No Spark edits, hosted work or push.

Two-squad combat/loot/aircraft slice (17 November):
`build/native-delta-squad-combat-salvage-roundtrip/result.json` PASSES two verified
Delta clients in separate one-member Covenant squads through physical Spirit
insertion/disembarkation, four actual Flood kills, distinct native dropped-weapon
pickups, private authored objectives, both first-attempt activation countdowns,
queued physical boarding/evacuation, independent banking, hub exits and
uninterrupted exact-ID re-equipping. Four serialized weapon IDs remain unique;
each durable record reserves its starter plus its recovered field weapon, matching
the native inventory. No forced boarding, objective setters, damage injection,
teleport, restart, settlement bypass or mandatory raid timer. Existing native
HSC/AI/transport/inventory systems run the operation; the finite director is OFF.
Native Invader compile/readback and the actual two-peer run use cache
`940a49c2…ca098`, binary `6744161c…1cc09`. Comparisons: 674 player seconds/1,348
observations, no persistent divergence under unchanged limits; transient aim,
position, riding and grenade differences remain recorded (position maximum 3.837).
All 678 item snapshots agree, all 12 new host items seen; 663 AI snapshots/2,652
unit comparisons agree, all four combat deaths common. Two final PNGs inspected.
Source modules are `tools/fixtures/extraction_transport_{objectives_native.hsc,
objectives_native.hmt,controls_native.txt}`; no commercial assets are tracked.
The earlier salvage observer failure mixed separate live reads across pickup;
retained complete snapshots prove distinct ownership. Using one immutable read
retains every acceptance assertion. Historical attempts stay rejected. Original
accounts/cache unchanged; stopped-job runtimes/maps and duplicate BMPs cleaned.
This accepts one bounded fixture operation and re-equipping, not another mission
playthrough, full Spark Black Echo, six independent clients or human/hardware/
platform acceptance. Spark's authored hub/pad clearance blocker remains open.

Campaign/profile crash repair (17 November): reproduced the owner's exact
`DeLa`/`schi` failure and all five stack offsets through Spark's native
`HALO_START_MAP=be_native@ce` path with a fresh private profile. Ordinary a10
startup alone did not reproduce it. Forerunner's close-all deletion opened the
profile-saving screen's successor difficulty menu; that widget retained old-map
tag indices after replacement. Close-all now suppresses successor openings while
retaining deletion cleanup and ordinary profile transitions. Windows64 incremental
build and 10 focused teardown/keyboard checks pass, including detection of the
old successor leak. The same unchanged Spark `31505afb…3ebab` cache now starts,
admits its native Extraction hub and renders without an exception in the bounded
repeat. Screenshot inspected. Binary `6744161c…1cc09`; exact logs/hashes and scope
are in `build/native-campaign-profile-crash/result.json`. This is an engine-side
startup repair, not full Black Echo acceptance or a Spark installation update.
Original accounts were not used in the crash reproduction. Owned runtime/map
copies cleaned; Spark remains read-only. The later authenticated operation above
also uses this repaired binary without a native exception.

Current native Spirit transport/gear acceptance (source `565401afb8`):
`build/native-delta-spirit-return-footpath/result.json` PASSES two authenticated
clients in separate one-member Covenant squads through two native insertions,
two queued physical evacuations, independent banks, normal hub exits and
uninterrupted re-equipping of each exact banked weapon ID. Both native weapons
and issued records agree; the two IDs remain distinct. No game/process restart,
forced boarding, teleport, flight/settlement change or relaxed acceptance rule.
The native cache is byte-identical to the previous `205f6a16…13dc8` candidate.
Normal walking follows the already observed outward footpath in reverse instead
of the earlier direct path into the parked hull/terrain. Player comparison:
698 seconds / 1,396 observations, zero mismatches; 702 item snapshots agree,
all five new host items seen. Binary SHA256
`b428588dd363b066fe276798bda74a65dae0fae9c44ee9414909d969d187e1a9`.
Two final native PNGs inspected. Original accounts and accepted source cache are
unchanged; owned runtimes/maps and 126,318,721B of duplicate debug/BMP/derived-cache
scratch removed. No engine build or unrelated regression run was repeated.

The earlier departure-readiness failure is explained by its retained host chat:
activation near tick 10,350, walking resumed at 10,470, then ACTIVATION CANCELLED
near 10,530, before the ten-second hold finished. Later boarding could not create
a receipt for that cancelled run. Current accepted calls/countdowns/receipts
require no gate bypass or speculative engine patch. This closes the aircraft/
same-session gear leg only: field combat/loot collection, a further playthrough,
full Spark Black Echo, six independent clients, human/headset/platform acceptance
and the whole engine goal remain OPEN. No hosted work, Spark writes or push.

Previous gameplay checkpoint (source base `8256a166c7`): Spark `8fdfe91` delivered
its retained combined Pelican/Black Echo review map, SHA256
`31505afb15da14ff32af694afecc28362ff911bd6df6b79778195493c6c3ebab`.
The unchanged Windows64 runtime loads it with two verified accounts and admits
the native hub. Full operation FAILS before deployment: the observed control
approach stops under the parked Pelican and offers its seat instead of the
deployment control. The grounded, stationary ship also has up 0.942 / landed 0,
below the existing 0.95 landing-attitude requirement. No gear deployment is
admitted. Spark owns hub/pad/control clearance corrections; exact coordinates,
cache identity and next revision requirements are in the existing contract.
`build/native-spark-black-echo-aircraft/result.json` retains the rejected attempt:
90 player seconds/180 observations and 94 item snapshots agree. Two inspected
PNGs show the obstructed approach. The optional overlength console query was
refused, so pilot readiness is unverified. No map/source/landing-gate bypass.

Independent Firefight defeat/loss/restart PASSES in
`build/native-firefight-defeat-restart/result.json`: two real Flood combatants
kill both idle players, use the one paid native respawn, then exhaust the team.
At tick 1350 both are dead; two durable records have lost outcome and zero stash,
reserved or escrow gear. No victory or recovery reward. Native lobby return
restarts the encounter with both living players, fresh issued runs and reset
lives. Comparisons: 45/8 player seconds, 56/16 living observations, zero mismatches;
49/12 item snapshots match, all 13/5 new host items seen. This reuses the accepted
CE609 and binary `f02fd1bf…145d9`; no rebuild for either native check.

The defeat PNGs exposed a separate spectator HUD defect: casualties with nobody
to watch were labeled JOINING THE GAME. `coop_spectate_draw` now uses native
death statistics to display WAITING FOR TEAM RECOVERY, retaining first-join
labels, own-body timing and faction/camera privacy. Windows64 incremental build
and all nine existing spectator checks PASS (`build/spectator-recovery-{build,
checks-configured}.log`). Initial check attempts lacked the existing MSVC header/
linker environment; configuring it resolved those setup failures, without new
tools or weakened checks. The changed label is source/compiled/automated verified;
the retained native screenshots show the prior defect, not a post-fix render.
Both native runs' original account/cache hashes remain unchanged; owned runtimes,
maps, 19,661,016B BMP scratch and 423,348B scenario-tag scratch are cleaned.
Full Black Echo, dropship redeployment, human/hardware/platform and the complete
engine roadmap remain open. No hosted jobs, spending changes, Spark writes or push.

Previous bounded native Firefight round trip (source base `3d432e2128`): two
authenticated clients clear two actual combat waves, return through the native
lobby and start the next encounter with reset lives, statistics and healthy
equipped bodies. The existing opt-in `network_test` rotation now remembers a
running co-op round, which has no multiplayer postgame scoreboard. No production
gameplay, packet, save or victory gate changes. Windows64 compiles; seven focused
existing log-parser checks pass. `build/native-firefight-roundtrip-fixed/result.json`
records the accepted bounded run: each controlled native death spends exactly one
life and produces a distinct healthy body with the native loss kit. Survivor
rifle reserves refill 240→638 and stowed pistol 72→132. First/second-round player
comparisons cover 59/10 seconds and 85/20 living observations, zero mismatches;
63/14 item snapshots match, including all 17/3 new host items. Two inspected PNGs
show native victory; disposable runtime/maps and 9,830,508B of BMP scratch removed.
Original account files and owned source cache unchanged. Binary SHA256:
`f02fd1bfabc9869e52d440eb734f28195d6124409ba1129d2fb62196718145d9`;
the CE609 hash remains the one below. The preceding round-trip probe is explicitly
rejected: its driver assumed `(players)` list order matched network player indexes
and watched the wrong victim. Native script lists are unchanged; the corrected
probe observes actual death/body/life changes. This closes bounded Firefight
victory/lobby/restart coverage, not human, full Black Echo, aircraft, late-join or
cross-platform acceptance. The complete roadmap remains active. Hosted execution
stays disabled automatically; no hosted run, spending change or push requested.

Previous built-in Firefight equipment/life repair (source base `3446ed13a6`):
`coop_enemies.c::firefight_resupply_players` reuses `game_modes_inventory_capture`
for its eligible slots instead of requiring a model parent. Both readied and
properly owned stowed weapons replenish; stale/transferred/dropped/objective gear
and pending deaths refuse admission. No second ownership implementation or grant.
`players.c::player_add_equipment` preserves native vitality for zero-health/zero-
shield equipment-only profiles while this director is active. Those kits previously
erased fresh respawn health. Explicit vitality profiles, ordinary campaign resets,
native weapon/grenade replacement and death flags keep their existing behavior.
The resupply tests now share the actual inventory world; the orphaned parent-only
fixture was removed after caller review. Windows64 compiles; the final related
inventory/faction/profile run passes 126 cases, including the resupply/respawn
checks (`build/firefight-life-regression-checks.log`).

`build/native-firefight-life-resupply/result.json` separately verifies two real
accounts' first-wave weapon combat and the surviving client's readied rifle
240→637 / stowed pistol 72→132 refill. A real host death spends one life; the fresh
body at tick 540 has health/shield 1/1, versus 0 health before this repair. Salted
body handles differ; this is a new native spawn, not a cleared dead flag. Player
comparison: 37 seconds / 67 living observations, zero mismatches; 41 item snapshots
match. Original identities/cache unchanged; owned runtime/map staging removed.
The overall probe remains UNACCEPTED: the optional sequential forced-respawn
command omitted the required unit cast and was correctly refused. Earlier probes
record native enemy-erasure abort, conflicting idle input, and loss of an original
secondary after actual death. They are not full two-loadout or full-match passes.
No more native reruns after these observations. Binary SHA256:
`fcf135cb8d972f66bbb1bbb66199aaf7b40f7bf2d1eb60e55879f1344aa5dd19`;
reused CE609 `bc2b80b52d519e166c318bd1d8c24a585c1b94a7965222a3fb10524ddc2b5f25`.
Full match/human/platform acceptance, aircraft redeployment and the expanded Spark
mission stay open. Native Linux execution is unavailable here (no installed WSL
distribution); no replacement environment or toolchain was installed. No hosted
jobs, pushes, Spark edits or new subsystem.

Previous unarmed aircraft-exit repair (source base `6c136ccbf5`): native
`units.c::unit_adjust_for_seat_change` now mirrors seat entry's existing
missing-unarmed animation fallback for living, detached, unarmed players.
Stock Grunts have passenger poses but no named unarmed ground weapon type;
after seated banking they retained the passenger class and could not walk.
The fix selects an existing native standing class, without granting gear,
moving bodies, editing animation assets or changing armed/NPC/death handling.
Windows64 incremental compilation and 15 focused existing-harness checks pass
(`build/unarmed-exit-{build,checks}.log`), including the removed-fix control.

Two real Delta accounts, separate Covenant squads and the same shared Spirit
complete two physical insertions, serial evacuations, independent durable banks
and normal hub exits in `build/native-delta-spirit-squad-roundtrip-fixed/result.json`.
Both now walk unarmed; the remote client redeploys its exact banked plasma-pistol
identity. The host's input route hits the parked hull, so complete same-session
redeployment is NOT accepted. Existing player comparison passes 701 seconds /
1,402 observations, zero divergence; 705 item snapshots, zero out of step.
Binary SHA256 `f0560bbd28197c2eb6a92da2181ebfbddf463422290649def0a2478e294b0384`;
owned CE609 SHA256 `205f6a16dbef7471a42e4829941b3aad561241dd005bc4d3385879f94c713dc8`.
The derived fixture reuses the existing native serial HSC controller and accepted
Spirit scenario, with two ordinary squad terminals; no second flight controller.

The earlier bounded `native-delta-spirit-squad-roundtrip-route` attempt corrects
the hub walking route, but stops earlier: both insert, the first player physically
boards at the LZ, and departure readiness never clears before the deadline.
No evacuation/banking/redeployment pass is claimed for that attempt. Later direct
readback of its retained host chat identifies the cancelled activation described
in the current checkpoint. Earlier pre-fix unarmed locomotion failure
and operator-stopped probe remain explicitly partial, not acceptance.

Follow-through on `978169e0c3`: `extraction_tell` now records actual host notices
only under the existing string-valued `debug.network_test` selector. No gameplay,
packet, authoring or settlement rule changed. The first diagnostic attempt used
the wrong boolean getter and was stopped before extraction; its result is rejected.
The corrected Windows64 build and 60 focused transport checks pass
(`build/transport-ack-final-{build,checks}.log`). The existing harness now rejects
reading this string selector as a boolean, preventing that diagnostic mistake.
`build/native-delta-spirit-control-ack-final/result.json` verifies both host-accepted
calls, completed activation countdowns, boarding receipts, serial physical flights,
separate banks and hub exits. No cancellation/retry occurred. The earlier cancelled
activation is now established from that older run's own retained host chat.
Both players walk unarmed, but neither reaches redeployment before the bounded
deadline: their walking routes encounter the aircraft/terrain. That run remains
partial; the later accepted reverse-footpath run above closes the gear leg.
Player comparison: 702 seconds / 1,404 observations, no sustained divergence;
one transient aim mismatch. All 706 item snapshots match. Binary SHA256:
`2f94e8631f7a6c5278a0f36eaa219cc9b7b89562c346827a231348e67a5682df`;
same CE609 hash above. Account originals unchanged; owned runtimes/staging and
the restored disposable cache are cleaned, compact logs/records retained.
Read-only Spark is now `40d115e`; its latest recovered Save/HUD cache was disposed
with QA26367/run-aVu7Oz. No retained expanded mission handoff is identified there.
Spark's retained combined mission handoff below remains required for actual
Black Echo aircraft acceptance. Private cinematics, six independent clients,
human/headset/platform acceptance and the full engine roadmap remain open.
All seven remote workflow blobs match the local zero-spend guards; no hosted
run, spending increase or push. Account balance/budgets are not readable here.

Previous native squad mission radio (source base `3ed2916704`): ordinary static
`sound` helpers `forerunner_squad_01_radio`, etc. now play native authored cues
only for eligible living/verified current-operation participants. Existing
Extraction queries choose the audience; machines with any other local player
are withheld. Existing co-op event resends carry host-only full-machine audience
metadata; other clients receive empty impulses with the same event number.
This preserves existing sequence/wrap and wire layout. Native impulse playback
and script timing share one implementation; radio has no microphone access or
second VOIP path. Discovery adds `extraction.squad_radio.v1`.

Windows64 compile/link PASS (`build/squad-radio-final-build.log`). Existing
harnesses pass 29 affected Extraction/query cases, 47 interpreter cases, 21 host
audio/event cases, 16 client audio cases and compiled discovery (114 total).
Coverage includes mixed local audiences, queue compaction/fullness, reconnect
handles, sequence wrap, no-op recipients, native timing and ordinary playback.
The new playback trace uses the existing debug.network_test setting only.
Initial trace compilation exposed game/platform header boundaries; the final
source uses the existing native logger declaration, without Linux host headers.

`build/native-delta-squad-mission-radio-final/result.json` accepts two verified
Delta accounts deploying through native controls and physically completing
their separate HSC objectives. Each squad's recovery/completion cue creates
exactly two native sound instances only on its own machine. The client never
plays Squad 01; the host explicitly withholds Squad 02 playback while preserving
host script timing. Player comparison: 119 seconds/238 observations, zero
divergence. This uses SDL's software dummy output, not physical listening or VR.
The first native attempt completed objectives, but guest console timer probes
were refused by host-authority policy; that attempt is explicitly audio-unverified.
No guard was weakened. Final native trace closes process-level playback routing.

Binary SHA-256: `96d92b7b7dcde476d4f4af950c06fad38d2e1053e8504496b660453fc7493091`.
Disposable CE609 cache SHA-256:
`432602b7e40f96891827c7e499156c1f5d3c3a0c012922a9bbd71816260e77e2`.
Original accounts/accepted cache unchanged. Owned processes/runtime/map copies,
derived cache and discovery scratch cleaned; exact previous/current four-file
native authoring snapshots and compact evidence retained.

Read-only Spark `54c1984` now records complete combined Pelican/Spirit source/
CE609 compilation, not merely the older radio recipe. Production revised hashes
`31505afb...c3ebab` (Pelican) and `2d6b31b5...0b176` (Spirit) belong to disposed
QA28356/run-tRm24j output. No retained final cache/saved build-input handoff is identified
in that checkpoint. The contract requests that exact reviewed handoff through existing
exports; no Spark rebuild or write. Full mission/aircraft human acceptance, six
authenticated clients, physical audio and other platforms remain open. No hosted
jobs, budget change or push; the complete engine goal remains active.

Previous squad-authored operation notices (source base `4727bd47ef`): standard
CE609 static `hud_message` helpers named `forerunner_squad_01_notice`, etc.
evaluate native HSC normally, then deliver that HMT message through the existing
authoritative squad query and personal notice path. Discovery adds
`extraction.squad_notices.v1`; no new opcode, packet, quest state or HUD renderer.
Only living verified current-operation participants receive text. Ordinary
scripts/global objectives remain unchanged; unsupported HMT messages refuse
delivery with one map diagnostic.

Windows64 incremental compile/link PASS (`build/squad-notice-final-build.log`);
20 affected Extraction/query checks, 46 interpreter/regression checks and one
compiled native squad-discovery check PASS. Existing Invader compiles native
HSC/HMT/cache. `build/native-delta-squad-notices/result.json` accepts two real
authenticated clients in independent squads, native control deployment and
physical objective traversal. All eight inspected PNGs show the correct recovery/
return cues only on intended host chat or remote hidden-chat HUD. The unchanged
player comparator passes 109 seconds/218 observations, zero divergence.
No console objective setters or notice injection; no banking rerun.

Binary SHA-256: `1ac46a5c8d20e739f08c8341acad35a3bd2fd198ef97670a059e5372ee356fdd`.
Disposable CE609 cache SHA-256:
`8b1b503cdb3039f09c2ba529e54a74ec2cca86476f4baec4af5fff106383bfa8`.
Original accepted cache/account files unchanged; Spark read-only. Owned runtime/
map copies, derived cache, BMP scratch and discovery runtime cleaned; authoring
inputs/compact evidence retained. Full Black Echo aircraft/cinematics, six
independent clients and other platforms stay open. The owner's billing annotation
is a provider refusal, not an engine failure: no hosted jobs, spending changes or
push. Full engine goal remains active.

Previous personal operation feedback repair (source base `0cec942dce`): existing
`P1 | ...` host notices now address their actual local view, including sparse
controllers and wrapped continuation lines. Missing/invalid recipients cannot
become broadcasts. Hidden-chat incoming personal notices use the native HUD;
Extraction and chat now share the existing wrapper in `hud_messaging.c` instead
of keeping it private to Extraction. Global notices and ordinary chat keep their
scope. No new packet, renderer, editor interface or inventory authority.

Windows64 compile/link PASS (`build/directed-notice-final-build.log`); 90 chat
checks PASS (`build/directed-notice-final-checks.log`) and 26 affected notice/
debrief checks PASS (`build/directed-notice-extraction-checks.log`). Native
`build/native-directed-operation-{target,hidden}/result.json` accepts actual
deployment-control feedback only in view 2, through chat and its HUD fallback.
The missing-profile guard still refuses deployment; no identity was invented.
`build/native-delta-directed-notice/result.json` accepts a real incoming personal
notice on the hidden-chat client with two verified Delta accounts. Three sampled
player seconds match; this is UI/receipt evidence, not a synchronization milestone.
Inspected PNGs confirm those scopes. Initial `sv_say` probes exercised global HSC
HUD text, and the first control probe mixed keyboard/gamepad view ownership;
these are rejected probes, retained with explicit reasons, not native acceptance.

Binary SHA-256: `3d0913afd9b40ccf8eebcb4c00d651784f3790e7b1ff708a195900cabc000bda`.
Original cache/accounts/Spark unchanged. Owned jobs/runtime/map copies and
39,322,032B BMP scratch cleaned; compact traces/PNGs retained. Private mission
cinematics, full Black Echo, six independent clients, VR and other platforms stay
open. Spark `4339020` advances recovered radio authoring but still records no
retained combined candidate. No hosted jobs or push. The full goal remains active.

Optional XR holster draw (source base `604880d744`) adapts GoatH1's
`holsters_update` at `28f7932d`. The weapon-hand grip selects the next eligible
carried weapon via native inventory rotation. Forerunner dcc4c61ec8 adds live
reach to the animated body sockets already authored in Spark. The existing VR
settings expose Holster Draw. Win64 b7628331 passed 123 OpenXR input cases,
capability discovery and Spark private launch on Be Native bce7a0a3.
Physical holster fit and tracked peers, first-person holster visuals and
authored reload gameplay acceptance remain open.
[Win64 and same-machine LAN evidence](TEST_EVIDENCE.md#openxr-holster-draw).
The Vive wand profile supplies tracked grip/aim, trigger, squeeze, menu,
haptics and trackpad input through the same Windows bridge as Index and
Touch. Physical wand/Quest, paired headset play and headset timing remain
separate acceptance gates. [Controller evidence](TEST_EVIDENCE.md#openxr-vive-wand-profile).

Previous optional two-handed bracing (source base `45642bd8a2`):
`vr.two_handed` / `HALO_VR_TWO_HANDED`, off by default, adapts OpenH1
`baed7757`'s foregrip reach, grip hysteresis, smoothing, blend and one-handed
weapon exclusions through the existing OpenXR adapter. The support grip steers
both native eye-converged aim and native weapon posing. Input ticks alone advance
the filter; duplicate calls/eyes do not. Tracking, ownership, weapon/body/reference
changes and lost rendering release it; held input cannot reattach without release.
Support-grip WHITE action is reserved while enabled; assigned PTT retains priority.
No new renderer, hand mesh, recoil/damage change, inventory or network format.

Windows64 incremental compile/link PASS (`build/vr-two-handed-final-build.log`);
52 focused checks PASS (`build/vr-two-handed-final-checks.log`). Initial fixture
macro/positive-case/fault-control errors were corrected without weakening runtime
guards. Existing `build/native-two-handed-fallback/result.json` workflow PASSES
native menu/input replay with bracing enabled but XR disabled; inspected PNG
shows the menu. Binary SHA-256:
`bd03396236f1f249bed8fef4b5f93093a0506a03c03e37460a609dd045af45df`.
This does not prove physical bracing, stereo calibration, mixed-client VR or any
headset/platform acceptance. Reload/holsters and complete VR gunplay remain open.
Previous aircraft/banking/download evidence preserved, not rerun. Owned jobs and
disposable payloads stopped/removed; 9,830,508B BMP scratch cleaned, two PNGs kept.
Original assets, credentials and Spark unchanged; no hosted jobs or push.

Previous reviewed-cache distribution checkpoint (source base `0098e03c49`):
the existing `map_torrents.py` make/hash/share commands accept one explicit .map
file as well as folders. A creator can approve exactly a reviewed compiled cache
in a private native index without copying it into another project or approving
adjacent maps. Existing native trust, signed-index and payload checks remain;
no new registry, protocol, launcher or trust bypass. 14 tool checks PASS in
`build/map-explicit-approval-checks.log`, including real CLI index/torrent readback
and exclusion of an unreviewed neighbouring cache.

`build/native-delta-map-handoff-approved/result.json` PASSES: the client starts
without `fn_sqnav.map`, downloads all 110,032,772 bytes through native map sharing,
matches original SHA-256 `e71943d6...ae871c3` and spawns alongside the other verified
Delta account. Native join takes 21.485 seconds including startup; this is not a
throughput benchmark. 31 synchronized player seconds: zero position/aim error,
sampled mismatches or persistent divergences. Earlier `native-delta-map-handoff`
records the expected default refusal of a cache absent from the approved index;
its join failed, and the safeguard was not removed. Public seeding/index refresh
disabled only in the isolated private configuration; CE resources supplied locally.

Existing `88b70c81...d229f` Windows binary reused without rebuilding. Original
cache/account files unchanged; stopped runtime/map copies removed. Contract
records the exact existing settings Spark can adopt after reviewed cache approval.
This is private Windows co-op download/join acceptance, not the finished Black
Echo mission, resource redistribution, Internet performance or platform parity.
No hosted job, spending change, push or publication. Full goal remains active.

The current Win64 private LAN acceptance also covers Spark's CE609
gsmegaroad (bb36c99c). The default index refused the missing unapproved
cache. With a reviewed single-cache index, a fresh guest downloaded
matching bytes, saw the corrected map name and preview in the lobby,
then spawned and moved alongside the host. The existing transfer hook
now allows the lobby to retry its cached missing-map lookup. See
[the native comparison](TEST_EVIDENCE.md#fresh-guest-ce-map-transfer-and-lobby-refresh).
Spark Online packaging and recipient adoption, external community server
compatibility, and mixed Windows/Linux sessions retain separate acceptance.

The later Spark three-donor CE609 ZIP `e77bd4c4` installed exact cache
`5f9e9ee7` into the extracted Windows owner-review package. Local
System Link matched the host's bytes, rejected the stock CE cache of
the same name, and returned the restarted guest to the continuing
Slayer match with a steady third peer. Spark's exact-client invitation
preview passed. Dedicated Win64 now carries the validated CE family
name into the lobby and passed exact-cache gameplay with two local
clients. A third client restarted into a continuing dedicated match
with two steady peers. Join through a live invitation, authenticated
progression restart, independent computers and native Linux runtime
distribution remain open. See [native evidence](TEST_EVIDENCE.md#spark-ce609-recipient-and-local-session-recovery).

Previous authenticated aircraft continuation (unchanged engine `fe5fd79c86`):
`build/native-delta-squad-transport-redeployment/result.json` PASSES two verified
accounts' separate native insertions, queued Pelican evacuations, independent
durable banking, both crews' physical hub disembarkation and same-session native
redeployment. This closes the previously undriven second crew exit/redeployment
below. Each owner reserves exactly its two banked IDs, with the actual rifle and
pistol present on its native body. All four IDs remain distinct. First banking
does not settle the waiting squad. Both native squad completion callbacks fire.
No forced boarding, player teleport, synthetic settlement or engine patch.

Player comparison PASS: 439 seconds, zero sampled mismatches or persistent
divergences, position maximum 0.554902 and aim maximum seven degrees. Item
comparison PASS: 443 snapshots, zero out of step; all six sampled new host items
appear on the client. Inspected PNGs show both players back on foot at deployment
with recovered native weapons. Fixture device labels still contain authored
placeholder text; these captures do not establish finished mission UX.

Existing CE609 `23a8f945...cfa746` and binary `88b70c81...d229f` reused without
recompilation; original cache/account files unchanged. Owned processes stopped,
runtime/map copies and 9,830,508B BMP scratch removed; two PNGs and compact
records/traces retained. No hosted jobs, spending changes or push.
Scope is one Windows/OpenGL listen host plus one independent authenticated client
on the same machine. This is not six independent clients, Spirit serial dispatch,
private cinematics, a second flight after redeployment, VR, human acceptance or
the combined Spark Black Echo mission. Read-only Spark `aa7c7f3` has its next
native authoring check in progress, not a retained full-mission handoff.

Previous optional VR pickup checkpoint (source base `cfdad7dcfd`):
`vr.weapon_grab` / `HALO_VR_WEAPON_GRAB` is off by default. With controller aim,
the dominant grip can submit native pickup/swap for the currently offered world
weapon when the tracked hand is close enough. The native body range, exact object
ownership and host admission still decide pickup. No inventory grants, packet
changes, extra renderer or interaction manager. Adapts the credited OpenH1
`vr_grab.c` / `vr.c` policy at `baed77571d53abe32b27434b4ba869f11db00fe9`.

Release is required after focus/tracking/reference/body changes; held or firing
input cannot start pickup. Active grip push-to-talk retains priority. Enabling
pickup reserves the weapon-hand grip's native BLACK action during gameplay;
face-button pickup and the default disabled mapping remain available.

31 focused checks PASS in `build/vr-weapon-grab-final-checks.log`, including
reach, ownership, handedness, focus/reference loss, voice priority and negative
controls. Windows64 incremental compile/link PASS in
`build/vr-weapon-grab-final-build.log`. The initial missing-header build failure
was corrected before these final checks; no new toolchain was created.
`build/native-weapon-grab-fallback/result.json` PASSES the bounded offline native
Windows/OpenGL menu/input replay with XR explicitly disabled. Inspected PNGs
show the native menu; this is desktop fallback evidence, not VR interaction.
Binary SHA-256: `88b70c81fd210e5b271fb8c7c18e693c117df10b49aa05e6733604056b5d229f`.

Physical headset pickup/calibration, stereo, mixed-client VR and other-platform
acceptance remain UNVERIFIED. Physical reload/holsters and complete VR gunplay
remain unfinished. Prior banking/multiplayer evidence was preserved, not rerun.
Owned jobs stopped; disposable runtime/map copies and 9,830,508B BMP scratch
removed, two lossless PNGs and compact traces retained. No original game assets,
account material or Spark files edited; no hosted jobs, push or publication.

Previous authoritative rival-loot checkpoint (unchanged engine `55a4c63b22`):
two real verified accounts reverse host/client roles. The new Covenant/Grunt host
owns an actual previously banked pistol, reserves that exact ID and deploys it;
its incompatible rifle stays safely stored. The UNSC/Spartan rival in squad 2
kills it with actual projectiles, physically picks up that exact native weapon,
activates extraction, waits the native hold and walks back to bank it.

`build/native-delta-owned-gear-transfer/result.json` PASSES. The pistol's existing
ID appears once under the new owner and nowhere in the defeated owner's record.
Native object 21 moves from victim body 19 to the world and then survivor body 12.
The former owner's undeployed rifle remains byte-identical; all three owned IDs
are unique. No synthetic damage, forced pickup, teleport or settlement bypass.

`build/native-delta-owned-gear-redeploy/result.json` PASSES fresh processes:
the former owner opens its one-weapon/lost debrief, while the rival redeploys the
same two native weapons and transferred pistol ID. The old owner retains only
its protected rifle. Original accepted banks remain unchanged. Inspected PNGs
show the looted/redeployed pistol and the former owner's one-weapon lost report.

Player comparisons PASS 289 operation/63 restart seconds, no persistent
divergence or sampled state mismatches, position max 0.102903/0.067097 and aim zero.
Item comparisons PASS 293/67 snapshots, zero out of step; all ten/three sampled
new host items appear on the client. This is not latency/stress proof.
The earlier starter-kit baseline and observer failure remain in `9d84139f1a`
and unchanged `build/native-delta-pvp-loot{,-fixed,-redeploy}/` evidence.
No engine patch, rebuild or new harness was needed for this ownership case.

Read-only Spark `2a5839c` advances first-insertion NPC/escort authoring and
CE609 component readback. Its checkpoint explicitly disposes the test candidates;
a retained/reproducible full Black Echo aircraft/crew/mission handoff is still
needed for combined runtime acceptance. This is a content handoff requirement,
not an invented new engine interface or a claim its game sequence was tested.

Same binary `77781f69...d5e4a65d` and owned CE609 `e71943d6...ae871c3`; original
identities/map unchanged. Owned jobs/runtime/map copies and 29,491,524B of BMP
scratch cleaned; six lossless PNGs and compact records/traces retained.
This proves bounded Windows/OpenGL two-account serialized rival transfer and
redeployment, not full Spark Black Echo, simultaneous AI PvPvE, aircraft, six
independent clients, human, VR or other-platform acceptance. No new inventory/
network system, hosted job, push or publication. The complete goal remains active.

Previous campaign/co-op checkpoint repair (source base `389a685037`): successful
native saves now snapshot the existing guidance replay cache alongside the live
checkpoint metadata. A normal host revert restores that snapshot, resets replay
cursors and drops bindings to viewers/objects removed by current-roster repair.
Failed saves cannot replace it; a new map clears it. Both inherited checkpoint
layouts reuse one local marker-clear routine before restored host replay. No new
save layout, packet, protocol, quest system or inventory exception was added.

Both original defects reproduce in the existing guidance fixture. The affected
guidance/save/wipe checks PASS 53 cases; the existing queued-recovery check also
PASSES with its explicit client-clear observation. Its first compile attempts
lacked the installed MSVC include/link paths; the existing installation was
used, with no new toolchain. Windows64 incremental compile/link PASS:
`build/nav-checkpoint-paths-build.log`; focused logs share the checkpoint prefix.

`build/native-delta-nav-checkpoint-fixed/result.json` PASSES two authenticated
Windows/OpenGL clients: normal `game_save` writes a 20,971,520B native checkpoint,
the client changes from the saved flag to an object marker, and normal
`game_revert` restores only the saved flag. Both final PNGs are inspected.
Native revert is 175 ticks with clock held at 418; 15 player seconds and 19 item
snapshots PASS, zero position/aim difference or out-of-step items. Exact binary
`77781f69...d5e4a65d`, unchanged owned CE609 `e71943d6...ae871c3`.
The first native attempt (`native-delta-nav-checkpoint`) FAILS visual acceptance:
the flag returned but the later object marker remained. It exposed the second
inherited recovery entry point; its trace/PNGs and original driver claim remain.
The corrected check uses their shared clearing routine, not a packet workaround.

Original identities/maps unchanged; owned runtimes/maps/checkpoints and BMP
scratch cleaned, six lossless PNGs retained per attempt. No gear transaction;
saved-world banking stays suspended under the existing anti-duplication policy.
This is in-process native checkpoint guidance, not disk-resume, complete campaign,
full Spark Black Echo, human or other-platform acceptance. Read-only Spark
`01d108b` still lists unfinished NPC crew/seat/native compiled-mission handoff;
no new complete Black Echo aircraft candidate was accepted. No hosted jobs/push.

Previous co-op guidance checkpoint (source base `cdd004abbf`): native object
deletion now retires retained nav bindings for the exact viewer/target handle.
Flags and a reused slot's new salted handle survive. Cache compaction preserves
the existing eight-events-per-tick fair replay, so a moved tail is not skipped.
Client activation waits for a real target; deactivation still works after target
loss. Native callbacks, HUD capacity and ordinary HaloScript remain intact.

A native follow-up exposed a second concrete defect: named controls/scenery use
independent client-local handles. Nav events now reuse `object_find` and existing
optional name/definition fields, as scenery/device synchronization already does.
Legacy events retain exact-handle behavior; no packet layout/protocol change.
The old receiver cannot gain named-target resolution merely from compatibility.
Before-fix harness reproductions fail stale-body retention, pending-target
activation and named-handle resolution; all 40 focused checks PASS afterward.
Windows64 incremental compile/link PASS (`build/nav-named-{checks,build}.log`).

`build/native-delta-nav-lifetime/result.json` records two authenticated native
clients, three object replacements, separate flag/object views and real second-
client reconnect/requery. Initial/rejoined player comparison PASS 12/11 seconds;
17 initial item snapshots PASS. The unfiltered reconnect item comparison FAILS
seven differences before its authoritative clock/replica is ready; raw failure
is retained. From actual ready tick 930, 11 item snapshots PASS, zero out of step.
The rejoined body occupies slot 2 rather than old slot 1; this is not reconnect-
persistent squad ownership. Body-specific script calls must requery membership.

`build/native-delta-nav-named/result.json` PASSES final-source native named-target
guidance over three replacements: inspected PNGs show the remote object arrow
and a different host location flag. Player comparison PASS 13 seconds, zero
position/aim difference; 17 item snapshots PASS, zero out of step. Binary
`2c2a6e7d...4037fb61`, unchanged owned CE609 `e71943d6...ae871c3`.
The earlier combined-command attempt exceeded native telnet's line limit;
`native-delta-nav-ordering` retains that invalid result. The shorter-command
`native-delta-nav-supported` retains the genuine missing-remote-marker failure
that led to the named-object repair. Later print acknowledgments alone did not
prove either result. Forced event-before-replica ordering and capacity turnover
are harness evidence; native replacements are bounded, not same-tick proof.
No mission/banking repeat or persistence transaction. Original identities/maps
unchanged; owned runtimes/maps and BMP scratch cleaned, lossless PNGs retained.
Full Spark composition, six independent clients, human and other-platform
acceptance remain open. No hosted jobs, billing change, push or new framework.

Previous native carrier-reuse checkpoint (source `62bf118b47`, no engine rebuild):
two authenticated Windows/OpenGL clients ran the intact owned Library cache with
the existing authored `enc0` spawn selection. Seven carriers produced 26 native
infection forms in one wave; all 33 distinct tracked bodies reached final death,
score 3,300, and both survivors banked two weapons/four unique IDs. Thirty-three
cumulative births in the unchanged 32-entry table exercise actual entry reuse;
this is not 33 simultaneous tracked bodies or large-horde performance proof.
`build/native-delta-carrier-reuse/result.json` retains scoped native results.
Its overall driver FAILS on an observer regex that captured `c` from `child` as
another parent. Correct eight-digit handle readback and validated native records
prove those results separately; the mission was not rerun to hide that failure.

The preceding two-carrier check (`build/native-delta-native-carriers/result.json`)
records eight native children/all ten final deaths, score 1,000, one survivor's
two banked weapons and one casualty's native loss/zero reward. Its driver FAILS
because it demanded positive rewards for both players. No failed-run reward or
death override was added. Player comparisons PASS 77/54 seconds, no persistent
divergence; pressure has two transient aim differences (max 61 degrees). Item
comparisons PASS 81/58 snapshots, zero out of step; AI movement/damage/death PASS
47/24 snapshots and 767/535 unit comparisons. These sampled comparisons do not
claim every short-lived child's death was captured on both peers. No PNGs were
captured after the failed observers; human/visual/hardware acceptance stays open.

Owned native cache SHA256 `6560cd88...943d6b8`, unchanged binary `ae10c265...42c24f`.
Original identities/cache unchanged, voice/VR off, owned processes/runtime/maps
and 81,384,851B of cache/tag staging cleaned. Installed Invader failed to reconstruct
one native carrier particle-system tag during a minimal extraction attempt; the
intact cache was used instead, with no invalid-tag bypass or VFX substitution.
CE609 carrier conversion/Spark composition, full Zombies, human/other-platform
acceptance and large populations remain open. This cycle verifies the existing
source's native spawn/combat/recovery path; no new infrastructure/hosted jobs/push.
Read-only Spark `70e8366` advances native objective flags/personal squad guidance;
its moving-target, Windows and complete mission/game handoff remain open.

Previous Flood tracker checkpoint (source base `de7db7ac37`): native carrier
offspring can reuse completed dead entries in the existing 32-entry tracker.
Living enemies, unfinished native bursts and the current spawning parent keep
their slots. Each reused entry resets death/damager metadata; final-death score
and player kill credit remain once-only. Corpses stay with native garbage
collection. Invalid/partial/full-capacity spawns still abort. No larger arrays,
new spawner, packet or director; authored HaloScript ownership stays unchanged.

An existing-harness reproduction refused a valid child with an available dead
entry before the change. Nineteen focused pursuit/child checks then PASS; four
added partial-spawn/stale-handle/negative-control cases PASS. Repeated offspring
retain 32 entries and correct native kill totals; negative controls prove the
parent/pending-burst exclusions. Windows64 incremental compile/link PASS:
`build/firefight-children-build.log`; focused logs share that prefix.

`build/native-delta-flood-combat/result.json` PASSES two authenticated clients
against two loaded human Flood combat forms: native held-trigger projectile
combat using the existing aim diagnostic, two final deaths, one finite wave/
200 points and two independent escaped records with four unique banked weapons.
Player/item comparison PASS 18 seconds/22 snapshots, zero divergence/out-of-step;
AI movement/damage/death PASS 23 snapshots/48 unit comparisons, both deaths seen
by both peers. Two native PNGs inspected. Binary `ae10c265...42c24f`, unchanged
owned CE609 cache `053f24c1...328329c`; original identities unchanged, voice/VR off.
Owned runtime/maps and 9,830,508B of BMP scratch cleaned. The retained fixture
has combat forms but lacks carrier/infection dependencies: native reuse under
burst pressure, large hordes, full Zombies, human/other-platform acceptance remain
UNVERIFIED. This cycle delivers bounded offspring tracking plus a native Flood
combat/reward regression, without expanding infrastructure. No hosted jobs/push.

Previous endless-Survival acceptance checkpoint (source `46b23f5766`): the existing
director/Extraction path already implements optional evacuation; no replacement
or speculative engine patch was needed. `build/native-delta-endless-evacuation-ready/result.json`
now records two verified Delta clients, native endless wave start, separate real
control activations/ten-second holds, physical on-foot hub returns, two durable
escaped outcomes and four unique banked weapon IDs. The first escape leaves the
other living player's run active; only both completed banks end the director.
`build/native-delta-endless-redeploy-ready/result.json` PASSES fresh-process native
redeployment of those same four IDs and actual owned AR/pistol pairs, with stored
grenade ownership conserved and original bank seeds unchanged.

The operation driver overall FAILS after both native banks: it then requires the
second player to reach a point already occupied by the first. That failure stays
recorded; stopped logs/validated records separately prove the scoped native results.
Initial preparation and first restart drivers also fail premature wave readiness
and an incorrect zero-grenade assumption. Only unaccepted stages were retried,
without rebuilding/repeating the completed evacuation. Player comparisons PASS
62 operation/8 restart seconds (position max 0.075060, aim zero); item comparisons
PASS 66/12 snapshots, zero out of step. Native AI movement/state PASS 67 snapshots,
123 unit comparisons; no AI damage/death acceptance in this check. Binary
`6b1148df...e49ba6`; unchanged owned CE609 cache `053f24c1...328329c`.
Three retained PNGs inspected. Voice/VR off; originals/identities unchanged.
Owned runtime/map copies and 24,576,270B of BMP scratch cleaned. No hosted jobs/push.
This proves the existing on-foot endless evacuation/banking/redeployment slice,
not full Zombies, aircraft, Spark Black Echo, human or other-platform acceptance.
Read-only Spark `50837f2` advances native squad authoring; its combined mission
delivery/gameplay acceptance remains open. Full engine roadmap remains active.

Previous failed-BSP recovery checkpoint (source base `f729a63494`): the native
loader already restores the old BSP when its destination cannot load or fails
capacity validation. Its reconnect callbacks nevertheless consumed the pending
destination gather, ejecting/moving a remote passenger even though the source
area was restored. `players.c::players_reconnect_to_structure_bsp` now consumes
invalid or mismatched pending requests without relocating anyone, while still
invalidating player clusters. Matching successful classic co-op/split-screen
transitions retain their gather behavior. No new loader, world state or protocol.

The existing asset-free C harness compiles the real loader, reconnect and BSP
teleport functions together. Before the fix: refused-load passenger preservation
FAILS, forward co-op/split-screen PASS. Afterward: thirteen focused cases PASS,
including a negative control that removes the destination comparison; one added
failed-load-then-successful-retry case also PASSES. Logs:
`build/coop-bsp-baseline.log`, `build/coop-bsp-checks.log` and
`build/coop-bsp-retry-check.log`. Windows64 incremental compile/link PASSES
(`build/coop-bsp-build.log`, existing Expat import warnings). IO, collision and
movement are fixture boundaries; this is not native failed-load gameplay or
proof that all AI/world state rolls back. No unrelated native runs were repeated.
Spark's connected two-region delivery and bounded simultaneous residency remain
open under the existing contract. Spark/originals untouched, no hosted jobs/push.
This cycle fixes a campaign/connected-world foundation bug; no new infrastructure.

Previous controller-loadout checkpoint (source base `e0ed8fe766`): native controllers
share Reload/Use on X. The existing alternate hub actions now also accept held
Flashlight + Use: change the secondary at Loadout, or leave the stash safe at
Deploy. `player_queues_new.c::update_client_loadout_modifier_held` reads the same
existing queue's held Reload/Flashlight bits. Native flashlight toggling, ordinary
Use after release, crouch discard, host ownership and automatic Survival remain.
No packet, record, configuration, input state or XR binding layer added. Existing
Controls bindings apply; the existing OpenXR gamepad map is reused, hardware open.

Windows64 compiles (`build/controller-loadout-build.log`). Twenty-three existing
focused cases pass; twelve Flashlight cases/negative control pass after correcting
the test call to the existing single-case harness API. These reuse the same native
selection, retry, release, full-handle, death/disconnect, recovery and faction-kit
workflows. Existing SDL virtual-pad test input now accepts button chords such as
`pad1:lb+x`, refusing malformed chords, without changing normal inputs or sticks.

`build/native-delta-controller-loadout/result.json` records both verified accounts'
native SDL LB+X secondary choices, ordinary X after release, malformed-chord
refusal, exact private ownership and protected deployment. Its operation completes;
the overall driver FAILS later when its screenshot observer ignores a restarted
process overwriting a prior screenshot path. The actual frame is retained; no
capture/runtime repair was needed. `build/native-delta-controller-reopen/result.json`
then PASSES only fresh controller-X readback of those exact three/two-item records,
without repeating selection/deployment or missions. Native PNGs inspected.

Player/item comparisons pass 175/179 and 26/30 seconds/snapshots, zero divergences/
out-of-step items; position max 0.074471, aim zero. The interrupted first reopen
also has 11 seconds of agreement. Binary `bc42de27...ba141a`, unchanged objective
cache `0ee91a31...70616`; exact hashes remain in results. Original identities and
seed banks unchanged; voice off. Owned processes/copies/BMP scratch cleaned.
These are virtual controller actions with existing keyboard/stick approach, not
physical gamepad/OpenXR/Quest/Vive, other-platform or full mission acceptance.
Spark remains untouched. No hosted jobs or push. Complete roadmap remains active.

Previous stash-safe deployment checkpoint (source base `024e95820d`): Reload + Use
on the existing Deploy control leaves all stored weapons/grenades banked, using
the map's ordinary faction starter kit or currently carried native equipment.
Ordinary Use and automatic Survival still bring the saved loadout. The same
`gear_loadout` / `gear_reserve` now take an explicit choice; prepared reservations
remain authoritative across changed retry gestures. No record/schema/version,
packet, input state, inventory manager or Spark marker added. Existing loss,
refund, escrow and identity gates remain. Compact native help keeps both choices
visible. This lets successful runs accumulate loot beside safely stored gear.

Windows64 compiles (`build/starter-loadout-help-build.log`). Focused gear/terminal/
inventory regressions pass across the broad run and targeted follow-ups; the
initial two remaining fixture failures needed released Reload input before an
ordinary deployment and the updated deployment-signal negative-control call.
Both native faction kits and failed-kit rollback pass automated checks. Four
actual OS-lock/process-kill cases pass, including prepared/issued starter-only
records preserving banked items. Version-1 recovery is unchanged. Initial new
fixtures incorrectly assumed recovered items append and bypassed the existing
one-second refund retry; corrected the expectations, not runtime settlement.

Native `build/native-delta-starter-continuation/result.json` PASSES two verified
accounts' stash protection/recovery, host three-item secondary selection, exact
owned reservation and actual AR/pistol inventory, client native HaloScript
objective/activation/physical hub return/banking while the host stays separately
deployed, and fresh-process reopening of the client's three saved IDs. Player/
item comparisons pass 204/208 and 6/10 seconds/snapshots, zero divergences or
out-of-step items; position max 0.076085 and aim zero. Native PNGs inspected.
Binary `88320f7b...60405`, unchanged owned objective cache `0ee91a31...70616`;
exact hashes remain in the result. Original accounts and seed banks are unchanged.

Two earlier native drivers retain overall FAIL. `native-delta-starter-operations`
selected the older non-objective cache; both protected deployments passed before
it was stopped at the missing authored objective. `native-delta-starter-objectives`
then completed the first squad's native objective/escape/bank, but its driver
expected two new weapons instead of the actual one-weapon authored kit. The
first stash correctly grows two to three with both old items byte-identical.
Its real banks/unfinished second-account record seed the accepted continuation;
the first completed bank was not repeated. Their stopped comparisons also pass.
This is bounded acceptance across sessions, not one uninterrupted full mission.

Owned jobs stopped; runtime/map copies and preserved BMP/duplicate-log scratch
removed. No hosted job, push, original/Spark write or recreated toolchain. Full
Black Echo handoff, aircraft integration for this change, controller/VR and other
platform acceptance remain open. The complete engine roadmap stays active.

Previous loadout checkpoint (source base `20540dc0d9`): the existing hub terminal
now supports choosing the secondary independently with Reload + Use while keeping
the primary. Ordinary Use keeps cycling the lead pair; first use previews and
crouch-use keeps confirmed primary discard. The same compatible stash subsequence,
version-1 record/lock/atomic save, reservation, refund and recovery remain owners.
No new format, packet, menu manager or Spark marker. Two compatible items have
only one secondary for their primary, so that gesture then writes nothing.

The native input failure was real: device use precedes the body's current control
publication, and Reload is a one-shot latched action. Reading old body flags or
a temporary current-action snapshot both failed native held Reload + Use. Those
failures remain in `build/native-delta-secondary-loadout/result.json` and
`build/native-delta-secondary-current-input/result.json`. After two failures the
queue was traced; final `player_queues_new.c::update_client_reload_held` reads its
existing full-player held flags. The temporary snapshot/hook changes are removed;
ordinary native action latching and medical control are unchanged.

Windows64 compiles (`build/secondary-held-input-build.log`). Initial 120 focused
gear/terminal/inventory checks pass; seven final held-input/selection cases pass,
including a broken-body-input negative control. A further tightened queue absence/
full-handle case passes. Earlier 36 input/medical checks passed during diagnosis;
they are not additional distinct final tests. Larger-stash coverage proves all
12 ordered pairs of four owned items, exact identities/quantities, compatibility,
uncertain-save retry, reopen, reservation/refund, banking and redeployment.
The first four-item test setup omitted its fourth object handle; corrected that
fixture input without weakening runtime inventory admission.

`build/native-delta-secondary-held-input/result.json` PASSES two authenticated
accounts' actual keyboard Reload + Use, independent ordinary-Use choices and
fresh-process reopening of the exact selected records. Both native stashes have
two items: larger-stash selection/grant/recovery remains automated-only this cycle.
Player/item agreement passes 44/48 and 23/27 seconds/snapshots, zero divergences/
out-of-step items; position max 0.066873, aim zero. Native PNGs inspected. Binary
`e57f6edd...36b6b`, unchanged aircraft cache `23a8f945...fa746`; exact hashes in result.
Original accounts/seed banks are unchanged; voice off. Owned jobs stopped, runtime/
map copies and losslessly preserved BMP/duplicate-log scratch removed. No hosted
run or push. Controller/VR selection and full Black Echo remain open.

Read-only Spark `0f61442` now composes native faction kits, aircraft-relative
cameras, recovered mission radio and protected HUD with both mission transports.
Its checkpoint records compiled caches as disposed test output, not a retained
combined Black Echo handoff. Contract updated with that exact remaining delivery/
native-acceptance gap, without rebuilding or modifying Spark. Full goal active.

Previous operation-radio checkpoint (source base `a6f7b06bde`): native Delta TEAM
radio now uses existing authoritative squad membership, or native faction when
unsquadded, instead of broadcasting across all co-op operations. Unknown/pending
or restored membership and mixed-group split-screen machines are isolated.
Ordinary co-op, party/proximity, capture controls and native teams remain intact.
No new transport, packet, membership manager or Spark marker. Existing squad
notices/settings help explain the channel. Windows64 compiles; 35 focused checks
pass, including native membership/restore and actual inherited routing tests.

Two verified Delta accounts' synthetic-tone sessions prove faction/same-squad
TEAM reception, separate-squad isolation, live regrouping and TEAM beyond the
15-unit proximity range (minimum sampled separation 24.15). Existing evidence:
`build/native-delta-squad-radio/result.json` and `build/native-delta-squad-radio-regroup/result.json`.
Both drivers retain overall FAIL after those completed phases: respectively an
unlogged leave-message expectation and an unreached exact movement target.
No engine workaround was added for either driver. The final range-only run,
`build/native-delta-squad-radio-range/result.json`, PASSES nearby proximity and
refusal at 20.866 units with normal continued encoding. It uses the final restore
privacy fix, binary `30a989a0...b7169`; exact hashes remain in each result.
Player/item agreement passes 112/116, 124/128 and 28/32 seconds/snapshots,
zero divergences/out-of-step items; largest position difference is 0.067268.
The unchanged native cache is `23a8f945...fa746`. No duplicate transport/bank run.

Tone replaces capture: neither physical microphone opened; original identities
are unchanged. Owned jobs are stopped, disposable runtimes/maps/tone files and
2,386,971B of duplicate debug logs removed. Human sound, headset/microphone/PTT,
six independent clients, restored/mixed-local native behavior, browser, other
platforms and cross-region acoustics remain unverified. Spark authoring is
unchanged. Live GitHub workflows retain manual-only builds and guarded auxiliary
jobs; the owner's billing-block annotation does not authorize raising budgets or
starting hosted work. No hosted run, spending change or push. Full goal active.

Previous serial-transport checkpoint (source base `092ea348b3`): the unchanged
native aircraft cache now passes both authenticated one-player squads' separate
insertion, physical evacuation boarding, pilot return/landing and independent
durable banking in one session. Squad 1 banks while squad 2 stays ready in the
field; the shared pilot then accepts the waiting pickup without another insertion.
Both owner records are idle with two items each, four distinct item IDs, and both
native squad completion callbacks fire. This closes the earlier second-boarding
input blocker, not six-client, full Black Echo or private-cinematic acceptance.

The input correction preserves the previously working initial approach and stops
restarting its circle when the nearest seat changes. Final evacuation approaches
the native seat point rather than only its entry-animation endpoint, which was
below the local floor in the failed run. `units.c::unit_find_nearby_seat` already
accepts either point within the unchanged <1.0 distance. No engine range, collision,
seat admission, pilot, cache, transport/settlement gate or player placement changed.
`build/native-delta-squad-transport-seat/result.json` passes 398 player seconds/
402 item snapshots, no divergences/out-of-step items, position max 0.551157 and
aim max two degrees. Native final PNGs are inspected. Actual binary is the prior
`704e303e...c2ff`; exact binary/cache hashes remain in that result. The second crew
is still aboard after banking; its final hub disembark/redeployment was not driven.

The reproduced screenshot replay failure is repaired in the existing optional
test-input path: one-shot screenshot/capture/pointer actions reset when a new
script starts instead of inheriting the preceding script's last step number.
Three real-source baseline cases fail before the fix; all 17 existing/extended
input checks pass, including a duplicate-action negative control. Windows64
compiles (`build/input-replay-build.log`). `build/native-input-replay/result.json`
passes two identical step-zero screenshot commands in an isolated native main menu
on the new `65aeffbc...b27c8` binary. This is a test-control repair, not another
capture backend or rendering/gameplay feature; no gameplay simulation changed.

Original identity hashes are unchanged. Owned processes/copies are stopped and
removed; four losslessly preserved BMPs (19,661,016B) and duplicate debug files
removed. Earlier input failures and accepted banks remain preserved. Full Spark
mission, six independent clients, Spirit serial dispatch, private presentation,
other platforms/hardware and the complete engine roadmap remain open. No hosted
jobs or push; the persistent goal remains active.

Previous stash checkpoint (source base `5ffba191bf`): the existing native debrief
now pages through every owned stored weapon after the run report, including gear
unavailable to the current map/body. It shares `gear_item_available` with loadout
selection. Crouch-use reviews that exact item; a separate delayed crouch-use
confirms discard, while ordinary Use cancels/pages. Owner, full body, generation,
idle phase and native hub/life gates remain. Loadout filtering, at-risk gear,
grenades, record format/locking and network packets are unchanged. Published
deletions retry without selecting another item, including after preview expiry.
No new inventory/UI manager, editor operation or authored marker is required.

Windows64 compiles (`build/stash-browser-build.log`). Forty-five focused existing/
extended stash, debrief, notice and discard checks pass, plus one stale-preview
negative control. The initial six browser cases fail against the old source;
existing report-wrap expectations now include the appended stash pages. An older
test's blanket wrong-cache discard refusal is replaced with explicit owned-ID
deletion and unchanged incompatible-loadout refusal. Runtime admission is not
relaxed to make stored content equipable.

Native `build/native-delta-stash-browser-controls/result.json` verifies two bound
Delta accounts' separate stash views and normal crouch/Action confirmation removing
only the displayed unavailable weapon. The other owner's complete record stays
byte-identical. That driver's overall result FAILS at a later screenshot, whose
step index matched the preceding capture; completed deletion remains separate
evidence. `build/native-delta-stash-browser-reopen/result.json` then PASSES fresh
processes opening those exact saved records: zero/two stored weapons, unchanged
remaining item identities and grenades. No repeated deletion or reward grant.
Player comparison passes 68/35 seconds, zero divergences (position max 0.066250/
0.067083); item comparison passes 72/39 snapshots, zero out-of-step items.
Inspected PNGs show both stashes, explicit confirmation/completion and restart
state. Binary `704e303e6872af2e1880a45d9dcb48d8e8586a6d6fe36f592525122dd396c2ff`;
owned CE609 `063f0f5091b3f357bebd1711051c18afa7dc9b23ede430e38ca7d1d8d3ff548d`.

Seeds were isolated copies of prior accepted native Survival banks, not fabricated
identities/rewards. The first setup rejected still-deployed transport records
before launch; the first UI attempt separated crouch/Use tokens, paged instead,
and left records unchanged. Both failures remain recorded. Original identities,
prior banks and reusable source are unchanged; stopped runtime/map copies,
78,644,064B of losslessly preserved BMP scratch and duplicate debug files removed.
Deletion remains idle-only. Full Black Echo, rarity/upgrades, hardware and other
platform acceptance remain open. Read-only Spark `b24bac4` reports composed faction
kit compilation but explicitly not a complete delivered/gameplay-accepted mission;
relative cameras/radio and faction alignment remain its next authoring work.
No hosted jobs or push. The complete engine goal remains active.

Previous reinforcement checkpoint (source base `8efc4a537d`): the inherited co-op
dropship release loop removed queued extra AI before checking native actor
allocation. It now consumes a queued rider/placement offset only after success,
retrying at the existing four-tick interval. Craft destruction/stale handles still
discard that craft's queue; host authority and native encounter/squad/defaults
remain. Two real-source before-fix failures reproduce lost reinforcements; all
26 existing/extended vehicle checks now pass, including five release cases and
two negative controls (`build/rider-release-regression-checks.log`). Windows64
compiles (`build/rider-release-build.log`). The first test setup duplicated an
existing harness macro; that was removed before recording the gameplay failures.
Recovery under actual native pool pressure remains UNVERIFIED; this is not
large-horde or finished mission acceptance. No new queue/AI system or asset edits.

The bounded `build/native-delta-squad-transport-replan/result.json` attempt was
stopped early: one actual insertion/landing/disembarkation passed, but replanning
on nearest-seat changes repeatedly reset the second initial boarding approach.
Both serial recoveries remain unverified. This input adapter correction is not
accepted; no native boarding/collision regression was reproduced or patched.
The unchanged aircraft cache and prior accepted results remain. Original identity
hashes are unchanged; owned jobs/copies and redundant debug copies are removed.
Do not repeat the route unchanged. Read-only Spark `defc08c` now reports composed
seven-objective Pelican/Spirit CE609 variants and checked pilot graph bindings;
the contract replaces the obsolete technology/pilot-composition requirements.
Actual combined-map flight/gameplay delivery/acceptance remains separate. No
hosted jobs, push or publication. The complete engine goal stays active.

Previous Survival checkpoint (source base `5240fdad3b`): the existing director now
holds wave progression while everybody is incapacitated, pending native death or
awaiting a paid respawn. It verifies full player/body ownership. Only exhausted
actual deaths start the full three-second defeat grace; a standing survivor
resumes progress. Existing lives, spawn grants, outcome and gear owners remain.
Firefight global/equipment notices now reuse Extraction's chat/native-HUD fallback
and controller scope instead of duplicate overlapping HUD formatting. No new
director, UI system, packet, persistence format or Spark authoring interface.

Thirty-six focused Survival/evacuation/notice checks pass in the existing harness
(`build/survival-notice-checks-checks.log`), including real-source paid-spawn,
salted-owner, downed/death-grace cases and three negative controls. Five of seven
new wipe cases fail before the fix. Windows64 compiles; the final incremental
build is `build/survival-notice-build.log`. Existing Expat import warnings remain.

`build/native-delta-survival-wipe-fire/result.json` passes a finite native two-wave
Survival loop with two authenticated Delta clients: actual AI/projectile combat,
two enemy deaths, six seconds all-downed without victory or bank, controlled
authored aid, ordinary native biofoam revival, victory and both owners' durable
unique recovered gear. The host then returns to pregame (native debug line 1366).
Controlled authored damage/aid and diagnostic aim are fixture inputs, not human
play or the finished Zombie map. Player comparison passes 27 seconds with zero
divergences; 31 item snapshots have zero out-of-step items and all seven new host
items appear. Native actor comparison passes 32 snapshots/65 unit comparisons,
maximum position difference 0.242188, both peers seeing two damaged/killed enemies.
Core binary `a9ae29054fc64bac1343ed3c981d625a75c2386dd3a085599d69b1ee9b5906ad`;
owned CE609 cache `053f24c19f53e560c2ce4adc836d59077246942154f67ddbc0c724024328329c`.

The first native setup (`build/native-delta-survival-wipe/result.json`) did not
fire: its menu-wait input overrides the held-trigger diagnostic. It timed out
without clearing waves; correcting ordinary trigger input, not engine behavior,
produced the accepted run above. Its captures exposed overlapping native status
text. After sharing the existing notice path, the short display-only followup
`build/native-delta-survival-notices/result.json` passes: both inspected PNGs show
readable wave/equipment chat, nine player seconds have no divergences, and no
banking/restart acceptance was repeated. Final binary
`694420187afef45ee28e7ca7d5754b3709c7565ee651f9685b596faa681b81d1`.
The native device prompt's placeholder string belongs to the owned fixture.

Original identities and reusable source inputs are unchanged. Owned processes
are stopped; disposable runtime/map payloads and losslessly converted BMP scratch
are removed, compact logs/PNGs retained. Native paid-respawn acceptance, full
Zombie Apocalypse, late joins, human/hardware and other-platform acceptance remain
open. Existing Spark aircraft-composition and second-squad steering limits below
are unchanged; this cycle advances independent gameplay rather than rerunning them.
No hosted runner, paid service, push or publication was requested.

Previous shared-transport checkpoint (source base `0f73f18e05`): existing boarded
outputs now derive participating squads from physical passengers/current operation
epochs. Another unboarded squad of the same faction cannot veto departure at the
hub or LZ. Requesting members of an aboard squad still wait for activation/seats;
mixed actual crews participate, stale operation passengers refuse departure and
unsquadded crews retain the previous whole-faction behavior. No flight registry,
packet, gear authority or native boarding/collision limit was added or weakened.

The existing native HSC fixture reuses its insertion/extraction legs as static
helpers. Its existing loop can serve another insertion while a squad stays in
the field, or an outstanding pickup after return without a fresh insertion. It
keeps the call control available and still waits for durable banking and actual
disembarkation before reuse. This is one shared aircraft, not concurrent private
aircraft/cinematics. Seventy focused transport cases pass (69 in the main run,
one added stale-operation case); Windows64 compiles and the owned native HSC/CE609
cache compiles. Initial new fixture setup bypassed the ordinary owner-open step,
which correctly cleared unowned membership; the fixture now opens gear before
assigning its test membership. The corrected baseline reproduces three departure
veto failures before the runtime fix; same-squad waiting already passed.

`build/native-delta-squad-transport-fixed/result.json` has PARTIAL native acceptance:
two authenticated squads physically complete separate insertion trips. Squad 1
then physically evacuates/banks two items while squad 2 stays ready in the field.
After the first crew's normal disembarkation, the pilot accepts the waiting second
call and lands for pickup without another insertion. Squad 2's boarding/banking
is UNVERIFIED: its steering retained a seat-4 approach after the native nearest
seat changed to 1 and stopped outside the preserved <1.0 interaction distance
(>=1.10). The aircraft is landed/unlocked/healthy and the diagnostic's native seat
admission succeeds; no engine interaction regression is established. An exhausted
approach will be replanned when the selected seat changes; that adapter correction
is unverified. No third unchanged route run or speculative boarding-radius patch.
An earlier partial run was stopped to fix driver phase accounting before later
evacuation, rather than treating old insertion counters as an exit instruction.

Stopped-log comparison passes 582 player seconds and 586 item snapshots, zero
divergences/out-of-step items, position max 0.866070 and no aim mismatch beyond
one degree. Durable records show one owner banked and the other still deployed;
overall workflow completion remains false. Binary SHA256
`d67daf2ea6bd9cde361c53caedc32be6d0862bccd5b2961fd535654b8b1d2f33`;
cache `23a8f945f5b0d056d7b693cc82651a66b40a8111c28b39abc82d9773ebcfa746`.
Original identities/source are unchanged and stopped runtime/map copies removed.
Full Black Echo, both squads' completed serial recovery, six independent clients,
Spirit dispatch replay, private presentation and other platforms remain open.
The complete engine goal stays active; continue independent engine work rather
than repeating this unchanged steering case.

Accepted crowded-rescue checkpoint (source base `f7bdca9d02`): held Action keeps
an existing valid treatment stable and selects the nearest available allied
casualty for a new treatment. Lower player slots no longer divert it. Busy
caregivers, native faction/collision/range, damage, pending death, interruption
and once-per-tick progress remain protected. Existing medical/inventory owners
remain; no squad-only rescue restriction, new state manager or packet was added.

Native execution exposed another real defect: scripted current-vitality repair
still reached every player despite the existing authored-action policy, silently
repairing the first casualty during second-casualty preparation. The current
setter now respects that policy; default legacy party-wide repair is preserved.
Maximum-vitality scaling remains campaign-wide, not a newly supported per-player
replication capability. Actual before-fix failures cover both targeting defects
and the repair-routing defect. Thirty focused medical cases (including corrected
negative controls) and eighteen existing co-op action cases pass. Windows64
compiles (`build/medical-target-vitality-build.log`). The initial nearest-target
negative mutation caused an unused-variable compile failure; its corrected fault
keeps the variable read and reaches the intended failing gameplay assertion.

`build/native-medical-target-selection-fixed/result.json` records three local
native split-screen bodies. Ordinary held Action treats player 2 first despite
player 1 becoming eligible closer to the healer, then treats player 1. Both
five-second revivals preserve the original bodies. Tick 630 reads healer health
1.00 and both recovered players 0.25. Original identity hashes are unchanged;
no credentials were copied into this offline probe. The screenshot wait FAILS:
the probe omitted its destination directory. Its overall runner result remains
false, while health/treatment-log acceptance is separate; no image or independent
client acceptance is claimed. Future probe setup creates that directory; no
third native run merely repeats these completed rescues. The first failed probe
also incorrectly assumed an offline runtime could not generate its own local
identity file; cleanup was completed and that assertion removed. Stopped runtime/
map copies are removed. Native fixture source is retained; the reusable squad
source is restored to its prior accepted hash. Existing banking and authenticated
two-client evidence remain accepted without repeating them.

Read-only Spark `4249bb5` now reports a composed seven-objective native core,
with repaired Flood/route BSP diagnostics, rather than the earlier two-beat work.
It still explicitly requires creation of the not-automatically-placed technology
weapon after retiring the original startup, plus full pilot/crew and aircraft
controller composition before delivering the combined CE609 mission. The existing
contract is updated; Spark files were not modified or rebuilt. Full mission,
independent six-client, maximum-health-per-player and other platform/hardware
acceptance stay open. The complete engine goal remains active.

Accepted squad-guidance checkpoint (source base `b27833e172`): the existing co-op
nav cache now retains the configured players' and native teams' four-marker
budgets. Two six-member squads' two markers each previously retained only 16/24;
both host/client failures are reproduced before the fix. The native four-marker
HUD/save layout is unchanged. Existing event replay sends at most eight markers
per tick, keeps its cursor across refreshes and retries queue congestion without
starving later squads. No new packet, marker manager, quest or identity system.

Windows64 compiles (`build/squad-guidance-build.log`). Twenty-five existing
marker-harness cases cover the enlarged bounded cache, per-view isolation,
deactivation, busy-queue retry/fairness and three new negative controls; ten
medical-guidance regressions pass after sharing the native constant through
`hud.h`. These bounded source checks are not twelve independent clients.

`build/native-delta-squad-guidance/result.json` passes two authenticated clients'
separate objectives, durable banking and first-squad same-ID redeployment:
170 player seconds/174 item snapshots, zero divergences/out-of-step items.
Its visual guidance check FAILS: a waypoint on the shared collectible disappears
after the first squad picks that weapon up. The exact cause belongs to this
owned fixture's authoring, not Spark or an engine regression. Original HSC and
failed client screenshot remain. Only that authored target was corrected to a
native cutscene flag; no runtime rebuild or repeated banking test was needed.

`build/native-delta-squad-guidance-flag/result.json` passes the focused native
Windows/OpenGL check. Inspected PNGs show only the host's extraction marker
(15.1m) and the client's still-active artifact marker (22.4m), after the first
artifact pickup. Player/item comparison has zero divergences/out-of-step items.
Both sessions use binary SHA256
`1c38a681660ea2baab3e1e7e6ca578224c30abc9c26d2f9beacb05d3ba399d53`;
corrected cache `e71943d678379b44decc2373e39ad89afde535ae42ab6c0ca9fd8b20aae871c3`.
Original identities and accepted squad/objective caches are unchanged. Stopped
runtime/map copies and raw BMPs are removed; four PNGs, compact evidence and the
owned reusable fixture remain. Spark's contract now gives native marker calls,
limits and the stable-location requirement. Full Black Echo, six independent
clients, scoped audio/cinematics, native late joins under a full marker budget,
VR and other platforms remain unverified. The complete engine goal stays active.

Accepted return-feedback checkpoint (source base `8ed77de466`): normal network
Extraction notices and debrief pages share the existing chat layout. Complete
text/controller prefixes fit the existing notice packet; chat owns wrapping.
The local native HUD remains the fallback for offline/hidden chat, with its
record budget and opposite display order preserved. Global chat notices are
queued once per machine, while native HUD fallback still addresses each local
view. Return/squad summaries are shorter; the duplicate report formatter is gone.
No new renderer, notification manager, packet, save or Spark input was introduced.

Windows64 compiles (`build/extraction-notice-fallback-build.log`). Thirty-six
focused notice/debrief/medical/identity cases are covered by the main run and
the corrected native-prefix word-boundary expectation; tail fault controls pass.
`build/native-delta-extraction-feedback/result.json` passes two authenticated
clients' normal return displays: inspected host/client PNGs have readable reports
without the overlapping large HUD text. Comparison: 94 player seconds/98 item
snapshots, no divergences/out-of-step items. Its binary SHA256 is
`c6019e385f93d88496410b6ee8a526412ccb97c08bf9dd60f52933b4c4c566fd`.
`build/native-delta-extraction-feedback-fallback/result.json` separately verifies
the hidden-chat host's four native HUD rows in correct order and the visible-chat
client's report. Comparison: 123 seconds/127 snapshots, no divergences/out-of-step
items; current binary `2a741d7f3861c4d1ee4c141fcd3ae31fc4309586ec1b5d947d8ef74ae59a20be`.
Both use the unchanged accepted `25d28447...` cache. Original identity files are
unchanged; stopped runtime/map copies and raw BMPs are removed, four lossless PNGs
and compact evidence retained. These UI probes exercised normal banking; accepted
restart/redeployment, objective and aircraft evidence was retained. Standalone offline
startup, split-screen/VR/human acceptance remain open; remote hidden chat retains
its inherited console behavior. The complete engine roadmap remains active.

Accepted authored squad-objective checkpoint (source base `39c45fc17b`): ordinary
static HSC helpers select only living, verified participants in the squad's current
operation. Existing authored co-op policy is required. Optional native readiness
groups gate extraction independently, cancel revoked readiness before escrow and
rearm at a new confirmed deployment. Native HSC still owns objectives, with no new
quest/save/packet system. Native list allocation now reports reference exhaustion
without inventing members, allowing queries to discard incomplete lists safely.

Windows64 compiles (`build/squad-objective-build.log`). The existing Extraction,
co-op gate/action and stale-object harnesses cover 322 cases across the regression
run and focused corrections. Test adapter signatures, Windows CRT naming and an
ambiguous fault anchor were corrected; no production protection was weakened.
The real native accessor verifies the safe fallback index 32767; negative indices
select the first object and are not used. Native HSC/cache compilation passes.
`build/native-delta-squad-script-objectives/result.json` passes two authenticated
Delta clients' separate native volume objectives, readiness, physical return,
banking, callbacks and same-ID redeployment while the other squad remains deployed.
Each owner banks one distinct item. Player comparison: 166 seconds, zero
divergences, position max 0.075134, no aim mismatch. Items: 170 snapshots, zero out
of step, all four new host items seen. Original identity files are unchanged.
Cache SHA256 `0ee91a31da3ef28725f98e4a1dbf0d3a4fa172766b09c9dc3f0baf9355470616`;
gameplay binary `4ffa99f1bdb0fffa7e2983005b3458457d657099e3d8a173bd6fc1dfa7a60b87`.
Existing discovery/reference client now negotiate `extraction.squad_objectives.v1`;
the actual preceding executable lacking its advertisement is refused. Twelve
discovery cases pass across the main run and corrected stale network expectation.
Advertised protocol 45/native layout 44 remain unchanged. Metadata-only final
build SHA256 `20259a4d2143d83cdb37b6d153da6e52cff865338232f23650fee91fddad6310`;
gameplay was not repeated for that metadata change. Stopped native/discovery copies
are removed; owned source/reusable fixtures remain. This accepts two single-member
squads' trigger objectives/settlement, not full Black Echo, six clients, rescue/
combat here, alliances, scoped presentation, per-squad aircraft, persistent squad
membership, other platforms or hardware. The complete roadmap remains active.

Accepted squad checkpoint (source base `b10d91264e`): optional native hub terminals
select host-owned six-member squads inside existing Extraction runs. Membership
requires existing gear identity/locking, matching factions and ordinary powered
control use. Gear remains per owner. Active members cannot switch squads/factions
or redeploy over unfinished squad operations. Reusable squad completion callbacks
follow actual durable survivor settlement; another deployed squad does not block
them. Disconnect/slot reuse and owner changes do not inherit membership.

Windows64 compiles (`build/native-squad-build.log`). The existing Extraction
harness covers admission, capacity, pending writes, loss, independent callbacks,
redeployment and legacy behavior. The regression run and focused corrections/
negative controls cover 232 cases; compact logs are `build/native-squad-*.log`.
Test adapters now declare fatal exits correctly, and the old departed-refund fault
removes both existing refund protections instead of falsely expecting one removal
to lose equipment. No production refund/transport protection was changed.

`build/native-delta-squad-settlement/result.json` passes two real authenticated
Delta clients normally selecting different squads and deploying. Squad 1 banks
two unique items, wakes its native HSC callback and redeploys those same saved IDs
while squad 2 remains deployed. Squad 2 then banks its own distinct item and wakes
its own callback while squad 1 remains deployed. Player comparison: 122 seconds,
zero divergences, maximum position difference 0.086464, no aim mismatch. Item
comparison: 126 snapshots, zero out of step; all five new host items seen.
Cache SHA256 `25d28447a49aa4ddf849729f1890b1ccaad78bb4b9c55be30c2bbc4ba1a45196`;
binary `06f50ed1253d89334f81e767219467938fa94afc2a58b0dacec4fb61d8c1e696`.
Original identity files are unchanged; all stopped runtime/map copies are removed.
One reusable compiled fixture remains with its existing owned source tags.
Earlier input attempts exposed a terminal beside a parked aircraft, cabinet
approach and an over-eager log assertion; corrected in disposable authoring/input,
with collision, normal interaction and all settlement gates preserved.
This accepts two single-member squads' native selection/settlement/redeployment,
not six independent clients, squad objectives/alliances, scoped cinematics/audio,
same-faction aircraft scheduling, persistent squad membership, full Black Echo,
other platforms or human/headset acceptance. Those requirements remain open.

Accepted usability checkpoint (source base `9eb95de7e8`): Server Setup -> Co-op
Options -> GAMEPLAY now selects CLASSIC, FIREFIGHT or EXTRACTION through the
existing settings writer. The latter two are exclusive host choices; Classic
preserves authored HaloScript encounters. Extraction still requires a compatible
native solo map. No new config format, director, launcher or packet was added.
Fourteen focused existing menu cases pass (`build/operations-mode-menu-tests.log`),
and the incremental Windows64 build passes (`build/native-operations-mode-build.log`).
The actual offline native menu saves Extraction, reopens it after process restart,
preserves it on Cancel, then saves Firefight and Classic with the competing mode
disabled. Rendered selection/help and restart captures were inspected.
`build/native-operations-mode-menu/result.json` records binary SHA256
`d52975701a076279b6132e33980dfc5036f704db07ccf62b7ce509d87ccbb60e` and unchanged
original UI inputs. This verifies menu/settings only, not a new mission or
multiplayer acceptance. Stopped runtime/input copies and BMP scratch are removed;
compact PNGs/logs remain. Accepted transport checks below were not repeated.

Accepted transport checkpoint (source base `39ca3cd9a7`): the existing native transport
HSC now shares one configurable flight/boarding/settlement loop for Pelican or
Spirit. It resolves the named craft when used (globals initialize before objects
are placed), tests the single aircraft directly, recognizes both native passenger
seat families and exports both existing durable-completion callbacks. Rejected
hub bindings now report the actual faction/profile/body/signal indices; no
admission, identity, flight, collision or bank gate was weakened.

Windows64 compiles (`build/native-spirit-admission-build.log`); both native HSC
bindings compile. `build/native-delta-spirit-normal-controls/result.json` passes
two distinct authenticated Delta players selecting Covenant/Grunt, preparing real
equipment, normal boarding, seated insertion, native landing/disembarkation, empty
hub return, recall, pickup landing, physical evacuation boarding, departure camera,
loaded hub return and banking one unique item per owner. Fresh native processes
redeploy the same two saved IDs with matching actual weapons. Existing comparison:
390/89 player seconds, no divergences under its existing tolerances; one transient
18-degree aiming mismatch in the operation, none after restart. Item comparison:
394/93 snapshots, zero out of step. Both departure PNGs were inspected.
CE609 SHA256 `bc2b80b52d519e166c318bd1d8c24a585c1b94a7965222a3fb10524ddc2b5f25`;
binary `a6360793da5abebfc251268bf1a95959c9bb5335432419d5b3906c1730d12650`.
This accepts the owned transport fixture, not the complete Spark mission, combat/
rescue in this cache, opposing simultaneous squads, other platforms or human/VR
acceptance. The previously accepted Pelican cache and original fn_native are unchanged.

The owned Spirit uses its actual native model/animation/collision/physics, a
compatible Grunt pilot variant whose graph supports its exact driver label, and
a measured AI throttle budget of 0.30. The initial 0.65 approach coasted outside
the pad. Hub/LZ volumes were not enlarged. Authored duplicate groups and a missing
pilot animation label were corrected in disposable content. Input-driver repairs
(crew preparation order, ordinary button approach and stick-step tolerance) are
verification overhead, not engine features; no new test framework was added.
All stopped runtime/map staging and BMP scratch are removed; compact logs, PNGs,
owned source tags and gear evidence remain. Original identity files are unchanged.
No hosted CI run, push or publication was requested. Full roadmap remains active.

Accepted Pelican checkpoint (source base `a3c820a142`): two distinct authenticated Delta
clients complete the physical Pelican roundtrip in the owned Windows64/GL fixture
`build/native-delta-transport-complete-crew/result.json`. Both normally board,
fly/land/disembark, request extraction, board the returning aircraft, depart through
the native camera, arrive at the actual hub and bank four unique items across two
owner records. Fresh processes redeploy both owners with the same saved item IDs.
Player comparison: 244 player seconds in the operation and nine after restart,
zero divergences under the existing tolerances. Item comparison: 248/13 snapshots,
zero out of step. Original identity files are unchanged. Native CE609 SHA256
`dccd58c9d9703ae5702aaf6df363d163f38b7dc4c7b28940fd6a417447ab2c2b`;
binary `54414ece225094553a99beb42345fcfc21eeaa4b120aa5ca1736e1d8951f10cd`.
This is bounded native transport execution, not the complete Spark mission,
combat/rescue in this fixture, Spirit flight, human acceptance or VR proof.

Configured human-plane movement uses the aircraft's native world origin while
preserving pilot perception. Final grounded settling uses the existing authored
destination tolerance, not an invented clearance multiplier, and does not interrupt
a valid recovery path. The fixture's four-unit final radius matches its native
aircraft physics radius; unchanged hub/LZ volumes and real collision/boarding/
settlement checks remain mandatory. Camera offsets are object-relative; native
Invader angles are radians, with orientation derived through Halo's native Euler
convention. Departure frames from both clients show the aircraft. Earlier mistaken
degree/angle assumptions are corrected in the existing owned source profile;
historical failed evidence remains. No taxi controller or new flight engine remains.
Windows64 compiled (`build/native-plane-native-radius-build.log`); previous 13
actor/readback and 51 transport checks remain accepted, not repeatedly rerun.
The earlier serial-boarding probe banked gear but failed full acceptance because
one player's input path left the hub before insertion; the final ordinary-input
route keeps both initial boarding approaches within the unchanged hub.
Stopped runtime/map staging and BMP scratch are removed; compact logs/PNG/gear
evidence remain. Original fn_native SHA remains
`09c939b9b440dd25a8c139dea7283253dcb9ea227bb7f0bfd845bee82ba2e4b3`.

CI startup is externally blocked, not a compiler failure: the owner supplied
GitHub's failed-payment/spending-limit annotation for Build `43918366727`,
gate job `133478596699` (runner 0, no steps). No account spending is authorized.
Local commit `569487db0d` makes Build/Web/Server Image manual-only, excludes
Forerunner label runners and blocks its hosted cache writes, fixing inherited
unguarded/duplicate cache actions. Twelve focused workflow cases pass, with the
Web cache follow-up passing; the complete trust gate is unchanged. No hosted job
was dispatched, rerun or pushed. These source restrictions only affect GitHub
after the founder publishes them. The latest inspected repository state has no
running/queued jobs or successful runs and no artifacts from the two inspected
failed runs; account-wide charges and retained storage are not verified.
The owner must retain an account Actions $0 budget with Stop usage enabled;
the repository connection cannot inspect or change billing. Do not bypass this
external block or claim hosted verification. Continue local engine development.

Read-only Spark `bb8e906` adds recovered objective/native mission composition;
its checkpoint still requires full Black Echo composition and fixes to out-of-BSP
AI/flight points. It also includes reviewed aircraft append/cache readback,
`returnAfterInsertion` empty-return/recall controller authoring and native route/
landing-pad authoring/readback. Geometric endpoint admission is not observed flight.
Its current handoff still explicitly lacks the complete combined Black Echo CE609 flight
package; marker caches and controller-syntax probes are separate evidence. Exact next authoring requirements and source references are
in `SPARK_INTEGRATION_CONTRACT.md`. Previously accepted actual Black Echo two-account
combat/rescue/technology/Flood/defense and on-foot banking/restart remain accepted;
they do not prove aircraft evacuation. Next native milestone: the real aircraft-
equipped Spark mission, then independent squads
and the complete roadmap. Preserve this passing fixture rather than rebuilding
or rerunning it without a changed dependency or reproduced regression.

Previous accepted checkpoint (base `b813f9611e`): faction selection now refreshes only that
local viewer's native objective markers from the existing co-op HUD cache.
Clients retain received markers in the same cache; no packet, squad manager or
quest state was added. First attachment, same-team respawn and recovery preserve
the native HUD rather than clearing checkpoint-restored guidance. Windows64,
12 connected cases and four defect controls pass. Final two-account native
`build/native-delta-faction-guidance-aim` verifies normal Covenant/UNSC selection
and swapped roles: each view replaces the previous faction's marker, without
deployment or banking. Comparisons pass (54 player seconds/58 item snapshots),
no exception; original identities unchanged. A preceding armed/banked swap also
passes (190/194); the first final-input probe missed the high human control while
aiming horizontally as a Grunt, corrected without rebuilding the binary/map.
Runtime/map staging, 49,152,540B of BMP scratch and the 110,030,744B derivative
cache are removed; original faction cache unchanged. Native checkpoint/respawn,
other platforms, independent squad membership/objectives and dropship flight
remain separate acceptance gates. Continue the gameplay roadmap, not UI polish.

Accepted debrief checkpoint (base `ea5409a3c6`): personal native debrief now connects
confirmed recovery/loss, item details, combat totals and next deployment through
the existing gear transaction and native control/chat UI. No save or packet
format changed. `build/native-delta-debrief-complete` passes two verified Delta
owners banking, reading separate report pages without changing gear, redeploying
the same saved items, and native death/loss with the other stash unchanged.
Comparisons pass: 275 player seconds, 279 item snapshots, all nine new items
seen, no divergence or exception. The earlier UI probe used the wrong distance/
aim for the Grunt; normal close-range input renders all four rows. Native readback
exposed plasma battery misclassification from a placeholder magazine; the native
age-limited flag fixes it. Final Windows64 compilation, 12 debrief cases, three
defect controls and 49 transport workflows pass. That last battery correction
is compiled/automated, not yet visually rechecked. Runtime/map copies and
44,237,286B of converted BMP scratch are removed; original identities preserved.
This accepts the hub-return results component, not full Black Echo, aircraft
return/banking, human play or platform parity. The pilot left its seat during the
failed aircraft return; keep native collision/ejection and the bank gate intact.

Accepted transport checkpoint (base `818c305537`): transport safety gates are already
committed, including scheduled-death rejection at `51883fce31`; the Spark
contract now identifies their exact verification boundary and native flight
handoff. Existing pilot diagnostics expose driver/throttle/facing and native
go-to rejection without changing control or packets. Windows64 compilation,
12 readback cases and two authority/ownership defect controls pass. Latest
single-account `build/native-pelican-pilot-arrival` passes physical boarding,
insertion and disembarkation, but empty-craft return misses the hub volume.
No pickup, aircraft banking or redeployment is accepted; no native exception.
The native go-to completed without actual vehicle arrival, so further work
must address physical flight/landing rather than weaken the gate. Owned runtime
and map staging are removed. Pending debrief source remains separate; continue
playable dropships rather than extending documentation or repeating this route.

Accepted follow checkpoint (base `4ec42be17a`): bounded two-account native Marine
following/return now passes. `build/native-delta-encounter-follow-ground` verifies
the nearby field player retains the same Marine while another player stays at
the hub, then the Marine changes group and walks from (54.843,-85.471) to
(49.138,-87.785). Unchanged player/item/AI comparison passes (24 player seconds),
no exception; original identities stay unchanged. The earlier fixture inherited
the aircraft encounter's 3D firing-point flag. Host AI readback proved active guard
state with no destination/path; clearing that flag on the owned ground encounter
let native compilation provide usable BSP-surface firing points. Existing guard
contexts/state were retained. No pathfinding rejection, motion or mission gate
was bypassed. The existing opt-in readback now exposes host action/destination/
path state with full ownership checks; its private network-action count is named
separately from the native AI enum, without changing wire values. Windows64,
12 readback cases and two defect controls pass. Owned runtime/staging and derivative
cache are removed. This accepts Windows two-client follow/navigation only, not
full Black Echo rescue objectives, independent squads, six clients or dropship
flight. Pending debrief source remains preserved and native-UI unverified.

Earlier follow-target checkpoint (base `51883fce31`): opted-in Extraction encounters using native
`ai_follow_target_players` now choose the nearest living, correctly owned body.
Classic campaign target ordering and explicit unit/AI targets remain unchanged;
the native eight-target bound is retained. Windows64 compilation, 12 connected
follow/migration cases (six simulated players, death/respawn, stale ownership,
ties/tolerance and legacy behavior) and two defect controls pass. No squad manager,
quest engine or network format was added. `build/native-delta-encounter-follow-native-guard`
proves two authenticated clients and the expected field/hub encounter-group choices;
unchanged player/item checks pass for 69 player seconds. Physical Marine return
FAILS: net displacement 0.0108 units, and the unchanged actor comparator returns
ERROR for no common tracked AI movement. Firing-context and guard-state fixture
corrections did not solve movement; cause remains unresolved. Do not rerun this
candidate without new navigation/state evidence. This is not a completed escort,
independent squad objective system or six-client acceptance. Originals/identities
are preserved; owned runtime/map staging and derivative follow cache are removed.
The existing pending debrief source remains uncommitted and native-UI unverified.

Accepted transport-crash checkpoint (base `f01c33a11b`): existing passenger receipts now reject
all three native scheduled-death flags on their ship, matching physical admission.
This closes an automated reproduction of banking a dying craft at the return pad.
Windows64 compilation, 49 focused transport workflows and an original-defect
control pass: no premature bank/consumption/loss for a surviving passenger, no
receipt inherited by a salted replacement at the hub, fresh physical LZ boarding,
cinematic-gated recovery once and redeployment. Crew readiness also clears on a
dying ship. Build evidence: `build/native-transport-crash-build.log`; connected
cases: `tools/harness/tests/test_extraction.py`. These are compiled/automated
results, not native crash/rescue or completed flight acceptance. Read-only Spark
`6c5e9dc` adds native command-list editing; no completed flight handoff was found.
Do not repeat the unchanged failed recall route. Preserve the unfinished debrief
work; return to a different independently actionable engine requirement.

Accepted faction-call checkpoint (base `66092de992`): optional native Pelican/Spirit call groups
now distinguish real faction requests at the shared extraction control. They reuse
the existing device-group binding/replication and host run/seat ownership; no new
state manager or protocol. The existing aircraft HSC consumes the Pelican request
while native activation continues, retaining the separate physical-crew departure
gate. Windows64/native HSC/cache compilation, 44 focused transport workflows and
two defect controls pass. `build/native-pelican-faction-call-deployed` verifies
authenticated deployment, physical boarding, insertion, disembarkation and the
native pilot script consuming the request. It intentionally stops at recall
initiation: no aircraft bank, no exception, gear still deployed. One earlier stale
driver mistook the script prompt for deployment and correctly remained parked;
the corrected probe uses the actual durable deployment record, same binary/cache.
Owned runtime/map staging is removed. Spirit/multi-client request signals and full
recall/landing/departure/banking remain unverified. Unfinished debrief source is
preserved separately; it has not passed native UI acceptance. Return to actual
aircraft flight/content work rather than extending the report UI.

Accepted casualties checkpoint (base `265a333e20`): equipment-only faction profiles no longer
clear a freshly spawned biped's native health/shield values. The existing
Extraction hub respawn override is preserved, with no new respawn controller.
Windows64 compilation and actual two-account native casualties/re-entry pass:
`build/native-delta-faction-respawn` uses previously banked real test gear and
shared native-cache admission, normal grenade deaths, same-faction Grunt/Spartan
hub respawns with fresh native health, confirmed losses and redeployment. The
other player's body/gear stays intact. Incompatible stored gear survives unchanged;
issued UNSC gear is lost and failed runs award nothing.
`build/native-delta-faction-loss-restart` resumes the same binary/retained in-flight
records and proves loss/stash preservation after process restart and redeployment.
The first restart probe mistook old deployed records for a new deployment before
faction selection; only that stage was repeated, with no rebuild. Player comparison
has no persistent divergence (122 operation/50 restart seconds; one transient
alive/grenade difference each in the death run); items match for 126/54 snapshots.
Original identity files unchanged; owned runtime/maps and 235,932,192B of BMP
scratch removed; two lossless frames retained. Native two-faction Pelican/Spirit
boarding remains accepted at `265a333e20`. Full flight/departure/banking, other
bodies/platforms, human play and VR remain open. Spark `11f5849` was inspected
read-only: newer area authoring, no new flight handoff in its integration notes.

Accepted transport repeat checkpoint (base `0c32af94de`): repeatable aircraft scripts now separate
one-time pilot setup from the trip loop, park continuous camera/crew handlers until
woken, wait for old passengers to disembark and reuse native gear/seat readiness.
Cleared players can recall through the powered LZ control without another gear
transaction/countdown. Legacy whole-mission completion stays dormant-only/one-shot.
Missing faction craft bindings now refuse selection/recall without reserving gear
or falsely promising hub escape; those final guards are compiled/automated only.
Windows64/native HSC/cache compilation, 19 focused workflows and two defect controls
pass. `build/native-delta-crew-cycle` verifies two-account insertion and presentation
handler reactivation (three explicit camera wakes); both peers enter/leave each
cinematic. Settlement stays parked/false and gear remains at risk. Captured player/
item comparisons pass (73 seconds/77 snapshots), no native exception, original
identity files unchanged. Runtime/maps and 103,220,334B of BMP scratch are removed;
two lossless probe frames remain. Actual recall flight, departure/bank, full second
trip and Spirit remain unverified. Spark `d8136fa` was inspected read-only at this
milestone: native camera/patrol authoring advances; no Spark rebuild/write occurred.

Accepted boarding checkpoint (base `d201275d55`): native dedicated device groups
now coordinate boarding with existing HaloScript. A first passenger cannot depart
without other deployed hub crew or same-faction requested evacuation crew actually
aboard. The existing aircraft script consumes the signal and covers all ten native
Pelican passenger seats. Windows64/native HSC/cache compilation, nine new connected
cases (115 workflows across this cycle) and three defect controls pass.
`build/native-delta-crew-boarding` proves two bound Delta accounts deploying,
first passenger waiting 90 ticks with native output zero, second physical boarding,
synchronized insertion and both disembarking. Player/item comparisons pass (54
seconds/58 snapshots), no native exception, original identity files unchanged.
Runtime/map copies and BMP scratch are removed; compact evidence remains. This
advances real two-player insertion, not recall/departure, Spirit, six independent
clients, VR or full aircraft banking acceptance. The failed recall route was not
rerun. Continue actual authored approach/landing and departure content next.

Accepted faction/loadout checkpoint (base `f1cea96764`): native hub faction controls now connect
per-player allegiance, authored starting kits, recovered-loadout priority and the
existing reservation/bank/redeployment transaction. Windows64 compilation, 100
connected workflows and a grenade-stacking defect control pass. Two real bound
Delta accounts choose Covenant/UNSC through normal controls, deploy with plasma
rifle/assault rifle, escape/bank, restart and redeploy the same two unique saved
items. Captured player comparisons pass (97 operation/14 restart seconds), item
comparisons show zero mismatches, and no native exception occurs. Evidence:
`build/native-delta-faction-workflow`; original identity files are unchanged.
This is hub-return component acceptance, not aircraft, changed character models,
faction objectives or full Black Echo acceptance. The first readback attempt had
a probe regex error, corrected without rebuilding or modifying the native map.
Contract updated in place; continue playable transport boarding/departure next.

Transport continuation: native recorded-flight chaining now preserves the unit's
original controllability and clears the previous flight's kill/delete/hover flags
when reused before cleanup. Four connected lifecycle checks and both original-
defect controls pass; incremental Windows64 compilation passes. Source:
`source/cutscene/recorded_animations.c`; build log `build/native-recorded-flight-build.log`.
This is compiled/automated evidence, not native flight acceptance. The fixture's
AI recall still misses the LZ; actual authored flight/landing data remains needed.

Transport crew continuation (base `4ab2ec2c31`): native Pelican/Spirit settlement
wakes are now independent of whole-operation completion. Real boarded receipts
group each crew; pending durable settlement/loss waits, and another craft or field
player cannot hold its release. The owned aircraft HSC consumes the Pelican wake.
Windows64 compilation, six new connected cases (106 total workflows), two defect
controls and native HSC compilation pass. Build evidence is
`build/native-transport-release-build.log` and the existing aircraft fixture's
`transport-release-script.log`. Actual flight/callback gameplay remains unverified;
the unchanged recall route was not rerun. No new protocol or flight manager.

Accepted Black Echo checkpoint (base `71b761be02`): Spark `ac3f144` supplies a reproducible
CE609 candidate. Forerunner reproduced its exact `08389ed4...` cache and independent
scenario/HSC readbacks, then completed the two-account native operation with fresh
isolated gear: deployment, combat, Marine rescue, actual technology ownership,
optional Flood, defense, both activations/returns/banks, settled callback, process
restart and the same four unique saved items redeployed. Player/AI/item comparisons
pass; see `build/native-spark-black-echo` and `TEST_EVIDENCE.md`. This accepts the
current candidate's bounded automated native path, not expanded Black Echo,
human play, revival in this session, dropships or independent squads.

Transport source now extends the existing Extraction settlement: optional native
`extraction_pelican`/`extraction_spirit` names require a valid faction-assigned seat
at the LZ, continued boarding to the return hub and an ended native cinematic.
Walking/timing alone, stale ships, wrong seats/factions and disembarkation cannot
bank. Existing hub-only maps and finite Survival rewards retain their paths.
Windows64 and 89 connected workflows plus a cinematic fault control pass; actual
transport gameplay is UNVERIFIED. The tested Spark candidate has zero vehicles
and zero vehicle-palette entries. Next: native transport flight/seat/camera content
under `SPARK_INTEGRATION_CONTRACT.md`, plus faction selection/bipeds/loadouts and
insertion. No new inventory, director, protocol or launcher. Owned runtime and
source-build scratch is removed; compact native evidence and six PNGs remain.

Native transport checkpoint (base `67b9b42fac`): the contract and mandatory
boarding/arrival/cinematic banking gate are committed. The original native
`tools/fixtures/extraction_transport_native.hsc` reuses Halo AI, seats, controls
and cameras. Windows64 compilation and native script/cache compilation pass.
`build/native-pelican-recall` verifies an authenticated player boarding normally,
pilot-driven insertion, concurrent camera/arrival monitoring, LZ arrival,
normal disembarkation and activation of the extraction control, with no native
halt. The pilot's recall route fails to reach the LZ; extraction boarding,
departure, banking, Spirit flights and faction gameplay remain UNVERIFIED.
The earlier camera halt was a fixture FOV/radian authoring error; the missed
initial arrival was a blocking camera script. Both are corrected without
weakening engine validation. Activation now remains available while the pilot
repositions. Existing actor readback reports native seat geometry without
moving/boarding players. No repeat of the accepted Spark mission or gear suite.
Continue the native flight/landing path; do not substitute a timer or foot return.

Faction spectator checkpoint (base `bb83c1c7a7`): co-op selection, cycling and
HUD now require mutually non-hostile native teams and recheck live body ownership.
Mixed/unknown factions cannot fall through to the host's joining camera, including
a dead enemy host. Ordinary allied co-op retains its joining view and death delay.
The existing connected spectator checks pass, including seven defect controls;
Windows64 compiles. Native probes under `build/native-faction-spectator-*` expose
the real director target through existing opt-in readback. The final probe assigns
native teams and kills the intended player, but hub respawn precedes the expected
spectator observation: mixed-faction camera gameplay acceptance is INCONCLUSIVE.
Earlier setup probes hit an empty initial clock, console buffering and incorrect
player-list/timing assumptions; no simulation or respawn safeguard was weakened.
Native faction selection/bipeds, independent squads and transport recall remain
open. Advance their existing paths; do not repeat this unchanged hub probe.

Faction recovery checkpoint (base `0df008ab10`): existing co-op anchor search,
majority grouping, placement retries and stranded-player rescue now filter live
owned friendly bodies. Each native faction gets its own anchor in a respawn
batch; a faction without a survivor cannot hold back another. The shared native
team policy also serves spectating; no new protocol, roster or save format.
Focused connected respawn/placement and spectator checks, defect controls and
Windows64 compilation pass. `build/native-faction-respawn-active/result.json`
verifies three local native network-co-op players: ordinary movement separates
the opponent, a human death respawns 0.40 units from the ally and 15.28 from the
opponent, the Covenant death stays out with no ally, its actual director keeps
the corpse rather than either enemy, and another human death recovers while that
faction waits. No inventory/account or mission outcome acceptance is implied.
The first probe's paused-AI death did not complete; normal AI execution passes
without changing death rules. Independent clients/squads, faction UI/bipeds,
per-squad recovery rules and dropship recall remain open. Disposable runtime and
screenshots are cleaned after stopping; compact native evidence is retained.

Native allegiance handoff (base `1b5bbaaa67`): existing reliable object
descriptions now announce live team changes and apply them to reused objects.
Native co-op player attachment and authored `ai_attach`/`ai_set_team` reconcile
the matching player's team with its actual body, preserving classic MP handling
and rejecting invalid co-op team values. No new packet or faction manager.
Focused replica/ownership regressions, original-defect controls and Windows64
compilation pass. `build/native-delta-allegiance-rejoin` observes both verified
accounts receiving distinct native teams, reversed teams, live rejoin retaining
the host's allegiance/body, reassignment of the new guest and restored ordinary
co-op. This is a bounded native HaloScript command smoke, not authored faction
mission acceptance. Faction selection, equipment/objective/transport rules and
independent squad outcomes remain open; see `TEST_EVIDENCE.md` for exact limits.

Authenticated operations: local host and remote players use verified, bound Delta
accounts; offline profile owners remain separate. `37bdd12f3a` fixes host lookup
and NPC loot authority; `f9b6d8dc5f` retains authored hub starts on live rejoin while
preserving campaign/intro/cinematic gates. Existing refund, pending-death, inventory,
medical and disconnect safeguards remain; no identity fallback or new protocol.
`build/native-delta-extraction-readback` verifies two-account combat/escape/bank/
process-restart/redeployment. `build/native-delta-hub-reconnect` verifies bank
preservation on hub disconnect, hub rejoin while the host stays in the field,
deployment, disconnect loss and another rejoin without refund.

`build/native-delta-death-bank` extends the owned native fixture through actual
grenade death, explicit loss, hub respawn/new deployment, survivor pickup of the
original dropped object, both physical escapes/banks, process restart and native
equipment readback. That item's saved identity changes accounts exactly once;
four unique banked item records redeploy byte-identically. Unchanged player/AI/item
comparisons pass (103 player seconds, 107 item snapshots, zero mismatches).
The necessary source repair is diagnostic: native holstered items have no scene
parent, so the existing logger now resolves their actual inventory carrier while
leaving readied orphans and bad/ambiguous ownership visible. Thirty-five related
native helper cases, two fault controls and incremental Windows64 pass. Gameplay
rules and packet formats are unchanged. Earlier failures remain in `TEST_EVIDENCE.md`.
These runs seed earlier owned native bank records, not original user inventories;
the bankable technology weapon is a regression placeholder, not Spark's accepted
quest content. Original identity files stay unchanged; runtime/map/BMP scratch is
removed with compact native evidence retained. Spark's actual mission, broader
crash/reconnect, factions/dropships, independent squads and other-platform/VR
acceptance remain open.

Six independent instances: the NPC drop repair now passes the unchanged native
player/AI/item comparisons on all five clients in
`build/native-six-operation-world-drop`: 111 player seconds, 116 actor snapshots,
115 item snapshots, zero item mismatches and all 40 new host items observed per
client. Replica NPC death timers retain host-owned equipment until a validated
authoritative world state releases it from a dead NPC; live/player/vehicle/local
inventories retain their existing paths. Twenty-six related native helper cases,
eight retry cases and both drop fault controls pass. The earlier retain-only
attempt failed natively and remains recorded; no tolerances or packets changed.
CE unload and actor cadence fixes remain intact. This proves the bounded encounter
through extraction availability, not six authenticated banks, independent squad
objectives, Spark mission acceptance, cross-platform parity or larger rosters.

Larger native combat repair (base `c7f7a61ce4`): reserve-ammo settling is now
independent of loaded shots, so sustained fire no longer hides host pickups.
Reload protection, absolute host counts and existing packets remain. Replica
deaths clear grenade counts without creating duplicate loot, including MCC's
extra types. The original failures reproduce through real-code native cases;
18 related cases, four fault controls and incremental Windows64 builds pass.
`build/native-coop-six-loot` now passes unchanged player/AI/item checks through
combat, Marine rescue, later-player technology collection, Flood containment,
defense and extraction availability. Both peers observe the 180-round pickup;
maximum rifle ammo difference is one round, with zero items out of step across
141 snapshots. This is three local players per native peer, not six clients or
independent squads. Split-screen HUD overlap, authenticated remote banking and
the complete multiplayer escape/bank/redeploy loop remain unaccepted. Earlier
failed native runs remain evidence; detailed metrics are in `TEST_EVIDENCE.md`.

Native stowed-refresh integration (base `638dd8b1d9`): repeated host inventories
no longer forget/re-add a healthy holstered player weapon with native item flags,
full player owner and no world connection. The old helper reproduces a lost
pending weapon choice and cleared use history. The repair preserves both while
still applying authoritative ammo. Readied orphans, wrong-owner/ground items and
ambiguous NPC slots still use the existing repair. Twenty-three related replica
cases, six fault controls and Windows64 compilation pass. Actual native two-peer
switching passes player/item checks; rifle/pistol captures prove normal switching,
not a native injected pending-state fault. No packet or persistence format change.
The existing authenticated Delta overlay/binding prerequisite remains unchanged;
a test issuer alone does not enable remote banking on a plain LAN session.

Native local results milestone (base `e370889f4e`): Extraction's bank report now
renders its full stash totals and next-run instruction. Native HUD records hold
only 62 characters plus NUL; local notices retain the existing record/save layout
and enqueue word-bounded parts in headline-first display order. Plain HUD text
uses the inherited wrapper within the existing row budget; item/icon lines keep
their path. Windows64, 74 connected Extraction cases, a lost-tail fault control
and the existing Unicode parser cases pass. An actual owned local mission again
fights/rescues/collects/extracts/banks and captures the complete two-line report.
Remote/split-screen/VR results, broader UI typography and Spark's final terminal
labels remain unverified. Disposable runtime/cache/BMP files are removed.

Native Flood feigned-death repair (base `761de4e44f`): the existing object-state
format now distinguishes a nonplayer biped feigning death and carries its packed
positive vitality in the field used for vehicle prediction time on vehicles.
Packet size/version stay unchanged; players and vehicle prediction are excluded.
Client corpses retain authoritative health without an independent wake timer;
later living actor states still own reanimation. Eighteen focused replica cases,
three fault controls, actual old-receiver helper comparison and Windows64 build
pass. The default two-player mission reaches extraction availability and passes
unchanged player/AI/item checks. A separate controlled native cache changes only
Flood feign eligibility from 40% to 100%: real pistol hits produce two matching
positive-health corpses and reanimations at the same ticks on both peers. Its
unchanged AI/item/player checks pass. Original mission cache is unchanged; the
earlier failed and non-exercising runs remain evidence. Full mixed-fork native,
cross-platform and large-horde acceptance are still open.

Native local operation milestone (base `f036b81913` plus this change): a genuine
native Settings profile now completes the owned CE fixture through deployment,
Covenant combat, physical Marine rescue, technology-placeholder pickup, Flood
combat, extraction defense, activation countdown and walking back into the hub.
The runtime banks two real weapons and wakes the authored completion once.
A second engine process reopens that stash and ordinary terminal deployment
issues both: exact item identities/quantities are unchanged, stash/reserved
counts move from 2/0 to 0/2. This is local native acceptance, NOT Spark's Black
Echo package or two-player banking acceptance. Shared inventory now recognizes
Halo's detached stowed weapons through native item/player ownership; ground,
wrong-owner and wrong-parent claims remain refused. All 73 connected Extraction
workflows, ownership fault controls and Windows64 compilation pass. Passive
logging no longer blocks the existing private CE startup; the existing aim
helper supports solo encounters without replenishing ammunition. Fixture waves
use native encounter activation and one-tick spawn observation.

The two-player authored mission reaches extraction availability (102 compared
seconds, zero divergent prediction ticks; full item check passes). Its strict AI
check initially FAILED on a Flood feigned-death body value: both bodies are dead, host health
is positive and the client's kill replay is negative; both later reanimate with
matching health. That original failure is retained; the bounded native repair
above now passes without changing checker tolerances or packet layout/version.
Remote banking still needs verified host-bound
Delta identities. Remote HUD results, revive-with-banking, larger squads, actual
Spark content, VR and connected-world acceptance remain separate unfinished gates.

Current client ownership repair: a repeated authoritative inventory now checks
the actual weapon parent even when its slot already remembers the same full
handle. Detached/wrong-owner items reuse the existing release/attach helpers;
no object is cloned and missing host objects still wait. The old source fails
both real-helper orphan/transfer cases; the repair passes them, related replica
recovery and late-inventory checks. Windows64 compiles. A native two-player run
passes 87 compared seconds plus the broader item check (91 snapshots, zero
items out of step). Existing AI diagnostics now include dormant world bipeds
and their actual slots; the full-world checker passes. Client console detachment
was refused by the existing host-authority guard, which remains intact: direct
native fault-repair acceptance is UNVERIFIED. Earlier intermittent Flood rifle
failures remain evidence, not a claim that their initiating race is eliminated.

Current operations handoff: Extraction can wake the optional native dormant-void
`forerunner_extraction_complete` once all living survivors have durably banked
and physically returned. It reuses Survival's return checks and native HaloScript;
no new writer, protocol, launcher or quest VM. Connected settlement/signature/
restore/redeployment checks and Windows64 compilation pass. Native callback now
passes locally above; full multiplayer banking remains UNVERIFIED. The existing death-timing harness
again compiles with current mode adapters and preserves spectator ownership.

Native CE fixture now demonstrates two equipped players, real walking/Action,
authored Covenant combat/clear, surviving Marines physically reaching rescue,
and a real technology-placeholder weapon pickup advancing HaloScript. The final
run passes 117 compared seconds, maximum player separation 0.055, no drift;
tracked actor movement/damage/death also passes unchanged limits. HOWEVER the
earlier broader item check FAILS after the optional Flood script activates: rifles 18/20
are held by host units 17/19 but appear loose on the client. Tracked-AI PASS does
not certify those Flood bodies. The later world census confirms those bodies
exist on both peers; the attachment repair above addresses a proven stale-slot
ownership gap, with initiating intermittent ordering still unresolved;
the later native runs above add Flood combat and local banking, not Black Echo
or full multiplayer Extraction acceptance. The tech
item is subsequently dropped, not banked. A separate actual terminal attempt
correctly refuses the test session's missing saved profile. Remote banking still
needs the existing verified host-bound Delta identity, not synthesized LAN IDs.

Spark d50b6fa has authored/compiled Black Echo evidence, superseding the old
absence claim, but its disposable MCC13 cache was removed and does not satisfy
the existing CE609 startup path by renaming. Exact next handoff, manual objective
4/7, native allegiances and escort squad requirements are in the existing Spark
contract. Keep Spark read-only. Original UI/carousel/SDK hashes are unchanged;
owned peer/map staging, SDK subset and bulk captures are removed. One 106 MB
compiled fixture, its authored scenario and compact evidence remain for reuse.
Next: verified remote identities for two-player banking, then the connected
revival/banking and multiplayer results workflows. Advance independent source
work if that identity prerequisite is unavailable. Revisit the earlier intermittent rifle
failure with its retained evidence if it recurs; do not repeat unchanged audits.

Current co-op spectator repair: next-player cycling keeps the sole survivor
selected and validates live full player/body ownership, departure and death.
The existing HUD follows the same eligibility; invalid local slots are safe.
The native director returns to the viewer's body when the last target vanishes;
the old dead-camera auto-cycle yields to co-op's existing selection owner.
Connected C selection/input/body-delay/HUD checks and three broken controls pass;
Windows64 compiles. Hidden OpenGL zero-lives Firefight B40 passes 66 compared
seconds, with the joining eliminated player visibly watching the same survivor
before/after two next presses. Original ordinary-respawn preparation passed
synchronization but missed its short spectator window; that gap remains recorded.
The misleading eliminated-player respawn hint is corrected, compiled but not
recaptured. Native disconnect/last-target fallback, other platforms, larger
squads and hardware acceptance remain open. Original maps retain their hashes;
copied maps/runtimes and bulky captures are removed; two lossless PNGs remain.

Current native death repair: all three forced-death requests now block equipment
capture, deployment/terminal actions, escape settlement and Survival evacuation
completion until Halo resolves them. Medical admission, guidance and treatment
also honor silent/no-statistics requests, including a healer killed on the final
treatment tick. Native death/drop processing remains authoritative; a refused
request can clear normally. The old source reproduces improper admission and
revival; 62 connected checks and three broken controls pass. Windows64 compiles.
Hidden OpenGL B40 co-op passes 77 compared seconds: silent death interrupts the
healer, no revival completes, and the same rifle drops on both peers. The casualty
later bleeds out natively. An initial helper assumed script/network player order
matched; corrected readback validates the existing logs without another run.
Native death-to-stash recovery, authored operations, other platforms and hardware
acceptance remain open. Copied maps, peer runtimes and scratch are removed.

Current inventory repair: unissued loadouts now have a prepared reservation,
distinct from confirmed native deployments. If grant/confirmation fails, only
its new objects and added grenades are revoked; a prepared record refunds on
reopen even when the outage lasted through disconnect, slot reuse or map exit.
Published confirmations remain authoritative while their flush retries, and
issued gear retains normal death/disconnect/crash loss. The actual prior source
reproduces ungranted departure loss; 45 connected workflows, 18 record cases and
three broken controls pass. Windows64 compiles. Two real Windows-backend process
termination cases prove prepared refund versus confirmed loss, lock exclusion
and repeated recovery without duplication. No user stash or game map was opened.
Version-1 fields and phase 0/1/2 values remain; old readers safely reject new
in-flight phase 3, which needs this updated runtime to recover. Legacy deployed
records keep their old conservative loss policy. Native authored-map grants,
physical power loss and other-platform execution remain unverified. Existing
carried drops retain the prior rollback behavior. Scratch/child records are
removed; one writer/lock and the existing native file harness are reused.

Current revival guidance: the existing medical state now drives the native HUD's
four nearest friendly casualty arrows, without consuming scripted mission-marker
slots. Native occlusion/off-screen/distance drawing and render interpolation are
reused; custom HUDs fall back from `target_blue` to `default`, then omit missing
art safely. Host-private notices announce a downed ally and bounded bleedout
reminders. Thirty-five connected checks and five broken controls pass; Windows64
compiles. Actual hidden OpenGL B40 co-op demonstrates host and joining-player
held-Action treatment, the same body recovering to 25% health, and marker removal.
Both acceptance runs compare 77 seconds at unchanged synchronization limits.
Client capture exposed tiny positive health quantizing to zero: guidance now
uses native death/incapacitation authority instead of requiring positive health.
The corrected client marker is visually confirmed. Earlier stimulus failures
and missing-marker captures remain as compact evidence; copied maps/A/B runtimes,
bulk screenshots and compile scratch are removed. Final shorter casualty-caption
text compiles but is not recaptured. Enemy/ownership/budget gates have source
coverage; dense squads, native hostile encounters, other platforms, human and
headset acceptance remain open. No new renderer, wire state, timer or writer.
Next: native death-loot ownership and persistent recovery through the existing
inventory paths. Do not expand this accepted guidance slice or repeat old
protocol/revival investigations without a new defect.

Current equipment repair: Extraction and Survival now test each recovered
weapon with Halo's existing `unit_can_use_weapon` before dropping any carried
gear. Loaded/native-compatible tags can still be unusable by a different biped's
seat/weapon animation or active gametype. Either refused weapon now leaves the
carried objects and selection untouched, deletes provisional grants and refunds
the same saved identities. A compatible retry uses the existing deploy/escape
loop. Twenty-three connected checks pass; three original-defect controls detect
carried-equipment displacement. Windows64 compiles incrementally. Actual native
alternate-biped deployment, authored hub gameplay and other platforms remain
unverified. Later unforeseen attachment failures retain the existing rollback
behavior (old drops remain world loot); no stronger atomic-grant claim. No new
storage, UI, protocol or Spark interface. Compile scratch is removed.

Current multiplayer repair: a capped host frame could discard elapsed time while
clients kept advancing, leaving them permanently ahead. Client pacing now uses
the existing validated host tick, receipt age and bounded measured latency. No
clock rewind, wire change or second synchronization owner; stale evidence stops
holding the client, and host/local/menu clocks retain their behavior. Ten actual
clock workflows and four broken controls pass; Windows64 compiles incrementally.
An isolated hidden OpenGL A30 session with a forced 2.203-second host pause passes
36 compared seconds at unchanged limits (maximum separation 0.116 world units).
The same controlled pre-fix pause fails and leaves the client 39 ticks ahead;
the fix returns it to two ticks. Failed results remain intact. Native Linux,
WAN/loss, longer sessions, larger squads and hardware VR remain unverified.
Owned maps/peer copies/scratch are removed; compact logs and one baseline binary
remain. This resolves the diagnosed rendered co-op clock defect, not complete
multiplayer acceptance. Resume the highest-value independent gameplay slice.

Current VR gameplay source: OpenH1 dominant-hand reuse now connects controller
aim/fire/grips, optional move/turn stick roles, model camera/reflected native
nodes, scoped OpenGL/bgfx winding and rumble. Physical buttons/PTT and native
menu/gamepad behavior stay consistent; live role changes require neutral input.
Fourteen connected checks and three negative controls pass; Windows64 compiles.
Headset, mirrored GPU output, rumble and full VR gameplay remain unverified.
Hidden OpenGL A30 player-state agreement initially failed both the handedness
build and unmodified `4bde81ed08` baseline. The clock defect above reproduces and
repairs that failure class; original failures remain intact. This is desktop
co-op evidence with XR disabled, not VR hardware acceptance.

Current Survival recovery: the built-in encounter now reuses native Extraction
activation/return controls, escrow and hub redeployment. An individual can recover
and rejoin while others fight; every living player recovered and physically home
ends the existing director through its result/lobby path. Endless gear requires
valid hub bindings before reserving a stash; finite completion without a hub
remains. Victory/defeat during activation, pending writes, stale ownership and
zero survivors are covered by 20 connected checks plus two negative controls.
Windows64 builds; native endless B40 passes 77 compared seconds, two clears/200
points and third-wave progression, with AI/damage/death agreement. This is stock
combat, not authored evacuation or Zombie outbreak acceptance. Existing Spark
contract specifies the same native markers; no new save/director/protocol/editor.
Copied maps/peer runtimes/scratch are removed; compact evidence remains.

Current authored co-op handoff: optional host `network.coop_script_adaptations`
defaults true for legacy campaigns. False preserves exact authored player lists,
ALL/visibility tests, individual transport/equipment actions and native script
save safety. Existing host execution, replication, explicit teleports and empty
player wait protection remain. Policy is captured at map start so live setting
changes cannot split a cutscene's suspend/resume. Twenty-seven connected cases
and two ignored-policy controls pass; Windows64 builds. Final native A30 co-op
with only the host setting false passes 37 compared seconds at unchanged limits.
Maps/peer copies/scratch are removed; originals retain their hashes. The existing
Spark contract names the launch option. Authored operations, independent squads,
Black Echo objectives, cutscene acceptance and other platforms remain unfinished.

Current Extraction repair: failed native equipment grants retain their refund
policy through disconnect, player-slot reuse and map exit. Actual deployed
departures still lose gear. Native weapon admission now matches distributed
inventory's authored starting-ammo limit. Eighteen connected workflows and two
original-defect controls pass; Windows64 compiles incrementally. The existing
fixture checks identities, grenades, cleanup, redeployment and recovery; authored
native-map acceptance remains open. The earlier close-time refund outage is
resolved by prepared-grant recovery above; confirmed deployments retain their
normal interrupted-run loss policy. No new writer, protocol or subsystem was added, and owned
compile scratch is removed. Details are in TEST_EVIDENCE.md.

Current co-op voice repair: native co-op has no multiplayer engine, so the old
Chupathingy engine-pointer gate incorrectly selected lobby routing. Both existing
voice providers now share the native client-session phase predicate. Chupathingy's
positional context accepts only a live, owned unit and valid native coordinates.
Seventeen connected context/router checks and two original-defect controls pass;
Windows64 builds. A private native A30 run with lobby voice disabled exchanges
and decodes the built-in synthetic tone on proximity in both directions, with
37 seconds of player agreement. Physical microphones stay unopened. Copied maps,
peer runtimes and generated tone WAVs are removed; compact logs remain. Actual
microphone/PTT/headset, spatial-hearing/occlusion, cross-region, cross-session party
and OpenCE/Delta voice-bridge acceptance remain open. No voice packet or codec
change and no new capture/transport system.

Current Firefight AI repair: Faber-derived pursuit now respects the actor's native
hostility table and current live player ownership. It stops reclassifying allies
as enemies and ignores departed/recycled bodies. Ten focused cases and two
negative controls pass; Windows64 builds incrementally. A private B40 one-wave
run observes the tracked enemy alive, moving, damaged and dead on both peers,
100 team points, victory and lobby return. Existing AI comparison passes at
unchanged limits. The generic 90-second duration gate reports ERROR because the
finite encounter ends after 50 seconds; its result is retained, not relabeled.
Native alliance-change, creator-map, defeat/lives and other-platform acceptance
remain open. Copied maps and peer runtimes are removed; compact evidence is in
TEST_EVIDENCE.md. No new director, target-state owner or wire format.

Current shared equipment: optional host `game.shared_gear` enables compatible
weapons across Extraction/Survival maps and rebuilt caches. Selection, confirmed
discard, reservation/refund and recovery reuse the existing version-1 owner bank.
One native admission function checks loaded paths, objective flags and exact
ammo/battery bounds; unavailable items stay stored. Target-map weapon behavior
is authoritative; this does not import tags or prove mod-content equivalence.
Default off preserves per-cache choices. Fifteen gear and twelve connected source
workflows pass, including cross-cache Survival reuse and preserved item identity;
native-admission and uncertain-choice negative controls are detected. Windows64
bgfx/OpenXR compiles incrementally in the retained non-LTO environment. Actual
authored cross-map gameplay remains unverified; no repeat of the unchanged map
handoff blocker or earlier native protocol/revival investigations was needed.

Current gameplay handoff: accepted Extraction deployment and activation now use
the native control-group transition and effects, allowing authored HaloScript to
observe them. Refused/storage actions stay consumed; the host rechecks native
power, usability and one-use locks before touching gear or activation. Six
connected source workflows pass with MSVC, and restoring the original swallowed
deployment signal makes the regression fail. Windows64 with bgfx/OpenXR compiles
in the existing non-LTO mode. A private A30 two-peer native smoke compares 37
seconds at unchanged tolerances (largest position difference 0.1184 world units).
Both players move/use weapons; this does not prove AI encounter progression or
the authored controls/gear loop. Spark-authored mission and headset acceptance
remain open. Copied maps/peer runtimes are removed; compact logs and one reusable
root-local build cache remain. Unfinished HDR work is preserved in a named local
stash and deferred in favor of core gameplay. TEST_EVIDENCE.md records the native
commands, input correction and LTO limitation; do not repeat those investigations
without a new failure. The existing dependency downloader now restores the same
pinned licensed renderer sources without creating nested Git repositories.

Current stash management: the existing optional loadout terminal can now preview
and explicitly discard one owned stored weapon to make capacity. Crouch-use
shows the exact weapon/ammo; a second use after one second, within ten seconds,
confirms that item's identity and record generation. Stand-use cancels a preview;
an already published confirmed deletion is finished rather than falsely reported
as cancelled. Body/owner/hub/life changes cancel stale previews. Grenades, other
owners, other cache gear and deployed reservations are protected. Fourteen gear
cases and 25 connected source workflows compile/pass with installed MSVC; actual
native terminal gameplay remains unverified. No new save format, marker or writer.

Current inventory slice: hub loadout choices now persist through the existing
locked version-1 gear record. Compatible item order stores the choice; no new
save fields, writer or packet is needed. Each native cache's order rotates
independently, uncertain published choices retry without cycling twice, failed
native grants restore the selected pair, and successful recovery leaves returned
gear ready for the next deployment. The existing terminal reports saved choices
and clears a recovered save error. Eleven real gear-source cases and 21 connected
Extraction/Survival/medical workflows compile and pass with installed 32-bit
MSVC; the saved-choice flow also crosses into finite Survival with recovered
ammunition unchanged. A broken uncertain-retry control is detected. This is
focused harness evidence, not a full engine build or native gameplay acceptance.
Only tiny repository-local scratch was used and removed; original saves/assets
and other repositories were untouched. Rarity, upgrades, armor/equipment and the
full stash/hub interface remain unfinished.

Current medical milestone: optional native living incapacitation, continuous
held-Action biofoam and negotiated client input suppression are implemented.
Windows64/OpenXR compiles; 45 connected medical/gear/resupply/co-op checks and
nine checkpoint checks pass. A private two-peer B40 smoke proves downed movement
suppression, same-body revival and matching 25% native health, with 66 seconds
compared at unchanged tolerances. Native Action is edge-latched, so treatment
reuses its existing unlatched long-hold gesture. Medical metadata now uses the
active native checkpoint epoch, fixing an observed client movement divergence.
Missing optional scripted damage resources now no-op instead of asserting.
The probe pauses AI and sets up the injury; it is not Black Echo, human play,
death-looting acceptance, physical VR or complete multiplayer operations proof.

Current postprocessing: bgfx now reuses the OpenGL FXAA source through the
existing pre-HUD hook, compiler queue/cache, fullscreen quad and copy helper.
The native AA reader's old FXAA-to-MSAA remap was still disconnecting that pass;
the connected saved-setting regression reproduced it, and the remap now covers
only unsupported SMAA/SSAA. Ten real settings/pass/lifecycle cases compile/pass.
One source texture is reused across ordered windows/eyes; copying and filtering
are clipped to each view, native destination alpha is preserved, and resize or
disable retires the old copy. Pending/failed shaders and unavailable resources
leave the native picture intact. Nine real pass/lifecycle cases and three
backend shader-source rewrites compile/pass; broken alpha, resize retirement
and texel-bound controls are detected. Driver compilation, real captures, GPU
cost and hardware stereo remain unverified. No simulation, packets or assets
changed. SMAA/SSAA and HDR still need bgfx adapters; the inherited model Light
effects now have a source connection below, with real driver acceptance open;
OpenXR MSAA now has source implementation through the same renderer, below.

Current stereo anti-aliasing: the existing MSAA setting selects a common eye,
native intermediate-color and depth sample count. Two owned eye targets reuse
bgfx's resolve/copy pass into single-sample runtime images; size/format changes
retire their framebuffers. Unsupported capabilities, missing programs and failed
allocations retain single-sample rendering without allocating every frame. Menu
canvases remain single-sample, and disabling MSAA releases the owned targets.
Shader preparation uses the known headset format. Material target lookups now
select the same owned eye target as draws; a connected regression caught the old
lookup returning the unresolved runtime image. Nine actual-source lifecycle
cases compile/pass on MSVC x64, three broken controls are detected, nine FXAA
regressions and five format checks pass. GPU calls are fixtures: actual Vulkan
shader compilation, hardware stereo, image encoding and GPU cost remain open.
No headset, map, original asset or network packet was touched.

Current custom lighting: the twelve inherited GulchCE effects now have individual
saved switches under Video's Custom Light Effects view in both existing menu
styles. Advanced > Light Effects > Custom uses them; Auto/Low/High/Off keep their
previous behavior. Classic still turns enhanced lights off, and per-effect
choices survive preset changes. The existing selector caches the mask instead
of rereading twelve settings per draw. Five actual-source choice/reload/cache
cases, three unsupported-target guards and six native menu cases compile/pass;
rendered UI, visual effects, driver/hardware and dense-encounter cost are open.
The inherited model effects now have a bgfx connection below; actual rendering
remains unverified. The source audit
now includes pinned Faber, OpenCE-Forge and GulchCE setting declarations and their
remaining semantic gaps. No second effect, renderer, menu engine or writer.

Current graphics integration: the existing native Video screen now previews
Classic/Enhanced shading, shadows, model detail and filtering, with Custom for
manual combinations. OK uses the individual settings' existing writer; Cancel
writes nothing. No preset file or second settings system was introduced.
The shared bgfx path now connects inherited per-pixel model lighting, native
light registers, matched shader pairs, async/failed-link Classic fallback and
shader preparation. Its missing MCC bump-material key is also connected.
Ten graphics-source cases, five native-menu workflows and the MCC combiner
compile/pass; four deliberately broken controls are detected. Windows/Linux/
Metal driver compilation, actual UI/gameplay, GPU timing and VR remain unverified.
Video help states bgfx's HDR/SMAA/SSAA limits and unverified model-effect path.
The owner's Universal Halo Graphics directive explicitly authorizes adapting
OpenH1's World/ray-query AO in the existing renderer. No approval remains pending
for that work, but no AO implementation or working AO option is claimed yet.
Exact option classifications and renderer requirements are in the existing
UPSTREAM_FEATURE_MATRIX.md; native baked lightmaps must not be darkened twice.

Current model Light effects: bgfx reuses GulchCE's native selected-light mask,
vertex/per-pixel falloff and collision-filtered volume fields. It binds those
fields through the ordinary native texture cache at fixed units 6/7, preserving
material stages 0..3. The existing shader cache/preparation retains distinct
immediate/streamed, vertex/per-pixel and effect variants; pending/failed effects
fall back to ordinary lighting and retry their cached jobs. Unsupported vertex
volume/sampler capabilities or optional startup failures keep the native path.
Missing fields use white visibility; partial startup resources are released.
Fifteen actual-source resource/variant/preparation/rewrite workflows compile/pass
on MSVC x64, ten existing lighting regressions pass on x86, and three broken
controls are detected. GPU/OpenXR calls are fixtures, not driver compilation or
gameplay. Real Vulkan/Metal/D3D11, stereo, map transitions and GPU cost remain
open. OpenH1 World/ray-query AO, its world-light-list/normal-map path and bgfx
HDR remain unfinished. No new lighting system, collision field, cache or writer.

Previous graphics milestone: Faber's optional soft shadow budget is connected through
the native renderer, setting persistence and generated Video/Advanced menus.
Default zero preserves stock selection/fade arithmetic. Bounded per-window
history resets on map load; repeated passes in the same native frame share one
threshold, including stereo eye passes. Windows64/OpenXR compiles and ten focused
shadow/menu checks pass. Hidden Vulkan gameplay frames were inspected, but the
native comparison is INCOMPLETE: 288 on-foot drift samples fall short of the
existing 300-sample minimum. Keep that result open; do not relax the judge.
GPU savings, dense-crowd appearance, Linux execution and hardware stereo are
unverified. OpenH1 AO/enhanced graphics parity remains unfinished.
Latest scope: further work/files remain only in this root repository on master;
do not access external staging or other repositories without renewed direction.
The [complete directive](docs/forerunner/MASTER_DIRECTIVE_2026-11-14.md) is retained;
none of its unaccepted requirements is superseded by this checkpoint.

## Authoritative source and provenance

- Source: `D:\Project Forerunner`, branch `master` (renamed at the user's request;
  existing commits and working edits retained).
- Foundation: FractumSeraph/OpenCE `eae91445333bc8ebfb1604e08fcedffbd5c3a558`.
  Its history contains OpenCE `1519c65facbb068e44b956da2769198a83a17847`
  and Chupathingy through `a42702df52416de4008e91fe18c49f94d9efabb0`.
- Latest gameplay implementation: `21a809b004a057548b641d023df24a613cf14f47`,
  a finite Faber-derived Firefight encounter using existing co-op replication.
  Campaign variant repair: `cf7cb64a`; actor readback: `5c3266fc`.
  Seven verified repair/tool commits follow `b2bd604329c71f06c1109c632ff19ea4c29e4027`,
  the author-preserving cherry-pick of Milenko's Chupathingy commit
  `78d28a70839998775322af8aa571fa494966c0c8`.
- All upstream history, licenses, credits and notices remain in place.
  The configured upstream remotes have disabled push URLs; no publication was authorized.
- [Source comparison](UPSTREAM_FEATURE_MATRIX.md), [target compatibility](COMPATIBILITY_MATRIX.md),
  [test evidence](TEST_EVIDENCE.md), [limitations](KNOWN_LIMITATIONS.md),
  [Spark contract status](SPARK_INTEGRATION_CONTRACT.md).

## Earlier host and local Extraction milestone

At this checkpoint, the connected host/local Extraction weapon/grenade
loop was implemented using native pickup ownership, a shared owner gear record,
hub loadout selection, reserve-before-grant deployment, physical escape,
consume-before-bank settlement, loss, hub respawn and redeployment. The owner
explicitly approved native gear records and locking. Verified remote account
proof is inherited from Delta; clients never submit stash inventories. Interrupted
deployed reservations lose only at-risk gear; saved escape escrow rolls forward
once. Checkpoint/core restores quarantine banking until a fresh map.
Windows64/OpenXR compiles; 29 focused checks pass, including real Windows file
locking/process death and connected source workflows. A private x64/x86 B40
compatibility smoke passes; it has no Extraction markers and creates no gear
records. This does NOT prove native multiplayer Extraction. Spark must supply
the compiled authored hub/cache through its existing handoff and adopt a reviewed
current runtime identity. Its optional loadout control/readback is specified in
the existing contract. Finite built-in Survival now optionally shares those same
owner sessions and native gear transactions: spawn reservations, true-death loss,
actual finite-victory recovery and lobby wait/retry. Default off; endless waves
do not reserve gear without an authored recovery path. Existing shared lives and
script ownership are unchanged. Windows64/OpenXR compiles and 37 focused checks
pass. Private x64/x86 co-op reaches director preparation and passes comparison,
but no native winner bank or successful Survival session is proven.
Armor/equipment, rarity/upgrades, arbitrary cross-cache asset equivalence and the
original full hub/menu remain unfinished. Optional native-compatible cross-cache
weapon reuse is source-implemented above; it does not make missing tags usable.
No personal inventories, original maps, Spark source or remote configuration
were modified. This cycle delivered runtime gameplay source and necessary
durability/ownership fixes, not a new editor or coordination framework.

Previous runtime milestone: Windows64 compiles with the existing optional
OpenXR/bgfx Vulkan path enabled, after repairing native script-string conversion
and missing declarations. With VR requested and its loader unavailable, it renders
native desktop gameplay and completes a 32-second private comparison with the x86
peer. Real frames were inspected. Shared controller/PTT checks and the existing
Spark discovery client pass; stereo headset play and physical interactions remain
unverified. Sparse peer comparisons now fail instead of passing on one sample;
native logs sample at absolute simulation seconds without changing wire data.
The observed large position difference is at the scripted test gather boundary,
and shield differences occur across scripted-hit boundaries; no tolerance changed.

Inventory retry/resupply ownership repairs in `c6f9255c2` and `3d5f28dcc` remain
compiled and covered by focused/native checks. Historical results, exact build
identities and limitations stay in `TEST_EVIDENCE.md`; only redundant current-status
prose is consolidated here. Durable reservation/settlement, verified owner
admission and failed-run reward protection now have connected source coverage;
native authored-map multiplayer and crash/gameplay acceptance remain open.

CI safety source now keeps master/main development artifacts and existing
Windows/Linux/macOS packaging, but removes inherited automatic native publication/
pruning and browser web-latest replacement. Manual owner-repository requests may
only prepare unique review drafts; Forerunner packages retain development updater
identity, without inherited signing/update manifests. Map-index branch replacement
is disabled; the inherited container publisher already restricts itself to OpenCE.
All native-workflow jobs now wait for its existing commit gate, which admits
master/main and release-* history; packaged jobs use the same selected source.
Five focused guard checks pass. Two inherited cache-policy checks also fail on
the unmodified baseline; no cache framework rewrite was added. Shell gate execution
and actual multi-platform CI packaging remain unverified on this Windows host.
Local `master` still tracks `origin/main`; no branch/remote was changed. Spark's
existing build/release workflows were read only. No CI, draft, release, signing
key, tag, registry, map index or update channel was created/activated remotely.

The owner's Development & Verification Directive supersedes the earlier source-only
restriction. Implementation remains primary; use focused builds/tests after
meaningful changes, isolated native smoke checks for material runtime changes,
and multiplayer checks at integration milestones. Fix regressions before adding
dependent systems. Full playthroughs, stress tests, VR hardware/MegaWorld acceptance
and release certification remain final-phase gates. Historical deferred/unverified
entries below retain their evidence limits; authorization alone verifies nothing.

The latest Engineering Correction prioritizes the complete multiplayer Extraction
loop (authority, loot ownership, persistence, loss, escape and redeployment).
Keep one primary deliverable in progress and finish connected work before switching,
unless genuinely blocked. Firefight and the connected
19-region MegaWorld as permanent flagship requirements alongside Firefight,
VR and the other approved runtime work. Keep the anti-overengineering rules;
these additions do not authorize unrelated rewrites or duplicate editors.

The later [Persistent Spartan Operations directive](docs/forerunner/PERSISTENT_SPARTAN_OPERATIONS_2026-11-14.md)
is preserved in full. First operations acceptance is Spark's Operation Black Echo,
then independent squads (maximum six members), cooperative/hostile alliances,
bounded server-owned quests, downed-alive biofoam revival, actual-death looting,
scoped mission audio and reconnect-safe persistent rewards. Native HaloScript,
co-op, gear, AI and audio remain owners; only necessary per-squad extension state
is authorized. Spark's reviewed quest export/Black Echo package was not found in
the inspected current source; exact handoff requirements are in the existing
contract. Optional native living incapacitation/held-Action biofoam is now
source-implemented using the existing Extraction, native damage/control and
negotiated Delta object-sync paths. Actual death, native physics and gear loss
retain their existing owners; no corpse resurrection, quest VM or second bank
was added. Native factions are not independent squads. Complete operations and
concurrent connected regions remain unaccepted. Continue independent
engine work while that authoring handoff is missing.

Extraction acceptance requires an original Marathon-inspired hub/menu, inventory
and loadouts, deployment, AI with optional PvPvE, collectible loot, an interactable
extraction point, successful escape, death/loss, durable rewards, a post-run report
and redeployment. There is no mandatory raid timer; activation countdowns are
allowed. Complete one genuinely playable map before expanding that loop across
MegaWorld. Source presence is not gameplay acceptance.

MegaWorld acceptance requires all 19 original multiplayer regions connected by
natural bidirectional walk/drive/combat routes, with no boundary teleports or
map-loading screens. Preserve players, vehicles, weapons, inventory, AI and
mission state; allow multiplayer occupants and synchronized modes in different
regions. Order: two-region player/Warthog traversal, preserved simulation/network
state, bounded multi-region resource residency, all 19 regions, then world-wide
timerless Extraction. Do not load 19 whole caches or remove unrelated limits.
Spark owns geometry/layout; Forerunner owns residency, simulation and replication.
Stock Xbox support is not implied. Every stage remains unverified until gameplay.
The updated complete goal is in the user's attachment
`C:\Users\patri\.codex\attachments\767bbb4b-5e23-4cb8-91e5-4ba24b240624\pasted-text-1.txt`.
It retains the current foundation and makes Windows Vive/Knuckles VR the next
major milestone after playable multiplayer Firefight, followed by native Forge/Spark.
The repaired Fractum foundation is selected for the Windows x86 baseline:
four native OpenCE/Forerunner movement sessions pass across Blood Gulch and
Beaver Creek, with each runtime hosting. Scripted combat sessions also pass
both directions. The shader/loading crash is repaired; hidden OpenGL gameplay
renders and exits cleanly. These bounded automated results do not establish
complete campaign/match, human, VR, or cross-platform acceptance.
Snapshot 005 fixes a real campaign-host bug: the zero-valued co-op variant was
ignored and stale Slayer initialization asserted on campaign data. B40 now passes
92-second mixed-peer sessions in both hosting directions, and native actor readback
confirms nine moving units, seven damaged units and six deaths on both peers.
A10 no longer asserts, but its automated opening yields no on-foot acceptance.
The first B40 Firefight slice now completes three waves with two rendered native
clients: six real enemies move and die on both peers, team scores reach
200/400/600, both receive victory and return to pregame. Actor and player
comparisons pass. Inputs were automated; full Faber and human acceptance remain open.

## Early foundation acceptance

This table preserves the November foundation snapshot. Current scope and
remaining gates are in the [verified checkpoint](#flagship-acceptance)
and [capability limits](KNOWN_LIMITATIONS.md#unfinished-acceptance-requirements).

| Item | Implementation / verification | Remaining gate at that checkpoint |
| --- | --- | --- |
| Foundation comparison | Exact histories inspected; repaired Windows x86 baseline compiled; 4/4 mixed-peer movement sessions pass | Campaign/co-op, complete matches and wider platform regression |
| Upstream Workshop filename validation | Imported production parser, upstream tests and fuzz regressions in `b2bd6043`; integrated build and restored suite pass | Broader map/gameplay coverage |
| Workshop test coverage | Removed inherited blanket skip; repaired disabled-folder scan; 135 tests pass, 8 skip; actual parser/filesystem code compiled | Non-Windows platform coverage |
| Windows native comparison tool | Owned process trees/private copies; tests and real swapped-host sessions pass | Wider modes, transitions, physical machines |
| Isolated Windows build | Tracked-source export, source/tool identity, MSVC/SDK discovery implemented; isolation tests and integrated compilation pass | Other platforms and release pipeline |
| OpenGL loading/rendering | Desktop shader prologue and immediate draw declaration repaired; native gameplay captures and clean exit | Human play, performance, audio and other GPUs/backends |
| Firefight / Forge | Faber-derived actor spawning/pursuit and finite three-wave B40 encounter pass native two-client combat; Forge not integrated | Human play, creator map, full HUD/settings/lives, late join/restart and remaining Faber features |
| Extraction / AI Zombies | No native integration completed | Complete authoritative gameplay loops and persistence tests |
| OpenH1 VR | Shared Windows64 OpenXR/Vulkan device, eye targets and native stereo camera/FOV traversal connected in source, unverified | Headset menus, tracked gameplay input/physical interactions and hardware + desktop-peer combat |
| Spark / MegaWorld | Version-1 read-only discovery and reference client tested against real engine; no editing/world traversal | End-to-end editing and two-way player/vehicle traversal |
| Releases | No public release or push performed | Supported-platform, installer, regression and human acceptance |

## Workspace and data ownership

Research clones, portable tools, build outputs, copied maps and test logs are outside
the source tree at `C:\Users\patri\AppData\Local\Temp\forerunner-20261114`.
They belong to this engineering run. They are not committed or distributed.
Do not remove an active build, a unique source edit, an original input or a
previous-good runtime as cleanup.

The user authorized copying data from Guilty Spark. Xbox map copies came from
`D:\Project Guilty Spark\Runtimes\OpenCE\maps`; input hashes were checked against
the copies. The editor repository and original runtimes were not changed.
Only test processes started by this run may be stopped.

## Historical source increments

The entries below describe the state when each change was made. The
current acceptance above supersedes their old implementation status and
next actions. In particular, stock campaign guest completion was later
saved and checked in a controlled A10-to-A30 LAN transition.

Object-sync source correction: native creation excludes scenery. `forge_clone`
now refuses host scenery copies before allocation/quota changes, avoiding host-only
geometry/collision; local scenery and the existing scale refusal remain. Dynamic
scenery/scale needs a negotiated extension: `object_sync` covers vitals/names,
not these properties. No wire/capability number was repurposed. No tests/builds/
queries/games ran; refusal, local cloning and peer compatibility remain unverified.

Independent co-op/campaign source repair: network mission completion now credits
every non-quit local participant on the host, using the hosted map's campaign
identity. Previously it credited only local player zero through the last solo-menu
selection, which may name another mission. A new explicit-level entrypoint reuses
the existing level/difficulty guards and native profile writer; solo callers retain
their existing wrapper. Finite Firefight/MCC completion still takes its earlier
branches, and unknown CE missions are not written into stock campaign flags.
No tests/builds/queries/games or profile writes ran. This is unverified source;
split-screen/dead/quit/absent local players, stale solo selection and difficulty
credit remain native gates. Remote-client profile credit needs an explicit
authoritative completed-mission/difficulty signal distinct from loss/abort/lobby
reset; no new wire message or inferred victory was introduced here.

Independent Forge source increment: `forge_clone` is an appended, console-only
native object operation based on Faber's `port/forge/src/forge_3d_mode.c` placement
recipe at `e4ffe0fe9874870b4fca1fca76beb83514c793f4`. It returns an unnamed fresh
scenery/weapon/equipment/empty-vehicle copy with placement/variant/colors/team/scale,
using existing host-cheat gates, console quota and Xbox index limits. Attached or
dead objects, bipeds and objective weapons are refused. Native creation already
carries variant/colors but not scale, so scaled network copies are refused rather
than silently diverging. Existing script indices are preserved by appending; map
admission forbids the new call. No new packet, tag injection, UI, save/undo system,
Spark write API or file modification is introduced. Full Faber Forge still needs
its runtime-tag/editor/network integration; native scale transport is a separate
negotiated feature. No tests/builds/queries/games ran. This is unverified runtime
source, not accepted Forge or multiplayer compatibility.

The owner's new permanent goal explicitly authorizes independently actionable
source work across the full engine while tests/native execution remain deferred.
Independent AI/campaign increment: optional `game.solo_skulls` reuses the existing
Chupathingy/OpenCE MCC skull parser and 17 implemented gameplay hooks for native
local solo content, including CE. Empty is stock; network, multiplayer-scenario,
editor and MCC ownership remain excluded. Map start/restart initializes before
actor placement; disposal clears local state. Bandanna uses the existing ammo
helper. Unsupported names warn and are skipped. No parallel skull system, packet,
scoring multiplier or Spark rules importer was added. No tests/builds/queries/games
ran; new functionality is unverified. Native Firefight, creator-map, network-skull
and physical-VR acceptance remain open. AGENTS.md was not modified.

Resumed source development: Spark `3329a4a5ab12b6f02c75b82e054f75b0896f1e2a`
now has receipt-backed owned CE609 solo staging and an exact Forerunner profile;
its current admitted binary still uses native map selection. Forerunner now keeps
an explicit `game.start_map` request while a fresh private engine profile is created
in normal menus, then starts it once in the same process. Validation is retained
without per-frame cache reads/log spam. Desktop discovery adds optional local
startup metadata, with no new operation, launcher, network traffic or map-loaded
claim. Offline campaign startup cannot run the network-host-only finite director;
Spark also explicitly sets it OFF. Existing custom-solo completion and same-revision
Restart Level remain native. No tests/builds/queries/games ran; all new source is
unverified. The contract names Spark's exact next identity/parser/environment
changes. Continue independent Firefight source work; do not wait for a finished
Zombie map or call the overall goal complete/stalled on that content dependency.

Follow-up source repair applies the existing Firefight spawn-eligibility predicate
to network co-op respawn iteration and per-player retry scheduling. Eliminated
players without an allowance/grant no longer repeatedly request a refused spawn;
paid final-life and failed funded spawns still retry through existing paths.
Ordinary co-op remains allowed by that predicate. No timers, grants, packets or
spectator subsystem were added. No tests/builds/queries/games ran. Shared-life
exhaustion, funded/unfunded simultaneous deaths, placement failure and terminal
lobby transitions remain unverified. Private CE startup is preserved in
`018c67313`; continue from this source rather than waiting for Spark content.

Owner-requested companion check-in, source only: Spark is now at
`9bfb746549f93363e60572423438c7dd59d774ee`, with six dirty controller/catalog/UI
files preserved. It has bounded encounter/squad authoring and reviewed appended
script-module source, plus unfinished exact-encounter controller bindings. The
recovered-source writer/attachment still targets MCC/H1A; CE source admission and
identity-reviewed Forerunner private launch remain the next connection. The
existing `SPARK_INTEGRATION_CONTRACT.md` records the updated source findings and
ownership. No Spark files were changed and no tests/builds/queries/games ran.
Forerunner was inspected on root master at `d831ee13d`; the pending generator,
binding and generated-menu edits were preserved, unbuilt and untested. That cycle
produces integration requirements, not new gameplay or acceptance evidence.

Current source increment exposes finite Firefight OFF/ON through Server Setup →
Co-op Options, binding `network.firefight_encounter` through existing settings
init/save/cancel and row fitting. Only the existing server-settings XML was
regenerated from `tools/port_settings.py`; no new menu system or runtime controller.
Help keeps authored map waves separate. No tests/builds/queries/games ran. Native
layout, mouse/controller navigation, save/cancel persistence and normal hosted
encounter acceptance remain deferred. This cycle adds a gameplay entry control,
not gameplay acceptance; Spark CE content/launch and the synchronized creator-map
gate remain open.

Current source repair holds finite wave transitions while the existing
three-second unfunded team-elimination check is pending. Previously the final
wave's clear countdown could finish before that later wipe deadline and announce
victory with no living player or paid respawn. A live player/paid grant clears the
wait; an expired wipe uses the existing defeat/arena-return path. No new timer or
protocol was added. No tests/builds/queries/games ran. Final-clear versus last-player
death timing, funded respawn recovery and ordinary wave progression remain native
acceptance gates. This is a necessary gameplay repair in source, not accepted play.

Actor-path source audit at `d85d7929c`: finite spawning passes the exact selected
variant to native `actor_customize_unit`/`actor_create_for_unit`, matching Faber's
creation parameters while retaining real swarm attachment. Native `actor_combat.c`
still applies campaign difficulty values. Existing departure code detaches/deletes
or kills departing units. No additional rank/difficulty/leave patch was justified.
This cycle supplies source evidence only, with no runtime functionality added and
no tests/builds/queries/games. Next integration evidence still needs Spark's reviewed
CE candidate/launch route and authorized native execution; the broader HUD, creator
map, synchronized gameplay and hardware acceptance requirements remain open.

The owner selected Zombie Apocalypse as the authored Firefight candidate and asked
to use Spark's conversion workflow. The existing integration contract now records
the concrete Spark handoff, reusable code, ownership and missing engine operations.
Spark was inspected read-only at `b57cb654`; its unfinished work was not changed.
No Forerunner importer for Spark Firefight JSON exists, and no converted candidate
was produced by this coordination update. Do not relabel the B40 proof as Zombie play.

Code-only work is now requested: no new tests/builds/native runs until the owner
resumes execution. Shared-life/defeat source is preserved in `c8196f81`: real death
accounting, host-only respawn gate and no campaign-state rewind on a Firefight wipe.
Source checkpoint `2e9c17e57` selects an exact loaded actor variant and optional named
native squad spawn, preserves faction/native swarm attachment, refuses blocked
placement and excludes feigned Flood deaths from wave credit. It removes the
actor-count-limited setup removal list in favor of native body iteration. These
changes are unbuilt/untested; prior B40 evidence does not cover them. Existing small
harness edits predate the no-tests instruction and were not run.

Source checkpoint `1e791b589` records exact tracked wave deaths in native final
`unit_died`, adapting Faber's kill notification. Destruction damage can delete a
body before the director's polling tick; a recorded death now survives that removal.
Feigned deaths, duplicate notifications, clients and untracked/live deletions do
not award points. `actors_spawn_from_unit` also now reads its selected swarm or
individual binding, fixing the original wrong-binding lookup. Neither repair has
been built or tested. The original Zombie physics crash is not claimed repaired.

The requested Spark check-in inspected source read-only at `1f16760`, plus its
unfinished Firefight source-reconciliation edits. Spark now has unverified installed
Forerunner registration/discovery and prepared native-round source export. Its
OpenCE build preflight and exact-hash shared-data launch policy still block a
direct authored Forerunner loop. The existing contract records the exact modules,
path settings, CE scenario route and next handoff; no extra coordination system
was added. No Spark file, original game data, remote or branch was changed.

Continue the actual Zombie actor/spawner and authored encounter lifecycle in
Forerunner; Spark owns reviewed conversion/authoring and CE build receipt routing.
Source checkpoint `5bd98b76f` adapts Faber's Outbreak encounterless-child gate for
tracked Firefight parents only. Native children join the existing wave table,
bounded to Faber's 32 slots total per wave, with the same pursuit/final-death path.
Wave completion waits for a dead carrier's pending native spawn and all actual
children; partial, unsupported or over-capacity creation aborts explicitly. This
is unbuilt/untested source. Normal object deletion was inspected and is deferred;
no speculative destruction-order patch was applied and no physics-crash fix claimed.
Source checkpoint `19db0047d` sends a newly loaded client the host's current
wave/phase, remaining enemies, pending carrier spawns, team score and shared lives
through the existing reliable notice path. It retains the terminal outcome for a
join during victory/defeat/abort. Only the existing first-ready branch sends this;
repeated object-resync requests do not repeat it. This is unbuilt/untested text
presentation, not full late-join AI/gameplay or a structured Firefight HUD packet.
Source checkpoint `1cf570365` makes a full world revert restart the finite encounter
with wave/score/timers/handles cleared and its map-start life allowance restored.
Actor/spawn settings remain frozen for that map. Respawn-only Firefight wipes do
not call this reset and continue preserving progress/spent lives. Preparation also
retires old pending hostile carrier bursts from a restored world, without score.
Source review only; no tests/builds/native runs and no new recovery framework.
Source checkpoint `f96bf1d23` adds optional desktop `game.start_map` /
`HALO_START_MAP`: one installed CE solo cache selected once through the normal
campaign/profile/loader path, fresh instead of an older saved checkpoint. It
checks native cache kind/resources and refuses competing startups/sessions;
failure leaves normal menus available. This supplies Spark's missing source-side
exact-map selection without a new launcher, RPC or rules importer. It is unbuilt/
untested and absent from accepted binaries; Spark's build/staging identity and
shared-folder integration remain its responsibility. Native HaloScript owns the
authored solo encounter; keep the separate finite co-op director off for that path.
The original Demo multiplayer map, missing original audio, carrier gameplay,
multi-group waves, full HUD and creator-map/two-peer acceptance remain open. Do not
call the actor selector or the accepted B40 proof a completed Zombie encounter.

The companion follow-up inspected Spark read-only at
`20acb45fb84bd4789732a5f99c41c6a0acaafadb`, including its current native encounter
inspection/layout-readback edits. Its actor/weapon closure inclusion, exact native
round-layout checks and retained-build readback can feed Forerunner's existing CE
loader without duplicating authoring or simulation. Spark still owes a preserving
recovered-scenario append writer plus reviewed CE receipt-to-Forerunner launch
routing; OpenCE build preflight and the exact-executable shared-folder policy
remain closed. The existing integration contract records these concrete next steps.
Forerunner remains the runtime/playtest companion; the initial solo content gate
does not accept synchronized gameplay. Only these Forerunner documentation files
were changed in this follow-up. No tests, builds, queries, games, Spark writes or
remote/branch changes were performed.

Source checkpoint `e16b0f20f` adapts Faber's tracked AI kill credit to
the existing native player kill counter. The host retains each tracked body's last
actual damaging owner, including NONE for AI/environmental/no-statistics damage;
only the existing final-death callback awards once. Initial bodies and native
children start uncredited, full player handles reject departed/reused players,
and the short counter saturates rather than wrapping. Existing statistics
replication carries the change; team points remain unchanged. No tests, builds,
runtime queries or games ran. Individual point totals, assists, medals and HUD
integration remain open. This cycle adds gameplay source, not infrastructure.

Source checkpoint `d2fec18a6` removes the finite director's unnecessary
two-player start gate. One network co-op host may start; zero players, an opening
cinematic or any present player dead/unspawned/in a vehicle still waits. Ordinary
solo HaloScript playback is separate and the Demo multiplayer scenario remains
unsupported. Static review did not establish the retained Zombie crash's cause:
normal deletion is deferred and ordinary object allocation does not trigger GC.
No speculative physics/lifetime patch was made. No tests/builds/queries/games ran;
solo and two-peer gameplay acceptance remain open.

Source checkpoint `4266cbbfe` reuses the late-join status formatter
for changed combat counts: wave, remaining tracked enemies, pending carrier
spawns, team points and shared lives. The host samples at most once per second
and sends only changed text through existing local HUD/reliable peer notices.
Wave clear/terminal messages keep their existing path; new maps/full reverts
clear the notice cache. No new packet, capability, renderer or persistent HUD was
added. No tests/builds/queries/games ran; visual and peer acceptance remain open.

Source checkpoint `ce9bf1cf0` retains the respawn bought by the final shared life.
Death-time charging now reserves one spawn against the full player handle; only
a successful owned live spawn clears it. Per-player gates reject unfunded deaths,
while the team-wipe/defeat gates allow pending paid spawns at zero. Failed all-dead
spawns retry through the existing death timer; quit/reused slots cannot transfer
grants. New maps/full world reverts clear them. This fixes a source-visible
off-by-one and early-defeat path; it adds no packet or recovery subsystem.
No tests/builds/queries/games ran. Final-life solo/two-player deaths, failed spawn,
quit/slot reuse and later unfunded defeat still require native acceptance.

Source checkpoint `4a40f576b` removes a dead tracked parent from the native
garbage list while its animation still owes a child-spawn attempt. Native
`unit_test_spawning` releases that hold after setting its completion flag; actual
children continue through the existing tracker. This prevents automatic corpse
collection from silently cancelling the pending burst and clearing the wave.
Direct native destruction and zero-child rolls remain native; no synthetic spawn,
new tracking table or timeout was added. No tests/builds/queries/games ran.
Memory-pressure, carrier-child and creator-map gameplay remain unaccepted; the
historical Zombie damage/physics crash is not claimed repaired.

The retained C47 receipt gives nearest crash symbols, not a proven cause. Spark's
current `docs/SOURCE_ONLY_STORAGE_POLICY.md` records retirement of old raw QA
collections; the corresponding raw crash/symbol files were not found in the known
roots. Do not recreate that retired environment or infer a physics fix from the
receipt alone. A later authorized native run needs a fresh exact failure record.
Source checkpoint `2938c5798` adapts Faber's actor/unit reference prerequisites to
`actors_spawn_from_unit`: incomplete variants report their path and return no
actors; tracked Firefight requests also abort through the existing failure path.
The current empty-tag fallback already limits unsafe reads, so this is explicit
spawn rejection, not a claim to repair the old crash. No tags, originals or Spark
files were changed. No tests/builds/queries/games ran; native acceptance is open.

Source checkpoint `67a10a144` adapts Faber's reserve-ammunition refill
to an optional finite resupply before waves two and three. The existing module
refills only living players' carried weapons, bounded by native magazine capacity;
battery weapons regain charge. It preserves loaded rounds, reload state, heat,
weapons and grenade counts. `network.firefight_resupply` defaults off and freezes
at map start. Existing inventory snapshots carry reserves/age; no packet, inventory
framework, equipment spawning or infinite-ammo trait was added. No tests/builds/
queries/games ran. Reserve/battery behavior, reload timing, owner-client agreement
and creator-map acceptance remain open.

Source checkpoint `7f3cd6fbd` moves the existing finite Firefight
arena-return guard ahead of both campaign-completion paths. It previously followed
MCC package completion, whose `mcc_progress_complete` could record a mission win
and select the next mission even on a Firefight defeat/abort. The existing host
co-op lobby return now runs first; ordinary campaign order is unchanged. No new
result packet or transition mechanism was added. No tests/builds/queries/games or
profile writes ran. Terminal/lobby and MCC progress protection remain unverified
in gameplay; this does not establish MCC Firefight acceptance.

Companion milestone review reached Spark `3e47ad0403f1b4ea7023286fedb972018d861c9f`
plus its unfinished count/grid/native-operation UI edits, read-only. A preserving
single-variant/squad append now exists in source; its actual working-tag entrypoint
still requires `mcc-cea`. The original Zombie CE route, recovered multi-group
controller attachment and reviewed Forerunner launch routing remain incomplete.
The existing contract now points to the precise append/admission code and the
existing CE-aware owned-source checks to reuse. No additional engine API was
justified; no duplicate writer or simulation was added here. This cycle produces
integration evidence and requirements, not new runtime functionality. No tests,
builds, queries, games, Spark writes or remote/branch changes were performed.

Authored-solo source audit: CE suffixes are excluded from Xbox campaign identity
and profile completion already checks level/difficulty bounds. Fresh startup
skips disk checkpoints; native Restart Level resets the loaded world rather than
loading a revised cache. Spark revision acceptance therefore needs a fresh owned
process. Its current native controller's private score/result globals do not
provide human HUD/outcome/replay controls automatically. The existing contract
records those remaining content requirements. No engine bridge, arbitrary global
reader or extra source patch was justified. No tests/builds/queries/games ran;
the next executable gate remains deferred and Spark's reviewed CE controller/
launch handoff remains incomplete. Broader milestones are not substituted for it.

Approved VR source cycle: the owner explicitly authorized one optional Windows64
OpenXR implementation for Vive/Index Knuckles and Quest 2 PCVR, then selected
performance and reuse of existing runtimes. The implementation targets the
existing bgfx Vulkan renderer rather than a second renderer or an OpenGL-only
VR branch. `win32_openxr.c` adapts pinned OpenH1 device-creation callbacks,
session/frame lifecycle, pose/action reads, haptics and runtime-owned eye images.
Touch and Index profiles share actions. The existing bgfx patch path connects
runtime-required device creation and headset GPU selection; `--with-openxr`
and off-by-default `vr.enabled` keep ordinary builds/flat-screen selection.
Khronos header provenance remains pinned in the existing Windows build script.
This is necessary VR source progress, not working headset gameplay or a measured
performance result. Next: wire borrowed eye images and Vulkan synchronization
into the existing renderer, stereo camera/FOV rendering and tracked game input,
then adapt compatible OpenH1 physical interactions without changing simulation
or silently changing the network protocol. Session events/frame APIs have no
game-loop caller yet. All new functionality is UNVERIFIED. No configure, header
download, compiler, tests, native query, game, headset session, Spark mutation,
remote change or push ran. The full engine goal remains active.

Next VR source cycle adds the renderer eye adapter in the existing
`d3d8_bgfx.inl`: acquire/import runtime-owned Vulkan textures with bgfx's native
external-image argument, redirect the existing back buffer, scale screen/depth
intermediates to each eye, mirror the right eye, then release/end only after
same-thread bgfx frame submission. Its queue patch skips unacquired cached XR
images and returns acquired ones in COLOR_ATTACHMENT_OPTIMAL. Headset sessions
disable desktop vsync/hidden-window pacing; ordinary flat-screen paths retain
their settings. No new renderer, CPU image copy or per-eye device-idle wait was
introduced. The device patch was regenerated from exact pinned raw source after
inspection exposed whitespace differences in the earlier web representation.
Patch application itself remains unverified. Unused native format/size getters
were removed in favor of the single eye-image metadata interface. This cycle is
necessary runtime source progress; the game-side stereo camera/FOV caller,
headset menus, full pacing/input/interaction wiring and hardware acceptance
remain open. No tests, configure, builds, patch application, launches, Spark
changes or pushes ran. All new functionality remains UNVERIFIED.

Stereo caller source cycle connects `vr_render.c` to the existing native
`render_frame` traversal: two eye cameras and their interface views share one
native frame, retain the actual local-player index and use OpenH1-derived pose
axes/metre scale/asymmetric frustum normalization. Native camera structs,
simulated players, 30 Hz game time and network payloads are unchanged. Local
reference/session changes reset the render anchor. Active XR bypasses desktop
frame caps and legacy render throttling; menu/non-stereo callers pump a
zero-layer XR frame. A conditional Vulkan queue hook flushes pending resource
commands and drops the projection when a resize skips native submission,
without adding a per-eye GPU wait. All source remains UNVERIFIED; native
patch application, build, render, hardware, color/occlusion, camera collision,
headset menu and controller/physical interaction acceptance remain open. No
tests, configure, builds, launches, native queries, Spark mutations or pushes.

Mota subsequently supplied `SutlabSol/OpenCE-Forge` main, now pinned at
`2467e708b67bdab994b4f3725516a72e31f629b3` in the existing upstream matrix and
Spark contract. Its actual text-sidecar reader/writer and stock-versus-Forge
session protocol are identified; no competing format or reader was invented.
The user also relayed per-player BSP and server-selected third-person biped
work as follow-up source-comparison leads; those reports are not acceptance
evidence and do not establish first-person arms or protocol compatibility.

Controller source cycle adapts OpenH1's basic Xbox mapping into existing
`xinput_sdl.c`: Touch/Index face buttons, sticks, triggers and grip bumpers
join native port zero, with two-stick-click Start for Index and Touch's menu
action. XR keeps runtime focus and merges after SDL's desktop-focused remapper,
before existing guide/chat/capture ownership. Hints read one combined raw pad
snapshot; keyboard/SDL fallback stays merged. Fresh actions reuse the latest
located poses, with focus/stale/tracking neutralization and no second pose
query set. Existing rumble feeds both hands and zero feedback stops haptics.
This is necessary runtime source progress, UNVERIFIED. No tests, configure,
builds, native queries, launches, Spark changes or pushes. Headset menu rendering,
tracked weapon aim, physical interactions/collision, remote tracked poses and
both-headset multiplayer acceptance remain open; native simulation/wire format
are unchanged. Advanced SDL remap editing remains SDL-owned.

Menu source cycle reuses OpenH1's head-locked OpenXR quad approach on the
existing left-eye swapchain. Native menu ownership selects the ordinary single
game render; the current bgfx blit and overlay compose once into that image,
then a static full-quad copy mirrors the completed canvas to the desktop.
Desktop mouse/layout coordinates and physical-image cutouts are kept aligned.
XR menu submission does not depend on the desktop being due for presentation.
No additional renderer, swapchain, protocol or editor interface was introduced.
This is necessary runtime source progress, UNVERIFIED. No tests, configure,
builds, patch application, native queries, launches, Spark changes or pushes.
Headset menu appearance/comfort, ownership transitions, resize/loss and both
headsets still need authorized validation. Tracked weapon aim, physical
interactions/collision and remote tracked poses remain unfinished.

Replay source cycle extends the existing HREC object records to non-player
bipeds and their corpses, with an optional dead-state flag in the existing flags
byte. The viewer shows these unit tracks and death labels using its current
placeholder/local-map model path. Attached object snapshots now use native world
origin/orientation helpers; change detection and serialized positions agree.
No record size or network protocol changed. This is necessary runtime source
progress, UNVERIFIED; no tests, builds, launches, Spark changes or pushes. This
does not add AI animation/weapon/action history or native in-engine Theater.

Extraction source cycle adds a small native gameplay module using existing map
controls, trigger volumes and simulation ticks. The opt-in local-only path binds
live deployment/activation controls, records the full player/unit handles, runs
only a cancellable activation countdown, and rejects death/handle replacement or
checkpoint rewind. Readiness is not evacuation; loot, persistence and the full
hub/report/redeployment loop remain open. This is runtime source progress,
UNVERIFIED: no tests, builds, launches, Spark mutations or pushes. The updated
Spark contract records exact current bindings and the two-region MegaWorld
handoff, source identities and outstanding residency/replication requirements.

Voice is also a permanent integration requirement: preserve inherited proximity
chat including enemies, team/party radio across regions, range/PTT/mute/volume
controls and user-controlled microphone privacy. Review Windows headset capture
and Halo spatial playback before adding features. Connected cave/tunnel audio
must use the real world coordinate/portal context; no second VOIP stack or
unnecessary legacy packet change. Source review and hardware/gameplay acceptance
are separate; no headset microphone or multi-region audio pass is claimed.

Owner-added shared inventory requirement: Zombie Apocalypse Firefight Survival
and Combat Evolved Extraction must share loot/equipment/persistence, compatible
cross-mode recovered gear and pre-run loadouts. Include weapons, ammo, armor,
equipment, rarity, capacity and upgrades. Firefight recovery uses evacuation or
defined survival milestones; Extraction recovery uses successful extraction into
a personal stash, with meaningful configurable death loss and no mandatory raid
timer. Multiplayer ownership/settlement must be authoritative. Durable saves must
survive crashes and prevent duplicate awards, loadout duplication and unintended
overwrites. Reuse native/Faber inventory and existing profile storage before
adding anything else. These requirements are open; no persistent gear is claimed.

Voice source cycle reviewed inherited capture, Delta host routing, party hooks
and Halo playback. Native proximity includes enemies; in-session team/party radio,
PTT/mutes/volumes and named Windows device selection are connected in source.
Cross-session party transport has no caller; OpenCE/Delta bridging remains planned;
portal occlusion, region contexts and XR tracked-head listener integration are open.
Repaired explicit microphone selection: no silent system-device fallback, and
mode/device changes close capture, clear queues/gate and reset codec history.
Permission denials stay denied; capture remains off by default and opens only when
talking is authorized. Necessary bug fix, UNVERIFIED. No packet change, duplicate
VOIP stack, tests, builds, audio/runtime queries, launches, Spark edits or pushes.

Owner-prioritized roadmap continues native Linux alongside Windows/VR. Rendering
and lighting must consume Spark's target-compatible GPU-baked native content
within each target's real limits. Zombie Apocalypse must become distinct Flood
survival with outbreaks, changing objectives, scavenging, optional extraction,
persistent rewards and scalable hordes, reusing shared systems. Generic campaign
co-op/three-wave Firefight is not that acceptance. Genuine 19-region play and VR
remain flagship requirements; 128 players and huge Flood populations are targets
requiring eventual performance/replication proof, not established capabilities.

Shared equipment source cycle reuses `game_modes.c` for host/local native gear
capture (paths, slots, magazines, battery age, grenades and map provenance), with
ownership/death/duplicate checks and objective exclusion. Extraction now requires
an authored physical return volume after signal activation, records its carried
loadout once on arrival, reports it and permits redeployment using the same live
player/inventory. Firefight uses the same reader for per-owner wave-clear reports
before optional resupply. No gear is minted, restored, awarded or written to a
stash. This is necessary runtime source progress, UNVERIFIED; no builds, tests,
launches, Spark changes or pushes. Durable settlement/reservations, crash and
cross-process protection, stash UI, rarity/upgrades and multiplayer Extraction
remain open. Shared game code introduces no Windows-only inventory dependency,
packet change, global limit increase or new storage framework.

Positional-audio source cycle repairs the inherited VOIP coordinate boundary:
Halo's native sound listener transforms world sources before its canonical-origin
DirectSound mixer. Proximity voice now uses that same matrix, is positioned before
mixing, and stays silent while unlocated; radio remains non-positional. Optional
XR sound uses the midpoint/orientation of actual rendered eyes, once per frame
after camera preparation, with native acoustic-location lookup and stale/invalid
fallback. Observer state, tick velocity, simulation and wire formats are unchanged.
This is necessary runtime source progress, UNVERIFIED. No tests, builds, audio
queries, launches, headset sessions, Spark edits or pushes. Direction/gain, latency,
head motion, tracking loss and both headset/controller families need validation;
voice portal occlusion and multi-region audio contexts remain unfinished.

Cross-project source/ownership cycle follows the owner's explicit full-roadmap
AGENTS reconciliation; safety, source-only, attribution and approval rules remain.
Spark was inspected read-only at `d56354bee4813ea3a311afe0ac48a9b378505c3a`,
with its three unfinished GPU-draft/view files left untouched. Existing native
round/profile verification, runtime bindings, world assembly and light draft
responsibilities are compared with Forerunner and pinned upstream implementations
in the Spark contract; no editor code or preview director was copied into runtime.

Critical Firefight repair removes the blanket `hs_update` pause, preserving host
doors/triggers/objectives and existing client co-op authority. The optional finite
director checks Spark's actual compiled `gs_firefight`, `gs_ff_reset` and
`gs_ff_bootstrap` bindings before taking control, then disables itself if any is
present. Presence is not cache validation or generic controller detection; other
authored controllers still require the finite setting OFF. Finite result ownership
also prevents a now-running campaign script from bypassing its waves/result notice.
All other active/lives/death/spawn callers were reviewed and retained. Necessary
runtime bug fix, UNVERIFIED: no builds, tests, launches, Spark mutations or pushes.
Historical B40 evidence predates restored ambient mission scripting and does not
prove the current finite encounter or Spark native round. Durable loot, authored
Extraction, region residency and remaining full-engine gates stay open.

Inventory precondition source cycle reviewed pinned Faber `e4ffe0fe` profile
stats/identity/writer code before introducing storage. Its in-place Win32 text
writer and stats records do not supply portable atomic item ownership or run
settlement; no writer, identity secret or new storage framework was imported.
Reused the native active saved-profile getter to bind Extraction's run owner.

Necessary repairs: native checkpoint/disk/core before-load callbacks now clear
Extraction state explicitly, rather than relying solely on tick rewind. Profile
or controller-owner changes invalidate an active run, and failed native equipment
capture can no longer publish RUN COMPLETE or enable redeployment as a success.
The pending return retries without repeated failure messages or gear mutation.
UNVERIFIED; source/callers/diffs only, with no builds, tests, launches, user-save
access, Spark mutations or pushes. Durable reservations/item identity/settlement,
cross-mode stash/loadouts and authenticated multiplayer ownership remain open;
these safeguards do not establish persistence or duplication-exploit acceptance.

UNVERIFIED OpenH1 reuse cycle: optional Windows64 `vr.aim = "controller"`
connects cached right-hand aim to existing native first-person on-foot facing,
with native-eye convergence, separate body heading and body-relative throttle.
The default remains `"gamepad"`. Existing input/camera/menu/seat ownership gates,
map lifecycle and before-load callbacks release tracking; no new renderer,
network layout, source dependency or Spark schema was introduced. OpenH1 pin and
AGPL attribution remain in source and the Spark contract. Native Linux paths
remain outside HALO_OPENXR. This cycle is runtime functionality source, not
accepted gameplay; no tests, builds or launches. Tracked weapon rendering,
reticles, physical interactions, vehicle aiming and hardware proof remain open.

UNVERIFIED Extraction outcome repair: admitted native hub/run maps now own
completion through extraction_owns_map, including a deferred main-loop recheck
for first-tick HaloScript wins before binding. Campaign game_won cannot bypass
physical return/redeployment; general scripts and ordinary campaign completion
remain unchanged. This is a necessary gameplay repair, with no new subsystem.
Death recovery, durable settlement and combined finite-director outcomes remain
unfinished. Source/caller review only; no tests, builds or launches.

UNVERIFIED native voice reuse cycle: audio.voice_obstruction (off by default)
connects inherited Halo BSP sound/visibility/collision queries and millibel
conversion to existing Delta/Opus proximity playback and I3DL2 muffling. Radio
ignores the effect; microphone privacy and wire formats are unchanged. The
reused native query cache keys BSP identity and clears for maps/restores.
This is runtime source plus a necessary cache repair, with no second VOIP or
acoustic subsystem. Native Linux/Windows share the code. Only the current BSP
and native observer are covered; XR-origin and connected-region acoustics,
multiple local listeners and hardware behavior remain unfinished/unverified.
No builds, tests, launches or audio-device queries.

UNVERIFIED Extraction wipe recovery: the existing native player respawn loop
now shares one implementation for checkpoint relocation and authored starts.
Extraction uses native starts after a real local wipe, discards the failed
run/equipment result, and preserves the current world instead of reverting a
save. Native starting-equipment profiles remain authoritative; no recovered
gear is restored/granted. Failed allocation uses the existing loss timer for
retry. Live-player scripted failures and finite Firefight keep their existing
outcome owners. Spark must author all selectable solo starts in the safe hub,
with native equipment and collision clearance. No hub placement is verified.
This cycle adds gameplay recovery code, not a new respawn/storage system.
Persistent settlement, per-player multiplayer loss and combined director modes
remain open. Source/callers/diffs only; no tests, builds, launches or save access.

UNVERIFIED OpenH1 weapon-pose reuse: optional controller aim now supplies a
right-hand camera only while native first-person weapon nodes are built, then
restores the head camera for world rendering. Both eyes share that pose; native
models, animations and visibility rules remain authoritative. Reused OpenH1's
vr.weapon_offset setting/defaults with finite bounded parsing and kept headset
eye projection in control instead of flat-screen viewmodel FOV overrides.
This is runtime source plus a necessary stereo projection repair, with no new
renderer, game data, network fields or Linux dependency. Attribution/pin remains
in source and the Spark contract. Grip calibration, correct VR reticles,
standalone/two-hand/physical actions and vehicle aiming remain unfinished or
unverified. Source/caller/diff review only; no tests, builds or headset launches.

UNVERIFIED VR sight/aim source: reuse native weapon_get_projectile_ray (the
passenger preview path), native projectile collision and world-to-screen HUD
projection for one finite pre-spread target shared by both eyes. Scoped native
aiming sprites project per eye; warnings, meters and zoom images keep their
anchors. Invalid/behind/outside targets hide only aiming pieces. Flat reticle
FOV scaling is bypassed only inside that scope; world/fog FOV queries stay
unchanged. OpenH1's gamepad weapon-camera behavior now keeps the native body
pose before headset turning/leaning. No new HUD renderer, assets, simulation,
packets or Linux dependency. Source/caller/diff review only; no builds/tests or
launches. Reticle/grip alignment, vergence, physical scopes, vehicle aiming,
physical interactions and hardware performance/acceptance remain open.

UNVERIFIED settings protection: config_write_file honors SDL_FlushIO failure
before replacement, retaining its existing close/cleanup path. Pinned SDL header
and source review only; no tests, settings/save access or gear writer.

UNVERIFIED local inventory-owner repair: Extraction records the native saved
profile directory on deployment and compares it before publishing a return,
covering reuse of an enumeration slot. Missing return identity stays pending
with one-second retries; mismatched directory loses the result. No profile path
is logged/exported or gear written/granted. Source review also confirms native
CreateFileA ignores sharing, so it cannot supply a stash transaction lock.
This is a necessary ownership safeguard, not a new persistence subsystem.
Durable item/run identity, exclusivity and settlement remain open; no tests,
builds, launches or personal profile/save access.

UNVERIFIED Firefight survival source reuses the existing host director and
pinned Faber's zero-limit progression policy: map-start wave_limit defaults to
three, zero repeats until defeat/exit; initial_enemies defaults to two, valid
1..32. The shared 32-body/child tracker and native pools remain unchanged;
allocation/placement/capacity failure still aborts. Host counters saturate rather
than overflow. Dead bipeds no longer block spread as standing actors, while full
occupancy queries remain conservative. No corpse/loot deletion or new director.
Spark-native script ownership still wins. Network co-op authority and existing
status transport are unchanged. This is runtime source/necessary placement work,
not full Zombie Survival, local Extraction integration or large-horde proof.
Source/callers/diffs only; no tests, builds, launches, save access or pushes.

UNVERIFIED OpenH1 audio reuse: obstruction consumes the listener origin/cluster
actually applied by native audio. The existing XR adapter now shares eye-to-head
clearance and native-position fallback across solid geometry, retaining head
orientation; it retries changed poses/ticks/BSPs. Native datum/query caches key
BSP and native/head mode and clear with existing map/restore callbacks. Game
sounds and optional proximity voice share this path; radio, mic policy, native
observer/player state and packets are unchanged. No new audio/VOIP system.
This is runtime source/necessary cache work, not hardware or MegaWorld audio
acceptance. Source/callers/build-source gates reviewed only; no tests, builds,
launches, audio queries or save access. Multi-region acoustics remain open.

UNVERIFIED controller snap turning adapts pinned OpenH1's physical-right-stick
latch inside existing VR controller aim. Native smooth turning remains default;
optional snap steps use 0.7/0.3 thresholds and bounded 30-degree default settings.
Ownership, menu/focus/tracking, recenter and world changes require neutral before
rearming. Existing body heading, facing, renderer and packet paths are reused;
vehicles/gamepad aim remain native. Source/callers/diffs reviewed only; no tests,
builds, launches or hardware access. This is runtime source, not VR acceptance;
headset direction/comfort, bindings, mixed inputs and platform parity remain open.

UNVERIFIED Extraction handoff repair: read-only Spark f8213a5 now has native
terminal/volume authoring and touched-by-player source readback. Runtime binding
refuses duplicate markers, oversized short-index blocks, aliased terminals and
non-use control modes before claiming campaign outcomes. Reuses native controls
and volumes; no metadata importer or new subsystem. Spark still needs every
selectable hub start checked (currently any one suffices) and the compiled map.
Source/callers/diffs only; no tests, builds, launches, saves or pushes. This is
a necessary gameplay admission repair, not Extraction/persistence acceptance.

UNVERIFIED survival progression: optional host map-start wave_growth adds
initial enemies between cleared waves through the existing director/spawner.
Zero default retains fixed waves; 0..32 growth saturates at the current 32-body
tracker with bounded arithmetic even in endless runs. Native carrier children
still share capacity; placement/allocation/capacity failure aborts. Authored
HaloScript ownership, native pools/AI/replication and finite outcomes are kept.
This is runtime source, not complete Zombie outbreaks or huge-horde proof.
Source/callers/diff review only; no tests, builds, launches, saves or pushes.

Mota's latest lead refreshed OpenCE-Forge to 91099ce3 (2.10.11), 13 commits after
the old pin; source Forge protocol is now 0x4630 (README stale). UNVERIFIED reuse:
cherry-picked original OpenCE ebfa05b7 + slow-peer follow-up 796df195 with -x and
bnunu's authorship. Existing map sharing now uses eight host/two peer requests,
32 overall, 64-bit rate/allowance arithmetic and serving-frame catalog streams;
upload choices extend to 250 MB/s, default unchanged. The Forerunner private-join
status now uses the same rate helper, avoiding its remaining overflow. Existing
payload/hash/sandbox paths are retained; no new protocol or Forge tag admission.
Review/callers only; no tests, builds, launches, fetch, save access or pushes.
This is runtime performance/necessary arithmetic work. Source-only upstream
validation claims do not establish local throughput. Forge-specific tag fixes
and OpenCE campaign/cutscene source adoption remain independent next work;
file sharing is still unchanged and cannot yet supply an inventory bank lock.

UNVERIFIED campaign/co-op runtime progress: reused original ac152e44/8c70e633/
511da10e/8903981f/958cd833 with -x and bnunu/chestahh attribution. Dedicated
hosts can source native scripted camera presentation; older-host fallback shares
existing spectator/presentation paths. Campaign map_name uses owning-thread
permission and native destination lookup. Local source adapts CE to existing
map families, preserves MCC campaign order, known UI/Stubbs and local credit,
refuses client or mode-owned gameplay transitions, and clears pending names on
loss/restart/menu/map/restore. CE scripts do not grant unrelated stock credit;
reduced builds keep stubs. No new launcher, camera renderer, protocol or editor.
Existing upstream fixture source was adapted to CE names, without execution.
Source/callers/diffs only; no tests, builds, launches, saves or pushes. These
campaign transitions are not continuous MegaWorld regions or accepted gameplay.

UNVERIFIED VR/voice runtime bridge: optional vr.push_to_talk reserves a selected
Touch/Index grip or stick click and emits the existing PTT action for native
voice. Default off, native PTT mode required; focus/tracking, setting/reference
and menu/Guide/chat/capture changes require release. Both-stick pause wins.
No D-pad voting, new VOIP, packets, microphone SDK or extra XR sync was added;
native capture/device/channel/host/privacy gates and Linux controls are reused.
Source/all action consumers reviewed only; no tests, builds, launches, audio
queries, hardware/save access or pushes. Actual mic/controller behavior, peer
voice and cross-region audio remain acceptance gates. This is runtime input
integration, not full VR or native-voice interoperability proof.


Owner graphics requirement, 15 November: retain all compatible graphics options
from the reviewed runtime forks in the shared settings/menu/renderer paths.
Read-only option comparison against retained OpenCE, Chupathingy, Faber, Fractum
and OpenH1 found substantial existing overlap, with names that are not always
equivalent (Chupathingy's 70-degree FOV and inherited viewmodel behavior must not
be blindly renamed to Forerunner's 16:9 FOV/independent viewmodel control).
OpenH1 baed7757 contains real Vulkan ray-query ambient occlusion in
port/linux/vulkan/xgpu_vulkan_rt.c, world-space SDF/object-proxy AO in
docs/world-ao.md, and enhanced dynamic lighting/per-pixel model lighting.
Its ray tracing is ambient occlusion, not evidence of full path-traced global
illumination. It preserves the BSP's existing baked lighting by applying the
new occlusion only to the appropriate ambient term. Preserve that distinction
for Spark GPU-baked native content.

Graphics integration remains OPEN: the current bgfx Vulkan path does not yet
provide OpenH1's acceleration-structure/early-command/ambient-shader interfaces.
Do not copy its full guest/host renderer or expose a ray-tracing switch that
does nothing. Reuse its compatible algorithms, licensed source and fallback
behavior through the existing renderer after reviewing resource/device ownership.
Required parity also includes HDR/paper-white controls, anti-aliasing/filtering,
render scale/supersampling, shadows/model detail, frame pacing/latency, world,
vehicle and viewmodel FOV/offsets, projection and reticle options. Existing
options count only where their renderer consumer works. Classic defaults,
Linux/Windows support, VR eye consistency, bounded GPU use and resource-limited
targets remain mandatory. Source presence is not hardware/performance proof.

[Private Vulkan coverage](TEST_EVIDENCE.md#openremix-0014-gpu-coverage) passed 14 provider pixel checks. Game-scene cutout gloss remains open.

[Cutout gloss GPU response](TEST_EVIDENCE.md#forerunner-cutout-gloss-gpu-response) passed on controlled geometry with production binding and distinct texture IDs. In-game and same-ID live changes remain open.

Same-ID provider follow-up passed with explicit material rebinding on both visibility paths. Spark live editing and in-game appearance remain unverified.

[Direct campaign settings](TEST_EVIDENCE.md#launcher-to-ark-direct-campaign-settings) passed launcher-to-consumer native checks across four difficulties and ODST arena returns. Gameplay transitions remain open.

[Legacy MCC1 capacity](TEST_EVIDENCE.md#full-legacy-mcc1-journals) passed native file tests for duplicate recovery at the existing limit. Pending grouped client qualification.

[Win64 deferred map cache allocation](TEST_EVIDENCE.md#win64-deferred-map-cache-allocation) passed controlled file checks and private link. Pending client gameplay. Keep existing disk reservations for maximum occupancy.

[Cache publication](TEST_EVIDENCE.md#cache-worker-completion-and-stock-chill-out) passed controlled error injection and real stock payload reopen. Full threaded game verification pending.
- [Threaded stock cache recovery](TEST_EVIDENCE.md#threaded-stock-cache-recovery) passed controlled cancellation, failed writes, retry and private Win64 discovery. In-game map switching remains open.
- [Desktop custom game rename recovery](TEST_EVIDENCE.md#desktop-custom-game-rename-recovery) passed Windows storage failure injection and grouped private client link. Installed menu and re-import still open.
- Bound native playlist rename passed Windows TOML round-trip and fresh-process import with simulated profile callbacks. Installed menu acceptance remains open.
- [Ark campaign transition isolation](TEST_EVIDENCE.md#ark-campaign-transition-isolation) verified launcher cleanup and 30 H3 next-level decisions. Rendered and two-peer transitions remain open.
- [Preview BSP join continuity](TEST_EVIDENCE.md#preview-bsp-join-continuity) fixed in staged 0080. Compiled timing checks passed, pending live co-op traversal.
Ark staged 0080 remains open. Series application, four attribution checks and 33 object checks passed. Native link and gameplay pending. See TEST_EVIDENCE.md.
CE private 45264b102c71-dirty.59f39454582b passed grouped Windows link and dual-name Spark discovery after launcher and playlist changes. Installed gameplay remains open.
- [Direct MCC selection files](TEST_EVIDENCE.md#direct-mcc-selection-files-on-windows) passed all 30 selectable mission and arena entries on local Steam assets. Launch and gameplay gates separate.
- [Halo 2 MCC native BSP inspection](TEST_EVIDENCE.md#halo-2-mcc-native-bsp-inspection) passed 40 levels and 90 BSPs. Ark campaign and multiplayer gameplay remain separate.
- [Halo 2 support file detection](TEST_EVIDENCE.md#halo-2-renamed-levels-and-steam-bounds) passed native renamed-file and discovery bounds checks. Updated discovery awaits release integration.
- [CE custom match edit conflicts](TEST_EVIDENCE.md#ce-custom-match-edit-conflicts) reproduced and corrected for bound files edited or removed before final read. Installed UI still pending.

[Concurrent CE HTTP cancellation](TEST_EVIDENCE.md#ce-concurrent-http-cancellation-on-windows) passed for two native Win64 processes using the same requested map name. Joining a live server through installation remains separate.

[CE concurrent repository installation](TEST_EVIDENCE.md#ce-concurrent-repository-installation) passed same-content deduplication, preservation of distinct same-name revisions and truncated ZIP isolation with two local Win64 workers. Public server acquisition and playable join remain open.

### Unified source candidate at 245c9bff

Merge parent 245c9bff3cee5126653f16de5f2b6330d070bbf7 (ChupathingyCE nightly).
Recovery branch recovery/pre-unified-245c9bff pins a019b3a68480ff4b5fd42958509a25106e429bdf.
Use this merge lineage for subsequent upstream merges. See CONTRIBUTORS.md for source credits.
Win64 CI selects native titles with OpenXR. The installed runtime and external fallback remain unchanged.
Static checks covered module paths, build-script syntax, JSON and notice generation. No gameplay credit.

Pending after streaming: guarded compile and link, Delta ticket and title negotiation tests
(including legacy, mismatched title and missing capabilities), CE and all three Ark titles
through one process, campaign recovery, native peer and Forge sessions, Spark Direct Play,
MegaWorld, Extraction, OpenXR and traced rendering regressions. Require independent operation
without the external executable before changing the installed release or retiring the fallback.

### Unified Win64 private four-title gameplay

After 4f1096dcb3 and the upstream sampler correction, native halo.exe SHA-256
d16180eb54f59c6c0bd9cd4cc5083964f8704a324cb9dfc5e81244899de55665 ran
Blood Gulch, Lockout and Valhalla local Slayer and Tayari Plaza (sc100) solo
campaign via separate direct starts. Hidden 1280x720 D3D11, bot 7, player
movement, tick 180 exit 0 each, no logged shader compilation failures.
Valhalla and sc100 wrote films. Peak process commit 4448.3 MiB on Valhalla.
Guardian also passed on this binary. Riverworld was the menu background,
followed by Guardian's direct level, movement, 180 ticks and Guardian film.
Open gates include menu switching, campaign progression, peer play, Spark
and installed operation without Ark.
No visual parity or release claim.

Native Win64 1feb0216c4cdb79d211547b144bebd590ff39ff4b03670858cd4e375bc129f6e
accepted --setup with --mode halo2, --mode=halo3_mcc and --mode=halo3odst.
Scripted Play ran Lockout, Guardian and sc100 to tick 180. Reach, generic
ark and absent halo3_xbox360 stopped before play. In-session switching,
Spark handoff and installed acceptance remain open.

Spark discovery v1 on private unified Win64 8f44ef9e returned native modes.
Using those values, --mode and HALO_PACK_MENUS reached tick 180 with movement
in Lockout Slayer and HALO_H3_START_MISSION campaigns 010_jungle and sc100.
Sierra 117 saved scripts at checkpoint tick 173. Editor-driven map selection,
checkpoint restoration and installed acceptance remain separate.

- Unified private Win64 e8b58579 linked with H3/ODST save cancellation, revert and status bindings to the existing HS engine callbacks. Sierra 117 console revert at 480 restored scripts and AI at 243, reproduced player XYZ at 450 and saved again at 505. Tayari Plaza had no safe checkpoint by 480 and restarted. Script-originated recovery and ODST acceptance remain open. Latest unchanged.

- Unified private Win64 d99a3c42, D3D11 960x540 loopback Slayer. Restored upstream host and peer setup for menus without CE pregame widgets. Lockout previously exited 2 before lobby creation. Lockout and Guardian host and guest now show movement through tick 270 and exit 0 at 300. No public join, combat, prolonged sync or installed acceptance inferred. Guardian rejected Elite zbump format 0x16.

- Private Win64 0338dcdcf2 Guardian local Slayer D3D11 requested 1920x1080, 300 ticks, exit 0. Tex4 decoded previously refused signed V8U8 Elite 1024, techsuit 2048 and golf divot 128 normal maps. All channel byte values and truncated input checked. Visual comparison with MCC pending.

- Private unified Win64 2c37046998: native setup Play on Lockout then a second invocation on Blood Gulch with the same generated profile. Both moved through tick 150, exited 0 at 180 without missing-setting diagnostics. Explicit widgets, mods off and Delta values survived. Sparse hand-written profile timed out before setup on first candidate. No CE film observed in scripted test. In-session switching remains open.

- Private unified Win64 16fc3486f0: single-machine hosted Slayer films enabled. Blood Gulch originally diverged at admin end tick 150 of 361. After applying the H3 postgame boundary, Blood Gulch and Lockout both kept 150 gameplay ticks and replayed in fresh processes to EOF without sampled state-hash divergence. No Theater UI or remote-player claim.
