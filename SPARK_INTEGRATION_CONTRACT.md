# Spark–Forerunner integration contract status

## Direct MCC party selection

For Windows Halo 3 and ODST query --spark-capabilities 1. On builds with direct_campaign_players.selected_players (launcher.ark_campaign_players TOML string, 1 through 4, default 1), read mcc_campaign[].selection_ready for that selection. False includes selection_problem with a package path, player guidance or file diagnostic. Absent fields mean unknown. Cinematics can be selected solo without being playable starts. Requery after changing the launcher profile or installation. Local preflight only, no map writes, LiveLink, online seats, controller detection or proof of gameplay.

## Ark direct MCC file selection

On private Win64 builds exposing `direct_mcc_files.shared_verified` through `--spark-capabilities 1`, false includes `shared_problem` of `installation` (no selected root) or `shared.map` (incomplete or mismatched). Missing fields mean unknown. True covers only the selected shared cache and presence of a recognized level file. For menu and join readiness also check `level_verified`.

For Halo 3 and ODST MCC, private Win64 45264b102c71-dirty.14455c3b167a adds read-only discovery fields. `selected_root` names an entry in `ark_relative_roots` beneath Ark or `steam` for the resolved Steam fallback. Append /maps only if `nested_maps` is true. No selected folder omits both fields. Selection precedes integrity checks and is independent of gameplay. `campaign_verified` requires complete shared.map and campaign.map in that folder. Check each mission separately. Older responses without these fields give no additional evidence. Query again after any installation change. No edits, network authority or restart required.

 True requires at least one recognized level with an intact MCC header, matching internal name and declared length in that same folder. Absent means unknown. Also check the selected package, mission or arena separately. Read-only discovery on request, no profile writes, LiveLink edits or multiplayer authority implied.

Halo 3 and ODST report `compatibility_components[].direct_mcc_files`. Resolve each `ark_relative_roots` entry beneath Ark, checking the directory then its maps subfolder before the next entry. Try `steam_fallback` relative to MCC last when present. The first MCC shared header with a recognized level selects the folder. For explicit Halo 3 MCC Play and Join, require a complete shared.map and at least one verified level. A missing campaign.map alone does not block multiplayer. Direct mission and arena starts also require complete campaign and scenario caches. Auto and Xbox 360 selection retain their own discovery paths. The 32-byte internal name at MCC header offset 0xc0 must match the requested stem ignoring case, with a terminating NUL. Do not fill gaps from another installation. ODST Alpha Site also requires `alpha_site_info` relative to that folder. These are read-only search rules for the next launch, not evidence of installation or live editing.

## Ark package verification

On Windows, read `package_verified` on each compatibility component and its
`preview_component` or `offline_component` when present. Missing fields mean
unknown on older runtimes. A false result names the first absent, unreadable
or mismatched relative file in `package_problem`. Restore that file from the
matching distribution and query again. The nested result requires the base
package too. Check it before offering direct local split screen. The declared
mission player limit is a capability ceiling. Game files, build selection,
controllers and actual gameplay require separate checks.

## Ark documentation hashes (private Win64 build)

Discovery v1 compatibility_components for Ark may include license_sha256
and notices_sha256 together. They identify Ark/LICENSE.txt and
Ark/THIRD-PARTY-NOTICES.txt. Compare both across modes and against
the installed files. Older catalogs omit both. The nested companion
notices_sha256 still identifies Ark/odst/THIRD-PARTY-NOTICES.txt only.

## CE private game rotations

Check `--spark-authoring` for `custom_mode.gametype_rotation`. Requires
the Windows CE host changes after 96df28fc001. Private Win64 9c0d02ac
confirmed discovery with both executable names. Two local System Link
players followed the host's saved Slayer rules from 37 to 61 points and
enemy vehicle entry from enabled to disabled. This verifies a lobby
handoff with installed stock maps. Private Win64 81eb734f additionally
verified both titles and loaded maps in a Team Slayer rotation. Online
acceptance remains open.
Use installed multiplayer levels and host-only `gametypes/<stem>.toml`
files under the private save root, using the existing `gametype_file`
schema. For example, use `HALO_NETWORK_TEST=host:bloodgulch@ce+sidewinder@ce:file:arena1,file:arena2`
and leave `HALO_NETWORK_TEST_SCORE` unset. Launch a guest normally.

Use one map per variant for a strict pairing and verify every map is
installed first. The engine skips missing maps and holds the last
installed map for extra games. Each expanded map path fits 127 bytes,
each saved stem 31. Empty entries fail before hosting. Rules are read
when their game is selected. Compare the first second's diagnostic on
both peers, for example `network test: active game map=wizard engine=2 score=61 title=Second`.
The title is the in-game description, not the filename. Nonprintable
and non-ASCII characters appear as question marks. No LiveLink mutation, new network fields
or content recompilation. Restart the private session to change the list.

## CE traced material fallback — source after f8cb3f4f7d5

For the Windows CE ray and path previews, retain valid native bitmap
mip levels when compiling environments. If the full texture will not
fit, the runtime can select the largest fitting authored CE level for
a base color, detail, normal or RGB reflection mask. No new sidecar
field or live edit. Keep authored repeat scales and do not reduce
baked charts. Recompile changed bitmaps and relaunch. Verify layer
and mask uploads in the current BSP's preview log and compare the
visible material with Classic. This changes no network state.

## CE session decisions and Ark 0071–0074 — source only

Win64 CE after 59cd7e9c4b6 uses the existing collision bounds and
host impact and blast checks on supported CE maps. The server resets
its match sampling when recording starts. No asset or protocol change.

In the staged Ark companion, Halo 2 Xbox and MCC clients request joins
using the selected local files. The host's advertised map and the
existing post-load checks still apply. Only the twelve measured pairs
in `delta_content_halo2_measured` qualify for mixed editions. Treat
edited maps as exact-match content. Halo 3 still requires matching
files. Inspect the browser file tag and join refusal before reporting
success. Keep the title and asset family intact.

**Select Game → Use Forerunner Settings in Ark** remains off by default.
On the next child launch, forward explicit compatible selections and
omit resets and pending defaults. With 0074, sharing only reverb leaves
the child's headphone choice intact and vice versa. Explicit launch
overrides keep precedence. No new map fields, saved preference format,
live edit or content rebuild. Read back the actual child's settings
before claiming a shared audio mode. Preview 68 lacks these patches.

## Win64 CE Delta mode offers — packet tested, not installed

Keep the existing Slayer SWAT choice and Hardcore option. The engine
derives the public support mask from the build and protocol. Neither
a map nor a ruleset can override it. For an agreed Delta connection,
`shared modes 0x3` in the peer log means both support SWAT (1) and
Hardcore (2). An absent offer gives no such assurance. Verify the
active rules separately from the shared mask. No new authoring fields,
asset rebuild or change to the OpenCE-only path.

## CE Delta late joins — ChupathingyCE #2984 adaptation

Win64 CE host or dedicated server with the counted HELLO reader.
All supported CE network map families use the same handshake. Keep
`network.late_join_wait` in the host settings as an integer number of
seconds from 0 to 30, default 5. Zero disables the split-screen wait.
`HALO_NET_LATE_JOIN_WAIT` is the process override. No map, gametype
or LiveLink field changes. Set before hosting. No rebuild of content.

The client derives its count from pending and joined local profiles
or the private test's requested players. Unknown counts and private
boarding retain the old deadline or four players. Validate through
host admission and the actual roster. The hint is not a membership
readback. No player-count override or client-side authority is exposed.

## CE environment reflection masks — 46ac9db0903

Verified on the privately linked client with the 0012 headers.
Read stdout as JSON and keep stderr separate for startup diagnostics.
On Win64 CE clients read `world_tracing` in
`--spark-authoring 1`. Missing or false `rgb_mask_binding_compiled`
means no RGB binding. True means the client can request the extension.
It does not confirm the loaded provider, GPU or rendered result.
Patch 0013 changes only local rendering of existing environment and
lightmap tags. No Spark format or additional property is required.
Verify sky contribution without local emitters as well as with them.

Patch 0014 adds `world_tracing.specular_tint_binding_compiled`.
Treat an absent or false value as unsupported. A true value needs a
matching provider. Use the existing perpendicular and parallel specular
RGB colors on opaque `senv` tags, including alpha-tested surfaces.
Use finite nonnegative components and positive finite specular brightness.
Both colors share the same peak. Equal white endpoints keep the scalar
response. A black endpoint suppresses the highlight at that angle.
The optional RGB mask multiplies the result. These are local display
properties. Rebuild the map after tag edits. Check `native specular tints`
for a nonzero material count and `view dependent` in the client log.
`scalar finish only` means the provider binding is unavailable.
Isolated discovery passed with 0014 headers. Linked readback is pending.

* Use the existing `shader_environment` (`senv`) on opaque Halo 1 BSP
  surfaces. Set **Bump map is specular mask**, provide an RGB bitmap in
  the bump slot and use finite repeats from 0.0001 to 1024 per axis.
  The runtime uses the authored scalar when positive runtime scales are
  unavailable. That slot can carry a tangent normal with the flag off.
  Preserve gloss alpha, cutout coverage, detail layers and baked lighting.
* Recompile and reload the map. No new sidecar, LiveLink operation,
  replication or host rule. This is local presentation. Select Lighting → World
  Tracing on Vulkan with a supported RTX GPU, or set
  `display.world_tracing` to `off` (default), `ray` or `path`.
  Spark can set `HALO_WORLD_TRACING` in the private game process.
  The Forerunner launcher filters inherited game settings. For a guarded
  CE609 check use `tools/forerunner_playtest.py --spark-map <export.map> --renderer vulkan --check-lighting --world-tracing ray`
  or select `path`. Add `--installed` for the installed executable and
  provider. Without it, the local client uses the approved Latest DLL
  and notices when present. To exercise the private provider build
  instead, supply `--provider-sha256 <64 hex digits>`. This stages the
  three files from build/openremix-win64 without changing either runtime.
  For a separate matching SDK build add `--private-tracing-build build/qa-remix-0014`
  with the provider pin. The isolated folder supplies halo.exe, SDL3.dll,
  remix.dll, OpenRemix-LICENSE.txt and OpenRemix-ThirdPartyLicenses.txt.
  This option is restricted to development tracing checks.
  Keep launch.json for component hashes. In result.json each
  `tracedComposites` entry lists map, BSP and indirect bounce count.
  A requested ray check requires zero and a path check requires one or
  two on the captured scene followed by composition. Without an explicit
  request a Vulkan capture alone still permits raster rendering.
* For CE exports authored with an RGB reflection mask, add
  `--require-rgb-masks` to the ray or path check. This optional
  validation requires a positive, complete repeated-mask upload on
  the captured map and BSP, then composition with visible BSP coverage.
  `launch.json` records `requireRgbMasks`. Each `rgbMaskComposites` entry
  in `result.json` reports map, BSP, indirect bounces and mask count.
  Omit the switch for maps without these masks and for Classic.
  It changes no asset, renderer setting or network behavior.
* For a CE609 export with nonwhite specular colors, add
  `--require-specular-tints` to the same private check. Use the client
  containing the per-BSP tint log and the matching patch 0014 provider.
  Rebuild the map for changes to native shader_environment colors.
  Reload the map to test. No LiveLink override, host rule or new map field.
  `requireSpecularTints` in launch.json requests a positive view-dependent
  binding count for the captured scene. The result's `specularTintComposites`
  records map, BSP, indirect bounces and tinted material count. With both
  switches, `tracedMaterialComposites` records map, BSP, bounces, mask count
  and tint count together. Separate visits cannot satisfy the combined check.
  Both modes require a positive resolution and at least one coverage draw.
  Older clients lacking the map-specific tint log cannot verify this check.
* Require the provider's repeated-normal and RGB-mask capabilities.
  Check `traceEvents` for `native RGB reflection masks` uploaded/requested
  for the intended map and BSP, then check composition before the HUD.
  A partial count warrants checking the bitmap, repeat and upload budget.
  A missing capability keeps the gloss path. A native raster fallback
  does not verify the traced result. Confirm actual appearance separately.

## Halo 3 and ODST — desktop GL exposure in staged Ark patch 0075

Applies only to the private Windows Preview with patch 0075 on
supported Xbox 360 and MCC caches. Choose the existing `gl` renderer
before launch. The client meters the rendered view asynchronously and
can reuse an earlier reading corrected for its exposure. The direct
path remains the fallback. Rebuild the companion to include this code.
No new editable field, map rebuild, live override or network rule.
Preview 68 lacks the change. Check the component hash, renderer and
frame log at a light transition. A direct fallback logs
`Halo 3: exposure buffer unavailable`. The queue test does not
qualify visual output.

## Halo 2 MCC — scripted props in Ark Preview 70

Private build, pending gameplay verification. Preview 68 lacks this fix.

Read `compatibility_components[mode=halo2].preview_component.patch_level`
and verify the package hashes before launch. With Jolt selected, existing
scripts that create a named loose scenery prop after the level starts
can now wake its physics body. Preserve the object's scenario name,
placement, compatible prop definition and collision data. The host
simulates motion. Use matching builds and content on peers.

No new fields, script operations or live edits. Existing maps only need
a reload. Rebuild the native cache if changing the scenario. Verify
the level and tag fingerprint, then compare the replacement object's
identity and successive positions on the belt before it reaches the end.
A creation event or matching initial coordinates alone cannot verify motion.
The shader warmup change adds no material or rendering overrides.

## CE co-op campaign script facing — d1909f1910d

Use the existing Halo 1 scenario script calls `object_set_facing` or
`object_teleport` with a live player unit and a resolved cutscene flag.
The authored flag determines world heading. Only teleport also moves the
unit. Retain normal scenario flag and script serialization. Recompile and
reload edited scenarios. No live property or sidecar key was added.

The host runs the script. Use matching Forerunner peers for guest control.
The numbered turn applies only to the addressed local slot and current
unit. Validate flag resolution and a live unit before dispatch. Compare
player aim on both peers after the cue, before new look input. Stock
C40 was exercised on foot. Other cache families, occupied seats and mixed
versions are outside this result.

## Halo 2 Preview 65 — single-weapon pickups

For an edited single-entry itmc with a supported weap reference,
Preview 65 resolves the referenced tag before building the equipment
slots. A collection named for its old weapon can keep that name.
energy_blade maps to energy_sword. Missing, unsupported and non-weapon
references retain the collection fallback. Multiple permutations keep
the existing weighted behavior. Restart the level on both peers with
the same edited cache and Preview 65. No new controls or file format.
[Lockout acceptance](TEST_EVIDENCE.md).

## Ark Preview 64 and traced Halo 1 materials

Preview 64 skips unused ranges between MCC Halo 3 page requests when
an existing restart point is available. Use preview_component.patch_level
and the verified executable hash. No format, authoring or protocol change.
Win64 discovery v1, experimental Shadowrun mode `s` only. Read optional
`ui_cache_present` independently of `package_verified`. When true,
`ui_cache_path` is the first nonempty regular `maps/ui.map` file under
`Ark/assets_shadowrun`, `Ark/assets_shadowrun_2005` or `Ark/assets_shadowrun_r6`
in that order. False includes `file_problem`. Missing field means unknown.
This read-only marker does not validate the cache contents or confer gameplay,
networking, editing or compilation support. Requery after installing files.
Select Game rechecks on launch. No serialized setting or live edit.

Build stamp 4 and the official default runtime are unchanged.
Staged Preview 80 uses stamp 32847 for vehicle version 14 and level make 28.
Pair identical Preview builds using the reported network_build_stamp and executable hash.
Do not infer compatibility from a common upstream base or map name.

On Windows x64, Vulkan World Tracing accepts the existing native
environment highlight intensity, perpendicular tint and extra-shiny bit.
Forerunner approximates the highlight with scalar roughness and metalness.
Only metal physics surfaces receive metalness. Texture rescaling uses the
original dimensions, even when only a smaller mip fits. Oversized detail
and normal layers need valid mip data. This does not resize a baked page.
Classic stays selectable with tracing off. No new assets or sidecar fields.

## Ark Preview 61–63 — Halo 2 map loading and prop lifetime

The optional Windows Preview reads the original file format's string
table at map open when the ranges fit. It retains the individual read
path for unavailable or oversized tables. This changes no content limits.
For original Xbox map files on PC select Halo 2 Preview and Xbox files.
Use MCC for MCC maps. Do not mix the files in one map directory.

From patch 62, an awake prop removed by a level script returns its
particle body to the pool only if that prop still owns it. The host
remains authoritative. From patch 63, when a script creates objects,
clients reclaim slots for deleted or replaced props before assigning
new ones. No map recompile is required. This changes no placement, conveyor, collision,
network or script format. No new editor controls or live edits. Reload
the map with a matching Preview to use the fixes. Read the verified
Halo 2 preview_component.patch_level and check the loaded map and tag
fingerprint. A stuck object can still be touching the end of a belt.

## Ark Preview 58–60 — dedicated server graphics work

At patch level 59, same-edition Halo 2 guests also recover small
clock differences. A forward host time adjustment during a stalled
Halo 2 or Halo 3 client frame counts toward that frame's elapsed
time. At level 60 the guest takes the newest ordered update within
that frame, with any remaining simulation steps still subject to
the elapsed frame budget. No authoring option or data change.
Compare aligned gameplay
ticks and current host time in paired traces, including after loading.

For Halo 2 and Halo 3, read `preview_component.dedicated_rendering`
after verifying the executable and notice hashes. The operator controls
the dedicated process. With the default enabled, it omits unused pixel
data and texture preparation. To compare full preparation, launch that
process with `HALO_H2_HEADLESS=0`. Omit it or use 1 for the default.
Reject other values in authoring tools. No serialized asset, graphics
setting, client option, live edit or protocol change. Restart the server
to apply. Keep the same Preview build and the selected game's own files.
Halo 3 Preview 66 and later also describe the dedicated model texture
policy in `preview_component.dedicated_rendering.model_textures`.
It applies to the server process only. The server keeps bitmap layout
and reads pixels when necessary for format selection or multipurpose
encoding. Rendered clients still load their textures. This uses the
same launch setting and restart rule, with no new field on a map.
Older components and Halo 2 omit this description.
For a same-edition room, compare the server and client level fingerprints
in the runtime logs. Different counts or hashes warrant checking content
identity and Preview versions before testing. A match by itself does
not prove state synchronization.

For private MCC checks use the verified companion, `--mode=halo2_mcc`
or `--mode=halo3_mcc`, and a relative `HALO_DEDICATED` playlist under
the server's isolated data root. Set `HALO_DEDICATED_PUBLIC=0` and
`HALO_NET_ONLINE=0` for LAN-only testing. No new public hosting or
cross-edition claims. This setting does not apply to listen hosts,
ODST, Halo CE or the default Nightly.

Win64 discovery v1 exposes optional selected_route and route_verified on
the Halo 2 and Halo 3 compatibility components for ordinary Play and
Join by IP. Read the top-level path, revision and SHA256 for nightly or
the nested preview_component values for preview_component. Missing means
unknown. False means inspect package_problem on the selected package.
Changing launcher.ark_preview in launcher settings applies on the next launch.
Disc setup always uses Nightly. These fields do not validate maps or a remote
host and supply no live edits, multiplayer authority or map serialization.

## Ark Preview 57 — multiplayer build matching

Read `preview_component.network_build_stamp` for the chosen Halo 2
or Halo 3 runtime. Require the same value on the host and joiners.
Preview 56 and 57 use 4. If a peer reports 3, update both installations or
choose a common Preview before joining. Recompiling a map cannot
correct this mismatch. Halo CE and default Nightly are unchanged.

## Ark Preview — Halo 2 multiplayer across content editions

Play → Select Game → Halo 2 + 3 Build → Preview. Each Windows
peer selects local files and the same Preview build. The Xbox label
identifies a file format, not console connectivity. Copy the server
IPv4 address or host:port and use Join Halo 2 by IP. Neither disc
setup nor the default Nightly changes. In discovery use
compatibility_components[mode=halo2].preview_component, compare
sha256 and network_build_stamp (4), then consult
xbox_mcc_multiplayer_maps. Only those 12 shared multiplayer scenarios
are eligible. Both peers must pass the native gameplay digest check.
Never compare cache-local item numbers between editions. The network
uses tag group and name. Halo 3 still requires the same edition.
This is launch-time selection without live editing. Lockout is the
tested pairing, other combinations are not implied.

## Custom Edition host recovery and patrol diagnostics

Source 50f79a13cf adds a separate profile checkpoint (`coop-ce.bin`). Select the original host profile and matching `@ce` mission in network co-op host setup. Local split-screen and dedicated hosts are excluded. Installed 400da259 predates this path. Spark campaign a80d1fb9 still needs a save and restart on a newer build.

For patrols, sample the host with `HALO_NETWORK_TEST_ACTORS=0.1`. Match `network test: ai control` by tick and unit. Check action and destination before interpreting `path` (valid/step/count), arrived, distance and throttle. A stationary unit alone cannot establish a pathfinding failure.

## Halo CE campaign Continue — airborne passengers

Stock Halo CE B30, Win64 host profile Continue. If lobby repair
retires all saved players, a returning machine, controller and team
in a changed slot can reclaim its vacant native vehicle seat in the
restored section. A replacement uses native starting gear. Check
both clients for matching vehicle handles, seats and disembarkation.
No new editable property, cache field, live operation, network bit or
authoring requirement. The host reads the existing checkpoint on load.
Verified with two local processes. No custom campaign save claim.

## Ark Preview 49 — Halo 3 MCC campaign load and lighting

Select Game → Halo 2 + 3 Build → Preview → Halo 3. Require matching
preview_component.patch_level >= 49 and matching verified component
hashes on the two players. Existing MCC content keeps the native
+x, +y, -x, -y, +z, -z order with six faces at each mip level. The
runtime maps them to the reflection atlas and reads the top mip for
horizon lighting. Do not swap source faces. Xbox 360 layout is unchanged.

Automatic at map open. No editable field, live change, new cache
format or authority transfer. Reload the map for a changed bitmap.
The native bitmap summary counts requests, worker completions, copies
and failures. The completion count can include work already in flight.
Verify actual play with both local players alive, seats and inventory
on both peers. The loading cover alone cannot confirm a successful join.

## Ark Preview 45 — campaign camera and loading

For Halo 2 and Halo 3 select Preview in Select Game → Halo 2 + 3 Build.
Check preview_component.patch_level >= 45 and the installed hashes.
Use the same component on both peers. For Halo 3 the loading screen
begins at blocking load. Its disappearance and the lobby countdown
are not evidence of a live player. Compare gameplay ticks and inventory
after the first host update. The built-in Halo 3 scenario camera
follows camera_set when a cinematic track is idle. Preserve the
original points and script indices. MCC skips the original 130
credits block. This adds no new editor action or format.

## Ark Preview 37 and CE co-op campaign saves

For a CE co-op host, continue using native player starting profiles.
When the scenario gives a player extra reserve for magazine zero,
the guest now accepts up to the matching map allowance. Normal
magazine capacity and pickup limits still apply. Do not add reserve
again on join. Continue restores the host's Extra Enemies choice
and values for subsequent placements, including after a section
change. A profile without the new marker uses the current lobby.

For MCC Halo 3, check preview_component.patch_level >= 37 and the
matching hashes before relying on the scripted camera correction.
Use native scene references, anchor flags, frame counts and lens
angles in degrees. The reader samples the current shot through
the existing director. Do not advertise cinematic actor animation
or soundtrack playback based on this capability. No map rewrite
or change to the default Nightly component.

## Ark Preview 35 — an opening campaign ride

Select Game → Halo 2 + 3 Build → Preview. Read patch_level at
compatibility_components → Halo 3 → preview_component and compare
the executable and notices hashes. Nightly remains the default.
For the MCC Halo 3 campaign, preserve the scenario’s existing
vehicle_load_magic target, passenger seat label and explicit guest
expression. A network host can now spawn that roster member for the
opening ride before the ordinary join delay expires. This exception
requires a connected guest with no body and no death. It does not
replace ordinary respawns or override native seat occupancy checks.
For an initial local rider, the client waits for the host vehicle
and resolves its seat before attaching the view. Existing players
keep their normal vehicle prediction. No new authored fields.

No new editable properties, save fields, packets or LiveLink commands.
Recompile changed scenario content, start the mission again on matching
builds, then verify both player bodies, seats and loadouts on both peers.
Section recovery and page storage are runtime-only. See the bounded
[The Storm comparison](TEST_EVIDENCE.md). This does not certify
arbitrary Halo 3 scenario compilation or online co-op.

## Ark campaign co-op and build selection — patches 0028 and 0029

Use Select Game → Halo 2 + 3 Build → Preview on PC. Nightly stays
the default for those games. Preview keeps separate profiles. ODST
uses the offline component. In runtime discovery compare patch_level
on Halo 2 and 3 preview_component, ODST offline_component and
offline_firefight. A missing level on older catalogs means unknown.
Verify path, revision, sha256 and notices_sha256 before launch.
The launch log includes the selected Preview patch number.

On the f901146bd0 base, Halo 3 campaign vehicle_load_magic resolves
the named player before assigning a seat. The exercised asset is MCC
040_voi.map. Keep the existing vehicle, seat label and player expression
(player0 through player3) in the scenario. The player must be present,
alive and unseated. Retain the existing seat-kind matching and separate
dropship handling. cs_run_command_script also accepts a call to
ai_get_driver with one literal squad starting location. Keep the
command script as its second argument. Use a living AI driver and
an existing vehicle volume wait for Ark ground driving. A human
driver stays under player control. No new asset fields, editor control, map conversion,
save conversion, LiveLink command or packet change. The host runs the
campaign script. Restart all peers with matching builds and reload the
mission. Compare both riders before and after checkpoint recovery.
Split-screen results do not establish networked vehicle replication.

## Ark Halo 3 co-op falls — private patch 0027

For matching PC Ark builds based on f901146bd0, use the existing Halo 3
campaign launch and map formats. The exercised path is MCC Sierra 117
on loopback. No new script, editable property, asset serialization,
rebuild of the map or LiveLink operation is needed. Restart both peers
on the updated runtime. Do not encode fall state in the scenario.

The host marks descending, unseated players outside collision with the
currently installed section ordinal (0–31). The guest keeps the floor
hold for a missing or different section or an absent marker. The marker
uses the high six bits of Ark’s optional unit flags. Preserve the low
two camouflage flags. The existing network test log appends host_tick
to identify the most recent host time received. It is context for
comparing the same local ticks, not a replacement snapshot timestamp.
Check movement through the fall, death, reappearance and inventory on
both players. Do not infer public or mixed-version compatibility.

## Ark campaign ammunition — private patch 0026

Halo 2 and Halo 3 campaign profiles in Ark’s existing map readers only.
The source total includes loaded rounds. Ark translates it into a clip
and a separate reserve. Use valid local weapon references and the
existing profile fields. Do not add an extra magazine to the total.
On co-op clients the host still determines current ammo. For magazine
zero of a player weapon, a larger reserve is accepted up to the largest
matching translated primary or secondary grant among the map’s first
32 profiles. The ordinary limit still applies to pickups. No sidecar,
live edit, network extension or new editor control. Reload a rebuilt
map on both peers. Compare weapon IDs and round counts at matching
live ticks. Installed Preview patch 12 lacks this adjustment. Private
2da97039 verified on MCC Sierra 117 only, direct and after Arrival.
For unattended Ark QA set HALO_PACK_MENUS=halo3_mcc alongside
--mode=halo3_mcc. Use HALO_RENDERER=bgfx for Vulkan. The Forerunner
launcher already passes the game selection and translates the backend.

## CE PC file picker, private Win64 d8f9fab524

Check custom_mode.opence_file_limits for "Direct play and Create Game".
Older direct-only builds must still use file: as below. The same seven
bases, host save folder, multiplayer caches and rule validation apply.
Write files before the menu loads. Custom lists file rows after saved
profiles. Game Setup cycles files with the Game Type arrows. Accept on
a file reloads its rules. Failed reads leave the active rules intact.
Restart the match to apply changes. Custom list names and previews are
from the menu scan. Game Setup updates the selected name after reload.
Private D3D11 verification covered SWAT score 37, rejected 1001 and
repaired score 41 without reopening the screen. Verify the loaded filename, engine and score in the host log.
No new sidecar, guest install, profile writeback or live edit channel.

Gun Game derives the winning score from the map's available weapon
levels at match start (port/linux/game/gun_game.c). Omit a custom
score_to_win for this mode. The load log reports the parsed value before
level selection. Verify the effective target in the playing tick instead.
Private d8f9fab524 on Xbox Blood Gulch parsed 38 and played to 8.

## CE Infection and OpenCE direct play, Win64 9bc47e24d0

Read --spark-authoring 1 on the selected binary. The infection_forms object
describes the player's display preference and required combat form tags.
This setting is local. Do not write it to a map sidecar.

Use custom_mode.opence_file_bases when present. The desktop file loader now
accepts swat, infection, gun_game, hardcore, hardcore_ctf, hardcore_oddball
and hardcore_king via the existing dedicated rules parser. Put the UTF-8
file in HALO_SAVE_ROOT/gametypes/looktest.toml on the host. Example verified
on a separate copy of the MCC13 multiplayer forest cache:

```toml
base = "infection"
[options]
time_limit = 1
[slayer]
infection_countdown = 0
```

Host with HALO_NETWORK_TEST=host:mcc_maps\forest:file:looktest and a guest
using join. The host must log "loaded looktest.toml" and "infection: active".
Keep Infection teams enabled and Gun Game teams disabled. Use the matching
engine table. Restart the match after a rule change. Guests do not need
the file. No LiveLink edits, legacy profile conversion or additional
sidecar permissions. This example is independent of the Survival package.
The desktop OpenCE path is for direct play. The ordinary Create Game
profile editor does not import these extended files.

## CE Infection appearance, private 362b5b4bc1

PC CE Infection only. In a native multiplayer cache include a model
(mode or mod2) and matching antr at `characters\floodcombat_human\floodcombat_human`
or `characters\floodcombat elite\floodcombat elite`. If no same-name antr
is present, a loaded biped using the exact model may reference a differently
named animation graph. The reference must resolve to a loaded antr datum.
Build the map and reload the match.
Require a matching skeleton, compatible node checksums and a base
idle animation. No donor pack, sidecar fields or live tag replacement.
The local display preference `display.infection_forms` accepts classic
(default), human or elite. The host still assigns Infection roles.
For private preview use HALO_INFECTION_FORMS. For a nonclassic selection
read the requested and resolved paths from the “infection: requested”
runtime log at match initialization. The other compatible form is used
if available, otherwise Classic. Selection does not prove a drawn frame.
No Spark UI or other game support is claimed.

## CE audio imports, runtime 2f61039a3a

On Windows CE609 maps and CE mod sounds, use the existing audio.resampler
string in config.toml or HALO_AUDIO_RESAMPLER for private Play. Values are
xbox (default), linear and sinc. With sinc, rate conversion on load uses
a band-limited filter. A Vorbis stream must be mono or stereo matching its
tag, decode within 16777216 frames and stay within that limit after
conversion. Input rates must be positive and at most 192000 Hz. Target
mono 22050 Hz or stereo 22050/44100 Hz follows the runtime tag format.
The map audio cache budget still applies. Xbox and linear retain prior
2:1 and 1:2 rate repair. Use matching rates for cross-setting compatibility.

Client presentation only. No script event, host rule, map serialization
change or engine rebuild. Reload the map after changing this option.
No live rewriting of cached samples. Read the first source and playback
rates and the total permutations resampled from Custom Edition maps
entries in debug.txt. Unsupported data logs a playback refusal. The Ark
session preference translation below is unchanged.

### CE Win64 bf1964ceba — Internet session diagnostics

Applies to native CE Internet joins independent of cache family. The
existing invite or listing sets visibility when reusing a connection.
A host whose answered joins time out gets a local Guide notice and
an aggregate count in the Internet play log. No names, extra packets,
new editable fields, live edits or content rebuilds. System Link and
dedicated endpoint rules are unchanged.

### CE Win64 60b3040da5 — Workshop Play and Internet binding

For installed MCC Workshop levels use the existing item identity. Only
one matching catalog level and its focused, enabled native row qualify
for automatic selection. Packs retain the chooser. The desktop process
can bind a temporary UDP port if the chosen network.tunnel_port cannot
bind. A dedicated server keeps its explicit port requirement. Read the
binding diagnostic for the actual port. Neither change requires a cache
rebuild or a new sidecar field. No live edits or authority changes.
Private direct launches keep their existing explicit map and mode.

### CE Online Games pointer selection (source after 9750485c01)

PC CE listings, all supported cache formats. Moving onto another live row
selects it. A click on a selected game requests the existing join. Reject
changed invites until the next draw. No map, service or serialization
changes, new authoring fields or live edits. Rebuild the client and verify
selection and sound against the displayed host. Host admission is unchanged.

### CE Online Games controller password entry (source after 3849b85b81)

PC CE browser only, independent of cache format. A or Start on the empty
password field opens the existing keyboard. Done submits 1-32 printable
ASCII characters for broker validation. Cancel returns to the prompt.
The server retains authority. No credentials in map data, persisted
settings, Spark launch parameters, live edits or readback. Requires a
rebuilt client. Observe the ordinary join or rejection in Online Games.

### Offline ODST Firefight, companion patch level 10 and later

Private companion 18 uses the selected starting point to prioritize whole
connected floor sections if an optional arena mesh exceeds available
storage. It never edits the input geometry or increases collision limits.
Check the actual surface count in the log. Distant sections can be omitted.

Private PC MCC ODST companions 16 and 17 retain the existing arena
selection, assigned firing positions and offline host authority. Level 16
tries another position in the task mask after a valid start and a rejected
route. Level 17 additionally honors HALO_H3_NAV_ACTORS=1 on full arena
loads by including instanced floors. HALO_H3_NAV_FLOORS=0 still disables
generation. Leave both unset for normal play. These are experimental
process overrides, with no map serialization, capability promise for
older companions, or live-edit support. Rebuild the companion and relaunch.
Check the child log for the number of surfaces added, route results and
the next wave event separately. A loaded arena alone proves none of them.

Companion patch 15 resolves the initial surface before routing on foot and
ranks eligible ODST follow positions against the player. Existing scenario
areas and firing positions only. No new fields or live edits. Offline,
local authority. Rebuild and check the same route and wave diagnostics.

Companion patch 14 returns rejected ODST Firefight follow orders to
native guard selection, preserving the 30-tick retry interval and flying
routes. No authored fields, persistence or live-edit changes. Offline
simulation only. Rebuild the companion and check route logs and wave progress.

Pending companion patch 13 reads the current menu mode for navigation.
No map edits, live switches or new launcher fields. Validate after rebuild
by selecting Firefight then campaign and checking navigation in each.


Level 12 keeps bonus reinforcements in the selected arena when a local
wave family is available. Use the same arena and difficulty bindings.
No new authoring key is needed. The opt-in play driver is for QA only.
Leave HALO_H3_RUN unset for interactive play.

Read the PC runtime's existing --spark-capabilities 1 response. Look up
halo3odst in compatibility_components. Require offline_firefight and
verify offline_component executable, SDL and notices hashes before launch.
The Ark base revision alone cannot identify a locally patched build.

Select a complete row from offline_firefight_arenas. Validate the installed
MCC scenario and required_mapinfo when present. Pass the scenario ID in
HALO_H3_START_MISSION and the decimal start_insertion in HALO_H3_INSERTION.
The older insertion field may be -1. Security Zone and Alpha Site share
sc130 but require 4 and 5 respectively. Set HALO_H3_SURVIVAL=1 and
HALO_H3_SURVIVAL_LIVES to a decimal 0–10 (default 7). The parent setting
is launcher.odst_firefight_lives. Use local_difficulty as documented below.

Use an isolated offline solo session with networking and updates disabled.
No map writes, CE sidecars, variant import, co-op or live edits. Relaunch
to change selections. Check child debug.txt for the loaded scenario,
survival 1, coop 0, start and wave placement. HALO_H3_SURVIVAL_LOG=1
enables scored kill diagnostics. A successful exit alone proves no wave
progression. Confirm a wave end, next wave and positive enemy count.

### Halo 1 PC medal artwork

Check the launched build's `--spark-authoring` response for
`medal_icons.version == 1`. Earlier builds may lack this object.
Use its exact `keys` and PNG constraints. Store one local file per override
at `mods/<folder>/assets/medals/<key>.png` with a sibling manifest
`mods/<folder>/mod.toml`. The atlas preserves aspect and alpha. No tags,
map rebuild, gametype sidecar or shared network state are involved.
Keep stock art for omitted icons. Disable the mod to revert. Restart
after changes and verify the runtime log and an earned medal with
`display.medals` enabled. No LiveLink write or remote medal awards.
See [the artwork guide](docs/mod-assets.md) for packer usage.

### CE sound variations (source after e21f5de207)

Discover `sound_variations.max_permutations_per_range` with
`--spark-authoring`. CE maps and compatible loose sound mods use the
native sound tag, 1–256 permutations per nonempty range. Linked
ranges declare the number of eligible starts, 1 through total count.
Keep continuation pieces after those starts and terminate each chain.
Do not serialize playback history. Rebuild edited map tags or replace
the loose sound, then reload on each peer. No LiveLink setter or new
packet. Forced choices and skip fractions still apply. If playback
history cannot be allocated only the first 32 are selected at random.
Verify eligible starts with distinct zero-skip samples across reloads.

### CE scripted speech (source through 927c697fa9)

Existing CE sound tags and HaloScript impulse calls retain their format.
Author speech-class sounds with mouth samples in permutation order.
A scripted line assigned to a unit notifies its speaker even when the
local mixer cannot allocate a voice. The simulation drives the jaw by
tick, following linked permutations. Stopping a script sound clears
its remaining time even if playback did not start. Private radio still
uses the existing recipient routing. No new host switch, network field
or live-edit command. Rebuild and reload changed tags as usual. Check
native script timing and unit speech state separately from audible
output. Checkpoint and seek continuity require separate validation.

### Campaign wait behavior (PC scanner 55788dd33d, discovery after it)

`--spark-authoring` → `campaign_coop` → `network.coop_script_adaptations`
is a host boolean (default true) latched on CE network campaign load.
Under Create Game → Server Setup → Co-op Options → Campaign Scripts,
Adapted means true and Native means false. Extraction retains native
actions regardless of this choice. No new tag or
sidecar field. Compile ordinary HaloScript, reload the map to change it.
A direct `sleep_until` on `volume_test_objects_all` with the players
list can release an AI-only retreat on one arrival without relocating
the rest. Doors, lifts and uncertain continuations retain conservative
gathering with an all-present check. To verify, compare player positions
across the retreat and check a blocked teammate still holds a door.
Disable adaptations for original ALL semantics.

### Keep Vehicles (PC source after 8828379327, pending native verification)

Discover `campaign_coop` via `--spark-authoring` and require the
`network.coop_vehicle_rescue` key before offering it on a CE network
campaign host. Applies to supported CE campaign caches without map
changes. Serialize a boolean in host configuration (default false,
environment override `HALO_NET_COOP_VEHICLE_RESCUE`). Configure before
hosting via Create Game → Server Setup → Co-op Options → Keep Vehicles.
No mode sidecar, live edit, client override or new network field.

On stranded rescue or BSP gather the host tries to place the crew's
vehicle upright near the regroup point. Excludes Extraction, dead,
recorded and AI-driven vehicles. Existing on-foot recovery remains
available if placement fails. Read back the saved toggle on reopening
setup. In play verify the same vehicle and seated crew on both peers
after recovery. Discovery alone does not establish passenger continuity.

### Bigger Battles (CE solo counts verified on f7dfe566)

Halo 1 PC native solo-scenario caches, including local campaign split
screen. Read `campaign.bigger_battles` from runtime discovery. Settings >
Gameplay > Bigger Battles accepts `off` (default), `2x` or `3x`. This is
a local player setting, not a live edit or a map sidecar property. No
rebuild is required. Start a fresh level to apply the selection.

Source after 5a275e48b8 also derives AI service slots per tick from the
selected growth, rounded up after the local Legendary reduction. Network
hosts use their own existing Extra Enemies rule with per-player growth
capped at 8x or a static multiplier up to 32x. This is a simulation
consequence of the rule, with no separate serialized property, live
override or wire change. Verify through the selected rule and host actor
timing. Installed CE f7dfe566 read all three settings on fresh solo
B40 starts. The first Covenant squad had 3/6/9 actors on Normal and
3/5/6 on Legendary. After the cinematic, the two Legendary squads
totalled 8/12/16 living actors across first contact and four in-session
returns per setting. On B40 Normal, Save and Quit at 3x followed by
a fresh process with Off and Campaign → Continue restored the saved
3x rule. The two squads spawned after loading the checkpoint. Private
Win64 cc4623a5 also confirmed 2x on B40 Normal in local split-screen
with two profiles (2 + 8 after the checkpoint and first recovery).
Settings → Gameplay verified Defaults, OK and Cancel through live 2x
play. System Link loopback used host Extra Enemies (None or 2x) despite
different local settings. The two squads totalled 5 or 10 respectively.
On installed B30 Normal, Off and 3x placed 20 and 60 Covenant
respectively while nine Marines landed in each run. Latest continued
a Previous 20b7a857 B40 save with the five existing enemies intact.
A 2x B30 solo save restored eight Spirit passengers after restarting
with Off. All 32 pending actors deployed after a live exit. For a
scripted drop, check the craft is at the destination, open it and
confirm disembarkation. An unload request alone did not trigger
deployment on the distant ship. A solo mid-drop checkpoint restored
the same remaining 16 releases on rewind and Continue. Later legacy
spawns, live AI service intervals and Internet sessions remain unverified.

Hostile squads gain count × (multiplier − 1) extra placements, halved
and rounded up on Legendary, subject to actor capacity, valid placement
and the scripted Monitor exemption. Allies, Extraction, Stubbs and
recognized Firefight round scripts are excluded. Network hosts retain
Extra Enemies. Saves retain the level choice and pending passengers
inside the runtime image. Legacy saves use original counts. Verify
through actual squad sizes before and after Continue. Discovery alone
cannot verify the effective choice of an existing save.

### Campaign reinforcements before a BSP switch (source after d4a9055a29)

On native Halo 1 PC multi-BSP campaigns, existing Bigger Battles and
co-op Extra Enemies use the authored starting locations. A scaled unit
whose start has no cluster in the current structure waits for loaded
ground. The simulation owner checks every 15 ticks. If its squad no
longer has actors, the pending unit is discarded. Pending rows count
against capacity and survive a checkpoint inside the existing checked
queue section. No new setting, tag, network message or live edit.

After 56073a4f9f in source, leave clearance for the final biped radius
and standing height. Provide alternate squad starts and nearby encounter
firing positions on the same floor for crowded rooms. Moving an extra
does not substitute the alternate start's actor or commands. Airborne
starts search at spawn height. An extra can be omitted if no safe spot
is found. Recompile changed native scenario tags and restart the level.
Verify actual live counts on the simulation owner.

Source after 096ea07185 varies extra facing by up to 0.35 radians
around the authored heading. Ground and airborne extras share this
behavior. Only tagged extras vary their base idle start frame. On
network clients the appearance flag applies at the next idle entry,
including after late join. Older clients ignore it. No new authoring
control, cache field, or live edit. Compare ordinary starts, extra
headings and idle transitions on both peers.

Keep original placements and script timing as authored. A delayed unit
can miss commands issued before its arrival. Verify the original squad
before the switch and the scaled members on both peers afterward.
Independently occupied MCC multiplayer regions use their own admission.

### Network campaign checkpoint riders (CE loopback verified on f7dfe566)

Halo 1 PC network campaign. In-session recovery starts at ab21f0d942.
Host Continue requires the subsequent FRCOOP02 reader and the matching
native campaign map, difficulty and profile. Existing co-op Extra Enemies
rules select scaling at map start. No new asset, script call or live edit
is required. The host retains pending transport passengers by native
encounter, squad, actor variant, occupied seat history and release delay.
This does not restore built-in Firefight waves.

After f1f41e18f7 the host distinguishes units added by Extra Enemies from
authored members in `ai_command_list_status`, including mixed swarms.
Only authored units affect this script wait. Living and death counts
still include extra enemies. A queued rider keeps its origin through
Continue. The marker belongs to the runtime, with no cache or script
schema changes. Check a fresh scaled encounter because earlier saves
lack the marker and existing actors retain ordinary command behavior.

After 1c225b681d the host checks any replacement vehicle table against
the same checkpoint tick and scenario vehicle rows before saving or
restoring the profile. Invalid vehicle data leaves the prior profile
intact. An absent table remains valid. No new editor fields or file
formats. Check that driving a replacement after Continue respects the
remaining host budget.

The runtime owns serialization. Empty queues retain FRCOOP01. Checkpoints
with waiting passengers or pending scaled units use FRCOOP02 and require an updated runtime.
The host validates the tag group and scenario rows before accepting the
image. If the restored clock or encounter handles disagree, the host logs
a queue discard. Verify the host Continue tick and actual disembarkation
on both peers. The Continue tick alone cannot confirm the queue.
On stock B30 with 2x, two scripted rewinds and fresh host Continue
each delivered the 16 pending units to the guest. This verifies a
controlled drop on one PC. On f7dfe566 the private host also restored
the remaining squad after both players died following Continue.
With Extra Vehicles set to per_player and the percentage at 200,
both peers saw a replacement Ghost at the saved launch point after
scripted departure. This does not verify a second budget request.

### Custom Edition multi-page particle effects (source only)

Applies to the Halo 1 PC Custom Edition cache path after 8e87b58057 with
the page batching change. Keep the existing particle bitmap, sequence,
frame and sprite bitmap index fields. A frame must reference a valid
sequence sprite and a nonnegative page within the bitmap group. The CE
particle renderer can submit more than eight distinct pages per depth
part while spare transparent groups and vertex buffers remain. The first
overflow emits a diagnostic with bitmap ID and page counts. Page count
alone cannot guarantee visibility under load. Other sprite producers
retain their existing limits. This is local presentation. No network
state, new setting, LiveLink write or format change. Rebuild/reload a
changed cache as usual. Compare rendered frames before advertising support.

### Halo 1 sprite and glow rendering (source only)

Existing PC Halo 1 caches and authoring formats are unchanged. Two- and
three-marker glows use marker Z and up-vector Z for inserted spline points.
First-person casing depth depends on a solid body depth pass. Unused
sprite reservations are returned locally without changing tag limits,
replication or saved game layouts. No new author property, LiveLink
command or server rule. Verify in a rendered playtest after runtime update.

### Halo 1 loose shader overrides v1 (source only)

For PCs running the Halo 1 runtime with this change, an enabled mod can
supply `mods/<pack>/tags/<existing tag path>.shader_model` or
`.shader_environment`. Use HEK/Invader big-endian version 2 tags with the
existing mod.toml ordering and map filters in [Mods](docs/mods.md).
Xbox and Custom Edition caches only. No asset injection or executable shader code.
Author surface color, maps, animation, bump and reflection fields. Use finite
values, valid enums and existing map references of the required kind. The
map retains its physics flags, material type and shader type. Client-local
presentation only, with no network message or server rule change.

Apply through the PC Mods menu or `mods_reload`. Check `mods_list` and the
per-file warnings. A malformed replacement leaves the active definition
in place. Removing the override restores the original on reload. No map
rebuild, LiveLink mutation or automatic Spark export is implied. Do not
advertise this on installed builds until their native fixtures pass.

### CE OpenGL output dithering (source only)

Discover `desktop_picture.dithering` before offering the private Play
option. Local `display.dithering` boolean defaults to false. Set in
config.toml or pass `HALO_DITHERING` for a private launch. No LiveLink
write, host rule or cache rebuild. Video Setup > Extra Effects shows the
requested value. The OpenGL log reports active quantization steps.
Only fixed-point 8-bit or 10-bit desktop OpenGL windows qualify.
This changes presentation after gamma. Authored lighting, lightmap
readback, headset rendering, scRGB, Vulkan and D3D11 are unchanged.

### CE campaign vehicle EMP (source only)

Discover `game.vehicle_emp` under `campaign_coop` on supporting desktop
builds. This local profile boolean defaults to false. Read it back in
Settings > Gameplay > Vehicle EMP. No host or mode override. In native
CE campaign maps use the existing damage effect (`jpt!`) side effect EMP
(value 3). Rebuild the map for a changed tag. No LiveLink tag update.
EMP damage to the hull or a rider cuts drive power for four seconds
from the latest hit. Weapons retain their native controls. Checkpoint
load clears the timer. No new serialized data. Network, Extraction and
Stubbs sessions are excluded. Ark uses its own game-specific rules.

### CE weapon inspect (source only)

Gate on the runtime discovery entry `weapon_inspect`. A native Halo CE
first-person animation graph can supply its existing posing slot. A
weapon without that animation has no inspect pose. Rebuild and reopen
the map for a changed animation. No LiveLink or sidecar field is needed.
The local keyboard profile stores `controls.inspect` as a string (default
`I`, read back under Controls Setup > Camera). Host rules, network actions
and remote animation state are unchanged. Installed acceptance pending.

### CE co-op campaign regroup (source only)

On builds listing `regroup` in the `network.coop_team_wipe` host settings
choices, Spark can select that exact string before hosting an existing
native CE co-op campaign. Read back the effective setting on the host.
Older builds keep their existing choices. Default `auto` is unchanged.
This is session configuration, with no cache edit, sidecar, live object
operation, protocol change or map rebuild. The host performs placement
on wipe without rewinding the world. Existing script volume tests
supply an estimate of mission progress, with host preference on ties.
No extra author markers are required. Branching campaigns can keep
`respawn` for individual placement. Independent regions use individual
positions. Extraction and Firefight retain their own recovery rules.
No installed revision has been qualified for this choice yet.

### Ark local difficulty, companion patch 8

Read each MCC campaign row's `playable` flag before enabling mission controls.
For older catalogs exclude 005_intro and 130_epilogue explicitly.
Use the `environment_values` string codes. Enable arena difficulty only
when `solo_firefight` is true.

Require `local_difficulty` on the selected component plus matching
companion and notices hashes. Base revision f901146bd0 alone is
insufficient. The level 7 release lacks this control. For direct MCC
Halo 3 Preview story missions and offline MCC ODST, save the profile
string `launcher.ark_local_difficulty` as easy, normal (default), heroic
or legendary. Read it back before the next local launch. The launcher
passes HALO_H3_LOCAL_DIFFICULTY as 0, 1, 2 or 3. Reject other values.
No sidecar, map rebuild, network or LiveLink write. Excludes cinematics,
custom games, joins and Nightly. Restart Solo uses saved difficulty.
ODST left/right changes the campaign or solo Firefight menu separately
for this session. Check that menu's label for the actual local selection.
Use the child's `h3 local level` message in debug.txt for the loaded map,
effective difficulty code, survival and co-op flags. A menu choice alone
does not verify the loaded settings. Difficulty does not set a scoring multiplier.

### Ark frame lighting

Check the selected binary's `--spark-authoring` component for
`frame_lighting` on Halo 3 (MCC or Xbox 360) or offline ODST (MCC).
Uses the component revision and its existing map admission. Under
`[launcher]`, serialize `halo3_bloom` as `"original"` (default),
`"half"` or `"off"` and `halo3_exposure` as `"auto"` (default) or
`"level"`. The discovery value lists are pipe-delimited. Reject other
values. Read back saved strings from the launcher profile. The child
receives HALO_H3_FRAME_BLOOM and HALO_H3_BLOOM_SCALE as 1/1, 1/0.5 or
0/1 respectively and HALO_H3_FRAME_AUTO as 1 or 0. Fixed camera
effects can take precedence. Local presentation only, shared between
titles, effective next Select Game launch. No network authority, map
edit, recompile or LiveLink write. Discovery does not prove rendering.

### Campaign ally weapon exchange

Read `campaign_coop` from the selected runtime's `--spark-authoring`.
The key `network.coop_allied_weapon_exchange` identifies the profile
boolean (default false). Check separately for `ally_weapon_poses` to
detect AI pose substitution. Neither key reports the active profile value.
Read the saved option under `[network]` on each PC before campaign play.

Use ordinary CE solo scenarios and friendly armed bipeds. The host checks
range, region, sight, weapon state and inventory compatibility. Supply a
usable weapon animation in the ally's seat. Exact poses take precedence
over a compatible class. No Extraction, versus, new sidecar or live write.
For matching builds the host's inventory determines which NPC weapons can
use substitutes, independently of a guest's prompt preference. Older hosts
send zero padding and cannot communicate a trade. No additional map tags.

### Local CE campaign vehicle hijacking

Require the selected PC binary to advertise
`campaign_coop["game.vehicle_hijack"]` through `--spark-authoring`.
This is a profile boolean under `[game]`, default false. Use the local
campaign profile before play. Read the saved choice from that profile.
Discovery reports local support only. No multiplayer setting, mode sidecar,
LiveLink write, map rebuild or new binding. Existing CE solo scenarios
use vehicle type, driver and gunner flags, hostility, entrance markers
and clearance. Extraction, Stubbs and all network sessions are excluded.
Verify the Action prompt and actual rider change in play. Older runtimes
without the key should hide the choice.

The FHJ1 co-op adapter is limited to private automated qualification.
Regular play and Spark launches do not offer it pending native validation. Do not infer online support from the local profile key, the
vehicle tag, or an OpenH1 protocol number. No creator data change.

### CE spectator viewpoint

Require the selected Windows runtime to advertise
`campaign_coop["display.death_camera"]` with `coop_eyes` in
`--spark-authoring`. Existing CE network campaign maps need no edits
or rebuild. This is a per-client TOML string in [display]. The choices
are `xbox` (default), `body` and `coop_eyes`. Apply in the profile or pause
menu. No sidecar, package data, LiveLink write or network rule is involved.
The host retains authority over players and teams. After the initial
body view, check the selected ally's on-foot view and fallback to the
external view when seated. Aim smoothing and weapon presentation use the
selected ally’s replicated state and existing first-person tags. No new
asset binding is required. Older binaries must omit the new choice.

### CE campaign checkpoints for returning hosts

Check the selected desktop runtime for `host_coop_continue` in
`--spark-authoring`. The control belongs to the listen host. In the default Chupathingy menus,
select the saved mission and open Game Setup. Cycle Difficulty past Legendary
to Continue Checkpoint, confirm the mission and saved difficulty, then Start
Game. All four regular difficulties start fresh. In the Gearbox menus choose
Host Co-op → Singleplayer → Continue, then start from Server Setup. This path uses installed stock Xbox-format CE campaign maps.
Stock Continue excludes MCC, custom scenarios, Extraction, Firefight, Survival and other titles.

For a stationary campaign actor, sample the local or listen host with
`HALO_NETWORK_TEST_ACTORS=0.1`. Match `network test: actor` and
`network test: ai control` by tick and unit. Action 11 means obey.
Read `path` as valid/step index/step count. Compare moving, arrived,
throttle and position over several samples. The target can be a steering
waypoint. Where available, match `network test: ai order` for the infantry
command list, command index and authored destination. Older builds such as
400da259 lack this line. Its absence cannot establish a script failure.

Only offer experimental Custom Edition Continue when the selected runtime
returns `host_coop_continue.custom_edition`. Select the same `basename@ce`
campaign in Chupathingy and cycle Game Setup difficulty past Legendary.
The listen host has one private `coop-ce.bin` per profile. A new CE checkpoint
replaces that CE slot and leaves the stock slot intact. Dedicated servers,
local split screen, Forge, Extraction, Firefight and authored rounds are
excluded. Never package or edit either save. Paired gameplay restart is pending.

The first active host profile owns one `coop-host.bin`. Each successful
campaign checkpoint can replace it atomically. The runtime checks the
profile, record checksum, map name and checksum, difficulty, spawn count
and native layout before accepting the image. It restores current session
membership and publishes normal checkpoint updates. A failed Continue
keeps the profile copy while the mission starts from the beginning.
Read the saved or continued tick in host `debug.txt`. Guests never supply a
save. Keep these local binary records out of content packages and LiveLink
writes. There is no cache rebuild or new script binding.

For dedicated CE, `dedicated_coop_rotation.completion` describes automatic
advancement on a scripted campaign win. The server follows its schedule
without requiring guests to install the next story level in between.
Ordinary listen hosts keep campaign order.

### Campaign rotation and solo mission restart

Detect these additive fields on the selected Windows binary. Older binaries
without the fields must keep their existing launch controls.

* CE `--spark-authoring` exposes `dedicated_coop_rotation`. Choose a full
  `level` from the dedicated host's `GET /api/maps` → `campaigns`. Keep
  Workshop package folders and spaces. The host accepts Xbox, Custom Edition
  and MCC campaign levels. Use `server.rotation` in the server profile or the
  authenticated Rotation panel. For example,
  `rotation = 'b30:coop+difficulty=easy+riding=true, a30:coop'` changes the
  first game only. Use `easy`, `normal`, `hard` (Heroic) or `impossible`
  (Legendary). Omit an override to inherit the server setting. The host
  resolves each entry when it opens a lobby. Read back `GET /api/rotation`
  → `entries[].coop_difficulty`, `rules` and `rejected`. No LiveLink change
  to a running mission and no map rebuild.
* The `--spark-capabilities` compatibility component's `solo_restart` requires
  its named component revision, executable and notices. Halo 3 Preview and
  ODST offline use their own profiles. Start an installed MCC story mission
  solo, then open the same title and profile in its basic menu and choose
  **Restart Solo**. It reloads the last mission from the beginning with its
  difficulty. The runtime owns the native `solo` record in `halo3_profile.txt`.
  No sidecar, checkpoint export, LiveLink write or multiplayer synchronization.
  Firefight, cinematics and co-op are excluded. Check the on-screen mission,
  the difficulty and the child's `RESTART SOLO` log. Keep Nightly separate.

### CE shader preparation for private Play

Read `display.prepare_shaders` in `--spark-authoring` → `runtime_settings`
and bind it to the executable version in `--spark-capabilities`.
Applies to the CE runtime's supported cache formats, locally per player.
Use a boolean in the private profile's `[display]` section or
`HALO_PREPARE_SHADERS=true` (default) or `false` before launch.
Restart Play after a change. This needs no asset rebuild, network change
or LiveLink edit. A level need not supply any shader lists. Forerunner
uses its shipped lists and the local cache. Desktop Vulkan can use
recorded pipelines outside HDR and VR. The runtime logs shader sources
and submitted pipeline counts at loading. These are local preparation
counts, not evidence that all driver compilation or asset loading finished.
Check actual gameplay for the selected level. Map lighting is unchanged.

### CE desktop picture

Read `desktop_picture` from the selected executable's `--spark-authoring`
response and pair it with its reported build. Older builds without the
object have no advertised brightness override. All supported Halo CE maps
use the same final desktop presentation on OpenGL, D3D11 and Vulkan.

For private Play, validate a finite number in [0.5, 2.0]. Use
`HALO_GAMMA` on the child or `gamma` in its isolated `[display]` TOML
section. The default is 1.0. The player can change Brightness in Display
or Video Settings → Lighting. A launch override takes precedence. Read
back the effective preference through that setting and check the final
window when comparing output. This is a local preference. It changes the
desktop picture and HUD, leaves authored texture data, lightmaps and headset
views intact and needs no map rebuild. Launch configuration takes effect on
the next Play. No network authority, map serialization or LiveLink writes
are involved.

### CE network session preferences

* Discover `network_session` in `--spark-authoring` for the exact executable
  reported by `--spark-capabilities`. Older builds without the object cannot
  advertise the lobby rule. This applies to the CE runtime's supported co-op
  and multiplayer map families. Ark profiles and protocols are separate.
* Serialize per process in the private profile's `config.toml` under
  `[network]`, or supply the environment values below before launch.
  No scenario field, mode sidecar, map rebuild, network protocol change
  or LiveLink operation is involved.
* `online` (`HALO_NET_ONLINE`) is boolean, default true. False pauses
  internet discovery, brokerage and automatic remote HTTP activity. Local
  browser services, System Link, Direct IP and deliberate player requests
  remain available. This preference does not disconnect an active game.
* `lobby_timeout` (`HALO_NET_LOBBY_TIMEOUT`) is host-only integer seconds,
  0–3600 inclusive, default 30. Reject out-of-range values before launch.
  Zero disables the rule. It applies once a remote guest reports the selected
  map ready and before the host sends start. Local players, active map
  transfers and post-countdown loading use their existing rules.
* Check Launcher → Settings → Network and the host log. Match the machine
  number in `has the selected map` to the `network.lobby_timeout` reason.
  Do not infer a successful reconnect from a timeout alone.

### Local MCC campaign parties and saved CE games

* For CE multiplayer, follow `--spark-authoring` → `custom_mode.gametype_file`.
  Write one host TOML under `HALO_SAVE_ROOT/gametypes` using a lowercase
  ASCII stem matching `[a-z0-9][a-z0-9_-]{0,30}`. Direct `file:` reads
  accept a unique case-insensitive filename. Rename conflicting files before
  play. Check the normalized name, engine and score in the host log on each
  restart. There is no guest copy or live file synchronization.
* In Windows game discovery, read `direct_campaign_players` and per-scenario
  `mcc_campaign[].max_local_players` for design limits. When present, use
  `direct_campaign_players.selected_route` (nightly, preview_component or
  offline_component), `route_verified` and each mission's `package_player_limit`
  (0 unavailable, 1 solo, 4 local maximum). A verified Nightly alone cannot
  enable companion features. Check `direct_campaign_players.package_allows_split_screen`,
  `local_difficulty.package_allows_difficulty` and `solo_restart.package_allows_restart`
  when present. Older builds require a verified route matching each feature's
  `component`. Restart also requires a saved mission. Check each ODST
  `offline_firefight_arenas[].package_allows_start` separately. These describe
  executable and notice checks only. Verify maps, insertion metadata and
  controllers separately. For direct starts, also require `files_verified`
  when present on each campaign or arena row. This checks header family,
  declared length, scenario name, shared and campaign caches and Alpha Site
  insertion metadata. A false result includes `file_problem` naming
  `installation` (no recognized folder), `shared.map`, `campaign.map`,
  `scenario` (check the row's scenario.map) or `info/sc130.mapinfo`.
  Refresh after installing or correcting files. No map writes, LiveLink or
  online authority are involved. Older runtimes omit these fields.
  A partial ODST companion requires repair. An absent
  one permits Nightly except for Alpha Site. Query again with the launch
  config after changing builds. Set `launcher.ark_campaign_players`
  to a string from `"1"` (solo) through `"4"`. For split screen select
  Halo 3 Preview or offline ODST with matching executable and notices.
  This selects controllers for a direct playable MCC campaign start.
  Cinematic-only starts allow one. Firefight, online joins and title lobbies
  use their own controls. Inspect the local count and body lines in the
  child debug log and check each view. No cache or script edit is involved.
* For private MCC campaign playtests, keep the same isolated title profile
  between sessions when checking progress. On Preview level 12 (c1df9d55),
  Halo 2 Campaign → Resume reads the solo profile checkpoint. Starting
  a mission from Select Level discards the prior solo save.
  Verify the mission, difficulty and checkpoint tick in the child log.
  Halo 3 and offline ODST Restart Solo reload the mission from the start.
  An in-session revert can restore a checkpoint. After a local wipe before
  the first safe save, tick zero is a valid fallback. Check the game tick
  and restored player bodies, since the cinematic clock can differ.
  For Halo 2 split screen, use the title's Campaign → Cooperative
  menu. The two-player Outskirts check restored both local positions
  in the running session and wrote no solo checkpoint to the profile.
  These saves belong to the game. No Spark serialization, live writes
  or online recovery are implied. See [campaign evidence](TEST_EVIDENCE.md).
* In the 6bdc6f66 companion, read `preview_component.host_rules` for
  the Preview title host. Store `[network]` keys in its own profile with
  the title closed. `lobby_timeout` accepts 0–3600 seconds (default 30,
  0 disables) after map acquisition. Halo 2 also accepts
  `hit_line_of_sight_halo2` (boolean, default false). Read back the
  network settings at the next host session. These controls do not grant
  live editing, cross-title networking or native CE simulation of Ark maps.

### CE occupied vehicles and Ark Preview (Windows x64 e7b4d4a913)

* Read `--spark-authoring` field `custom_mode.enemy_vehicle_entry`.
  CE multiplayer built-in rules and matching custom multiplayer maps.
  In a native profile gametype under `HALO_SAVE_ROOT/gametypes`, place
  `enemy_vehicle_entry = true` under `[vehicles]`. The dedicated rotation
  parser uses `[universal]` or `+enemy_vehicle_entry=true`. These are distinct
  formats. Use lowercase stems matching `[a-z0-9][a-z0-9_-]{0,30}`. Display names
  may contain capitals. Omission means off. Dedicated `[server]` uses its own value only
  with `enemy_vehicle_entry_override_gametype = true`.
  Start a match to apply. No recompilation, cache edits or live mutation.
  The host sends the frozen choice. Enabled rounds require the capability
  from joining and retained peers. Occupied seats remain unavailable.
  Use the QA tick 30 readback on each peer. A matching guest needs no
  private copy of the host TOML.
* Read `--spark-capabilities` field `compatibility_components[].preview_component`
  for matching Halo 2 and Halo 3 file formats. Validate both file hashes
  before offering the optional build. The existing launcher owns title
  startup. Set `launcher.ark_preview` for the next play, mission or join.
  It defaults off. The separate booleans `launcher.halo2_rukus` and
  `launcher.halo3_basic_menus` default to classic hulls and automatic menus.
  Vehicle physics follows the host. Check the child profile's debug log.
  No map conversion or live editing is implied. Use Nightly for disc setup.
  Keep Halo 2, Halo 3, Nightly and offline ODST saves separate.

### Halo CE host listing and ODST local lobby

* Windows x64 324ca78b8b. Read the executable version and component
  pins from the same runtime as the selected game. Neither feature
  requires a map rebuild. Neither is a LiveLink edit or a sidecar
  property. Keep ownership of local preferences with the player.
* Halo CE. `--spark-authoring` reports `internet_host_listing`. The
  hosting player chooses Listing in Create Game > Internet > Server Setup.
  Campaign maps use `network.coop_public` (boolean, false by default).
  A deliberate change saves the next co-op preference in config.toml.
  Competitive maps use `network.host_public` (boolean, true by default).
  A competitive listing change applies to the current game. Check the
  next lobby with the corresponding map family. A public listing provides
  no access guarantee. Local multiplayer is separate.
* Ark `halo3odst`. Read `compatibility_components[].offline_campaign_lobby`
  with `offline_component`. Require the matching private executable,
  notices, SDL and the owner's matching ODST MCC maps and mission data.
  Select Game > Halo 3: ODST > Campaign. On the mission list, additional
  controllers press A or Start to join, B to leave. Choose a mission
  after checking the count. The lobby supports up to four local slots.
  Two views were rendered under automation. Verify the viewport and HUD
  per player. Session-only, offline alpha. The separate ODST MCC CAMPAIGN
  launcher row starts directly in solo play. No network or remote party
  support, cross-title saves, map conversion or co-op Firefight implied.
* CE network playback is automatic. Supply valid native vehicle
  collision regions with the dies-when-object-dies flag and damaged
  permutations. The host determines which regions actually break.
  The game replays accepted AI throws and reconciles player inventory
  without a new authorable switch. Do not emit an extra grenade or
  a second death effect in a Spark script. Inspect both peers using
  the existing QA item trace. No new map, mode or profile format.
* Promotion used the existing Windows updater with the matching ODST
  payload. To replace the component on a verified installation use
  `python tools/forerunner_playtest.py --update-windows64 <ninja.exe> --install-ark-odst <kit>`.
  The kit supplies `forerunner-odst.exe` and `THIRD-PARTY-NOTICES.txt`.
  Both launcher catalogs must agree with the installed or replacement
  pins. The staged files use the ordinary rollback path. Omit the kit
  when the companion is unchanged. Keep owned assets in place.

### Halo CE player shields • Windows 7edad9884c

Read `shield_look` from `--spark-authoring 1`. These settings apply to the
running Halo CE profile, including supported custom caches with stock player
shields. The runtime compares the plasma settings, player hit function,
body and hands materials and native volume contents. An unknown, replaced
or still-loading texture leaves the authored shield in place.

| TOML key | Default | Playtest override | Behavior |
| --- | --- | --- | --- |
| `display.shield_look` | `"classic"` | `HALO_SHIELD_LOOK` | Choose `"classic_with_sprinkles"` for Enhanced. |
| `display.viewmodel_shield` | `false` | `HALO_VIEWMODEL_SHIELD` | Show the shield on first-person arms. |
| `network.allow_shield_look` | `false` | `HALO_NET_ALLOW_SHIELD_LOOK` | Competitive host permits each player to choose Enhanced. |

Use Video Setup → Extra Effects → Shield Look and the separate Arm Shields
switch. Host Rules and Gearbox Host Options offer Classic Only or Player's
Choice. A dedicated server can use `sv_set network.allow_shield_look true`
or `false`. A local game, including split-screen, or co-op uses the local
preference. A competitive client defaults to Classic until permitted by its
host on reliable native message 113. Older clients may ignore it. Native
version 45 and the existing glow, overshield and color controls are unchanged.

Select the preferences before private Play or change them in game.
No new cache, gametype, tag property or LiveLink operation is required.
To check the rendered result, deplete a stock player's shields and watch
the arcs, then the recharge flare. During an automated network test the
`Shield Look` lines distinguish stock acceptance, fallback and each draw
path. This preference does not alter health, timing, damage or scores.

#### Teammate names in CE

In `multiplayer_hud.teammate_names`, `controls.teammate_names` is a normal
TOML key binding. Default **Alt+H**, environment `HALO_KEY_TEAMMATE_NAMES`.
Change it in Controls Setup → Actions → Teammate Names. Controls Defaults
restores the binding. A press hides permitted allied overhead names in
all local views. Press again to restore them. The choice lasts until exit.
The host still controls `network.allow_player_names`. The profile's
`display.player_names` must allow allies. No map, network or score change.

#### Ark sight profiles

`--spark-capabilities 1` describes the companion revision and source formats
in `compatibility_components[]`. Only Halo 3 and ODST include `reticle`.
Read the component's `setting` as a boolean in the Forerunner launcher
profile. Choose each independently under Select Game.

| Profile | Default | Enabled | Child environment |
| --- | --- | --- | --- |
| `launcher.halo3_center_reticle` | Original | Halo 3 Reticle → Centered | `HALO_H3_RETICLE=0` |
| `launcher.odst_flat_visor` | Original | ODST Visor → Flat + Center | `HALO_H3_RETICLE=0` and `HALO_H3_HUD_WARP=0` |

The launcher clears inherited overrides on each start. For ODST, use both
`environment` and `visor_environment`. Zero pitch alone leaves the curved
visor's reticle below center. Flat changes the visor for the session.
Original keeps the native presentation. The sight setting targets local
unzoomed first-person aim on foot. It carries no server authority and
needs no map, tag, LiveLink write or compilation. It applies on the next
game launch even when Use Forerunner Settings in Ark is off. Verify the
saved preferences separately from sight alignment in actual play.

### Halo CE multiplayer HUD • Windows 498f1e08ea

Read `multiplayer_hud` from `--spark-authoring 1`. All supported CE multiplayer
caches can use the native, localized death messages. This is a runtime
preference and a host policy. Neither belongs in the map or gametype file.

| Key | Default | Effect |
| --- | --- | --- |
| `display.kill_feed` | `false` | The local machine requests bystander notices. |
| `network.kill_feed` | `true` | The host allows that choice. False suppresses it on supporting peers. |

Use TOML booleans in the selected runtime profile. For isolated playtests
the corresponding environment variables are `HALO_KILL_FEED` and
`HALO_NET_KILL_FEED`. No map rebuild, cache publication or LiveLink write.
The player can change the display preference from Video Setup → HUD &
Scoreboard or pause → Network Setup → Multiplayer HUD. The host can use
Host Rules or Gearbox Server Setup → Host Options. A dedicated host can
change the policy with `sv_set network.kill_feed false` or `true`.

Verify with a third player watching a kill by another player. The local
viewer must have a free HUD slot. The killer and victim keep their own
messages. Split-screen shares the profile choice but routes each line by
local player. The feed grants no score, medal or persistent history.
Native protocol 45 retains the normal packets by default. After an override,
reliable host message 114 carries the policy, including on late join and
after a checkpoint. Older builds may ignore it. No alternate game adapter
or new editor control is implied.

### Native Windows Halo CE • fb089726a7

Read `multiplayer_map_preview` in `--spark-authoring 1`. The optional companion
for a local Custom Edition, HaloMD or retail PC map is a Windows BMP beside
the map, with the same base name. For example `maps_ce/fissurefall.bmp`
belongs to `maps_ce/fissurefall.map`. Use uncompressed BGR24 or BGRX32, at
most 8192 pixels on each axis and 64 MiB per file. Art is center-cropped
to 140 by 114. Supply it to each client separately. It is optional, cosmetic,
and has no effect on gameplay, map verification or simulation identity.

After editing the companion, restart the client to discard cached previews.
There is no LiveLink update or map recompilation. Check the selected row
in Online Games and in a dedicated ballot. The default Windows and Gearbox
menus use the PC voting screen. A missing BMP can use cached art or an
unknown-map thumbnail. Lobby and ballot fallback reads do not initiate an
external lookup. Selecting a public browser listing keeps its existing
online artwork behavior. This runtime contract does not assert that Spark
exports the image.

The dedicated host owns the rotation and the winner. Configure `server.map_vote`
(default false), `server.map_vote_choices` (2–8, default 4) and
`server.map_vote_seconds` (5–120, default 20). Use two or more distinct
valid rotation entries. Read back the server's vote events and the actual
next loaded level. Native v45 uses the original 500-byte status and
16-byte reply. Qualified CE and MCC identities that exceed 31 printable
ASCII bytes fall back to a legacy leaf on the ballot. Two such choices
can still be ambiguous to a player. The server retains separate row IDs.

### Windows ce86e2760f • offline ODST component

In `--spark-capabilities 1`, read the entry in `compatibility_components`
whose mode is `halo3odst`. The parent fields describe the required Ark
package. Its optional `offline_component` describes a separate Win64
executable based on ChupathingyCE 095e5b9676 plus the three patches in
`tools/ark-patches`. Check `path`, `sha256`, `sdl_sha256` and
`notices_sha256` against the local install. Run
`python tools/forerunner_playtest.py --check-installed` to see
`arkPackage.odst_sha256` when present. A catalog alone cannot prove
installation. The first-time installer `--install-ark-odst DIR` requires
the pinned forerunner-odst.exe and THIRD-PARTY-NOTICES.txt in DIR.
Existing components and profiles are retained. For any mission or arena with
`requires_offline_component` true, block direct play if the add-on
is missing. Other ODST selections can fall back to official Ark.
`required_mapinfo` identifies metadata relative to the chosen MCC
maps folder. For direct Firefight Alpha Site, check the levl 3.1
records in info/sc130.mapinfo for the two distinct arena insertions.

Use the MCC ODST campaign and Firefight selectors below. Store the
activity with its scenario, and `start_insertion` for an arena. Retain
the matching MCC mapinfo, level, shared and campaign files. Let the
runtime resolve the insertion's structure and authored starts. Avoid
BSP overrides. Campaign ONI Alpha Site starts on the bridge. Firefight
Alpha Site uses sc130 insertion 5. Check `Ark/odst/debug.txt` for the
scenario, start, squad placements and live enemy count or checkpoint.
The separate profile uses Ark/odst. Lives still use the launcher string
setting below. Offline local authority only. No CE network, live-edit,
content serialization or runtime rebuild for changing selections.
Relaunch after changing the activity or data.

### Inherited MCC13 bank identity in Windows 3f9c0fdc12

For a partial package require `maps.mcc13_inherited_banks.v1` in the
existing optional `requiredNativeFeatures` list. Discover its rules in
`--spark-authoring 1` under `mcc_inherited_banks`. This is Halo CE MCC13
only. Keep the map and its own companion files together. Let each machine
resolve omitted external bitmaps and sounds from its installed MCC data.
Do not bundle base game banks. A conflicting named local entry fails
validation. No new map fields, live swaps or LiveLink edits. Reload after
changing a package.

The host and joining peers check the same ordered content. Matching
requires the exact map, package companions and shared banks actually
used. Paths are local. Unused banks do not change the content identity.
Check `mcc resources:` lines for the files used and `mcc identity:` for
a match. Older peers with the prior partial-package identity cannot
confirm the new digest. Use matching runtimes on both PCs. Complete
standalone maps and ordinary primary-only identities are unchanged.

### Halo CE MCC13 shared sound permutations on Windows

Runtime 32a6214e21 adds `maps.mcc13_shared_sound_permutations.v1` to
`--spark-capabilities 1` and the `mcc_shared_sounds` object in
`--spark-authoring 1`. The existing optional `requiredNativeFeatures`
list accepts this requirement only for MCC13. The lookup also runs for
ordinary maps without a sidecar. This describes the reader, not the
availability of a particular bank.

Preserve native sound names, pitch ranges, permutation order, format,
sample sizes and external sample flags when exporting. Leave the original
level offsets intact. The engine reads matching grouped samples from the
local shared bank. Map-specific and legacy root overrides retain precedence.
No new settings or serialized game state. Reload the level after changing
a bank. No LiveLink override or engine rebuild is needed. Each peer checks
its own selected files before joining. Confirm the selected level hash,
`mcc resources: using` and `mcc audio:` conversion in the game log.
A grouped mismatch identifies the tag, range and permutation. Supply
the matching sound bank rather than changing sample sizes to force a load.

### MCC Halo CE shared resources on PC

Win64 bfd30fef3c provides local discovery for existing MCC Halo CE maps, independent of
Project Ark. Preserve the native map dependencies and existing package
layout. No new settings, map fields, networking or LiveLink messages.
A local `maps_mcc` or `mcc_maps` override retains precedence. For
Steam installations the supported paths relative to the MCC install are
`halo1/maps` for campaign and `halo1/maps/custom_edition` for multiplayer.
Each can supply `bitmaps.map` and `sounds.map`.

When a missing bank prevents matching a map’s resources, the Windows Workshop Files action can open
the game's Steam page. Check the Halo CE DLC in MCC properties. Open or
refresh Workshop after installation. The catalog rechecks the pending
files and validates resources when the map is loaded. This needs no
rebuild of the map. A successful path lookup alone cannot validate the
map's individual resource references. A mismatched package still needs
the matching banks.

### Scripted HUD guidance on private Win64 build 096868da93

Use `--spark-capabilities 1` and require `hud.scripted_nav_64.v1` in
the existing `requiredNativeFeatures` list when more than four concurrent
native markers matter. Check `--spark-authoring 1` → `scripted_nav_points`.
Applies to Halo CE native HaloScript on supported scenario caches.
It does not increase MCC breadcrumb slots or the four nearest casualties.

* Compile the existing `activate_nav_point_flag`, `activate_nav_point_object`,
  `activate_team_nav_point_flag` or `activate_team_nav_point_object` call.
  Supply a HUD arrow name, a viewer unit or campaign team, a valid
  cutscene flag or an object, and vertical offset in world units. Example
  for a scenario with a flag named `start` and matching arrow
  `(activate_team_nav_point_flag default player start 1)`.
* The shared per-viewer limit is 64. Begin with no markers. Reusing a
  target of the same kind updates its style and offset. Release the slot
  with the matching deactivation command, for example
  `(deactivate_team_nav_point_flag player start)`. Script changes require
  a cache rebuild and map reload. No LiveLink write or player setting.
* In network co-op the host owns the script. Use capable clients for
  full presentation. Replay sends up to eight entries per tick, subject
  to event queue capacity. Compare the intended flags on every viewer
  after joining, reviving, removing a target or reverting a checkpoint.
  An old client can understand the messages and still display only four.
  Reissue unit-targeted markers when replacing the viewer's body.

### Halo CE multiplayer HUD and native vehicle effects on Win64

Use the private 41817d7e34 executable's `--spark-authoring 1` output.
The `runtime_settings` entry `display.scoreboard_stats` is a local
boolean, default false. Store `scoreboard_stats = true` under
`[display]` in a private profile or use `HALO_SCOREBOARD_STATS=true`
for a single launch. Do not serialize it into a mode, level or host rule.
The control is in Video Setup → HUD & Scoreboard → Kills and Deaths
and the in-game Network Setup → Multiplayer HUD. Accept applies a
local edit. Defaults restores Off. Existing `display.auto_scoreboard`
choices off, dead and always now also cover network co-op. HUD hiding
still takes precedence for automatic display.

* Applies to Halo 1 multiplayer and network co-op on the existing
  supported native map paths. No asset change or recompilation.
  Full-screen scoreboards fit translated headings before showing the
  extra columns. Insufficient space falls back to the ordinary board.
  Split-screen retains its own layout. Campaign co-op counts hostile
  actors and swarms on the host. Firefight keeps its existing director.
  The client display choice never enables or disables scoring.
  Check ordinary scoreboard output or compare both players' k/d
  fields in network test samples. No new LiveLink write verb.
* Existing native vehicle tags can drive a looping effect whose damage
  part pushes the same vehicle. Requires physics, positive acceleration
  scale and instantaneous acceleration. Keep the effect attached to
  its owning vehicle. No mode flag, sidecar or alternate packet layout.
  Rebuild the edited map and reload on all peers. Driver prediction
  starts after a host mark. Unmarked hosts retain authoritative playback.
  Verify a driver and observer with the same map. Live boost behavior
  remains unqualified. No extrapolation to Ark or other game formats.

### CE legacy game types and Halo 2 companion preferences on Win64

CE from private 4ebf38bae2 advertises custom_mode.legacy_gametype_import
beside gametype_file in --spark-authoring 1. Check the chosen executable
before offering import. Use HALO_SAVE_ROOT/gametypes/<folder>/blam.lst
for Halo PC, Custom Edition or Mac rules up to 8192 bytes. This is a
saved game type, separate from a map or scenario sidecar. The local
menu validates the checksum and converts CTF, Slayer, Oddball, King
and Race into editable server-format TOML. It leaves the input intact.
No engine or map rebuild is needed.

* Load the main menu and open Create Game → Game Setup → Game Type.
  Check debug.txt for the generated filename, unsupported values or
  checksum failure. A title collision can give a numbered name.
* Let the host select the result. Private launch can use
  HALO_NETWORK_TEST=host:bloodgulch:file:frontier with frontier.toml.
  Guests need the same map. The host transmits the rules.
* A changed legacy source imports once per folder and content stamp.
  Do not remove blam_imported.txt to refresh a match. Edit the TOML
  or use Edit Game Type and restart the match. No mid-match edit.
  Verify the host file identity, native engine, score limit and each
  peer's “playing to” readback. Check the selected map separately.

The optional Ark Halo 2 component advertises campaign_levels_setting
and campaign_levels_environment in --spark-capabilities 1. On the
expanded menu, Select Game → Halo 2 Levels chooses All (default) or
Unlocked (through the next available mission). The child uses the
existing profile and owns progression. This feature exposes no progress
editor. Compatibility components remain separate from the CE simulation.

From 8c39b10e7f the editor follows an imported TOML's actual stem
when its display name differs. The game refuses an edit on an ambiguous
or changed source. Reload the menu and resolve duplicate titles or save
under another name. Keep the legacy input and existing TOML separate.

For the optional, hash-checked Halo 2 component only, graphics_overrides
maps launcher.halo2_shadows and launcher.halo2_materials to its child
environment. Read valid choices from runtime_settings. ark_default
leaves Ark's environment and profile alone, full requests the detailed
path and cheap is displayed as Basic. Shadows also accept off. Values
apply on the next Halo 2 launch, independently of shared CE preferences.
These local presentation choices require no map rebuild and have no
network authority. They do not change native Halo 2 saves or add map
editing, LiveLink, campaign completion or cross-engine network support.

Separate editor-side receipt from Spark 1412cbb7 on installed runtime
088bd276. A Sidewinder weapon imported to CE609 Blood Gulch was present
in HALO_NETWORK_TEST_ITEMS at tick 90 on caches 52a487e0 and d818858f.
Spark reported successful Stop and cleanup. This does not cover the
new legacy format or the companion graphics settings.

### CE saved rules, display pacing and private launch

Installed Spark 72efd3a8 verified the Level editor two-player action,
custom loadout, host score change and Stop with private Forerunner
156fb65145. Both clients read both weapon IDs. See TEST_EVIDENCE.md
for the exact tested revisions. Later private 0c08d0c0f0 advertised
custom_mode.gametype_file with both filenames. Installed edd7a52e7a
lacks this property. Require capability discovery on the selected
executable before offering file-based match rules. Changing the base
engine without loading the saved file does not verify a custom match.

The native CE host reads saves/gametypes/<name>.toml. Supply the same
cache to both peers. Select the custom game type on the host. A private
loopback check can use HALO_NETWORK_TEST=host:bloodgulch:file:private50
for the saved private50.toml. Check both the selected base engine and
the native "playing to" value on both peers. The host supplies the
rules. A display name alone cannot establish their identity.

Spark d7232164 and private 54c486cbaa verified local play and rendered
System Link with Invader Blood Gulch b4eebe29 and Workshop export
gs_private50.toml 2dbace8a. See TEST_EVIDENCE.md for full hashes and
scope. Current host setup in 156fb65145 also applies CE rules before
a test guest can read the initial lobby. Keep launch type, selected
map, file digest and runtime digest in the same receipt.

Desktop display.menu_max_fps is a local preference from 156fb65145.
The default 0 follows refresh. The desktop choices are 30, 60, 120,
144, 240 and Off (-1, game pacing). The existing launch override is
HALO_MENU_MAX_FPS. An active lower game limit prevails. This setting
is independent of authored data and needs no cache rebuild. Save in
Video Setup → Frame Rate → Menu Frame Rate. OpenXR drives its own
cadence. The in-game pause overlay does not select the menu scenario.
The 156fb65145 compiled --spark-authoring 1 readback matched the native
catalog, including the desktop cap and Workshop choices and limit.
The check used a disposable copy with no game data. No profile data
was exposed or changed.

### PC map acquisition and join behavior from ce3a89c29a

CE multiplayer selects the installed map family before persisting a
stock map choice. A missing stock cache or required CE resource bank
does not replace the last valid selection. Verify the host accepted it
and read the selected level and game type from the launch result.
Wrong-family Xbox imports and desktop graphics startup errors are
reported at startup. Quiet and server launches keep diagnostics in logs.

For an MCC Workshop handoff, retain the decimal item identifier and the
exact Halo CE level within the package. A host's unavailable transfer
may offer that item through the browser. It must pass the existing MCC
and Steam CE checks. A mismatched digest or interrupted peer transfer
cannot force a different version. Classic CE downloads, Spark sidecars
and host snapshots retain their separate validation.

Open Online → Map Sharing in profile settings, or use Network Setup
→ Map Sharing from the pause menu. From 54c486cbaa, CE Maps on Join
controls the Custom Edition download prompt. Peer Downloads allows
transfers from players. Workshop on Join defaults to Ask. Always still
requires confirmation for unknown sizes and items above the Workshop
Limit. The limit defaults to 1024 MB. Choose Ask First (0) or one of
the sizes from 64 through 8192 MB. Choose Never under Workshop on Join
to disable those offers. The Guide can stop and resume a private update.
MCC Downloads manages host snapshots separately. The client owns these
preferences and the download folder. No custom mode properties, map
recompilation, server rule, credentials in content, or LiveLink command
is needed. Read back the resolved package, selected level and host
identity after installation. Download progress alone is insufficient.

For private Win64 QA, HALO_NETWORK_TEST=direct:127.0.0.215:5150
exercises the CE Direct Link search and join using a loopback target.
The guest needs the same map. The host supplies the game rules. Check
for a direct target match and join initiation on the guest, then read
the rule limit on both peers. This fixture accepts loopback addresses only.

Spark 993b847c reported native editor Play on installed edd7a52e.
CE Vulkan direct rays used f7bd0b37 at 1280×720 with zero indirect
bounces. Path tracing used 542c1d5c with one bounce. Both reports
matched the launched level and live BSP composite before HUD. These
are Spark's runtime checks, separate from the private networking tests.

### CE game type file playtests from 56a3a96e65

Check the authoring catalog for custom_mode.gametype_file before launch.
Use a CE runtime multiplayer map and the server TOML format documented
in server/docs/playlists.md. Store the file in a private save root as
gametypes/private50.toml. A stem has 1–31 lowercase ASCII letters, digits,
underscores or hyphens and starts with a letter or digit. Keep the text
below 4096 bytes. Set HALO_SAVE_ROOT to the save root and use
HALO_NETWORK_TEST=local:bloodgulch:file:private50 for a local match or
host:bloodgulch:file:private50 for a system link host. Guests join normally.

The host reads the base, title and overrides at match setup. Restart
the match after edits. No engine build, cache rebuild or live edit is
required. Keep debug score overrides off. The log identifies file, title,
engine and initial score limit. Missing or invalid files exit with code 2
when selected. Use an isolated profile because menu import also discovers
files in that directory. These rules do not replace a map's Spark sidecar.

### ODST campaign on Win64

For builds exposing `compatibility_components[].mcc_campaign` on
`halo3odst`, select a `scenario` from **that component's** array.
Display its `title`. Store the mode and scenario together in a launch
request. A scenario can also have Firefight starts, so a bare filename
cannot identify the activity. Play > Select Game > ODST MCC Campaign
defaults to Tayari Plaza and remembers the selection within this launcher
session. The separate Halo 3 selection is unchanged.

The selected ODST component consumes the basename through `mission_environment`
(`HALO_H3_START_MISSION`) in a fresh offline `--mode=halo3odst` child.
Launch requires matching MCC ODST shared, campaign and level caches
from one installation. Exclude the two cinematic-only entries. Clear
inherited Firefight, insertion, BSP, edition and join overrides. The
launcher resets these in the child without writing either profile.
Check the component hash and scenario in the child log and confirm an
active player in the level. This is a launch choice with offline local
authority. No map serialization, rebuild, live edit or network join is
supported through this field. Mission transitions require separate
verification.

### ODST offline Firefight on Win64

Starting with Windows 3cd8a16dda read compatibility_components for halo3odst
from --spark-capabilities 1. Use offline_firefight_arenas for supported MCC
scenario basenames and insertion indices. The pair identifies an arena.
The legacy insertion field reflects Ark's own menu. A value of -1
lets Ark choose among flagged starts. With Windows builds that expose
start_insertion, pair that positive integer with scenario for direct
offline play. Select Game > ODST Firefight cycles the ten MCC locations.
Play checks the component, shared.map, campaign.map and the selected
level in one installation. It supplies the scenario basename as
HALO_H3_START_MISSION, start_insertion as HALO_H3_INSERTION and
HALO_H3_SURVIVAL=1 to Ark for that session only. The choice resets
when the launcher closes. The regular ODST entry keeps Ark's front end.
The capability list is independent of file availability. Check the
companion log for the loaded level, survival script, set and wave.

For a direct Windows launch of the 6bdc6f6648 Ark companion, use
`HALO_RENDERER=bgfx` for Vulkan. The CE-specific `vulkan` spelling can
select OpenGL fallback in this component. Use `gl` for OpenGL.
Check the child's actual `renderer=` log entry before crediting a backend.
A successful exit alone cannot identify which renderer ran. Leave the
variable unset to keep the title's existing choice.

For a private first-wave check, record the companion revision, scenario,
requested insertion, player's starting structure and active arena family.
Read the first `h3 survival` line containing `places a wave`. Require a
positive enemy count and confirm it with the matching script's
`h3 campaign` placement lines at that tick. Each encounter reports
the living actors placed. A set or wave announcement and even a full
squad request count can accompany zero living enemies. Report a missing
placement with the scenario, insertion and family. Play does not certify
any other arena sharing the same scenario.

Select Game > ODST Firefight Lives writes offline_lives_setting
(launcher.odst_firefight_lives). Use the string choices 0 through 10
from runtime_settings in --spark-authoring 1. Default and fallback are 7.
Zero means no spare lives. The ODST front end and direct Firefight receive
HALO_H3_SURVIVAL_LIVES. The selected component owns offline play.
Use direct play for sc130 (Security Zone 4, Alpha Site 5) and h100
(Crater Night 7, Rally Night 8). Ark's internal menu can mix starts
on those maps. Official Ark 0b53ca82180a placed zero enemies on Alpha
Site. The corrected offline component placed 13 in the opening wave.
Variant edits, live changes, online support and CE wave settings are
outside this contract. No map rebuild is needed.

### CE browser preference on Win64

Windows 3cd8a16dda adds `pinned` to the runtime_settings choices
for display.online_games_view. Default remains public. Read the running
binary's choices before offering it. This is a local startup preference.
No map field, LiveLink command, host authority or protocol change is needed.

### Installed Windows companion readback

The existing tools/forerunner_playtest.py --check-installed JSON adds
arkPackage. Compare status against verified, absent, mismatch or unsupported.
The check uses the installed runtime's compatibility_components pins, hashes
the executable and SDL once, and checks for nonempty license and attribution
files. A mismatch includes issues. This is read-only package evidence for
the listed modes, separate from title assets, gameplay or editor support.
It does not launch Ark, change saves or enable authoring.

### CE Direct Link on Win64

Detect support through the network.direct_ip_host entry in the runtime_settings
catalog from --spark-capabilities 1. Host preference only, boolean, default
false. Configure through Settings > Network > Public Direct IP before hosting,
or set HALO_NET_DIRECT_IP_HOST for the host process. No sidecar override,
map edits, recompilation or LiveLink operation. This controls discovery
replies and does not configure port forwarding.

Multiplayer > Join Game > Direct Link > Paste Link accepts an invite or
numeric IPv4 address with an optional port (1–65535, default 5150).
Host names require an explicit port. Lookup runs in the background for
up to 30 seconds and uses IPv4. A new paste supersedes a pending lookup.
A matching live reply is required. Check the host and port after 15 seconds
without a reply and paste again. Existing CE map formats, download checks,
version negotiation and host authority apply. No Ark protocol translation.

### Reach discovery on Win64

In builds reporting the reserved `reach` entry in `--spark-capabilities 1` under `game_runtimes`, `mcc_marker` is a relative Steam content hint. The optional boolean mcc_marker_present reports whether a nonempty shared.map file was found in any discovered Steam MCC library. Omission means unknown. Maps and discovery use the same check. Refresh Maps or rerun discovery after an install. A marker cannot establish cache validity or installation completeness. No launch, compilation, serialization, live edits or network authority are available. Do not route these files to CE. Explicit Reach modes return a configuration error.

### Private ordered campaign playtests on Win64

Use Spark's **Install ordered campaign** in a private game folder. From the
Forerunner checkout, select that package's CampaignInfo.json. For example

```powershell
python tools\forerunner_playtest.py --installed --spark-map "D:\PrivateGame\mcc_maps\night_shift\CampaignInfo.json"
```

Choose Campaign and the first chapter printed by the launcher. The launcher
copies only Spark's flat Halo 1 package metadata and named MCC13 chapters.
A linked file, missing mission, duplicate name or unexpected mode receipt
stops launch. Campaign order is enabled for this process. Changes to any
chapter, metadata, order or runtime select a separate private save folder.
The existing private staging allowance applies to the entire package.

Discover `--spark-check-campaign` in `process_entrypoints`. Pass the package
directory to read the native manifest order and check each solo cache header.
Success returns JSON with `mode` set to `campaign`, `cacheVersion` 13,
`scenarioType` 0 and ordered `chapters`. The private launch compares this
order to the staged files. `launch.json` pins the inputs and `result.json`
lists observed `campaignLoads`. The first load in the selected package must
be its opening chapter. `campaignOrderedLoads` records the matching prefix,
ignoring consecutive reloads. `campaignOrderMismatch` identifies the first
unexpected chapter if present. The private Windows playtest tool reports
`campaignSequenceLoaded` only as true for a full ordered sequence without
a mismatch. `campaignNextExpected` names the first missing chapter after
the matching prefix. Missing fields in older receipts mean unknown.
These fields confirm loads only. Spark staging requires ModInfo Engine
Halo1 and GameModContents.HasCampaign true. CampaignMapKind must be
absent or Default (ASCII case insensitive), matching native admission.
Progression requires observing subsequent chapters and mission outcomes.

### MCC campaign chapter changes

Install the same ordered campaign on both peers. A plain Finish mission follows manifest order. Forerunner f06af41847 keeps returning players in the lobby during the bounded next-map check and processes the host reply there. No new Spark fields. [Two local clients verified](TEST_EVIDENCE.md#ordered-mcc-co-op-travel-from-a-fresh-install).

### OpenXR player height and readouts

Use the existing --spark-authoring 1 runtime_settings catalog. Tracking
Height (vr.height) offers standing (native default), real_size and seated.
Real Size scales the player's visual on-foot pose from a settled STAGE eye
height in local play and campaign co-op. Matching peers see a rounded size
in 5% steps from 50% to 125%. The existing player input padding and high
unit flag bits carry size only. The separate, negotiated VRP1 pose
extension below is optional. No save, hitbox or map changes are needed. Native vehicle seats and
competitive network modes keep their original size.

Real Size fits the optional arm rig, hip and shoulder reach, and reload
pouches to the standing reference. The draw check for authored weapon_hip
and weapon_back markers uses the same foot pivot as the visual attachment.
Grip radii, offsets in centimetres and weapon action travel remain physical.
World Grip (Settings > VR > Tracking, vr.world_grip) lets either open
hand brush loose items when unarmed or holstered. A held weapon reserves
that hand. In campaign co-op the host must also enable World Grip. A
compatible host advertises rule bit 0x40 alongside VRP1. The client may
then mark open left/right palms with pose flags 0x10/0x20. The host checks
consecutive ticks, region, inventory, native reach and line of sight before
applying the item's acceleration scale. Clients never specify the item or
impulse. Competitive matches retain native physics. No new map fields.

Head Camera Height keeps the existing vr.standing_trim profile key in
metres, -0.20 through +0.60, default 0. It does not set the avatar size.
Settings > VR > HUD contains vr.readout_size (1 to 1.5, default 1.25),
vr.waypoint_size (0.25 to 1, default 0.45) and vr.hud_distance (default
1.5 metres, existing explicit values preserved). These are user preferences.
Mode files must leave them under player control.

### Halo 1 local armor on Windows x64

The optional `player_armor` object in `--spark-authoring 1` describes local
cosmetics. Read the selector choices and defaults from `runtime_settings`.
These settings are player preferences. Maps cannot select a player's armor,
change service records or require new multiplayer fields.

Use exact region names `fr_helmet`, `fr_shoulders`, `fr_chest` within the first
eight biped regions. Leave permutation zero as the normal appearance. Mark
optional variants `scout`, `recon`, `commando` as nonrandom. Use indices 1–127
and supply the needed LODs. Existing active permutations take priority.
Variant selection changes the current player's local render only and leaves
the biped, collision, team and saved map untouched. The independent finish
uses the stock cyborg armor channel C, otherwise channel A, outside team
modes and co-op. The stock cyborg gets an original head-mounted kit only
when fr_helmet is absent. Custom shaders that omit
that channel may not show a change. All selectors default to Classic.

Profile unlocks use hostile Covenant AI kills in campaign and completed
multiplayer service-record kills. Scout requires 10 or 3, Recon 40 or 10
and Commando 100 or 25 respectively. These are local cosmetic thresholds,
separate from authenticated multiplayer progression.

### Win64 game selection and read-only Halo 2 inspection

The optional `game_runtimes` array in `--spark-capabilities 1` separates
`halo1` (native), `halo2` (inspection_only) and `stubbs` (experimental_pack).
These are build capabilities, not installed games or a live process list.
A loaded multiplayer map report carries `game_runtime` separately from
`family`. Older reports omit it. A reader never authorizes a launch.
Only the Halo 1 entry owns the existing authoring, map_targets, simulation,
enhancements and Delta contracts. Never choose a compiler by version 13 alone.

Use `forerunner.exe --halo2-check-map "<full map path>"` for an offline
Xbox or MCC Halo 2 scenario and BSP check with adjacent shared files.
The same argument accepts an original Xbox .iso or .xiso image. In that
case the CLI checks campaign and multiplayer scenarios and BSPs directly
in the image. The menu picker counts level headers only. Neither path
extracts assets, mounts a volume or executes the disc's program.
Exit 0 means the structures were read. Exit 3 indicates missing or incompatible
data. Neither outcome authorizes compilation, playtest, editing or networking.
Selecting HALO 2 MAPS in the Win64 picker inspects metadata only, without importing
assets or changing the active pack. Stubbs requires the owner's compatible
maps_stubbs pack. Its compatibility path is experimental.
Win64 discovery v1 now includes optional `game_runtimes` Stubbs
`ui_header_supported` for the data root's maps_stubbs/ui.map. Missing means
unknown. False carries a file_problem for missing, invalid or PC data. True
checks the v5 build 400 header only, not the full cache, Halo Xbox prerequisite
or other levels. Supply original files and query again before launch. There
is no serialized override, network authority, compiler or live-edit operation. No native Halo 2
runtime, Stubbs engine, or corresponding live editor adapter is advertised.

#### Optional Windows compatibility component

Read `compatibility_components` separately from `game_runtimes` in
`--spark-capabilities 1`. An entry describes an external adapter,
not evidence of installation. Resolve its relative path beside the
queried executable. Verify `sha256` and the sibling SDL3.dll against
`sdl_sha256` before use. The Windows launcher checks both on selection.
Only the pinned ChupathingyCE Win64 component 0b53ca82180a is supported.

| Selector entry | Mode | Compatible input |
| --- | --- | --- |
| Halo 2 | halo2 | Installed MCC or extracted original Xbox maps |
| Halo 3 | halo3 | Installed MCC or extracted Xbox 360 maps |
| Halo 3 ODST | halo3odst | MCC maps including shared.map and an ODST scenario, offline alpha |
| Shadowrun | s | Owner-supplied prototype maps with a nonempty ui.map |

Use Select Game from the main menu or Switch Game from pause. On selection
the launcher hands off to the indicated component in Ark with private
config.toml, saves and cache. MCC discovery belongs to the component.
For local content use Ark/maps_halo2_mcc, Ark/maps_halo2_xbox,
Ark/maps_halo3_mcc, Ark/maps_halo3_xbox360, Ark/maps_halo3odst or
Ark/assets_shadowrun/maps. Keep each set with its own shared files.
Reach is reserved. ISO inspection is separate from gameplay.

For the Halo 3 MCC campaign, Select Game > Halo 3 MCC Campaign starts
the chosen scenario from its beginning. The Halo 3 compatibility entry
advertises mcc_campaign (scenario and title) and mission_environment.
Use only a listed basename as the environment value for a new process
with mode_mcc. Clear that variable for ordinary lobbies. No scenario
paths, CE sidecars, progression writes, difficulty override, live editing
or multiplayer authority are part of this handoff. The host checks
MCC v13 cache signatures, family-specific footer markers and lengths.
Halo 3 and ODST share a footer, so a recognized title level must also
be present. The first matching local set wins, including nested maps
folders. Missing dependencies in that set must be repaired there.
A shared cache alone does not shadow Steam. The component owns the final
load. Verify the scenario in frame readback. The entries include
cinematic levels. Selection does not certify mission completion.

Win64 companion entries with experimental_join_action and join_input
(clipboard_ipv4_or_hostname_with_port) support a user-initiated Direct IP
handoff. Under Select Game, choose Join Halo 2 by IP or Join Halo 3 by IP.
Select Auto or the host's file set. Copy an IPv4 address with optional
port or a host name with an explicit port from 1 through 65535. Activate
Join to read the clipboard. URLs and native IPv6 endpoints are unsupported.
The launcher passes HALO_CONNECT privately to the pinned Ark child.
IPv4-mapped literals become dotted IPv4. Octets and ports use decimal.
Host names retain a single explicit DNS root dot. Empty labels are invalid.
The component may save the address in its own Direct IP history.
Ordinary starts clear inherited direct joins and title redirects.
No editor clipboard read, live edit, profile transfer or map serialization.
The target host retains authority. Verify the target map, guest identity
and joined session in Ark before claiming network acceptance. This path
does not establish compatibility with CE, native Halo 2 or retail servers.

For Halo 3 MCC, use the component's Host Game lobby, select the map
and variant, then Start Game. Verify the actual level name in frame
readback as well as the direct-level message. The generic CE local
test route can report a requested level yet render another scene.
ODST uses its offline Campaign and Firefight menu. Confirm the arena,
insertion and survival script in debug.txt. Arena enumeration alone
does not mean a wave spawned. Neither adapter accepts CE wave rules,
custom mode sidecars or LiveLink edits.

For Halo 2 and Halo 3 the selector also accepts Left and Right or the
arrows beside the title. Enter or A starts the choice. Auto uses the
component's normal discovery. For a specific set pass --mode=<mode_mcc>
or --mode=<mode_disc> to the verified component in its directory with
HALO_PACK_MENUS set to that same ID. The disc choice reads extracted
maps. Disc setup passes disc_setup (--setup) instead. Use Maps > Add
maps from a file in the component to import a supported owned image.
The choice lasts for this launcher session. Verify the selected set
in the component log before treating the playtest as successful.

Halo 2 alone advertises experimental_menu_setting. Under Select Game,
Halo 2 Expanded Menu (launcher.halo2_extended_menu, boolean, default off)
requests the upstream experimental campaign, split screen and System Link
rows on launch via HALO_H2_BETA_MENU=0 and HALO_H2_CAMPAIGN=1. This does
not apply to disc import, other games, CE campaign or dedicated servers.
Confirm the selected level in the component log. A visible menu entry
does not establish completion, checkpoint recovery or online play.

On Win64 use each entry's `compatibility_components[].renderer` with
its listed mode, file families and pinned companion revision. The setting
`[launcher] ark_renderer` is a quoted TOML string. Use `ark_default` to
leave the title's choice alone. The keys of `renderer.backends` are the
remaining choices, `vulkan`, `d3d11`, `d3d12`, `gl` and `bgfx-gl`.
Values are the child process tokens. Reject other choices before launch.
The next Play or Join passes this local preference independently of
settings sharing, including direct campaign and ODST Firefight. Explicit
`HALO_RENDERER` wins. Forerunner translates the Windows Vulkan alias
in the child environment only. Disc setup skips the handoff.
No map edit, build, live update, save migration or network rule change.
Read the stored choice using the configuration interface. For the active
backend inspect the child log described in `renderer.readback`. A preferred
backend can fall back, and Halo 3's depth-dependent frame pass can disable
MSAA. The launcher and Spark must not infer active AA from the preference.

For Windows desktop the Select Game row Use Forerunner Settings in Ark
controls share_setting (launcher.share_ark_settings, boolean, default off).
When enabled, explicitly chosen session_preferences are sent through the
matching environment variables to the child on launch. Explicit process
overrides win. Disc setup skips this transfer. There is no live reload,
network override or profile copy. Read the launcher setting and the
session preference keys from discovery and their values from the existing
configuration interface. The child has separate persistent defaults.
On Win64 the optional session transfer also accepts display.vrr (off,
on or auto), display.anisotropic_filtering (0, 2, 4, 8 or 16),
audio.channels (auto, stereo, 5.1 or 7.1) and audio.resampler (xbox,
sinc or linear). The adapter maps the last key to HALO_AUDIO_RESAMPLING
in Ark 0b53ca82180a. Unspecified values retain each renderer's or
mixer's defaults. These options do not modify title data or host rules.

Select Game → Use Forerunner Settings in Ark is off by default.
Check `session_preferences` and `session_preference_rules` on the
component before offering session transfer. With the option enabled,
Halo 2, Halo 3 and offline ODST also accept explicit booleans for
`display.interpolation`, `display.high_res_text`, `display.high_res_hud`,
`audio.reverb` and `audio.doppler`. Headphone 3D (`audio.hrtf`) accepts
`on`, `off` and `auto`. CE's measured Xbox mode has no equivalent in
these Ark mixers. Keep that choice local. The Ark mixer treats an
unknown value as off.

The child receives these as launch overrides at next play or join,
excluding setup. Explicit environment values win. Individual titles
still control which HUD elements and audio outputs support the choice.
No map rebuild, network authority, live edit or file conversion is
involved. Discovery identifies supported keys, not the child's active
values. Check the child display and audio output separately.

For CE gamepads, input.gyro_aim takes "false", "true" or "zoom".
input.gyro_horizontal_axis is "yaw" or "roll". Horizontal and vertical
sensitivity range from 0.25 to 10 with default 1. Inversion defaults off.
input.gyro_deadzone is 0 to 10 degrees per second, default 0.75.
Settings apply locally through the existing controls page and TOML.
The device must expose SDL motion sensors. This changes local aim input
only and requires no serialization in maps or network protocol changes.

The editable content choices are game and file set, with no native map serialization, CE
sidecar, runtime injection, CE authority or LiveLink writes. Restart for
a different selection. The component owns profiles, sessions, protocols
and map acceptance. Its debug.txt and rendered level identify the actual
loaded title. Do not infer a loaded level, network interoperability,
multiplayer availability or a compiler from process creation.

Spark owns authoring and Forerunner owns execution. Version 1 read-only discovery
is verified on Windows x86 and x64. Latest contains the integrated supply
pair and the older ground preview. The installed Windows x64 runtime
advertises regional transfer log context through existing discovery. Verify each operation on its exact runtime. Full editor
launch, loaded-map readback and live editing coverage remain unfinished.

Authoritative source: `D:\Project Forerunner`, local `main`. Spark is
`D:\Project Guilty Spark`, inspected read-only. This existing document is the
handoff; each team updates only its own source/checkpoint at meaningful milestones.
No separate coordination service or repeated cross-project polling/builds.

## PC content and account boundaries

Continue emitting valid CE model strips with each index below the part's vertex count. For legacy maps the runtime repeats the preceding converted index (zero at the start) and logs the repair count. Source bytes, map hashes and mode identities remain unchanged. Correct the source mesh before rebuilding if this diagnostic appears. Missing vertex data and unreadable strips still fail validation.

Delta profile page visibility belongs to the linked player account. Keep it out of map settings and mode receipts. No schema or discovery version change is required.

## Native lightmap verification on PC

Use the existing private launcher from the checkout with a standalone CE609
multiplayer map, the installed CE resource banks and a guarded graphics slot.

    python tools/forerunner_playtest.py --spark-map "playtest-data/spark-gpu-8b21e2c9/longest.map" --renderer vulkan --check-lighting

Select d3d11 or gl for other backends. The default target is the development
build. Use --installed to verify Latest separately. Vulkan staging includes
the matching optional OpenRemix files and licenses when present. Do not
infer tracing from a Vulkan launch. Check result.json traceEvents for
actual composition or native fallback. The private profile controls World
Tracing. A page hash verifies decoded data, not final displayed lighting.
The lighting report excludes all-black BMPs from completeFrames and records
their names in blackFrames. Inspect gameplay frames after startup separately.

## Current PC playtest selection

From `D:\Project Forerunner`, run
`python tools\forerunner_playtest.py --check-installed` to compare both
executable hashes and read the installed native map and mode identities.
[Installed verification](TEST_EVIDENCE.md#pc-latest-2fececc3)
covers the integrated supply map and both Zombie exports on 2fececc3.
The updater reports null_renderer for headless native simulation.
Keep GPU approval separate. The shared lease is unchanged. CPU builds
skip GPU admission. Graphical QA uses [measured per-workload headroom](TEST_EVIDENCE.md#windows-graphical-qa-calibration).
Private --check-lighting sessions use the shared slot and a ten-minute
deadline. Enter gameplay promptly. When headroom is tight, launch.json
records qaWindowSize and qaFpsCap for the compact check. Ordinary private
play remains interactive. A scene capture alone does not verify visual fidelity.

Keep the named aircraft call anchor inside its own faction's field volume
and BSP. The existing in-zone binding supplies the pickup marker until
boarding and after an interrupted boarding. The Field Kit checks current
objective readiness, call phase, volume and live control again on use.
The hover instruction follows the existing field transfer binding. No
new marker or mode key is needed. Paid transport remains separate.

For a standalone Spark CE609 multiplayer lighting rebuild with no mode file,
run the following from the Forerunner root. The example uses the private
8b21e2c9 export. Select gl, d3d11 or vulkan. Use --installed for Latest.

```powershell
python tools/forerunner_playtest.py --installed --spark-map "playtest-data/spark-gpu-8b21e2c9/longest.map" --check-lighting --renderer vulkan
```

This starts a 65-second local Slayer check with scripted movement, capped
at 30 FPS and 640×480. Inspect launch.json for cache, resource bank and
executable hashes. In result.json verify selectedCeTagsLoaded, lastPlayerTick,
framesAfterWarmup, lighting.scene and each page's rgba8Sha256 against
the decoded authored page. No synthetic receipt is created. A supplied
mode or adjacent mode must still pass full validation. A standalone check
never certifies a custom gametype. For an interactive paired lighting check,
load the selected map first. The capture is one-shot.
The launcher checks the captured BSP map name, including the CE @ce suffix,
and both native logs. Inspect lighting.completeFrames in result.json for
complete native screenshots. Compare the actual images and page hashes
before accepting the scene.

Drag a new paired map or its sidecar onto
[Launch Private Extraction.bat](Launch%20Private%20Extraction.bat).
This selects **Latest/forerunner.exe**. Keep the two files together.
The equivalent command is
`python tools\forerunner_playtest.py --installed --spark-map "D:\path\example.map"`.
The private profile and launch receipt are under `playtest-data/private-spark`.
Use the printed menu, then check the loaded-map log against launch.json.
A changed hash creates a separate test profile. If validation fails, inspect
the named input, restore the matching export or re-export both files in Spark.
A missing library notice requires restoring its matching distribution files.

Double-clicking the batch without an export selects the historical pinned
runtime and reads the exact trial pair from `Latest/mcc_maps`. Both hashes
must match the manifest. To try a newer export with the installed runtime,
drag the new map or mode onto the batch. Discovery and staging use the same
pinned inputs. If Spark or the updater replaces one mid-launch, wait for
the write to finish and launch again.
Bare `--spark-map` without either selector uses the development build.
The installed selector passed discovery and input resolution. A complete
editor-to-gameplay and Live Link round trip remains open.

## Native death animations and ragdolls

Native equipment authoring continues to use the existing weapon tags and
unit inventory slots. During a weapon switch, a co-op replica stows the
current weapon only while that unit still holds it. The host's drop or
transfer remains authoritative. This recovery uses the normal ready
animation and requires no new Spark fields.

Author or import the biped with its native model, matching animation graph,
and `uses_limp_body_physics` biped flag. Keep the compatible standing and
airborne death clips on the graph. Existing Win64 Gameplay > Ragdolls uses
the model's skeletal hierarchy and the native death pose to build the rig
against the foreground BSP. Each peer chooses its own presentation setting.
The host continues to determine damage, death and respawn.

Spark's imported Covenant Elite passed the airborne death handoff, settling
and contact from the respawned player on the private Ice Fields LAN replay.
Use the exact biped, model and animation-graph identities in new authoring
handoffs and verify each added rig in gameplay.
[Native acceptance](TEST_EVIDENCE.md#imported-covenant-elite-ragdoll-in-lan).

Use native weapon, pickup and equipment tags for authored drops. The
host keeps authority over the loose item and normal pickup rules apply.
In Be Native LAN, an incompatible carried rifle dropped on native
faction selection, settled on the original terrain on both peers, and
was consumed once by the compatible host's proximity ammo pickup.
[Native drop evidence](TEST_EVIDENCE.md#settled-weapon-pickup-in-be-native).

### Extended vehicle boarding handoff

Spark's currently supported seats use native entry, exit, seat labels and
the matching biped animation graph. OpenSauce boarding into an occupied seat
is an upstream integration gate. The handoff requires a small reviewed
CE609 LAN cache, its resource identity, the biped and vehicle tags, the
boarding-to-powered-seat mapping, and the authored ejection and transfer
keyframes. For the first fixture, place one occupied powered seat and
one native boarding entry seat in a small LAN arena. Supply the entry
marker, the seat extension's target seat index and occupied-seat access
flag, the boarder and rider animation tags with the extended seat clips,
and the intended keyframe order. Eject the original rider before the
boarder transfers, and set the powered-seat takeover on transfer.
Preserve the cache header, extension declaration and resource identities
for the admission check. In the two-peer playtest, record the rider's seat
exit, the boarder's transfer and powered-seat control from both clients.
Keep a stock empty-seat control on the same authored vehicle.
[Upstream implementation and dependencies](UPSTREAM_FEATURE_MATRIX.md#authored-seats-and-campaign-checkpoint-reuse).

## Allied weapon exchange

Discover `campaign.allied_weapon_exchange.v1` through the existing
runtime capability response. Opt in through the campaign playtest
configuration with `network.coop_allied_weapon_exchange = true`
(`HALO_NET_COOP_ALLIED_WEAPON_EXCHANGE=true`). Match the setting on both
peers for the same prompts. The host validates nearby, visible, friendly
on-foot AI and applies the exchange on the ordinary hold-to-swap action.
The two native weapon objects trade owners with their ammunition and
battery charge. Each biped needs a compatible standing weapon class
and its usual hand and grip markers. Both weapons need to be readied and
idle. A different incoming weapon type cannot duplicate a carried backup.
No new tag block, animation marker or replication message is
required. The capability is off by default. Stock two-peer verification
covers a mixed Needler and assault-rifle exchange with a Marine and uses
the native ready transition.
[Host and guest LAN evidence](TEST_EVIDENCE.md#native-allied-weapon-exchange).

## Extraction rival squad takeover

A regional Extraction map can pair its existing squad selector
extraction_squad_NN with a native encounter named extraction_squad_NN_bots.
Give the encounter an explicit home BSP, native Spartan actor variants,
base starting positions, patrols, and the intended enemy allegiance. Enable
Not Initially Created, disable Respawn Enabled, and keep this encounter
outside regional encounter pools and scripted placement. The host owns its
placement and removal. Existing faction hub volumes and player starts
still choose where players spawn.

When a human claims a slot through its normal selector, the host removes
that slot’s bot encounter. Other vacant squads and regular encounters stay
active. A defeated bot squad stays defeated until a human claims and later
vacates that squad. Maps without these named encounters keep existing play.
Win64 source compilation and eight focused harness cases passed. The
separate regional-base fixture fails on both this source and its parent.
Installed Timberline 0b07627d / 0e360646 on Win64 d20c9e1b / b2df30d7
has two Spartan patrol members in Squad 01 (Timberland) and two Elite patrol
members in Squad 02 (Ice Fields). In normal LAN, the host Spartan and guest
Elite used their native selectors. Each claim removed only its own patrol.
The unclaimed patrol continued moving, including after Squad 01 rearmed
when the host left it. Existing faction start and regional pool data match.

## Community credits and package handoff

Forerunner's [contributors](CONTRIBUTORS.md) and
[third-party notices](THIRD_PARTY_NOTICES.md) record runtime provenance and
asset permissions. Spark `db01563` connects its existing Preservation
records to native Storage map exports. Each export carries a credits
sidecar with the map hash, recorded creator/source/permissions and
matching imported native asset provenance. Keep that sidecar with
map packages and credit the distributed content in release notes.
The native map format stays compatible. The CMT Elite FP Arms were
used in disposable private builds, and public redistribution permission
remains unverified.

## Restored forest Standard emitter, Win64 0d25d241a

Latest executable SHA-256 d935badc681b1bded925afad8e3f92669cb8d40b42ce4a1f177cefcff27e0c80.
The restored pair is 941c55ae6bee6bfd506c1b40bce25aee59b347e5b3e03f6214162d92f8d037ff /
10ff846165eddfdb0e2564c1fceb983817e27448d07bad6488df2315ae9aa043.
Keep the existing emitter and red creation effect. The host keeps the landing
spread, checks the standing biped capsule against structure and a vertical
object trace, then uses emitter Z above clear columns. Blocked columns
retain the ground fallback. Mixed carriers retain their prior behavior.

Both same-PC native peers loaded 2,166 tags. Through common tick 1890,
the same 56 unseated Standard actors (e56803f4) moved more than 0.5
horizontally while alive. Both recorded 19 deaths and five actors
with partial health. Eighteen descended over 0.5 in their first 45 ticks.
For e36e00fb, tick 3 to 45 Z was 4.975275 to 1.963283 on host and
4.967463 to 1.960013 on guest, health 1.0. No first-45-tick deaths.
Receipts are playtest-data/zombie-air-final/{pins.json,host.log,guest.log}.
Follow-up on the identical forest pair, same-PC LAN with normal test
inputs, playtest-data/zombie-air-traceA, diagnostic executable SHA-256
4257da50deffea0f79a56e798e1e4c1e54a63e4ab8269c7a3af1d9d40e0fb486.
Through common tick 1299 both sides recorded 56 unseated Standard actors,
54 moving over 0.5 horizontally while alive, 16 drops over 0.5 in 45 ticks,
20 deaths, and the same 17 victims with lethal native game_events_damage
and a non-null owner player. No first-45-tick deaths. The native effect
passed visibility on both sides. A separate isolated diagnostic view
at (63,-146,4) looking +Y on executable SHA-256
1d0f216fef5f0ccde9bde79e93e6660f3278dfbc5eab03a148221381ac4edc1e
captured red airborne bursts at the trees, frames 00756 and 00805 in
playtest-data/zombie-air-traceB/frames. Observer and traces removed.
This does not establish independent PC or player-view visibility for
every drop. Keep the original authored effect and collision checks.

## Win64 creator handoff 998a0448f7

The desktop build SHA-256 is
8d3a6805295d5412be8a7668d725fdf19d6e6c3644953f835bf11561dc844ae9.
Use `--spark-capabilities 1` and `--spark-authoring 1` on that executable.
Read `live_link` for the one-object HMV protocol, session variables and
private campaign limits. Check the next readback revision and position.
Spark Live diagnostics distinguish stale requests, bad HMV data, changed
object properties, blocked destinations and unavailable transform history.
No token is printed. The runtime retains its native clearance and authority
checks. A live editor round trip remains open.

`machinima.hrec_private_camera.v1` describes a desktop workflow.
Read `camera_recording` for private HREC pose, cut and BSP records.
Alt+[ and Alt+] pause at the preceding and following cut in Camera Review.
The first and last samples bound the search. A BSP change is a cut.
Object deltas (10), removals (11) and player poses (12) are recorded
telemetry. Object entries are 32 bytes after the tick, mode and count.
Player pose entries are 28 bytes after the tick and count. Camera Review
does not reconstruct historical actors, effects or audio from these records.

Do not require this in a map. Three focused camera privacy checks passed.
The desktop discovery, Conquest and shader suite passed 26 tests, including
rejection of modified header, middle and final bytes on a multi-chunk file.

Windows browser builds use the system SHA-256 provider with the existing
portable verifier when initialization is unavailable. A read or hashing
error rejects admission. Three warm process launches with `--spark-check-map`
on the same 279898504-byte integrated cache took 830/772/778 ms before
and 230/186/183 ms after the change. These are preflight checks only.

### Forge editor and Live Link

Read the Windows authoring catalog's `forge_editor` section for palette limits,
placement grid, angle steps and feature IDs. These are host tools. They do
not grant a guest placement permissions or expand the Live Link protocol.

- In Objects, enter a category and press Tab. Type a name, press Enter
  to use the filtered list, or Esc to clear. Spaces match dashes and
  underscores. The first 256 matching definitions are shown.
- Select a row with the mouse. Monitor shows the name and proposed pivot
  or a clearance warning. Left click checks again and places one copy.
  Options > Placement Grid cycles off, 0.05, 0.25 and 0.50 world units
  on X and Y. This applies to new palette placements.
- Select a copy under Properties. Choose Rotation Step and Turn Left
  or Turn Right. The host can repeat 5, 15, 45 or 90 degree turns.
  Undo Edit and Redo Edit apply to the last accepted transform. Network
  guests still use the negotiated 90 degree request.
- HMV import and export carry full placement data. Live Link remains
  position-only. Re-read the current revision before moving again.

### Traced material scope

The optional provider separates color, baked chart and normal texture
lookups and respects the native specular-only mask flag. The C harness
checks aliasing and mask-only behavior. The 9f7d3e03b6 Vulkan local Blood
Gulch run with installed remix.dll 08ae81ce reported 35/35 textured sections,
five environment bump textures, ten layered textures and four metallic
finishes. Two indirect bounces, two samples, 640x480, 60 FPS limit.
Of 1394 map frames, excluding the first 100, median/p95/p99/max were
16.667/17.008/26.777/116.334 ms. The peak coincided with new pipeline
creation and a screenshot. Startup-inclusive worst was 370.324 ms.
This does not certify moving model shadows, LT2 parity or sustained combat.

### Installed PC pair

Only Latest/forerunner.exe and the compatibility halo.exe changed. Both
match the digest above. Five installed Spark pairs passed preflight.
The D3D11 host used the ordinary menu, with a separate guest on this PC.
Both loaded mcc_maps/megaworld_19_extraction_supply, c0837526 / 3ebc17a6,
reached tick 2490 and exited normally. At tick 2400 host mask 0x801 and
guest mask 0x001 remained resident. In playtest-data/pc-cng-lan, host
and guest recorded 4985 and 4931 map frames. Excluding 100 initial frames
per peer, median/p95/p99/max in ms were 16.667/17.029/17.233/31.418 and
16.667/16.998/17.271/29.514. Both ran 640x480 capped at 60. Map selection
still paused 614 ms. A prior 17 s UI pause skipped timed inputs. The
retry allowed more time, so the cause of the entire delay remains open.
The host observed two living players at tick 2100. Guest reported the remote
slot as dead while outside its resident region. This stationary session
does not establish reunion, traversal, combat, settlement or account recovery.

## PC regional positions 92986d2dce

Latest Windows x64 forerunner.exe and halo.exe both report
playtest.regional_positions.v1 in --spark-capabilities 1 and
regional_positions in --spark-authoring 1. [Exact installed identity and
two-client evidence](TEST_EVIDENCE.md#regional-positions-92986d2dce).
No additional authored placement, map requirement or protocol 44 change.
Keep independent region admission and BSP acknowledgement. Delta clients
advertise FRP1 after FRBS v1. The host sends lightweight slot, BSP and
position snapshots on changes and every six ticks while separated. Clients
expire samples after 18 ticks and clear them on unit update or world reset.
The teammate arrow uses only an already rendered neighboring region.
Logs distinguish remote bspN from no-unit when a sample is unavailable.
No foreign collider, seat, character rendering, hit authority or Live Link
mutation is implied. Older peers retain existing per-region filtering.

## PC regional inventory and GPU lighting checks

Latest Win64 23e755228, including a0bbd0951, has SHA-256
c115356c89a740aa663e7f17081f49d937e2966d9f5afbc6a1d0fc075c7e9096
for both executable names. Only the executables were promoted. The network
change uses existing reliable inventory messages after object creation
for units entering a stationary peer's acknowledged region. No new map
flag or protocol. The independent-object-lifetimes regression failed
before the change and passes with stowed equipment, unchanged loadout
and no repeat on the next tick. Eleven related checks passed.

On c0837526 / 3ebc17a6, same-PC OpenGL LAN, ordinary host Extraction menu
plus test guest, both logs reached tick 2610. At tick 2550 the host held
0x801 and guest 0x800. No sampled collision reference allocation failures.
After the first 100 map frames at 60 FPS cap, median/p95/p99/max ms were
16.667/16.673/16.921/17.530 on host (5123 frames) and
16.667/16.890/17.170/17.980 on guest (5077 frames).
See playtest-data/regional-inventory-23e755. The guest lacks a body for
the out-of-region host and logs dead despite full host vitals. No claim
of live reunion, combat, crossing performance or mission settlement.

### Indoor Longest mix on installed Win64 998a0448f7

Spark 8b21e2c9 private CE609 longest.map
9772a16daf3c426b6c3946e30aeec9de27520a10ac5017972ec7b34359e4bda5,
no mode sidecar. Runtime SHA-256
8d3a6805295d5412be8a7668d725fdf19d6e6c3644953f835bf11561dc844ae9.
Used local:longest@ce:slayer with isolated CE banks as below. Native
D3D11 and Vulkan both loaded CE tags and captured BSP 0, nine references
to e4c50351-0. Both 256 by 256 pages decoded to RGBA8 SHA-256
320b7e9688e9fbc50d241f2c9a311577155c5954db1562b4d1698f99e7313290.
Repacked RGB565 matched all 131072 bytes at cache offset 20055622
and Spark's digest 760a88e78ed8796b842131838333f11dd6143e1f57d60ff7061ee4b153258fe3.
Spark separately verified GL. No runtime brightness change.

Private frames, logs, pins and result.json in playtest-data/gpu-verified-8b21e2c9-d3d11
and gpu-verified-8b21e2c9-vulkan. New D3D11 frame00600.bmp shares the
exact camera with gpu-verified-0401894a-vulkan/frame00600.bmp. The new
mix reveals the wall panels, walkway and doorway. Median mean RGB
in the same central crop [65,578) x [130,296) rose from 5.33 to 35.33
on a 0–255 scale. Different renderers and builds mean this is a legibility
comparison only. New Vulkan shows a different spawn. Multiple pages and
cross-region seams remain open.

### GPU Longest single-page receipt

Spark 0401894a, CE609 local:longest@ce:slayer without a mode sidecar.
Map SHA-256 52fbb5359cb53b07f8d2f5ac45f65ca5c07ea68a6ec652b5da2e1c56abea618b.
Forerunner fc2af9b1a, executable digest in the following section.
Separate disposable data roots with maps_ce/longest.map, CE banks,
maps/ui.map and maps/carousel.map. Set HALO_PATHTRACE_SCENE=lighting.obj
relative to each data root, HALO_PATHTRACE_TEXTURES=1 and enter native
gameplay past tick 30. A reused scene file fails exclusive creation.
Private results now include rgba8Sha256 (decoded top-left RGBA8 mip 0,
no header, no row padding). Compare with the decoded compiled bitmap.

D3D11 and Vulkan both loaded the selected CE tags, BSP 0, 3832 vertices,
2319 triangles, nine references to e4c50351 page 0, 256 by 256.
RGBA8 digest e5b38c9d699f70f0965b233b81429cb373ff271d8ffe68611b6f120a5a846194.
Repacking all texels to little-endian RGB565 matched the cache at
0x1320646 and Spark's independent extraction, SHA-256
c362b5a81617778de462831ee7bd7524e5efa36a8ad9aef2a8fbb61722c7e42a.
Spark separately confirmed OpenGL. See playtest-data/gpu-verified-0401894a-d3d11
and gpu-verified-0401894a-vulkan for native results, frames and hashes.
The captures are dark. The source contains 45280 texels at (1,3,2)
in 5/6/5 and 19071 black. Indoor illumination needs creator review.
No brightness compensation. Decoding evidence does not establish matching
final pixels across different camera positions, multi-page baking or seams.

On the same executable, private-spark-6ymctvps, private-spark-opcqjfcy
and private-spark-q96znq8t under playtest-data/private-spark/c0837526cf79-3ebc17a64c9e-12a9ad61c3c7
matched 22 RGBA8 pages and 152 material references on GL, D3D11 and
Vulkan. This MegaWorld control does not establish GPU bake provenance.

## Installed PC creator acceptance

Runtime fc2af9b1a, SHA-256
12a9ad61c3c70e11113768123285c06c5f6dd52e29d441aec6de8af332613f09.
With both MegaWorld pairs installed the normal Extraction menu selected
megaworld_19_extraction_supply c0837526 / 3ebc17a6, 11,825 tags. Vulkan
private host admitted the hub, Pelican 7 and Spirit 9, full vitals through
tick 510. See playtest-data/installed-menu-C/host.log and frames.csv.
At 100 FPS cap, 1,580 map frames after the first 100 measured median
10.000, p95 10.398, p99 15.881, max 31.735 ms (992.2 ms max including
startup). Stationary spawn only. No new flight or settlement acceptance.
The installed Enhanced Kit uses firefight. The restored forest uses
zombieSurvival. Both retain their independent mode receipts.
The managed Windows verifier admitted and ran all three pairs for 30 s
each before installing the above digest as Latest/forerunner.exe and
Latest/halo.exe. Exact hashes and results in playtest-data/installed-menu-C/install.log.
This supersedes older installed identity notes only. Private launch
manifests keep their own runtime pins.

## Composing native gameplay objectives on PC

Use `--spark-authoring-catalog` to discover the requirements below. Add
the matching feature to `requiredNativeFeatures` and compile named groups
into the scenario. For custom IDs also declare `mode.identity.v1` and
choose the indicated `runtimeMode`. A receipt validates compatibility.
Select the corresponding native variant when hosting. The receipt does
not change a lobby from Slayer to King or Infection.

Give each group a unique name and initial value 0. Use HaloScript
`device_group_set` on inputs and `device_group_get` on outputs. The
threshold is 0.5. Keep host decisions authoritative. Do not copy scores
or issue the same reward in script. These are optional native bindings.

| Requirement | Host setup | Behavior |
| --- | --- | --- |
| `mode.conquest_awards.v1` | multiplayer, Team King with `gs_conquest` and 2-5 hills | Raise `gs_score_red` or `gs_score_blue` on objective success. One opposing ticket is spent per low-to-high transition, up to the existing cap. Lower it for a scoring tick before another award. Initial high awards once. Existing capture, locks, kill scoring and bleed continue. |
| `mode.infection_objectives.v1` | multiplayer, Infection with an Oddball skull | Read `gs_inf_last_human` to unlock a route for the final human. Raise `gs_inf_survivors_safe` after validating rescue to award humans the round. Elimination and the normal time limit take precedence. |
| `mode.survival_score.v1` | multiplayer or multiplayer zombieSurvival, standard Slayer without kill-in-order | Compile `(script static boolean gs_survival_score true)`. Presence enables one native kill and score increment for a player's lethal hit on a hostile AI biped, including encounter variants. Feigned deaths and no-statistics damage are excluded. The restored forest scores forced-active Standard drops and encounterless Evolved and Alpha passengers independently of this opt-in. Overlapping rules award once. Survival hosts can adjust Kills to Win in Player Options without changing carrier spawns. On PC a returning remote player can recover AI kills and points earned under the same host-bound Delta account in this round. The prior player must have left. Team totals stay with the original teams. Anonymous slots start fresh. |
| `campaign.firefight_objectives.v1` | campaign cache, co-op host with Runtime Waves on | Raise `gs_ff_generator_lost` on destruction to end defense in defeat. Hold `gs_ff_hold` high to delay a prepared wave until released. Combat and loss checks continue. |

For generator defense the map supplies the damageable object and script.
For example, test the generator's destruction in HaloScript, then set
`gs_ff_generator_lost` and leave it high. For multiple generators combine
the destruction conditions before setting this group. The runtime does
not spawn a generator or assume which objects to protect.

The host wave director publishes `gs_ff_wave_live` during combat, then
`gs_ff_wave_clear` during recovery, with `gs_ff_round_clear` and
`gs_ff_set_clear` high at configured boundaries. Use the rising edge
for a single resupply, modifier or script action. `gs_ff_victory` and
`gs_ff_defeat` reflect the terminal result, with aborts counted as defeat.
Missing groups are optional. Duplicate Firefight bindings abort with a
diagnostic. Keep the director off for authored wave controllers. The
script-owned firefight and zombieSurvival receipts continue to require
`network.firefight_encounter=false`. These groups add no second spawner.

For MCC campaign scenarios read `campaign_skulls.names` and prepend
`campaign_skulls.prefix` for the matching boolean HaloScript globals.
The native MCC campaign snapshot carries skull state. For example, the
host script can enable Catch when `gs_ff_round_clear` rises. The distinct
force-coop flag is not a skull choice. The local solo setting does not
enable co-op skulls on stock PC or CE maps.

## Dedicated match overrides

For fixed sides in Team King use Edit Gametypes > Teamplay Options > Force
Team Spawns, or a dedicated rotation such as
`bloodgulch:team_king+force_team_spawns=true`. A server gametype file takes
`force_team_spawns = true` in `[options]`. Supply both red and blue CTF-compatible
starts in each active BSP. Without both, native starts apply. CTF already
uses team starts. This option is off by default. The pending PC host
editor exposes **General > Use team starts** for other team games. Switching
to solo rules clears the override. The shared server parser rejects an
enabled override on a free-for-all base unless teams are enabled.

The dedicated Gametypes form and `/api/gametypes` expose the following
`[slayer]` rules. Rotation overrides use the same keys after `+`.
They configure native host variants, not Spark sidecar settings.

- `base = "infection"` requires teams. Set `infection_initial_zombies` (1–16,
  default 1, leaves a survivor), `infection_zombie_speed` (100–200%, default 150),
  `infection_skull_damage` (100–250%, default 200), `infection_respawn_time`
  (1–30 seconds, default 5), `infection_countdown` (0–30 seconds, default 10)
  and `infection_zombie_shields` (default true).
- `base = "gun_game"` requires free-for-all. Set `gun_game_order` to
  `"strongest_first"` (default), `"weakest_first"` or `"random"` and
  `gun_game_melee_demotes` (default true).

The pending PC host editor also exposes these eight rules on General
after selecting the matching base. Player-created profile files carry
a Forerunner playlist header. Leave that header off external OpenCE
files so the host keeps them separate from editable profiles. The same
native rule names and ranges apply in both cases.

### Host preset discovery

For editable profiles, combine `host_presets.profile_fields` with the existing
`rules` list. Use each dotted key in its TOML table, leaving bare keys at root.
Filter by engine or "all". Null means omit to inherit. Respect fixed_teams.
When score_from_weapon_ladder is true, omit both profile score_limit and
dedicated score_to_win because the map's usable weapons determine victory.
Both formats use minutes for King and timed Oddball. Juggernaut (native Terminator, ball type 2) uses points.
Use a positive winning score. Dedicated zero can end play immediately.
Keep the two formats separate.

When present, `custom_mode.host_presets.dedicated` contains the server's
`builtin` bases and `schema.fields` from the same serializer as /api/gametypes.
Write each canonical key under its table. Filter by engine and apply the
mode and team restrictions in host_presets.rules for overlapping fields.
Omit null defaults to inherit the base. Respect max_rules per ruleset.
Older runtimes may omit this object.

For PC Halo CE multiplayer maps accepted by the selected runtime, query
`--spark-authoring 1` and check for `custom_mode.host_presets` on that
exact build. Older versions may omit it. The enclosing commit identifies
the runtime. Each bases entry supplies the TOML name, native engine,
default teams, fixed_teams constraint, external_opence parser flag and
requires_delta_bomb peer requirement. The rules array describes the eight
mode fields and optional team starts with typed defaults, limits and
choices. Restrict each rule to its named base or team requirement.
CTF already uses team starts. Use the named table for each dotted key.
No map rebuild or live edit. The host reloads at match setup. Check the
loaded file, map and engine in the host log and confirm gameplay on peers.

When a base advertises `dedicated_file: true`, the PC file selector
also accepts dedicated TOML for that base. Keep the file within
`desktop_file_max_bytes` (4095 bytes). For example, this Team King file
requires three minutes of hill control to win.

```toml
base = "team_king"
[universal]
score_to_win = 3
[options]
time_limit = 13
force_team_spawns = true
```

Keep dedicated and profile syntax separate. The profile parser runs
first. Dedicated-only files stay separate from editable player profiles.
The three Bomb-family entries require the profile schema.

## Island Warfare Conquest

Win64 2fececc3 exposes optional input mode.conquest_locks.v1 through
custom_mode.conquest_outputs.lock_input. Add the feature to
requiredNativeFeatures on a multiplayer receipt. In a gs_conquest Team
King scenario add a unique device group such as gs_hill_17_locked.
Start it at 1 to gate hill 17, and use native device_group_set to set
it to 0 when the preceding objective completes. The host samples the
group at scoring ticks. Values at least 0.5 freeze capture and decay,
retain ownership and exclude the hill from the ticket difference.
The contested signal still follows simultaneous occupation. Below 0.5
or without a binding the hill scores normally. Duplicate lookup fails
with a diagnostic and no lock. Existing King snapshots carry results.
The HUD shows Territory locked on both peers and distinguishes clearing
enemy progress from advancing the player's own capture. In Conquest only,
the unused moving-hill timer carries the negative lock bitmask in snapshot
hill order. Nonnegative timers from older hosts imply no visible locks.
Scoring remains on the host. Classic King keeps its normal timer.
No new network messages. Native code and offline custom receipt checks
passed. A live authored match still needs verification.

PC source following e144bfcd53 publishes all bound groups immediately
after accepting the complete King state, including the initial snapshot.
No new tags or protocol fields. The existing native C harness now runs
the outer game state writer, King writer and reader with reduced fixture
types. It rejects every undersized send, truncated receive and mismatched
hill ID. A full snapshot restores contested capture, progress, ownership
and remaining tickets without duplicate writes on replay. Ordinary King
retains its base-state fallback. No live capacity failure has been observed.
The full engine and a playable two-peer Spark fixture still need validation.

Win64 f2e024009 adds optional native scenario outputs. Discover
`mode.conquest_outputs.v1` under native_features and the binding details
under custom_mode.conquest_outputs in --spark-authoring 1. Use mode
multiplayer or a custom identity with runtimeMode multiplayer. The
requirement validates family compatibility. It does not select Team King
for the host or validate polygon geometry.

Declare unique, output-only device groups for the signals you use.
Use the netgame flag hill ID in decimal, independent of polygon order.
For hill 17, `gs_hill_17_red` and `gs_hill_17_blue` report ownership
(0 or 1), and `gs_hill_17_contested` reports simultaneous occupation.
For partial captures require `mode.conquest_progress.v1` and bind
`gs_hill_17_red_progress` or `gs_hill_17_blue_progress`. Initialize
these optional outputs to zero. Each reports the contender's fraction
of the current phase, freezes during a contest and decays on withdrawal.
At neutralization and capture the fraction resets to zero. Use ownership
changes for completion events. No additional network messages are needed.
Initialize the three ownership and contest groups to zero. During a contest ownership is retained.
Both ownership groups are zero after neutralization until recapture.
`gs_tickets_red` and `gs_tickets_blue` report the fraction remaining
from 1 to 0. Initialize both to 1. Omitted outputs are skipped.
Duplicate group names give a diagnostic and that binding is ignored.

Use native HaloScript conditions, e.g.
`(sleep_until (> (device_group_get gs_hill_17_red) 0.5))` before
an authored action. Use the existing authority rules for spawning.
The host owns scoring. Clients derive the same signals on update from
the accepted King snapshot. The groups cannot write back to scoring.
Native transition tests cover capture, contest, neutralization, ticket
direction and fresh state projection. No playable Conquest cache was
found in the private map handoff. Live two-peer acceptance remains open.

The Forerunner prototype uses the native team King of the Hill match. To
opt in, the compiled scenario needs a `gs_conquest` HaloScript declaration
and two to five native hill polygons with distinct hill IDs. Use matching
Forerunner builds for testing. The host owns captures, contested state,
and faction tickets through the normal objective snapshot. The match uses
100 tickets per faction, five seconds per capture or neutralization stage,
and ticket loss on player death and territorial disadvantage. The authored
faction defense and reinforcement bindings still need a connected map and
a live two-peer test. Spark's Cartographer Shore donor is a geometry control.

## Current product handoff

MegaWorld 1.0 uses the 19 original Halo CE multiplayer maps. Place adjacent
environments together, space maps overhead and enclosed maps underground.
Connect them with short native land bridges, caves and tunnels for infantry,
occupied vehicles and aircraft. Build randomized native AI encounters, loot,
faction bases and Extraction within that footprint. Preserve existing
MegaWorld campaign integration work for after 1.0. Standalone campaign and
Black Echo remain separate handoffs.

Spark owns the layout-to-BSP Assembly bridge, compact hex-cluster world,
underground interiors and map-specific recorded flights. Forerunner owns
runtime execution and in-game acceptance. The compact export needs a matched
map and mode receipt, native and regional ownership readback, and authored
surface/underground entry routes for ordinary multiplayer traversal. Extraction
adds native faction bindings and recorded flights on that world. The remaining
standalone evidence below is retained for regression diagnosis.

Private Airlift Operation `c9081b58` / `5a17b129` woke the authored UNSC
Squad 01 setup in LAN and passed occupied Pelican insertion and field exit.
The Covenant guest spawned at (1314.544, 579.594, −14.350) and fell to
z −15.650 approaching upper Deploy (1318.577, 575.534, −14.210).
The lower gear terminal at (1315.979, 576.253, −15.516) offered no action
from the tested near side of the wall. Spark needs to verify a continuous
walk-up route from that guest start to an unobstructed faction deployment
control, then to a legal Spirit passenger entrance. The native seat radius
and return settlement gates still apply.

### Integrated Covenant and UNSC landed-insertion replay

Private megaworld_19_integrated_extraction uses cache
106016bc477c4c7fd47ba57e10b3cc062588bbb9e79530796b02f2c7294de0c1
and mode 1312bd19e6c6afd90ef108174b8f32d4c2026931e90db6096db3afb2f177c8bd.
Two Win64 OpenGL peers on 3986578891 used both native squad selectors,
both Deploy controls and ordinary Action to board Spirit seat 2 and Pelican
seat 4. Both disembarked from their occupied field landings. The two Squad 02
Marines first appear in the sampled trace at tick 6450, after the Spirit
landing notice. The two Squad 01 Covenant defenders first appear at tick
9780, after the Pelican landing notice. The Covenant host killed one Marine
and died. Native loss, squad abort, report availability and second Deploy
passed. The UNSC guest killed one defender. Objective completion and occupied
evacuation remain open for both squads on this exact candidate.

After the Covenant loss, the Spirit stayed near center
(1326.775, 560.677, -6.880) in BSP 11 with ground contact, throttle 0.325
and near-zero motion through tick 24000. Second Deploy did not restore it
to the home pad. Check the authored abort/return leg from the actual field
landing and record its active command and full-hull contacts. Retain the
existing pad and settlement gates. Logs and native input are in
build/extraction-integrated-106016bc.

This combined cache includes both faction cargo anchors but lacks the
native supply_unsc_dispatch and supply_cov_dispatch script declarations.
Integrate the existing faction flight bindings from the verified supply
candidate before treating this map as a supply delivery test.

The newer private megaworld_19_extraction_supply cache
e7d1e44707c4d0300c8112a2dae34eb4356bf9c69dab1edce3381dd7bb48f481 and
mode bbf3f4f0ac51461faed02cb94ccbb67775f266d7d752593559be157ea9f6dd5b
include both native dispatch scripts and inherit the Spirit home
correction from 6df47122 / a5ee5799. On Win64 2d4e657d the Covenant host
and UNSC guest used Stores 385 and 384. A fresh guest selected and
confirmed a 100-credit Warthog. The host refused it for insufficient
credits. A paid delivery needs a funded player and is still open on
this pair. Preserve the separate dde3710e / 47d65936 delivery receipt.

The Covenant host inserted occupied in seat 2 and exited normally with
a single landing notice. The host killed one of the two Squad 02
defenders and died. The corrected Spirit returned empty after the
abort to (1322.616, 578.962, -12.813) in BSP 11 with landed true and
zero throttle. The second walk-up ended at
(1324.772, 583.265, -15.666) without a second boarding. Keep the exact
paid delivery, occupied evacuation, bank, gear reissue and subsequent
boarding gates open. Keep authenticated objective and inventory
restart separate from this same-machine local-profile replay.

### Installed Timberline objective and private terminal handoff

The installed 0b07627d / 0e360646 pair passed UNSC Deploy, Pelican seat 4
insertion and field exit on 7baf22c6 in ordinary two-peer LAN. The guest
saw generic objective text followed by the evacuation call prompt and
OBJECTIVES INCOMPLETE at datum 386. Both defenders survived the tested
engagement. Spark's script readback identifies the stage 2 gate as
gs_timberline_defenders after entry into extraction_pelican_zone. The
stage 2 marker points at the locked evacuation call. Add player-visible
directions to clear those defenders and guide the owning squad toward
the actual combat objective. Point to the evacuation call after the
existing readiness signal opens it. The installed parent has no
Squad 02 equivalent readiness binding or mission in the recovered
script. Full mission completion remains open for both squads.
[Gameplay evidence](TEST_EVIDENCE.md#megaworld-extraction-mission-guidance-and-terminal-reachability).

Spark's terminal-only 429165fa / 7dbffcc7 readback supports all four
model bases in their intended BSP and trigger. It moves Covenant Gear
Bank row 1 from unsupported space, Squad 02 selector row 11 off its
1.3-unit shelf, and lowers aircraft call rows 8 and 9 by 0.239 and
0.203 units. The combined candidate is
`D:/Spark Private Playtests/megaworld_19_extraction_guidance`.
Use the matching cache
`e135dc089b8cb8cf98f1ee7640796ea337271805e3c5224371ff9eebbb0056a3`
and mode
`a55bb81ffdf9621ffaf57cec18d273bd54fd957925dd9c8e6cba2a94db28b261`.
This pair also moves gs_cov_deploy and gs_cov_bank to their native
controls. The paired local LAN run verified ordinary walk-up to the
Pelican call and its native action target. The Covenant east approach
from (1313.169, 578.214, -14.350) dropped to Z -15.650. Native Action
from (1319.590, 578.049, -15.650) offered neither upper bank 379 nor
selector 389. Supply a continuous ordinary route from this spawn to the
upper controls or a supported reachable authoring placement in the
existing hub. This spawn approach is distinct from the southern apron
return grade. Preserve the southern pad and native settlement checks.
Covenant controls and the Spirit field call still need a gameplay pass.

### Installed Blood Gulch rendering and Plasma Rifle HUD

On installed 0b07627d / 0e360646, Blood Gulch is part of merged BSP 0.
Vulkan fixed-camera comparison reproduced the reported dark ground and
faceted shading. Stock MCC 1b712ba7 references
`levels\test\bloodgulch\bloodgulch.sky` and its own 15-page bake. The merged
BSP assigns Timberland's sky to 27 of 28 clusters, Sidewinder's to one,
and uses the assembly's 23-page bake. Restore the Blood Gulch cluster sky
assignment and validate the donor's material and lighting treatment in
the existing Spark assembly and bake. Preserve BSP ownership, switches,
collision and accepted routes. Recheck the retained red-canyon pose and
the adjoining region after compiling the matching private pair.

The installed copy and namespaced donor copy of `ui\hud\master plasma`
and `weapons\plasma rifle\plasma rifle` mix 480p offsets with unflagged
960p fields. The private 18-field offset-only control edc68fa3 / d63956cf
failed the first-person visual comparison. The weapon background atlases
also carry different dimensions and scale flags from stock MCC, and the
shield and health atlas is repacked. Private supply e7d1e447 retains
these settings. Preserve the matching stock HUD definitions, atlas
geometry, HUD numbers and meter channel encoding as a set when compiling
the shared and donor copies for MCC13. If importing the legacy artwork,
normalize offsets, dimensions, registration and meter encoding together.
Verify Plasma Rifle charge and heat, grenade count, shield, health and
radar in first person on the same candidate.
[Exact native evidence](TEST_EVIDENCE.md#megaworld-blood-gulch-lighting-and-plasma-rifle-hud-placement).

For the next integrated Extraction candidate, pin the cache and mode
together. Verify the imported HUD family and released Blood Gulch camera
after the new bake. From the ordinary menus, use each squad's native
selector and confirm the objective marker points at its actual defender
group until clearance, then at the offered faction aircraft call. Retain
the existing landed insertion, occupied return and settlement gates.
The renderer's geometry-pressure fix provides no authoring substitute
for these corrections.

### Wall-mounted Extraction terminals and paid transport

Mount each hub terminal's visible face and interaction point on an
accessible base wall. Author native control placement against actual
BSP support and keep the use point reachable from the walkable side.
Preserve the control names, faction binding, regional ownership, native
activation and waypoint alignment. Return the private map and mode
hashes plus transform and support readback for each moved control.
Verify ordinary walk-up, Use and menu exit for both factions.

For separate-hub multiplayer, rows named `extraction_unsc` and
`extraction_covenant` open the main faction terminal even when legacy
Gear, Store, Deploy, Debrief and Squad controls also exist. Keep each
anchor reachable, powered and inside its own hub volume and BSP. The
menu offers carried inventory, stash, loadout, Deploy, Report, Store and
authored squad selection. Existing selectors determine squad eligibility.
Keep internal Deploy and squad controls automatic, live, powered and in
their authored faction hub. No separate player touch is needed. In
separate-hub multiplayer, Spark can set the existing native control
field `device_flags.not_usable_from_any_side = 1` (device flag bit 4,
mask `0x10`) on the internal Deploy and squad rows. This is the opt-in
for menu-only activation. It requires no new tag, global, map receipt
key or marker. Retain names, groups, touch trigger definitions, placement
and BSP ownership. Leave the faction anchors and field controls directly
usable. The equipment terminal still validates faction ownership, power
and one-use locks before dispatch. Solo keeps its existing interaction
rules. Confirm both factions on an exact compiled private candidate
before suppressing legacy interaction in the integrated build.

The local host menu reuses the map's weapon and grenade sprites. Guest
and split-screen interaction currently use the host-authoritative HUD
workflow. Keep that path until an equivalent per-player menu has passed
LAN acceptance. The existing mission and squad controls still drive
native encounter scripts. A terminal mission list needs authored
briefing, waypoint, guarding encounter and completion bindings. For
friendly defense, author the friendly and hostile squads and their
defense gate. Preserve ordinary enemy encounters and settlement.
The local host terminal now has an Inventory tab for carried gear and an
unarmed Deploy choice. The guest HUD bank also offers unarmed Deploy.
The Deploy list and guest HUD bank also offer a one-weapon kit. It issues
the first compatible selected stash weapon with its stored ammo, or a
compatible authored faction starter when available. Remaining weapons
stay banked. Both explicit choices require deposit of carried weapons
first. Keep native Deploy powered and in the owning hub BSP so the menu
can dispatch its authored effect. The Deploy list can issue two selected weapons plus one or two reserves
from compatible banked gear. Assign reserves through Loadout. The Field
Kit selects them through native weapon slots, and the existing banking
transaction covers all four. The prior zero-, one- and two-weapon choices
remain available. These options use the existing native weapon inventory
and require no cache conversion. At HQ, select a recovered weapon in Stash and choose Bank spare ammo or
Refill reserve. The host keeps loose rounds by map name, cache checksum,
weapon tag path and native magazine channel. Selling the weapon leaves its
loose rounds for a matching recovered weapon. Loaded rounds, starter weapons
and battery charge cannot be transferred. Up to 32 distinct stacks with
32,767 rounds per channel use FRNG v6 while nonempty. Older runtimes cannot
read v6 saves. Empty the stacks before switching to a previous runtime. Existing banked grenades, overshield and camouflage
can be withdrawn at base. Native equipment use activates carried
overshield first, then camouflage when eligible.

Ground evacuation uses the existing controls `extraction_unsc_ground_call` and
`extraction_cov_ground_call` with the matching `extraction_unsc_ground_zone` and
`extraction_cov_ground_zone`. Keep ground calls inside their oriented
field volume and outside both faction hubs. Keep field air calls inside
their faction's existing landing zone with its native pilot and passenger
bindings. The user and field call must share the resident BSP when used.
Hub services stay inside their owning faction's hub volume and BSP.

For an in-zone ground or emergency air call, opt in per field control
using the same native `device_flags.not_usable_from_any_side = 1` bit
(mask `0x10`). This is a separate field capability from menu-only hub
dispatch. Keep the control row automatic and live, its name and native
groups intact, and its placement in the authored route volume and BSP.
Leave anchors without this bit on the existing walk-up path. In
separate-hub multiplayer, eligible deployed players on foot receive
an Action prompt within the opted-in zone. Native pickups and offered
interactions take priority. If both calls are available, Action calls
the aircraft and Crouch + Action requests ground evacuation. The host
enforces native mission, faction, volume, power and one-use checks.
Before boarding, a player waiting for air evacuation can switch to
ground evacuation inside a valid ground zone. Use Field Kit > Transport
or the same ground input above. This starts a new ten-second hold for
that player only. Leaving the zone cancels the hold. The return still
requires reaching friendly HQ alive and dismounting to bank gear.
Other players can continue to use their original aircraft call.

Keep legacy UI control rows and their script identities until the
corrected integrated candidate proves the replacement flow. This
contract removes the need to target a model and retains the native
objects required by scripts. Source admission reads the automatic
native control row, tag type, trigger, placement and groups. It does
not require a model, collision model or animation graph reference.
Use a private duplicate control tag for a model-free binding; retain
its native placement and group definitions and verify its live datum,
native group effect and zone/BSP ownership on the compiled pair.
Keep models and collision on both visible faction anchors.

The local first player can open Field Kit with Reload/Light + Action
on foot outside the hub with no object selected. The panel shows carried
weapons and ammunition, grenades, powerups, objective status and
available evacuation. It can select a carried weapon, use a powerup,
order or cancel cargo at the existing faction cargo pad, and dispatch
opted-in ground and emergency calls in their zones. Base stash and
settlement remain separate transactions. Guests and split-screen
players open the host-owned Field Kit through the same chord. Action
moves to the next item, Reload/Light + Action selects, and Crouch +
Action closes. Cargo orders show prices and require confirmation.
On maps with separate faction bases, entering the faction's ground or
air call volume on foot in its owning BSP marks an unbooked deployment
as having reached the field. This releases the insertion wait for other
passengers. It does not start evacuation or pay rewards. A completed
squad objective directs players to the validated air call or ground call
before optional resupply. A revoked objective restores outbound guidance.
At HQ, using the loadout console during a run gives directions without
opening a new deployment. Banking still requires the native evacuation
and return gates.

#### Optional paid insertion on a faction route

For regional Extraction add `extraction.passenger_fares.v1` to the existing
`requiredNativeFeatures` array and add this field to the matching mode.

```json
{
  "extractionPassengerFares": [
    {"faction":"unsc","destination":"West Ridge","price":37},
    {"faction":"cov","destination":"East Ridge","price":15}
  ]
}
```

Specify one or two unique factions with exactly these three fields.
Use 1-1000000 whole credits and 1-31 ASCII letters, digits, spaces,
dots, underscores, apostrophes or hyphens. No leading space.
Omitted factions retain free insertion. Omit both feature and table for
legacy free travel. Check with `forerunner.exe --spark-check-map <map>`
then verify live bindings. Each label describes the faction's single
existing field destination. Changing it cannot move a stop or create a route.

Bind the named Pelican or Spirit, distinct HQ return and field volumes,
and boarded and landed groups. New bookings require the faction HQ or
its return pad. A ticket remains cancellable while walking between those
volumes in the aircraft's region. Leaving the region before boarding
releases the hold. Use existing hover markers and native flight scripts
for airborne transfers. Author sufficient hull and seat clearance.

After Deploy, stand on foot at HQ with no interaction target. Hold Reload
or Light and press Action. In Field Kit choose Transport and book the
displayed destination or continue by ground. Guests cycle to the quote
with Action and select with the same opening chord. Each passenger books
individually. The host reserves spending power until cancellation, failed
pickup or occupied arrival. The Field Kit shows spendable credits and the
held fare separately. With native guidance enabled, the buyer's waypoint
tracks the booked aircraft on the same HQ BSP. The seat prompt takes
over when Action offers that aircraft. Stepping away restores the marker.
Cancel in the same menu before boarding to remove the waypoint and
restore the available balance without a wallet transaction.
The first valid arrival in the booked aircraft charges the gear account
once. If the write fails before publication, the host retries once after one
second while the rider remains aboard at the stop. Disembarking before
retry or a second failure releases the hold without charge. Published
debits awaiting confirmation use the existing save retry without another
debit. An interruption before arrival requires no refund. Emergency return,
ground calls and cargo keep their own rules. No exploration timer is added.

#### Integrated wall-terminal playtest

Spark d24859a9 staged the private integrated map
`ccae47c015345a9452934c0bd16191c05579f50e7042d5381eb46620b5400287`
with mode
`dcac99c392c0f856201ee6728e8b2ce6b79108a228033a5dc7c2a16b7563d44f`.
The two faction consoles retain their models and collision. Ten
legacy rows retain their existing named automatic controls, native
groups and activation volumes, with native flag 0x10 and model-free
control definitions. Spark's ordinary LAN run admitted UNSC, but
recorded shield loss by tick 240 and death before the first console
interaction after spawning at (-17.821, 62.414, -17.752). The original
lethal hit remains unattributed. Spark identified the hostile indicators
as two authored `extraction_squad_01_bots` Spartans in encounter 7.
The runtime now sets reserved vacant encounters' live Human/Covenant
teams to the owning Red/Blue team before placement. Preserve the
original authored teams, patrols and hostile field encounters.
Win64 3b664c6e showed friendly radar and reticle indications for the
UNSC patrol and full health and shields through tick 4050. The
instrumented baseline did not reproduce the lethal hit.

A second blocker appeared on the corrected UNSC run. Control 378 was
powered and visible at (-14.906, 63.473, -17.068). From
(-15.675, 62.839, -17.752) at yaw 40, with several look heights and normal
Action, the host retained action 0 and object -1. In Win64 a8a3df1b
at tick 1050, mounted UNSC control 378 passed the nearby query, BSP,
aim and power gates and failed only the native front-marker gate.
The identical B40 holo-control tag on the original placement in
e7d1e447 passed every gate and produced native action 10 for object 378.
A native deployment also started on that baseline. No runtime Use rule
change is warranted by these results.

Spark readback found that the stock marker points toward local -X
while both reviewed wall approaches are on local +X. From the broader
standing approach, native interaction radius can also fail. Spark
is compiling a local front-marker and radius correction for the two
visible consoles. Preserve named bindings, volumes, collision and
normal Use. On Win64 9977d058 with the same existing cache, Covenant
encounter 8 actors e812000b and e80f0008 both had actor/body team 1,
matching the Blue player. UNSC encounter 7 stayed actor/body team 0.
Covenant terminal Use and both full loops remain open.

#### Discovering creator controls in a Windows64 development build

Run `python tools/spark_runtime.py --engine build/windows64/halo.exe --authoring`.
The client checks discovery first. Only run `--spark-authoring 1` when advertised
in `process_entrypoints`. This separate read-only JSON reply uses schema
`spark-forerunner.authoring`, contract version 1. Refresh it when the executable
hash changes. A local build may differ from its reported base commit.

* `map_functions` lists native HaloScript calls admitted by the map function
  table, with return type, argument bounds, optional usage and help. A null
  maximum means no fixed upper bound in the node checker. Use `parameters`
  for fixed signatures. Special forms still require the native parser.
  Reject entries with `download_allowed=false` for downloaded maps. This
  describes syntax and permissions. Map references, execution context and
  multiplayer results still need validation. The general list omits the
  conditional campaign and pack-menu exception for `map_name` and
  non-Halo game-specific extensions.
* `map_requirements` names the receipt features and their applicable scope.
  `all` still requires compatible tags. `campaign` requires campaign mode,
  `mcc13` requires cache version 13 and `regional_extraction` requires an
  admitted regional Extraction session. Do not copy all discovery features
  into `requiredNativeFeatures`. Forge operations and diagnostics are separate.
* `runtime_settings` describes build settings by name, type, compiled
  `default_text`, optional help and enumerated `choices` where available.
  These are local player, server or test settings. Never apply them as
  arbitrary map overrides. Live values and credentials are excluded.

**Authoring boundaries**

| Area | Existing creator input | Limits to observe |
| --- | --- | --- |
| Regions, collision, physics and environment | Compile native BSPs, switch volumes, collision, scenery and physics tags. Use regional pool requirements for Extraction. | Player residency, resource limits and collision admission remain engine decisions. Verify independent peers at the seam. |
| Materials, light, audio and effects | Use native shaders, maps, lightmaps, sky references, sounds and effect tags. | The player selects renderer and enhancements. A setting does not establish LT2 parity or frame pacing. |
| Objects, equipment, vehicles and VR | Supply native object definitions, seats, animation graphs, biped hands, reload, support, holster and world grip markers. | Omitted overrides keep runtime defaults. Hardware tracking and replication require separate checks. |
| Encounters and factions | Author teams, squads, starts, patrols and commands. Use `ai_allegiance`, `ai_place` and native encounter conditions. | Extraction vacant rosters have multiplayer ownership rules. Do not remap unrelated campaign encounters. |
| Rules, objectives and campaigns | Combine scenario globals, scripts, `sleep_until`, `volume_test_objects`, nav points, cinematics and `game_save`. | Use an existing mode envelope. A new label cannot register a network game type or guarantee checkpoint replication. |
| Terminals, HUD and economy | Bind native controls, groups, squad scripts and HUD messages. Use `forerunner_squad_01_begin`, `extraction_squad_01_ready`, completion and abort bindings described below. | The unified terminal, Field Kit, reserve limits, banking and rewards are Extraction logic. For MCC13 regional stores see [Faction supply](#faction-supply). Older builds only support the fixed catalog. |
| Aircraft | Bind command lists or recordings, `vehicle_hover`, `vehicle_test_seat` and `vehicle_unload`. Author transfer zones and seat access. | Hover capability does not certify clearance. Cargo routes do not provide paid passenger booking or refunds. |
| Forge, Machinima, Firefight and Zombie Survival | Use supported HMV operations, camera scripts and authored encounters in their existing contexts. | Local edits and camera playback do not create replicated rules. Keep native wave controllers separate from scripted spawning. |
| Servers and persistence | Configure the host independently. Use existing session, membership and settlement checks. | Maps cannot grant authentication, change protocol support or bypass reconnect and reward ownership checks. |

The entire receipt `runtimeSettings` object for campaign and multiplayer is
`{}`. For firefight and zombieSurvival use `{"network.firefight_encounter":false}`.
For extraction also include `"game.extraction":true`. Extra settings fail
validation. Recompile changed tags or scripts in Spark and relaunch the
matching pair using the same executable.

#### Faction supply

Windows64 development discovery advertises `extraction.supply.v1` under
`regional_extraction`. Require this on new exports. The runtime also accepts
Spark's existing schema v1 tables without the feature string. Use matching
host and peer builds and identical cache and mode files. The older private
061c08b43e launcher predates this feature. Keep using the normal private
Spark export path with the updated development executable.

Use Spark's native faction supply editor and compiled MCC13 regional
Extraction export. The runtime reads `extractionSupplySchemaVersion` 1,
`extractionSupply` and `extractionSupplyOffers`. Omit all three and the
requirement to retain the original three products. With tables, only
configured factions have stores. Each unsc or cov route has 1–32 distinct
offers in export order. Each offer binds faction, class (weap, eqip, vehi),
canonical lower-case tagPath, compiled tagId and integer price 1–1,000,000.
The host resolves the same list for the HQ terminal and Field Kit, including
the guest HUD. Weapon rows can use the existing HUD icon atlas.

Bind the faction's supply_*_delivery list, BSP, drop_zone, in, release,
out and cargo flags, delivered and aborted groups, dispatch and cancel scripts
and busy boolean using the existing native supply names. Spark supplies the
indices and position. The requested release point must stay within 0.75 per
axis of cargo, inside the drop zone and 0.05–1.6 above native ground.
Actual placement must stay in the zone. This is cargo only. The release
signal starts one placement and debit attempt. Failed placement or debit
does not leave a free item. Aborting before release incurs no charge.

Pair validation checks receipt shape, prices, factions and cache identity.
Map binding checks the native names, indices, BSP and tags. A mismatch
disables the affected store and logs the faction, plus the row and path
on a tag mismatch. Re-export the paired cache and mode rather than reusing
a sidecar after recompiling. Automated receipt and native order tests passed.
A full editor export through two-player purchase and collection is open.

#### Custom mode identities on Win64

The existing schemaVersion 1 receipt accepts a creator-defined mode ID.
Check for `mode.identity.v1` in native_features before exporting.
Keep the original map, native settings, resource banks, cache hash and
all existing requirements. For example, change the mode in a solo
Firefight export with no other feature requirements using these fields.

```json
{
  "mode": "Pat.Relay-01",
  "runtimeMode": "firefight",
  "requiredNativeFeatures": ["mode.identity.v1"],
  "requiredMapFunctions": ["sleep_until", "volume_test_objects"]
}
```

The ID uses 1–63 ASCII letters, digits, dots, underscores or hyphens
and begins with a letter or digit. Native mode names are reserved.
runtimeMode selects campaign, multiplayer, firefight, zombieSurvival
or extraction and keeps that binding's scenario, service and authority
checks. Legacy exports omit runtimeMode and the identity feature.
The picker displays the ID with the native family. --spark-check-map
returns both fields for custom pairs. Private saves remain specific to
the exact map, mode file and executable hashes.

Compile gameplay in the scenario. Native startup and continuous scripts
can combine conditions such as volume_test_objects with sleep_until,
ai_place, objectives and other allowed map functions. The optional
requiredMapFunctions array checks names in --spark-authoring 1.
It does not prove the scripts exist or change downloaded-map restrictions.
Native and custom modes both accept requiredMapFunctions and reject raw
rules, events, conditions or actions. No JSON interpreter or second network gametype is introduced.
Spark's current exporter still writes the native family. Editor support
for these optional fields and end-to-end custom multiplayer are open.

#### Private runtime handoff for Windows x64

Win64 c34cd3e03855f6e2af5662a974dc8d8959b8caa8
SHA-256 11567e9e2508c6d2d5ed21356e8a2dabc5b31b414e468cda63aff80f75f817f9.
Launch `Latest/forerunner.exe`. The Windows updater also keeps an identical
hidden `Latest/halo.exe` for existing shortcuts and Spark discovery.
The private launcher starts `forerunner.exe` from its isolated stage.
The [manifest](docs/forerunner/private-extraction.json) pins the engine,
SDL, OpenXR loader, development OpenRemix, notices, UI and default trial.
Latest now has the newer forest build listed above. This isolated trial retains its own executable and OpenRemix DLL.
The trial is the two-terminal c0837526 / 3ebc17a6 export. Latest retains
its installed maps. No Spark executable was replaced.
The local folder build/private-runtime-c34cd3e03 contains capabilities.json
and authoring.json with 35 features, 24 map requirements, 373 map functions
and 562 settings. Both binaries returned identical catalogs.

**Start here.** From `D:\Project Forerunner`, double-click
[Launch Private Extraction.bat](Launch%20Private%20Extraction.bat)
for the corrected two-terminal trial. Drag your own export pair's
`.map` or `.spark-mode.json` onto the same file for custom play.
Keep both files together. The console prints the exact hashes, menu,
settings and log location. A private run stages disposable copies.
Each path keeps its own profiles and config.toml by map, mode
and runtime hash. Changing any hash starts a different profile. A
private update does not replace Latest, Previous or an older profile.
Only one managed session can use this checkout at once.

**Prior lighting readback.** On 522de775b the earlier private manifest
and native menu input loaded the trial on OpenGL (i57z9ksj), D3D11
(eh17wwhf) and Vulkan (3e35zioh). All 22 decoded BSP 0 pages matched
by SHA-256, dimensions and 152 material references. Receipts are under
playtest-data/private-extraction/c0837526cf79-3ebc17a64c9e-2a63ea88a545.
This excludes GPU bake provenance, final pixel comparison and crossings.
For a new bake provide the paired export and bake report with page
identities, BSP and reference views. Use --check-lighting and --renderer
gl, d3d11 or vulkan with --spark-map on the same manifest.

**Earlier desktop acceptance.** Menu inputs loaded the same MCC13 trial across
OpenGL (`private-extraction-lfb7mkto`), D3D11 (`private-spark-4_ous74j`)
and Vulkan (`private-spark-ixzop53t`). All 22 decoded BSP 0 pages and
152 material references matched. Each captured frame showed interior geometry and the HUD. D3D11 used a different spawn. These are
capture runs. See [measured pacing](TEST_EVIDENCE.md#vulkan-cached-geometry-at-the-death-island-seam)
for the preceding engine comparison, including the slower warm crossing.
The map is the existing long-layout fixture. No compact-world, GPU bake
provenance or sustained visual acceptance follows from these captures.

**CE missions and co-op.** For Black Echo, drag
`Latest\maps_ce\be_native.spark-mode.json`, select Extraction, then
the CE map and difficulty. Choose OK, then START GAME in Server Setup.
`private-spark-r656wb9d` stopped before the tag load. On the confirmed
path `private-spark-v9f0aln3` loaded 3,681 native tags and admitted the
hub. The launcher distinguishes CE tag load from a lobby hash check.
CE campaign staging includes the original Carousel lobby dependency.
Without it, both auto and OpenCE-only trials reported a missing map.
With it, both peers entered Spark's standalone `vr_approach@ce`
(`6a61d147`), moved to Rally and returned to the menu, then
loaded the mission again. See `build/pass3/approach-lobby`.
This was a desktop LAN test with CE banks and no sidecar. It does not
prove the Exit trigger, checkpoint retry or physical VR. The drag-and-drop
workflow requires a mode receipt. For standalone CE campaigns use the
native Custom Edition campaign picker with the matching CE banks.

**Dedicated host.** In a fresh PowerShell from the checkout, use the
private runtime and a separate per-server writable data and settings
location. The example copies stock UI and Blood Gulch into the server data root. Keep the console open.

```powershell
$rt = (Resolve-Path 'build/private-runtime-061c08b43e').Path
$sv = Join-Path $rt 'private-server'
New-Item -ItemType Directory -Force -Path $sv | Out-Null
$cfg = Join-Path $sv 'server.toml'
if (!(Test-Path $cfg)) { Copy-Item "$rt\server.toml" $cfg }
$env:HALO_CONFIG_FILE = $cfg
$env:HALO_DATA_ROOT = "$sv\data"
New-Item -ItemType Directory -Force -Path "$sv\data\maps" | Out-Null
foreach ($map in 'ui.map','bloodgulch.map') {
    if (!(Test-Path "$sv\data\maps\$map")) { Copy-Item "Latest\maps\$map" "$sv\data\maps" }
}
$env:HALO_SAVE_ROOT = "$sv\saves"
$env:HALO_LOG_ROOT = "$sv\logs"
$env:HALO_NET_ONLINE = 'false'
$env:HALO_SERVER_PUBLIC = 'false'
& "$rt\halo.exe" --server --config $cfg
```

Two loopback clients joined Blood Gulch Slayer on this configuration
with private staged data, explicit loopback addresses and announcements
at version 44. Both reached tick 480. The server stopped with exit 0.
Use `build/pass3/dedicated` for logs and exact configuration. The server
logged a reliable endpoint failure during shutdown after both clients left.
Independent PCs and reconnect recovery remain separate checks.

**Settings and linked editing.** Use the private settings file printed
at launch for audio, controls and physics. It survived relaunch of
`941c55ae / 10ff8461`. The launcher overrides renderer and online
settings. The included `Forerunner-VR.cmd` and `Forerunner-tracing.cmd`
use stock installed data and separate test settings, outside the staged
map picker. For SparkLink and Live Link follow the steps below with this
private executable selected. End-to-end editor control and tracked VR
remain unverified on this binary.

See the [consolidated PC owner checks](KNOWN_LIMITATIONS.md#owner-verification).

#### Private Spark export checks on Windows64

**Integrated control receipt.** Win64
`27f2119b49433af2b4ad5076c5b77203002284f2a3bd6a2d2be249b15bf502bf`
with map `c0837526cf79f22fd590c6afde2f0e59b1fae4f4087bc84404d52613e27f5400`
and mode `3ebc17a64c9e6f03452f1688ed9b8430cef43c3633c50b4542ea0bd9a027e707`
loaded the native HQ via menu input. Under
`playtest-data/private-spark/c0837526cf79-3ebc17a64c9e-27f2119b4943`,
see `private-spark-1vy6yc4n` (Vulkan), `private-spark-8w3aqx25` (D3D11)
and `private-spark-potg11ai` (OpenGL). All 22 BSP 0 decoded page hashes
and 152 material references matched. The HUD and geometry were present
at three different spawns. This does not verify a new GPU bake, matched
final frames or transitions. Spark should hand off the bake inputs below.
Team King Conquest requirements above are unchanged. No new playable
Conquest pair or two-peer acceptance is recorded.

Same-PC LAN `private-spark-w1hwh_to` admitted both processes after server
setup. Host held 0x801 and guest held 0x800 at tick 150. The host reported
two healthy players and both HQ notices. Guest local position agreed but
its remote player 0 had no local unit (logged dead). Check visibility and
state on reunion before accepting synchronization. Earlier join during
setup in `private-spark-r6sn9ra3` had pregame update errors and no load.
On 98063d5b, the early guest can now join during validation. The host
must wait for CHECKING MAP to change to START GAME before confirming.
Same-PC run `private-spark-1b8azc3a` matched both hashes and reached both
HQs. No change to map requirements, server settings or protocol.
The launcher flags a missing MCC load even on exit 0. Mode progress
still requires gameplay evidence.

**Private owner workflow, Windows64.** Run from `D:\Project Forerunner`.
Use `build\private-runtime-061c08b43e`. Keep the installed UI and
CE resource banks intact. Drag the file onto the launcher as described
below, or run these commands with your own export path.

```powershell
$map = 'build\predeploy-attribution\corrected\megaworld_19_extraction_supply.map'
.\build\private-runtime-061c08b43e\halo.exe --spark-check-map $map
python tools\forerunner_playtest.py --private-extraction docs/forerunner/private-extraction.json --spark-map $map --renderer vulkan --check-lighting
```

* **Lighting.** Select the printed mode and enter gameplay for at least
  30 simulation ticks. Exit normally. Compare `result.json`, the window BMP
  and `debug.txt` beside `launch.json`. Choose `gl` (default), `d3d11` or
  `vulkan`. A fallback is reported as a failed backend check. The optional
  lighting check reads the first active gameplay BSP using the existing
  scene export, hashes native decoded TGA pages, and discards scratch
  geometry and textures. Its 128-texture, 1024-pixel side and 32 MiB limits
  apply to the capture only. Missing UVs, pages or a screenshot require
  investigation. Omit the check for performance runs. A decoded page hash
  cannot establish the bake source or final shader output. For GPU bake
  acceptance supply the matching cache, receipt, bake revision, BSP/page
  dimensions and reference camera. Compare materials on both sides of each
  seam. A first-BSP capture alone does not cover a crossing.
* **Missions and progression.** Select the printed campaign or Extraction
  menu, start the exported scenario, trigger an objective, checkpoint,
  fail and retry. Verify objective and successor on each player. For
  inventory, note quantities and credits before deployment, after banking
  and after relaunch of the identical triple. A different runtime, map or
  mode hash selects a different private save folder. Offline profiles
  cannot certify authenticated restart or shared progression.
* **Aircraft.** Test the authored seat prompt, rider identity, hold,
  disembark, departure, recall and return. For AI holds check command
  status 2 at the scripted wait inside the stop volume, then actual
  hover and clearance. For a recording use `recording_play_and_hover`.
  Inspect the seat and hull at each stop. A landing is not hover evidence.
* **Multiplayer.** Use the ordinary private LAN host menu on the mode
  named by the receipt. Join a matching build and cache from Multiplayer
  after the lobby is ready. For dedicated operation use a separate data
  root with the matching map and banks. In a private TOML file set
  `[server]`, `public = false`, `rotation_fallback = false` and e.g.
  `rotation = 'mcc_maps\my_map:slayer'` on separate lines. Set
  `HALO_DATA_ROOT` for that process and run
  `build\private-runtime-061c08b43e\halo.exe --server --config <private.toml>`.
  See [server configuration](docs/dedicated_server.md#mcc-maps) for
  coop and namespaces. A Slayer rotation does not select Extraction.
  This is a server configuration path, not certification of custom modes.
* **Graphics, physics and VR.** Query the authoring catalog first.
  Use `display.renderer`, `game.ragdolls` and `vr.enabled` under their
  TOML sections in a private profile. For OpenXR use the Windows64
  runtime with `--vr` and an active OpenXR runtime. The isolated desktop
  launcher filters inherited HALO variables. It is not a VR test.
* **SparkLink and Live Link.** Use SparkLink shared source, export
  the acknowledged HMV and import through Forge Layouts on the matching
  stock map. For live editing review the registered runtime in Spark,
  open the identical stock map and choose Forerunner Live Link →
  Start private Live Link (or Start private LAN Live Link). Use one
  eligible fixed copy, verify position readback and Undo. Spark owns the
  process token and temporary profile. Use Stop Live Link when finished.
  See [limits and pending linked tests](#private-spark-live-link).
* **Recovery.** Resolve the named receipt error and export both files
  again. If validation passed but the game failed, compare the loaded
  map name and active renderer in `runtime.log` with the launch receipt.
  Inspect `debug.txt` for tag corrections or missing resource banks.
  Preserve the failing run directory, restore the last matching input
  pair and relaunch. Never edit a checksum to force admission.


Drag one exported `.map` or its matching `.spark-mode.json` onto
[Launch Private Extraction.bat](Launch%20Private%20Extraction.bat).
With no argument it loads the pinned Extraction trial.
With an export, the launcher uses the same pinned runtime and the
ordinary menus. It stages only the selected pair, optional same-stem
briefing, runtime files, UI, CE campaign lobby map and required CE banks as applicable. Workshop
discovery, map torrents and public listing are off. An export change
needs a relaunch, with no engine rebuild. The hashes of the map, receipt
and executable identify the private save directory under
`playtest-data/private-spark`. Each successful launch records the source
paths, payload hashes, build identity and parsed mode in `launch.json`,
with `validation.log` and `runtime.log` beside it. The build commit is
the compiled base revision and may have local changes.

For editor preflight, query `--spark-capabilities 1` and require
`--spark-check-map` in `process_entrypoints` before invoking
`halo.exe --spark-check-map "<path to export.map>"`. Use the native
catalog's same-stem version 1 receipt (under 32768 bytes). Exit 0
prints JSON with `mode`, `cacheVersion` and `scenarioType`. Exit 3
reports a rejection on stderr. This checks header family, scenario
type, file name, SHA-256, mode settings, scoped native requirements,
declared bank names and regional pool structure. It does not load tags,
establish bank availability, execute scripts or prove gameplay.
Use the ordinary loader and gameplay logs for those gates. Built-in
mode labels do not register arbitrary JSON actions. Native encounters,
objectives, rules and events still need compiled scenario bindings.

#### Current 19-map owner playtest handoff

For the [installed build](TEST_EVIDENCE.md#installed-pc-payload), drag
`Latest/mcc_maps/megaworld_19_extraction_supply.map` onto
[Launch Private Extraction.bat](Launch%20Private%20Extraction.bat).
Keep its matching sidecar next to the map. Double-clicking the launcher
instead selects the archived runtime `c34cd3e03` described below.

The retired preview was `megaworld_19_playtest` (`0b07627d` map /
`0e360646` mode). In the historical playtest log directory,
the last recorded MegaWorld load was `mcc_maps/megaworld_19_playtest` at
06:10:51 local time on December 12, after a successful cache identity
match at 06:10:40. Runtime loaded 11,768 tags, and the host reported
127 multiplayer bots at tick zero. The log has no link to the owner's
specific report. No private `megaworld_19_extraction_supply` load appears
in that log.

Spark's independent native readback found 12 modeled controls on the
retired preview and two modeled consoles on the installed supply pair. Both
compiled maps retain 14 physical BSPs and 26 directed switches, with
about 767 units between Carousel and Ice Fields. The compact Atlas is still in authoring. Spark reviewed the two console
mounts against the existing compact geometry reference `b704296e`. The
Covenant mount moves to (931.284180, 188.060486, -15.124393) at yaw 90.
The proposed 52-unit Death Island link still contacts Blood Gulch's
receiving shoulder near (-44.5, -96.5, -11.7). No replacement integrated
cache was handed off. Keep the visual and complete gameplay gates open
for the preview and supply builds.

Spark's road-only Timberland–Sidewinder replay passed Halo Tool
structure and lighting and Invader CE609 validation
(`4c43f005d8e6786c9fc88b90d477c61a0f1c0dfd58bc684dd5af5867b1963749`,
CRC `12D9799C`). The disposable authoring source used the surveyed
36.45-unit crossing and corrected Timberland spawn 29 height. Spark
retired the scratch cache. Ordinary traversal, regional art and complete
Extraction still require the same compiled compact integrated cache.

Use [Launch Private Extraction.bat](Launch%20Private%20Extraction.bat)
from the Forerunner checkout and choose **Extraction** in the main menu.
The [candidate manifest](docs/forerunner/private-extraction.json) pins
the exact runtime, map, sidecar, libraries, notices and UI. The launcher copies
only those files into one temporary installation, verifies them again,
and prints the source revision and three payload identities. It refuses
a changed file or a sidecar that names another cache. It keeps private
profiles and a per-run `launch.json`, native logs and runtime output in
`playtest-data/private-extraction`. When reporting a playtest, attach
the per-run receipt and the native `mcc: loaded` line. The temporary
runtime and map payload are removed on normal exit. The launch uses
OpenGL and zero multiplayer filler bots. Authored AI remains enabled.
Latest, Previous and sealed candidates stay separate.

- Map `c0837526cf79f22fd590c6afde2f0e59b1fae4f4087bc84404d52613e27f5400`
- Mode `3ebc17a64c9e6f03452f1688ed9b8430cef43c3633c50b4542ea0bd9a027e707`

The previous `a9777278` revision corrected both front markers and the
interaction radius but left the Covenant console across a solid face
from the ordinary east-court approach. In `c0837526`, Spark relocated
only Covenant control row 1 and its Bank waypoint, with a new cache
CRC. Normal entry through Extraction matched both cache identities and
loaded the corrected map. Both factions spawned at full vitals and
opened the unified menu through native Action (UNSC 378, Covenant 379).
Forerunner observed both visible faction consoles and ten hidden native
bindings. Runtime admission, volumes and native device checks remain
authoritative. Both factions accepted their assigned mission and began
an unarmed deployment through the panel after banking their starter kit.

Covenant then boarded Spirit seat 1 by normal Action and rode to the
field. The private runtime logged the home Spirit on the ground at
(1323.379, 578.229, -13.023), then the field Spirit grounded and at rest
at (1331.270, 557.935, -13.556), with the native disembark prompt. Pelican
was grounded at its home position (-22.933, 34.962, -13.639). The owner
screenshot has no verified map or stop identity. Use the existing
authored hover opt-ins for the next private transfer pair. The runtime
checks native hover state and the cleared playback thread, so an AI
arrival followed by native `vehicle_hover` can satisfy those conditions.
`recording_play_and_hover` is the existing arrival path for recorded
legs. Verify stable hull and reachable seat clearance at both holds.
Also verify the UNSC path from the bunker to transport. The sampled
direct line met a solid wall at y=49.333 with the marker beyond it.

Spark 5234ab5b compiled the recorded airborne controller and exports the existing capability only when the native script declares it. Invader found zero embedded recordings in c0837526. No replacement gameplay cache has been delivered. Keep the exact pair and author a compatible seated hover route before repeating the flight check.

Keep the two console names and their faction/BSP ownership. HQ guidance
targets the live console and yields to the native Action prompt. The
runtime uses the existing mission objectives gate and authored mission
waypoints. Once the objective completes, it can mark the faction's
aircraft call without a visible device. Use the existing menu-only
binding with its native control origin inside the matching field
activation volume and the same BSP as the player. An out-of-volume or
other-region anchor is ineligible. Ground call flags, native Action
ownership and each faction's existing allowed routes remain in force. For the next integrated pass, Spark should verify that each
ordinary spawn has a readable walking approach, that each mission points
to its actual objective, and that the compact 19-map arrangement
preserves short traversable links, stock sky and HUD identity, and
consistent regional lighting. Capture exact crossing and camera evidence
on the same pair. Terminal acceptance is scoped to the tested opening;
paid passenger fares and complete mission settlement and redeployment
remain open on this pair.

### Private Timberline defender waypoint

Spark's exact private briefing candidate is
`D:/Spark Private Playtests/megaworld_19_extraction_briefing`.
Match cache `5b08b14d35d9bd8214c6bdef8a8691a73e8066f14ff0cccb5b08efc8a7bfc925`
with mode `492521c5bddc5dd1c908cdfe0fcdca8d9e40f12c3d8662a27e00230e65c7a8bf`.
It retains the four control placements and both Covenant HUD anchors.
All 14 native BSPs, tag order and regional masks were preserved in
Spark's readback. Stage 2 now points to gs_unsc_resupply near the
defenders. Stage 3 still points to the Pelican call after the living
count reaches zero. The longer same-stem menu description
`5ced4b661aa38efc64a037d7358f1fe2f58fe3c0c4900f20851697db4286df0d`
advised UNSC Squad 01 to clear the defenders near Resupply. At
960x720 the native Select Map panel clipped that wording at
"Pelican, clear the...". Spark 33b7484c adopted the full line
"Clear the guards at Resupply." The delivered sidecar now matches
the verified native preview byte for byte
(`be016e5f8c0c61cd8f2e9e179f37334845e32c6ba6472fd0244e4472cb7af909`).

Win64 7baf22c6 reproduced UNSC seat 4 insertion and normal field exit
on two local LAN peers. The stage 2 marker led to the lower bunker.
First-run death produced RUN LOST, SQUAD 01 READY and REPORT READY.
The guest redeployed. The Pelican had parked at center
(-20.382, 37.114, -15.001) with ground and landed set. The tested
approaches offered no second seat. On foot, the guest eliminated both
newly placed defenders, and the host emitted OBJECTIVES COMPLETE.
The guest went down in that final grenade exchange before calling
evacuation. Treat the verified living-count transition and loss as
separate from recall, occupied return and banking.

Spark surveyed an alternate upper-floor approach from the northern
Covenant spawn (1313.169, 578.214, -14.350). Follow the narrow west
strip at x approximately 1313.4 to y 574.6, jog through
(1313.6, 574.4) and (1313.8, 574.2), and follow the south rim east
to (1318.0, 574.2). Jog north and east through (1318.0, 574.4),
(1318.2, 574.6), (1318.4, 574.8), (1318.6, 575.0) and
(1318.8, 575.0), then follow the east strip to the controls.
The center and four neighboring floor samples passed on the
0.2-unit survey grid. That western-spawn route still needs live
traversal and control use. On the clean LAN run the Covenant host
instead spawned at (1317.375, 579.580, -14.350). The straight south
approach at constant X dropped between y 579.206 and 576.956 and
stayed at z -15.650 at y 575.080. Bank 379 and selector 389 remain
unverified from that central spawn. Survey the west connection or
another continuous upper route. The southern apron return grade
remains a separate handoff.

The clean UNSC LAN replay on 5b08b14d passed occupied insertion,
combat, call 386, occupied seat 1 return, one session bank, hub exit,
report and gear reissue on another Deploy. Both native completion
hooks woke. The guest's report showed one extraction, one objective,
one assault rifle and 50 credits. The Covenant host earned no bank.
A second occupied insertion and authenticated restart remain separate.
Spark 6b779644 and exact native readback identify the overlapping
groups. Regional row 4 gs_timberland_patrol and objective row 6
gs_timberline_defenders share actor palette row 2, both starts
and facing. The earlier replay drew row 2 gs_timberland_guard
upstairs. Vacant-squad row 7 uses a separate actor palette and
starts. Separate the ambient patrol along a supported native
route while preserving the regional pool, objective living-count
gate and banking rules.

The objective pair was already live at tick 2310. Player 1 was
on foot near (-21.090, 40.976, -17.242), with the first seat-4 record
at tick 2670. Native insertion volume row 34 spans X -35 to -21,
Y 41 to 53 and Z -17.80 to -10.65. The preceding walk samples
straddle its southeast corner. Review that approach overlap with
the stage 1 authoring so a walk to the waiting Pelican does not
advance the insertion objective. Retain native trigger semantics
and verify the revised route in a focused replay.
[Complete UNSC replay](TEST_EVIDENCE.md#timberline-same-session-evacuation-and-gear-reissue).

### Covenant western approach and isolated UNSC insertion correction

Win64 7baf22c6 ran exact 5b08b14d / 492521c5 on a private two-peer
LAN. The Covenant host started at (1314.544, 579.594, -14.350),
followed the western strip and south rim, and reached the upper
platform at z -14.350. Normal Use at selector 389 joined Squad 02.
Use at Deploy 381 from (1318.793, 575.088, -14.350) deployed the
same player. The Gear Bank 379 offered no Action on the tested
upper approaches. The host boarded Spirit seat 8, inserted and
exited at (1332.016, 558.926, -15.158). Control 387 accepted the
call and the ten-second countdown completed. This pair has no
native Squad 02 objective readiness binding.

The recalled aircraft e8160002 held at center
(1326.776, 560.677, -6.879) near an elevated rock shelf, about
8.3 vertical units above the player. From ticks 16170 to 19110
the motion dropped below 0.002 with throttle 0.325, up.k 0.995
and no usable seat. Normal re-call acknowledged the input and
left the hold unchanged. The compiled recall list is row 7
pt_spirit_recall. Nearby authored targets are p1
(1325, 565, -4.8) and p2 (1329.800, 560.741, -9.7).
The live command index and contact surface were not logged.
Use the exact runtime and map pins, host trace and matched
skyward frame in build/extraction-covenant-western-5b08b14d and
the static list in build/extraction-briefing-5b08b14d-encounter/spirit-recall-readback.txt.
Return, banking and reissue did not occur on that pair.

Spark's isolated MCC13 878c4fab / eef6a771 insertion candidate
changed three native bytes outside the CRC. On Win64 7baf22c6
the same UNSC boarding walk yielded only the regional patrol
through tick 2580. Occupied seat 4 began at tick 2670. The mission
pair first appeared at tick 3090 while the guest was still
airborne inside the narrower volume. The guest landed and exited
normally at (-30.049, 46.678, -17.076). The walking overlap is
resolved on this pair. The landed-only gate requires the combined
candidate. Inputs and exact receipts are under
build/extraction-insertion-878c4fab.

The combined Spirit return delivery is
`D:/Spark Private Playtests/megaworld_19_extraction_spirit_return`,
cache `9772d4b57f91de32e6cf0245d900ab8e86c273022ae8ed32801d3bfea8bd473b`
and mode `7c90faf5ef6290f6c23e44d826ed0aa5434228d59ade64755ae40116c042a75d`.
Its handoff combines the lower Covenant court, separate Timberland
patrol, landed gates for both squads, Squad 02's two-Marine field
objective and the 43877414 Spirit home approach. Verify the new
objectives, court controls and actual Spirit recall and occupied
return before using it for persistence acceptance. Preserve the
accepted UNSC run on its previous exact pair.

On this combined pair, Win64 7baf22c6 ran a private two-peer LAN match.
The UNSC guest used native Deploy and boarded Pelican seat 4. The
authored defenders f8ff0000 and f9020280 first appear at tick 10800
near their two native starts, with the Pelican grounded, landed and at
rest in BSP 0. Player 1 was still riding. Their ordinary exit followed
with the ON FOOT notice. The earlier airborne objective start was
absent on this run. The accepted UNSC full-loop receipt stays pinned
to 5b08b14d / 492521c5.

In BSP 11 the Covenant host reached Gear Bank 379 at
(1322.036, 581.026, -15.554) and later used Supply Store 385 from
(1322.097, 583.102, -15.574). Both opened their native UI. The first
spawn (1324.252, 582.207, -15.540) took damage in the hub and died by
tick 570 while using the bank. Both hostile Elite actors were present
at tick 30, e812000b near (1325.927, 580.991, -15.704) and e80f0008
at (1325.284, 584.882, -15.605). Native encounter row 8
extraction_squad_02_bots has matching starts
(1325.882, 580.806, -15.702) and (1325.285, 584.882, -15.606).
Its authored team is Covenant, separate from the human field
defenders in row 9. The log identifies the two hub actors and the
damage timeline. A successful retry used Deploy 381 at
(1322.055, 582.078, -15.551) after respawn. The runtime began Squad
02 operation 1 and removed only its vacant squad bots. The separate
selector's Use action was unverified from the tested east approach.
Approaching the Spirit from (1323.000, 581.267, -15.476) offered
seat 2 at a native distance of 0.883 units. Normal Action boarded
seat 2 by tick 17520. The Spirit inserted in BSP 11 and issued
the LANDED cue before the field pair 81680008 and 816b000d first
appeared at tick 18360. The host disembarked normally at
(1329.454, 555.537, -15.230). Both Marines were still alive when
the host died in the ensuing combat. The authored abort callback,
RUN LOST, SQUAD 02 READY and REPORT READY all fired. Successful
readiness, occupied evacuation, settlement and reissue stay open.
The pins, host trace and terminal frames are in
build/extraction-combined-9772d4b5.

Spark's sheltered-court follow-up
`D:/Spark Private Playtests/megaworld_19_extraction_sheltered_court`
has cache `9ac3ef899ee07b157938fee8974651534e37de0ca3d08bf8760f6438ce04b05a`
and mode `68c2922fe676ed6d26275e9c8565df3cf0db86b1461725e54953a0694139e5aa`.
It moves only vacant Squad 02's native starts, move and firing
positions to the west route. Win64 7baf22c6 on this exact follow-up
verified the native Squad Selector at (1321.825, 584.172, -15.627).
The Covenant host joined Squad 02, removing both bots, then left
through the same selector. The bots respawned and patrolled around
X 1308 while the host opened Supply Store 385 and Gear Bank 379
and kept full health and shields. Deploy 381 then started Squad 02
and removed its bots again. The operator accidentally threw a
grenade during the first bank approach while the panel was closed.
That self-inflicted death preceded the successful native control
checks. Both players stayed in the private match. After a later
occupied Spirit insertion, field combat produced the ordinary lost
run and authored abort. The owner reopened the bank and read Report
with one death, zero completed objectives and zero credits. A second
physical Deploy began Squad 02 operation 2. The empty Spirit returned
to the hub and was landed at center (1323.752, 574.969, -13.956) at
tick 12510. Normal Action from (1324.368, 579.716, -15.660)
boarded seat 4 at tick 14490 and the same hull took that player on
a second occupied insertion. Seat 4 exited at
(1330.477, 557.172, -15.176). The player still had full health and
0.88 shield at tick 15690 and was dead by tick 15720. The second
authored abort and loss report fired, and the guest remained in BSP 0.
Successful objective clearance and occupied evacuation still need a
replay. The observed deaths interrupted the field attempts before
recall and provide no current Spirit recall result.
See build/extraction-sheltered-9ac3ef89/court-controls.png,
court-bank.png and court-report.png with host.log and pins.json.

On the same sheltered pair and Win64
`7baf22c69e495e8846c4fdee96bf8692295c2c9a82cc520c75c41cd6b34fcc61`,
two private LAN runs now pass Covenant seat 2 insertion, ordinary exit,
both Squad 02 defender eliminations, OBJECTIVES COMPLETE, Action and
the ten-second hold through EVAC SIGNAL READY. The UNSC peer stayed
in BSP 0. In build/extraction-squad02-ridge-9ac3ef89 the empty ship
remained at (1323.793,573.900,-13.194) through tick 7410 despite a
second acknowledged call. That run did not trace the pilot.

The instrumented run under build/extraction-squad02-pilot-9ac3ef89
reached `pt_spirit_recall` #3 (go to p1, keep moving) after #1 set
radius 3.40 and #2 targeted p0. It never advanced to #4. At tick 5160
BSP 11 Spirit e8160002 was grounded at (1324.965,563.056,-9.011),
up.k 0.967, throttle 0.279, motion 0.0001. The player was at
(1328.003,562.685,-15.198). Seat -1, locked 1. Acknowledged re-call
left the ship there through 5460. The solver at tick 5160 reported

- right front arm on face 362, depth 0.2218
- left front arm on face 514, depth 0.1292
- gun mass point on face 3461, depth 0.1798
- left rear arm and body on small snow pine e63503c6 at
  (1322.4639,563.0312,-12.7031), depths 0.1355 and 0.2555.

Spark should clear the entire hull on the p0 to p1 approach and
descent past these surfaces. Moving only the tree leaves structural
contacts. Retain the southern pad, objective gate and native landing
checks. See pilot.log, host.log, guest.log, recall-contact.png and
pins.json. Occupied evacuation, settlement and reissue remain open.

#### Covenant recall, same-player settlement and second insertion

**Repeat Spirit list 6 blocked before field landing.** Private
megaworld_19_extraction_repeat cache
`e733870803f20c06343509a248e6463187abda40a8dfaa6168de1ae57a51537e`,
mode `0039f561153875a443bf698c99776b3bce57e114491f75e09bdad740b213033c`,
Win64 `2c8d74793d377be21ee7c309468c5b20bdcbac9d07b039a1b4626657cd6b3656`.
Local private LAN, Vulkan host, OpenGL guest. Normal Covenant body,
authored roster and ordinary controls. First host start
(1324.246,583.251,-15.610) failed to reach Deploy. See tree view
16958 and aircraft view 06140 in build/spirit-repeat-e7338708/host.
Check player clearance here. No individual biped contact attribution.

The fresh start (1323.000,581.250,-15.477) reached control 381 and
boarded e81a0002 seat 2. See build/spirit-repeat-e7338708-court
for exact pins, both named logs, inputs, window15455 and host.debug.txt.
Departure brushed 6077 and cleared. Pilot advanced #2→#3→#4→#5.
Last command #5 go to p2 keep_moving, radius 3.10. Review the turn
before p2 (1331.800049,556.25,-5.4). Nearest sampled origin, tick
3330 (1336.085,554.860,-5.421), was 4.505 away. The hull overshot
to (1340.113,555.516,-6.718) at 3510. First logged subsequent
contacts on 2787/3814/1565 at 3660/3840/4020. At 4710 left arm
front (1328.1440,554.2662,-10.7390) against 2787 depth 0.2135,
left arm mida (1329.5270,553.7453,-11.2065) against 3814 depth
0.2478 and lower point (1335.2533,554.0120,-14.2258) against 1565
depth 0.0486. Still seated at 6060 (1332.023,555.023,-11.629),
ground 1, landed 0, up 0.945, throttle 0.172. No field release,
objective or bank on this revision. Preserve the earlier acceptance below.

Private `megaworld_19_extraction_recall` cache
`bc16a94da6867f17adb3acd9ffe95d288479ab8941dade533035ed95bd3294f8`,
mode `eaafcc2a807edf623e89500b76c965cb4f737adef9ed07ae828c2aa94da2a4c6`,
Win64 `7a9c830dc4847181ab41fd5600433b53caa1521b9dc52de0aaf2cc46c27cb134`.
Two private local processes, Vulkan host in BSP 11 and GL guest in BSP 0,
ordinary scripted controls with native pilot/contact logging. Both logs
name the loaded map. No driver fixture, spawn override or flight correction.

- The Covenant host deployed, boarded at seat 2, landed and exited. Two
  credited NPC eliminations, OBJECTIVES COMPLETE and the normal evacuation
  call advanced Squad 02. Recall #3 advanced to #4 in two seconds. Face
  116 contact at 4050 was 0.0311. #5 brushed the tall pine at 4350.
  #7 still contacted small pine e63503c6 and tall pine e6750406 at 4590,
  then face 362 at 4680 (0.4262). Landed and unlocked at tick 5040.
- The approach to seat 5 stopped at distance 2.087. Walking west around
  the hull reached seat 1, distance 0.994 at 7980. Action boarded, home
  ran through #8, one GEAR BANKED notice reported stash 1/32 and plasma
  1, and one authored operation 1 settlement woke. SQUAD 02 READY and
  REPORT READY followed. The host exited at (1323.996,578.814,-15.671).
  From (1322.022,582.104,-15.554) Deploy began operation 2. Inventory
  changed from empty to d5d:0 and g0/1 by 11670. Seat 2 was closest at
  12570 and the same player was riding by 12600.
- **Repeat insertion still blocked.** On the unchanged `pt_spirit_deploy`
  #7, transient landed 1 at 15330 still showed locked 1. Action did not
  release the rider. At 16560 origin (1333.352,556.239,-13.283) had
  throttle 0.098, motion 0.0131, landed 0, locked 1. Left front contacted
  large snow boulder e63d03ce (1332.3817,551.2212,-14.8893) depth 0.0945,
  rear tall pine e61403a5 (1336.3552,558.3568,-14.7383) depth 0.1174,
  lower mass point face 740 depth 0.1026. Spark should check final approach
  clearance and field volume here while preserving the new recall leg.
  No claim that any one contact alone explains the stop.

See `build/extraction-recall-bc16a94d` pins.json, host.log, guest.log,
pilot.log, inputs and captures. The remote log showed the nonresident
host as dead while the host was active. This proves local saved-profile
reissue within a match. Same-region observation, authenticated remote
restart, credit persistence and repeatable touchdown remain open.

Stock Carousel on Linux64 f02054ef in WSL2 passed direct-IP dedicated
rejoin in the same round with online play disabled and the same saved
profile. As of Win64 7baf22c6, private Extraction uses session-only gear
for unsigned remote guests. Direct IP and the player display name
currently select no durable remote stash. A locally hosted player
opens their local saved profile stash. Durable authenticated remote
persistence remains an independent acceptance gate. See
build/wsl-direct-ip-dedicated-live-rejoin/receipt.json.

### Retained passenger hold evidence

The retained Passenger Hold cache `38674660` / `53bb4657` has a usable
south-rim approach from the Covenant start (1314.544, 574.048, −14.350).
Follow the upper south rim east, turn north to Deploy, and approach the
Spirit's near-side passenger entrance from the upper east doorway. A
private LAN guest boarded seat 8 at a measured distance of 0.950, flew to
the field, disembarked and completed the call countdown at control 387.
This establishes one walk-up route and leaves the northern guest spawn
from the Airlift run open.

On `38674660`, the occupied Spirit returned with the guest in seat 2
after the normal recall and boarding. Its final center was (1322.389,
583.578, −12.812) at rest. The authored home volume spans y 574.000 to
582.000 and the final go-to target is (1324.600, 578.200, −12.800).
The final approach needs a physically reachable touchdown inside the
existing pad, followed by normal cabin exit and settlement proof.
The pilot changed from Obey to Alert on the final leg. Capture command
results and the loaded arrival pose together to resolve that transition.

The next occupied replay on the same cache accepted `pt_spirit_home` #2
(`go_to p0 keep_moving`, target 1337.290, 546.030, -6.250) after boarding
seat 3. It remained at roughly (1334.33, 546.87, -1.17) with native ground
contact and never reached #3. BSP floor at that XY is z -15.454. The
nearby tall pine, scenery row 709, is at (1331.677, 549.057, -15.116)
with collision geometry up to z -3.293. The exact contact object is
unconfirmed. Spark needs to author a departure climb and turn with
clearance for the occupied hull around that scenery before proceeding to
p0. Verify the swept hull and command #3 in a matched map and receipt.
Keep home target p3, the existing pad and the native settlement criteria.
Retest the occupied transition from p5 to p3 and p4 after clearing the
earlier departure gate. On this replay the empty Spirit completed the
approach and enabled recall. The occupied replay never reached the final
approach, so the cause of the earlier 1.58-unit miss remains open.

Spark's f87024bb / f0c28e34 northern-start revision moves the two
Covenant starts and Gear control to the upper east walkway. The LAN guest
reached Deploy at z -14.35 and completed insertion, field exit and recall.
Normal Gear interaction remains to be verified.

The later Spirit south-pad cache
f5dd39a9ad175fb14e56c6ef44fb0b6a6a137f6502627c92c1050b8feeecf938
and receipt f10f05bd18c258b567197a9c32d8ccb20cd09cab9113fa9f483ee81ce92e8ae3
are in the existing Spark Passenger Validation c6db5e73 folder. It moves
the last descent, contact and facing targets 2.8 units south. Win64 ad6960b2
landed the empty Spirit inside the original pad and recalled it. Normal
Action from the west admitted the guest to passenger seat 1 at distance
0.698. Occupied return stalled at native home command 2, grounded at
(1330.580, 558.396, -10.904), with throttle 0.201. Spark 1342e5b0
confirmed the same cache, the target (1330.650, 558.500, 0.500) and
a clear center ray toward it. The static query leaves hull contact,
placed-object collision and live steering unresolved. The exact older replay is in Spark's docs/MEGAWORLD_PASSENGER_AUTHORING.md.

The matched south-pad LAN follow-up reached occupied home command 2 with
the Covenant host in seat 1. The native solver recorded the left front arm
against BSP 11 face 153 and the rear against opposing face 3114. The gun
also contacted floor face 559 and the placed snow boulder
`mp_boulder_snow_large_00` at (1330.0325, 554.9653, -15.2536).
The rear contacted that same boulder while the right front arm briefly
contacted face 152. Review these locations against the swept hull from
the recalled pickup through p0. The center ray alone misses these
contacts. The lane cleared after about 28 seconds on this pickup pose.
Keep the existing home volume, p3 and native settlement criteria. Also
review the #6 p5 leg, which returned FAILED during this same flight.

With the Covenant host aboard, native touchdown and one bank passed at
center (1323.789, 574.949, -13.910), followed by native seat exit. The
UNSC guest remained in BSP 0 and received no bank. The earlier remote
rider stayed on command 2 at a different center and attitude. The exact
contact at that older settled pose still needs a matched replay. The
current guest-driven attempt predicted seat 8 twice without retaining
the seat on the host. Keep that authority discrepancy separate from
the authored clearance review.
[Exact contacts and occupied return evidence](TEST_EVIDENCE.md#spirit-south-pad-occupied-return-and-hull-contacts).

The exact same cache has a new occupied route result on Win64 `81cce382`.
Normal recall settled at center (1330.836, 558.436, -13.472). From
there the Covenant host boarded seat 2. The returning hull took off
and later held grounded at roughly (1327.567, 560.943, -11.424)
for 96 simulation seconds, with up.k near 0.52 and throttle 0.33.
Survey the occupied hull from this recalled pickup through that later
approach before revising the flight. The contact owner and command at
this pose remain unverified. The host stayed seated. The native
settlement guard issued no bank. Preserve the original home volume and
banking rules. [Repeat route evidence](TEST_EVIDENCE.md#repeat-occupied-spirit-return-from-native-seat-2).

On combined `420ecde6` / `379b5a6f`, the occupied UNSC Pelican settled at
(-12.113, 47.514, -15.560). The UNSC host exited at (-11.493, 46.765,
-17.621) and reached control 382 before Timberland patrol fire ended
the run. The exact-cache retry used the west approach beneath the active
guard ridge and completed the call at control 386
(`extraction_pelican_activate`) at full health. Control 382 is the
ground-extraction call. The empty Pelican then remained grounded near
(-18.3, 49.2, -15.0) on `pt_pelican_home` #5, targeting p2
(-18.800, 35.000, -9.500). It never reached command #6 or started recall.
Check the empty departure corridor with the existing pilot commands and
authored scenery intact. Keep the field and hub validation gates.

The passenger-only parent banks a returned Pelican, then the authored
`pt_pelican_hold` command list fails on command 2 (`loop always` with
target `-1`). The pilot leaves the hold and the banked hull rolled from
(-23.225, 32.068, -14.551) to (-26.379, 23.128, -19.039). Replace command
2 of `pt_pelican_hold` with native `wait until told to advance` (atom
type 19, modifier 2). Keep the initial two-second pause. The existing
`ai_command_list` calls still select the next flight. Forerunner already
recognizes the native wait as a parked pilot order. Preserve the native
landing, seat and settlement gates. The isolated `904a17ed` derivative
verified the native wait through an occupied guest bank, normal exit and
a second occupied insertion with the reissued rifle in the same LAN
match. The isolated combined derivative `d872177c` also held the insertion
and passed the empty home leg with the guards present. The player died
before recall on that derivative. Export the native wait on the combined
map and verify the foot route to control 386 and pickup with the patrols
active.

Two UNSC peers on the combined native-wait derivative with Win64
`ad6960b2` both deployed and rode the same Pelican to Timberland. The host
completed control 386 from (-25.758, 47.876, -17.207). Both were lost to
patrol fire while the empty craft was returning. The authored test still
needs a protected approach and a place to wait for pickup with the live
patrols, followed by occupied return and banking. Keep the native wait
and existing return gates. Covenant Spirit clearance remains open.

On passenger-only native wait `904a17ed` / `b81ca182`, Win64
`ad6960b2` verified two occupied UNSC seats through return, one bank per
player, normal egress and both gear reissues. The Pelican crossed the
north boundary after the bank while throttle stayed zero. Compiled
`pelican_return` row 30 starts at (-27.000, 31.400, -16.120) and measures
(8.000, 8.000, 4.000). It stopped at center (-21.930, 41.015, -16.135)
with native ground/rest/landed and no eligible seat. The pad's north limit
is y 39.400. The final native `pt_pelican_home` command points toward
(-30, 35, -13.820) from the touchdown target (-23, 35, -13.820).
Validate the final occupied approach and parking on the existing pad
through both players' exit and next boarding. Keep the valid native wait,
and preserve the existing seat and settlement gates.

### Boulder-corrected Spirit return receipt

Spark 3822d55d delivered private map
438774142158a29bfc3831878c4749ffae6c39b47986f73dc4368b77cf779084
with receipt c134a88fa3cd280772ef648cd10842544079f1e18928c93262ef142cd983c5d9.
On Win64 29b71c74 the Covenant host completed ordinary seat-8 insertion,
recall and seat-2 evacuation. The UNSC peer remained in BSP 0. The host
landed, banked once and disembarked. Keep the current southern pad and
native banking checks.

Survey the swept hull on recall command 5 around tall pine e61303a4
at (1336.3552, 558.3568, -14.7383) and BSP 11 faces 153 and 577.
On occupied home command 2 the moved boulder was absent from the trace.
Gun contact with face 451 and rear contact with face 3814 still appeared
while the leg took 54 seconds. Preserve these contacts as repeatability
evidence. Verify a walkable link from seat-2 exit on the apron near
(1322.360, 580.053, -15.561) to the upper Covenant Deploy. The host
reached the east doorway approach but did not complete gear reissue or
second boarding. Seat 1 and remote-rider repeats remain open.
[Exact LAN evidence](TEST_EVIDENCE.md#boulder-corrected-spirit-occupied-return-and-bank).

Spark `9ee424c3` sampled the exact unchanged cache. The direct line from
the east approach loses BSP 11 floor. From (1320.600, 576.400, -14.470),
walk west to x 1319.800, north to y 576.600, west to x 1319.600, then
north to y 576.800. Cross west to x 1318.800 and go south to y 576.000
for upper Deploy control 3 at (1318.550, 575.600, -14.245). Native floor
and sampled clearance pass on that jog. Live biped traversal, reissue to
the banked owner and second boarding in the same match remain open.
Keep the southern pad and the existing flight and settlement gates.

The exact 43877414 / c134a88f pair repeated occupied insertion, recall,
seat-2 evacuation and one bank on Win64
3ccd86a4efc42e32e2e575fd786423a8d067e480b4d6130e0b8f64ddff121a8e.
Native Action targeted upper Deploy datum 381 on initial departure. The
UNSC peer stayed in BSP 0 throughout. This run's actual seat-2 exit was
(1322.751, 579.384, -15.571) at tick 12060 on the southern apron. From
there the same healthy biped reached (1324.228, 577.102, -15.669), then
stopped at the east-side approach lip near (1321.689, 576.599, -15.037)
despite forward input. The final interaction record was action 0,
object -1. It never reached the higher surveyed jog start at
(1320.600, 576.400, -14.470). Gear reissue and second boarding remain open.

Spark's native readback attributes the floor under the stop to BSP 11
face 2890 at Z -15.0652. All 15 samples from there to (1320.600, 576.400)
hit face 2890 and climb 0.5948 units over 1.107 horizontal units, a 53.7%
grade along the attempted diagonal. This attributes the floor. A
runtime contact trace at the stopped biped still needs to establish the
exact obstruction. Spark is checking that segment for the local grade
repair. Retain Halo's native biped collision, seat exit and the existing
southern pad and bank validation. Pins, native interaction and route
logs, and the one-bank readback are under build/spirit-seat2-east-jog-native.

### Private MegaWorld acceptance candidates

Spark's current grounded-terminal candidate is megaworld_19_covenant_hub_walkup
`820b3195c1ccceb2dd284bbbe7204fe948406465fd53a1cf4e0f2765a9e654ba` /
`179537a43c032a23cd2bd6f80cb2140d1f4f872401323ec4e7ffdd6de0fb14a3`.
It retains the 12 terminal identities, rotates both Gear Banks, seats the
Covenant Store on the upper shelf and moves southern start 1166 onto the
surveyed approach. Spark read back all 48 footprint samples. A native walk
from row 1165 reached the upper deck.

Two Windows64 OpenGL LAN peers used this exact pair on runtime
`581cb8ccdb16f6e825dae214f08b7ff6f71eacdc151ddba6593db9b7fc66399b`.
The Covenant host spawned at row 1166, walked the north and east upper
rim, opened Gear Bank 379 and the relocated Store 385, joined Squad 02
at selector 389, and used Deploy 381. The UNSC guest used Gear Bank 378,
joined Squad 01 at 388, and deployed at 380. Store 384 offered native Use
and returned the LAN stash text on the guest. Guest Store tabs and
purchase remain open. The guest reached Pelican call 386 near
(-24.614, 48.199, -17.305) and ground call 382 near
(-9.380, 45.804, -17.523). Both accepted Use and enforced
OBJECTIVES INCOMPLETE before the authored squad objective. The Covenant
host reached the lower hub floor and stopped on the tested east approach
at (1320.040, 576.459, -15.650). Covenant field calls 383 and 387 remain
unverified. The run covers interaction at ten terminals and does not
establish either faction's full sortie on this candidate. Paired logs
and controls are in build/extraction-covenant-walkup-820b3195.

The corrected Carousel candidate is megaworld_carousel_outward
`0f9b339ab8acc64e5754bde93e7d0d7de9e5c9d0e4bf37089e478078b13751f6` /
`83d8a58cf3aaa7c2af29a95dce276938e525e8731ffeaa7fef11dd976ad1e7fa`.
Spark native readback verifies the outward-facing solid with the original
14 BSPs, lightmaps and 26 switches. A same-PC Windows64 OpenGL LAN run on
581cb8cc admitted this exact pair. The UNSC guest used Deploy and held
BSP 0. Pool 17 instantiated row 164 in BSP 11, and the Spartan host
boarded the Warthog driver seat by native Use. At tick 11940 the host
was seated at (1321.540, 571.371, -15.571). The replay stayed in Ice
Fields until the time limit. Occupied descent, toe ascent and return
remain open. For a focused lower-deck control, stage the same driver
and Warthog on the stock upper Carousel route while retaining the lower
deck, switches and a second player in a different BSP. The long
11-to-3 route remains a separate same-cache acceptance gate. Paired
receipts and pins are in build/carousel-outward-0f9b339a.

The grounded-terminal pair is megaworld_19_grounded_controls.map
`29de5d4157d5fa7be2d2c4d1a0c360f517bd362b1a32670039993a46b56915ca`
with mode
`492597e3247ef32ca04e4076279b44dd7d5d4ff39e0a58bff0dde0625a6f4fbd`.
Native readback covers 12 controls. Two Win64 OpenGL peers admitted the
exact pair on runtime
`f2abc4aa1a04e6445ba806623acc8c3bebe9eee2489d0bad74a7852ca521ba2d`.
From the central Covenant spawn the host walked east to the upper strip
and south to Gear Bank 379, where native Action opened the Gear Terminal.
Farther south, selector 389 registered native Action and confirmed
Squad 02 membership. The UNSC guest stayed in BSP 0. Accept these two
Covenant controls from that approach. UNSC terminal interaction and
Squad 02 mission readiness remain open on this fixture. See
build/extraction-grounded-controls-29de5d41 for paired logs, pinned hashes
and the Gear Terminal capture at host/window36880.bmp.

Keep megaworld_19_compact_shared_landings
`b704296e9a4266b72acbd580f913d646f48d5313ad5499a2b9bec49b3f514d5f` /
`d7bf4eb63d56667e03be9e45476bcb31857447a833e9861d964ec25a30f1848c`
as the separate compact traversal candidate. Spark checked all 26 landing
directions and corrected the Death Island and Infinity return origins.
Live two-way occupied crossing on this pair is pending.
The Extraction shared-floor pair
`48a18aee8f68c05d88fe397104c5a078fcf997fb4e869894cafbfd84e366c685` /
`444ce65186813dc94dde3c022bbbf0d6b5e10ea62d220a719196235ffbc52d41`
changes the Ice Fields landing and switch on bc16a94d. Its Spirit flight
commands remain those of bc16a94d. The e7338708 field entry contact still
needs a new Spirit fixture. Keep the 1ac5d8f3 deck winding result as the
failure reference for the new Carousel pair.

### Compact world boundary construction

Discovery `map_targets` reports `max_scenario_bsps` and `bsp_membership_bits`
for each target. Both are 16 today. The MCC13 reader can describe 32
entries, but the gameplay schema, scenario-side cluster partitions,
breakable surfaces, AI encounter ownership and placement membership use
the 16-slot model. Keep physical slots in 0–15. Atlas logical regions use
stable source identity (source cache SHA-256 plus source BSP index) and
may share a physical slot when Spark verifies their compiled placement,
collision and portal ownership. A compiler can use fewer physical slots
than the number of Atlas regions. Use the owned Tool coordinate preflight
(±1,500 in the reviewed build), including the transformed footprint and
the connector. Apply the checked limit for the compiler in use.

Use one common, compiled coordinate space. The current native transition
and preview paths do not apply per-BSP transforms. Retain stock tags when
their geometry already shares that space. A transformed donor must carry
consistent render and collision vertices and planes, clusters, portals,
placements and lighting into the compiler output. Prefer short,
deterministically matched boundaries and rebuild only affected geometry.
Independent physical BSPs need native trigger volumes and reciprocal
source/destination switch rows for two-way continuous travel, with no
cutscene flag. Keep native portals and cluster links consistent within
each BSP. Match supported floor and entry height across the full usable
width. The native infantry contact probe has a 0.001-unit floor
tolerance. Author for that tolerance and check both directions. For
vehicles, compare actual hull contact points and the intended occupied
root's swept path. The current crossing permits existing floor contact
and rejects new terrain contact or a blocking destination object. Any
passage width claim must name the vehicle and tested loaded pose.

The look-ahead renderer uses the nearest continuously linked route within
48 world units, and a warm neighbor can supply its own baked lightmap.
Preview residency and simulation residency are distinct. Keep each BSP's
native sky assignment, material/lightmap references and collision intact
wherever possible. Verify the seam in motion in both directions and from a
stationary peer in another BSP. Cover lighting, collision, vehicle seats
and normal input. A rendered preview of an inactive region alone proves
neither collision nor independent multiplayer simulation.

Add compact construction metadata to the existing SHA-bound mode receipt
when both editors agree on the shape. Carry the reviewed Atlas region ID,
source cache hash, source/native BSP indices, applied translation and yaw,
axis bounds, sky/lightmap ownership, and per-edge boundary samples with
tolerance, native switch volume indices and directed adjacency. Retain the
native compiled review as the evidence owner. These fields describe what
Spark compiled and cannot override the scenario's native geometry or
feature eligibility. Use existing `requiredNativeFeatures` and the
negotiated regional capability for runtime admission. No new game message
is required for this authoring metadata.

Retained four-region compact fixture
`c00fd4dfd877f95508477edf67e917b042cff2a6f9f3520bdbbb0155a9d355db`
contains Timberland, Sidewinder, buried Chill Out and Blood Gulch in one
physical BSP. Spark measured five clusters, twelve portals, 275 starts
and 651 preserved stock placements. It is a construction and walk-in
fixture. Use a same-coordinate two-BSP map with one short, reviewed
transition to measure preview rendering, vehicle crossing and independent
occupancy. The existing ground Extraction preview remains the playable
release during this work.

### Private Timberline Ice Fields handoff

Spark's matched replay is `D:/Spark Private Playtests/megaworld_ice_fields_corridor_trial`.
The cache SHA-256 is
`36d296601915d2b5fb692a380fc6ac7f901c336f5bd39645b80fa54b6debaf84`
and the mode SHA-256 is
`6325113efc4d63653d30e02c7ace1bcf6f607e27e6732687a64113908bcf197b`.
Use the adjacent native and runtime readbacks. The installed 0b07627d
layout remains the parent. The candidate keeps Ice Fields' visibility
and lightmaps and changes the adjacent connector grade and return
trigger. All 26 directional landing checks pass on 14 native BSPs.

Forerunner Win64 `ad6960b2` verified local Extraction infantry movement
11→10 and 10→11 with the same biped, at ticks 1006 and 3149. Win64
`9fbcb622` also passed both directions in private LAN with the host in
BSP 0 after correcting a runtime AI sight assertion. A test copy pinned
the existing Covenant hub start for repeatable movement. Native collision,
switches, vehicles and materials match 36d29660. A matched comparison
of the dark D3D11 guest view followed a verified BSP 10 transfer. Classic OpenGL, D3D11 and Vulkan all
rendered black wall, floor and ceiling samples at (867.4, 59.1, -26.3).
The two attached RGB565 pages in
`levels/spark/assembly_92b9ce75/region_10.bitmap` contain 6,071 and
1,512 zero texels, respectively, plus only packed values 0xf800 and
0xffe0. The mouth-only bake acceptance on 867b8ec7 covers a different
layout. Spark `e5b2aeeb` confirmed the two extracted pages match the
native bitmap payload. Halo Tool reached final convergence on 36d29660
and rejected the oversized smooth chart for `gsconnector56e8e7bbx`.
It emitted no replacement pages or cache. Use the existing long-connector
chart partitioning on the exact grade, preserving the collision, switch
volumes, donor lightmaps and material bindings. Return the exact cache
and mode receipt with BSP 10 readback for the matched interior and mouth
captures. See Spark’s `docs/MEGAWORLD_SEAM_ROUTES_20261108.md` at that revision.
[Rendering evidence](TEST_EVIDENCE.md#ice-fields-corridor-interior-lightmap-comparison). The [LAN evidence](TEST_EVIDENCE.md#ice-fields-lan-foot-loop-and-regional-ai)
records this separately from the foot crossing.

Spark delivered the BSP 10 chart partition and Halo Tool bake as cache
c202d3febdc44b21d4068e32f03cabe55e7f5a77ace8da1c39a7ed231f0d5628
and mode
ac4cb7e9a361ab3440eb1a2c218ff6aec0ca60ea5ab439c1845260c3bb81a911.
The verified CRC is 5BAA5FAE. The readback retains all 148 oriented
render triangles, the collision fields, the original tag index,
26 switches and the other 13 BSPs. Halo Tool emitted the 256×128
lightmap and Spark restored the 17 compiled placement masks.

On Win64 3ccd86a4, Classic OpenGL rendered textured floor, walls
and ceiling at the retained tunnel camera, and a separate mouth capture
rendered after returning from BSP 10. The exact pair admitted two LAN
peers. After a controlled start at the Ice Fields mouth, normal foot
controls carried the same healthy biped 11→10 at tick 1654 and 10→11
at 2453 while the UNSC peer remained in BSP 0. The relight acceptance
covers that OpenGL camera and foot seam.

The regenerated private `megaworld_ice_fields_corridor_relit` passed
Classic D3D11 and Vulkan on Win64
`7baf22c69e495e8846c4fdee96bf8692295c2c9a82cc520c75c41cd6b34fcc61`.
Cache `b2b5adf2ce6b07e090c63332e2ece83dd5682db0ab55108d3f2abf7db05db948`
and mode `375464e62c60498606336b6b61bd3db486fba7877b043d292e7ff8d706c1900d`
show textured tunnel surfaces in BSP 10 at the matched camera and in
first person after walking through switch 21. Switch 20 returned the
same player to BSP 11. The second local LAN peer stayed in BSP 0.
UNSC Deploy drew pool 17 rows 170 (eb9d02fc) and 174 (eb8f030f)
respectively. Neither issued Warthog 164. Only the Elite was in Ice
Fields. Provide a legal Spartan start or approach there with 164
available for boarding. No driver seat or hull contact was tested. [Runtime evidence](TEST_EVIDENCE.md#ice-fields-baked-tunnel-and-two-native-foot-crossings).

Private stage a35ede2d / 0754c130 placed stock Ghost row 168 at the
Ice Fields mouth. On Win64 9fbcb622 the Covenant guest kept seat 0 through
both directions of 11↔10 and 10↔3 while the host stayed in BSP 0.
The upper landing provided a usable Carousel turnaround. The test
window ended partway through the longer return along BSP 10.

On the same Win64, 99627c1f / d2e0cb3a subsequently completed one
LAN loop through 11→10→3→10→11. The guest used the original Ghost
e3930124 and stayed in seat 0 while the host stayed in BSP 0. The
four transfers occurred at ticks 3032, 8834, 8982, 14268. The guest finished
in Ice Fields at (1341.999, 531.748, -14.940) with full vitality and the same
equipment. See [the continuous replay](TEST_EVIDENCE.md#continuous-ice-fields-to-carousel-ghost-round-trip).

A separate replay of stage 99627c1f entered the lower deck. The same driver held
full vitality at (791.969, −18.275, −31.343) while the Ghost rolled
to up.k −0.008 at tick 14490. Both peers recorded the death by tick
14520 before any 3→10 transfer. Check native ramp and lower-deck
contact along (787.210, −23.598) to (792.450, −17.370) against the
upper turnaround at (792.168, −16.710, −29.040). Spark `e5b2aeeb`
measured a 1.700-unit support drop across consecutive sections 0.509
units apart on the exact return line. A graded return between the
measured floors needs at least 10.007 horizontal units before landings
at the existing 25% grade limit. Await a corrected lower route with
native clearance readback. Preserve the verified upper route.

For the Warthog pass, row 164 is at (1321.421, 571.413, -15.922) in
BSP 11 and is eligible for the Extraction pool after Deploy. The
placement-only Slayer control spawned that Warthog but left the
regional guest without a live biped. The matched handoff needs a valid
Spartan start in BSP 11 and a stock W-driver seat the player can reach
while the other peer remains in another BSP. The existing Elite graph
has no Warthog entry or exit keyframes. Keep the Ghost upper turnaround
as the verified route while the lower-deck rollover contact and grade
are checked against a reviewed ramp handoff.
An earlier solo probe found the row 164 pad empty before Deploy. The
Warthog acceptance run needs an occupied crossing in both directions,
with the same driver seat and the stationary peer's independent BSP.
Keep the installed ground preview separate.

Exact 36d29660 readback puts Warthog row 164 at (1321.421, 571.413,
-15.922), with both Slayer spawn bits and native BSP 11 containment.
The matched mode lists it in the authored Extraction vehicle pool.
Forerunner draws pooled vehicles on committed Deploy, then issues the
selected rows when their BSP is active. The f0b51b57 local probe stayed
in phase 0. Its east-side walk reached z -14.350, but the tested Action
attempts did not commit Deploy. Confirm the ordinary Deploy interaction
and actual vehicle draw before changing the authored pad or evaluating
occupied clearance.

A placement-only Team Slayer diagnostic kept the 36d29660 BSPs and
switches byte-identical. Both LAN clients joined Win64 f0b51b57 and the
native item roster showed the staged Warthog at (1339.700, 530.700,
-14.96) after settling. The guest had no live initial biped in BSP 11.
This confirms stock vehicle creation in Slayer. Extraction deployment,
ordinary boarding and occupied independent traversal on 36d29660 are
still open. Stay on the exact route and establish a valid initial Ice
Fields player before the next physical crossing.

On the original 36d29660 / 6325113e pair and Win64
3ccd86a4efc42e32e2e575fd786423a8d067e480b4d6130e0b8f64ddff121a8e,
the UNSC guest used native Deploy datum 380 from
(-16.572, 63.905, -17.752) in BSP 0. Host phase 1 and pool 17's
BSP 11 selection confirmed the shared Deploy path. The server issued
row 165 as vehicle ee9f0266 in the Covenant host's resident BSP 11.
This draw left Warthog row 164 unissued. The live Spartan was in BSP 0,
and the Ice Fields host used the existing Elite. The floor approach
from that host's upper spawn reached (1318.170, 575.136, -15.650).
Warthog boarding, vehicle ownership and both occupied directions
remain open. The crossing needs a legal Spartan approach to BSP 11
and a native draw of row 164. A reviewed private cache with a reachable
Spartan start and the existing pool constrained to that row can make
the test repeatable. Retain the verified Ghost and upper Carousel
route. Pins and peer logs are under build/ice-fields-exact-native-deploy.

Spark's private traversal fixture `megaworld_ice_fields_driver`
uses cache `02bf85684b7bcc0271815e5c97c168a5883d9e0f0442d8bdbb3954c745643cb7`
and mode `722273a7fcaaf582fe673f307695e6f6a40319bb1f3c223a79826bb27d06136a`.
The parent is the lower ramp trial 8d05c864 / a8468cd0. On Win64
`7baf22c69e495e8846c4fdee96bf8692295c2c9a82cc520c75c41cd6b34fcc61`,
the private BSP 11 host spawned as cyborg_mp. The UNSC guest used
ordinary Deploy in BSP 0. Pool 17 issued row 164 as eaf1028f.
The driver reached the pad via the western exit on foot. Normal
Action at 0.237 units from the driver entrance led to seat 0 by
tick 5430. With the same hull and driver, the host reversed down the
connector to the upper Carousel landing and drove forward back toward
Ice Fields. Switches 21, 19, 18 and 20 transferred at 11531, 18576,
18675 and 23425. Held BSPs were 0+10, 0+3, 0+10 and 0+11.
The driver reached a closed end near (1336.89,528.92,-15.34) still in
BSP 10. Reversing slightly triggered switch 20. The returned vehicle
stopped facing the end wall in BSP 11. Review the return trigger
coverage against the vehicle center and provide a clear drive-out
line. There is no solver attribution for that wall. The guest stayed
in BSP 0 without a remote driver replica. These four occupied transfers
do not establish a clear onward exit, the separate lower diagonal
or full-length driving in both orientations. Keep the private body
override and pool out of normal Extraction. See
build/ice-fields-driver-02bf8568/host.log, guest.log, pins.json,
offer.png, driver.png, inside.png, outlet.png and return.png.

The private `megaworld_ice_fields_exit` revision passed the forward
return seam and drive-out on the same Win64 7baf22c6, Classic OpenGL.
Cache `1031ad4eb383cd3805a0542a99cd6fd79c3890ad6b93449439361294f6ed393d`,
mode `2a32e762bd57215a5074ee530eab4a779709cc72287fabee0ed8faa3040dde8f`.
The private Spartan walked out of the lower room through the north
door and around the west side. The BSP 0 guest deployed Warthog
eb87028f. Host seat 0 crossed into BSP 10 at 14344. From
(1328.476,519.507,-15.550) the driver accelerated forward at 50°
through switch 20 at 14847 (1335.981,528.128,-15.365). The crossing
was offset 807.853 in X minus Y, close to the previous stopped line
807.966. Forward throttle remained 1.00 across the transfer.

In BSP 11 the front right bumper and tire contacted snow boulder
fbb402d5 at (1340.8260,531.0524,-15.6913) at tick 14910, depths
0.0276 and 0.0644. The player steered right and drove on without
reverse to (1348.031,523.741,-15.417) with full vitality. No change
to the boulder is required by this pass. See the logs, contacts.log,
host.input, exit.png, turn.png and clear.png under
build/ice-fields-exit-1031ad4e. Preserve this as a private seam
result. The lower diagonal and the length of the new route were
not tested on this revision.

**Lower Carousel blocked on 1031ad4e / 2a32e762.** Windows64
`9d7f57ae0272627ecac5f120a44b44a36b7fcadaf616f481f0767b3d6b253e7d`,
private same-machine OpenGL LAN, both logs name megaworld_ice_fields_exit.
Guest P1 deployed in BSP 0. Host P0 entered e9520041 by Action, seat 0
at 6390. Switch 21 reported contact_changed at 11266 and 13344.
Realignment transferred 11→10 at 14589, then 10→3 via 19 at 21883.
Held masks 401 then 009. The guest saw no remote replica across regions.
The driver backed off the upper approach onto the slope, then tried to
back down to the toe and drive up. Neither cleared the pinch. At 23400,
seat retained, up 0.817 near (787.414,-17.360,-31.360), rear right
bumper touched fc4c007c carousel_deck underside (depth 0.2742, normal
0.15668,-0.18024,-0.97106) while the right rear tire touched its upper
face (0.2599). Left rear tire touched fc290059 metal_small (0.0427)
at scenery origin (786.823,-17.3863,-31.9523). Left rear bumper
contacted BSP 3 surface 1 (0.0646). Check this side entry and lower
tie-in for clearance before another run. No clean toe approach or
round trip claimed. See build/carousel-lower-1031ad4e for pins, inputs,
frames, named loads and transfers in host.log, guest.log and native
contacts in host.debug.txt. No changes to physics or the upper seam.

**Carousel clearance follow-up. Inverted solid confirmed.** Exact
`1ac5d8f36dabe408d8379475f7fd3dbb164b94830e15abc4405eb8d266d8ee19`
and `8404d5199e7de89e28da8b5b8d25ba9b755fc55c5e9c364d4a6ead10ba328acc`,
Win64 `2c8d74793d377be21ee7c309468c5b20bdcbac9d07b039a1b4626657cd6b3656`.
OpenGL LAN, guest normal Deploy in BSP 0. Host drove e8dc0041 seat 0
through 21 at 7457 and 19 at 14956. On side descent at 15030 the roof
touched row 1005 f2e2007c with normal Z −0.97106 and rear tire +0.97106.
After backing to (789.279,-17.515,-31.900) the occupied ascent reached
(794.203,-24.169,-30.046) under the lip. At 17700 the front bumpers
hit BSP 3 faces 749/830 at depths 0.1296/0.2412. Front right tire center
Z −30.2256, radius 0.26, depth 0.1933, normal +Z resolves to −30.2923.
Roof front left Z −29.9908, radius 0.30, depth 0.0016, normal −Z
resolves to −29.6924. Reversed to the lower slope still seated.
Side entry into the slab prevents clean toe and crest acceptance.

Invader extraction of the exact model_collision_geometry confirms
inward planes. Surface designators 0,1,2,3 have no reverse bit.
At origin Z −30.95 plane 2 is −Z at local top 1.257630 and plane 3
is +Z at local bottom 0.657630. Slope planes 0/1 likewise point in.
Spark should reverse winding and normals for the standalone solid
from export_graded_deck before JMS emission. Check collision_layer's
[0,2,1] order for a shell versus a scenery solid. Keep shared BSP
winding unchanged. Verify signed outward normals on the recompiled
faces, including top +Z, base −Z and slope top
(−0.156677,0.180237,0.971065), before replay. See
build/carousel-clearance-1ac5d8f3/deck-planes.json, host.debug.txt,
host.log, guest.log, both inputs and host/window59222.bmp.

Death Island `megaworld_death_island_clear.map` matches
`2b03f012c630bd6ab2070fdd56122ac7acdb1d4a0e0cd8428cf23fba62ba8ee1`.
No sidecar. The previous near-bridge LAN setup cannot be replayed directly
on that identity. All 229 start and 24 vehicle XYZ rows match the unstaged
scenario readback in build/megaworld-death-island-warthog-lan. Row 9 is
(68.099991,36.049122,-21.075043). The private abc29c35 placement was
(-205.453283,495.235868,-23.78). Use ordinary travel from the original
start for exact-cache evidence, or supply a separately pinned derivative
with the previous near-bridge start and driver placements to isolate lane
clearance. Neither the center nor outer lanes of 2b03f012 are accepted.

**Death Island private driver derivative.** On
`504a21e49adbc95d222a0f607b6fd6b0fb2643ec5c42e38e2abcea5cbf05d181`
(no mode), Win64
`2c8d74793d377be21ee7c309468c5b20bdcbac9d07b039a1b4626657cd6b3656`
passed the occupied center round trip in private OpenGL Slayer LAN.
Set `HALO_DEBUG_INDEPENDENT_REGIONAL_BSP=true` on both test copies as
in the prior standalone test. Without the host offer the control stayed
in BSP 0. No change to default room negotiation. Guest Action boarded
e2710002 seat 0, host stayed in BSP 0. Switches 4/6/7/5 transferred
at 1008/3579/3921/7947. Host held 1→9→11→9→1 (hex). All 265 matched
seated samples through 8190 agreed on root and seat. Largest sampled
position difference 0.252 units rounded up. Base stop
(-205.346,493.100,-23.528). Evidence in build/death-driver-504a21e4-regional,
including both named loads, host transfer rows and inputs. This verifies
the derivative from the new near-bridge starts, excluding stock approach.

The later Vulkan check on the same derivative verified an occupied
0→3→0→3 over the short base seam with the other player in BSP 0.
The vacated connector can stay resident as a preview without a
simulation hold. Spark needs no new switch flag or cache format.
The first guest crossing still had a render/present spike.
[Performance evidence](TEST_EVIDENCE.md#short-death-island-seam-and-bounded-bsp-reuse).

Two further occupied out-and-back drives in the same match kept
e2710002 seat 0. In switch order 4/6/7/5, positive side ticks
10315/13250/13562/18254 and opposite side 18737/22116/22445/26511.
Switch 7 reported contact_changed at 22443 and passed two ticks later.
Across stations 60–480, perpendicular offsets from the authored line
were +1.49 to +1.76 out and +1.56 to +1.79 back, then −2.01 to −1.76
out and −1.95 to −1.39 back. Lane changes used the base end. This
covers usable lanes, not full-width clearance. Before switch 4 at
8940 a wide base approach struck BSP 0 surfaces 21278 and 21122
(front bumper depths 0.2512 and 0.2160). Backing out and realigning
worked. All 883 paired driver samples retained seat and root through
27030. Peak local tick difference in position was 1.203 units rounded
up at 20670 (guest host_tick 20673). For 189 exact tick and host_tick
matches the maximum was 0.482 rounded up. Final position
(-207.927,492.556,-23.528), full vitality, held mask 1 on both.

## Historical standalone Black Echo candidates

The current UNSC dedicated-pad export is
`releases/black-echo-elite-unsc-pelican-pad-20261123/be_native.map`,
SHA-256 `d113e9dbec1bae9554e7d4df3843ecc2bb6d40b4ee2c7cdf5f81831fc7b29b09`.
Spark requires `extraction.pelican_return_pad.v1` in `native_features`. The
reviewed Windows x64 test executable is `build/windows64/halo.exe`, SHA-256
`9486e339ee2a06f5ef7a0cae14c4798e553fcc157e26ccb93750ee52694cd550`.
It advertises the marker in contract v1 and passes 14 discovery checks.
Its generated build ID reports base `f94fc443`; the hash identifies the
build including the discovery change.

Native solo Windows deployment, field insertion, combat, technology pickup,
defense, recall and physical evacuation passed on that exact cache. Occupied
boarding was confirmed at tick 11790. At tick 14730 the Pelican's center was
inside the dedicated pad at (56.327, -105.464, 1.182), grounded at up.k .989
and slowing. The native landing and settlement gate then banked the rifle
and technology. After clean exit and restart in the same private save root,
the record was byte-identical. E at the hub reissued the two exact item IDs
and the player held the technology. Both processes exited normally.
Receipt: `build/native-black-echo-d113-pelican-pad.json`. Two authenticated
humans, repeat mission reset, and Covenant loaded return remain open.

The delivered Windows build also passed solo UNSC insertion on the exact
installed `d113e9db` export. Executable SHA-256
`cf6a00e01c2a7f586c2c39e3852961e0d0a9caa9c6ea2f21a148de16cf4917dd`.
The test used a fresh local profile, Delta disabled, and normal
Extraction → Play Solo navigation, movement, aiming and E. Hub deploy
control 3 at (40.928, -109.997, 1.455) showed “Press [E] to use device”
from (40.602, -110.346, 1.415) and accepted deployment. The control sits
visually low in the grass. Review its placement and visibility in Spark
while retaining the reachable interaction point.

The parked Pelican at (53.339, -102.537, 1.348) was grounded and stationary.
Its native seat 4 entrance at (53.718, -102.715, -0.012) offered “Press [E]
to enter side seat of Pelican” from (53.56, -102.75, -0.03). E occupied
seat 4. The occupied flight landed at tick 4800 with center
(77.802, -124.896, 1.400), up.k .991 and native landed state true.
Normal E disembarkation left the player on foot at
(77.740, -125.738, .518) with full health and shields. This run ended at
field disembarkation. Field terminal, return flight, settlement and
two-human acceptance on this executable remain open. Both installed
hashes matched after the run and the disposable staging was removed.

Spark's deployment-waypoint candidate CE609
`974e2ffa2d7bc2e125c22e2db48695362f6f86295d8e2ccc14ec420705c3be00`
loaded through Extraction → Play Solo with Delta disabled on Win64
`695463627c9256cf4628ce430ba800c008a0e76d9425425ce309f612b0ba4676`.
The hub waypoint and E prompt were visible near control 3. Normal E
activated deployment and then boarded a Pelican passenger seat. The
waypoint was absent while riding and after normal field disembarkation.
At tick 3780 the occupied craft reported grounded, stationary and landed;
the player was on foot with full health and shields by tick 3870.
The terminal still appears low in the grass. Hub reappearance after
return, the Spirit route and human multiplayer remain open. The installed
executable and maps stayed on their previous-good hashes.

Spark's early-evacuation CE609 candidate
`95603ac1ac3e734c1e44c223fb7784cc20d662645ec15f6cf2b10b339efd7bc4`
launched from Extraction → Play Solo with Delta disabled on delivered
Win64 `cf6a00e01c2a7f586c2c39e3852961e0d0a9caa9c6ea2f21a148de16cf4917dd`.
With ordinary controls, the UNSC player rode the Pelican in, disembarked
and used field control 4 without completing rescue, collection or defense.
After the ten-second countdown the recalled craft landed at tick 8460.
E physically boarded seat 1 at tick 8880 and the occupied Pelican flew
back. By tick 11760 the rifle, pistol and two frag grenades were banked.
Both native completion hooks woke. Cessation of the optional script was
not independently observed.

The idle generation-4 bank passed checksum and record-length verification
with two items and no escrow. It reopened byte-identical after process
restart. E at Deploy issued both exact item IDs at generation 6 with no
duplicate stash or escrow entries. This verifies restart and gear reissue.

Same-session hub disembarkation remains blocked on this route. After
banking the intact craft settled near (55.391, -99.150, 0.655) at hull
center, up.k .947, ground/rest 1 and linear/angular speed near .0001.
Native landed remained 0 and normal E left the passenger seated. The
authored `pelican_return` sequence waits for `extraction_pelican_landed`
before releasing its lock. Review that approach and landing footprint
so the stopped hull sustains the engine's .950 minimum up.k, with
clear passenger egress. Covenant and human multiplayer remain open.
The installed build and cache stayed unchanged.

Forerunner retains a completed, durably banked return as the same stop
while the craft remains grounded within its dedicated pad. At rest, it
can keep the landing signal for egress and the next crew's regular
boarding checks at up.k .940 or higher. Lift-off, leaving the pad,
replacement and recorded playback invalidate the stop. Fresh touchdown,
field pickup and banking retain the native .950 check on maps declaring
a landing output. Other seat, collision, operation and gear gates apply.
The post-bank boarding regression failed for both craft before the
change. All 101 focused checks passed and Win64 compiled as
`824f1633cd4d9d1c5e95c3e822c35f048e54b25f48cb8afc2afc225a0e00295b`.

Spark's grounded squad cache CE609
`26be7e13c17a368934a3b3ed0b24a309be99310cc0a036fd498a3b7af717b57e`
loaded offline through Extraction → Play Solo on Win64
`e7bb4797520901a8ce6bf63334cb8667574aec4b4d3ee60e7995cc8879f37309`.
Approach object 8 from the west, near (42.51, -110.04, 1.10), and aim
east and down toward its native center (42.728, -109.997, 1.205).
The ordinary E prompt appeared at tick 570 and E selected Squad 01.
The earlier southern approach showed no prompt. Normal E at Deploy
woke operation 1 once. A controlled native grenade death before field
departure woke the authored abort and respawned the player at the hub.
The checksum-verified stash recorded a loss with zero items, reservations
or escrow. Normal E at Deploy then woke operation 2 in the same session
without reselecting the squad.

A separate run on that cache, Win64
`149d1324f7e4e792b7a956470e8ad216f363fe5fb18775c43cc09acf819693e5`,
completed UNSC insertion, early evacuation without optional containment,
pickup seat 1 at tick 10020, and banking by tick 12900. The authored
Squad 01 completion woke. At tick 13020 the return hull still reported
ground/rest 1, up.k .947, motion .0012, strict landed 0, and center
(54.244, -99.715, .671). Normal E started the exit animation and the player
was on foot at tick 13050. E at Deploy woke operation 2 and reissued both
exact weapon IDs from the generation-4 bank without duplicates. Approaching
the second boarding on that executable found no valid seat with the
authored lock open at up.k .946.

The retained-stop fix passed live second boarding and departure on the exact
same 26be7e13 cache, Win64
`467381a3a0dbc1ed44fd1343c2c33eb2bff77e3d8ae63b247c740615aeaa0939`.
Extraction → Play Solo used a disposable offline profile and scripted normal
controls. The first insertion reached strict landed at tick 10650 (up.k .952,
origin 78.092, -124.922, 1.633), then normal E disembarked. The player used
field control 4, boarded the recalled craft in seat 1 and returned. The stash
reported two weapons and two frag grenades banked, and the authored squad
completion woke. The player left the stopped aircraft with E and activated
Deploy again. Operation 2 began in the same session. At tick 23460 normal
boarding offered seat 1 from (54.966, -97.722, -.104) at the retained stop
(up.k .947, strict landed 0, lock open). E seated the player by tick 23700,
and at tick 23790 the same craft was airborne with its passenger.

The second field touchdown needs a separate route correction. The intact
aircraft settled at origin (78.781, -127.796, 1.394), center
(78.759, -127.420, .919), hull forward (.316, .872, .375), up.k .923,
speed and spin .0001, ground/rest 1, strict landed 0 at tick 27120.
Ordinary E did not release seat 1. The authored insertion invokes
`ai_command_list pilot field_route` and waits for both `extraction_zone`
and `extraction_pelican_landed`. Review the repeated field approach from
the returned craft's different heading. The first arrival was about
2.87 units north and faced almost east. The second faced almost north,
after the stopped hull slid south. Target a field contact footprint that
holds the existing .950 floor across both launch poses. Retain the native
landing and collision gates. Private guest and authenticated human acceptance
remain open.

Spark's field-pad revision CE609
`ee28d5914a5916f011634fd720443f9d63419eca025670093b28ea97073f77c8`
was tested on Win64
`55897bff5d55bb5e50f29c2414e387c3a96511ca6293b7c4f998e42bed3c8e43`
with a private offline profile and ordinary menu, movement and E inputs.
The first insertion boarded seat 4 and the pilot reported arrival at tick
3720 for goal (80, -122, 1.850). The actual origin was
(80.532, -123.701, 1.803), with hull up.k .981, motion .0131,
and ground/rest/landed 1/0/0. The commanded stop left zero throttle.
At tick 4830 origin was (80.211, -123.920, 1.541), hull up.k .937,
ground/rest/landed 1/1/0 and facing (.143, .980, .139). At tick 9720
it had slid farther to center (78.568, -127.240, .919), up.k .926.
Normal E left the healthy passenger seated. Review the actual approach
and north-facing contact footprint. The sampled goal is approximately
1.8 units away from the first arrival origin and the facing point did
not match the observed hull heading. The corrected cache did not reach
field disembarkation or the second insertion. Keep the .950 landing gate.

On that same map, Win64 heading-only
`7845ee22be1606b801cd3eddadf0a3a0cff2e759fd63289bf3f42bac0a850ccb`
honored the native final facing command. At tick 5010 the actual hull
forward vector was (.899, -.407, .162), hull up.k .986, motion .0066 and
ground/rest/landed 1/0/0. The hull then slid to (77.358, -121.084, 1.461)
by tick 5250, with up.k .932 and ground/rest/landed 1/1/0. Ordinary E
did not establish physical egress. The heading correction alone did not
hold the authored landing footprint.

The same map with experimental field braking on Win64
`55c9e3fadc132dbb116be02533dc7073162cbf6182395037f84ba1542261c7cc`
stopped nearer the target, but by tick 9540 the hull was at
(79.221, -122.370, 1.505), forward (.907, -.204, .368), up.k .929,
and ground/rest/landed 1/1/0. Ordinary E after settlement still left the
passenger aboard. The field brake was removed. The hull became steeper
as its nose rose during final settlement. Review the ground and aircraft
contacts across the actual stopped footprint, not only the authored goal.

The heading correction remains. For an opted-in Pelican at its field
stop, the landing output, crew readiness and normal exit now require
native rest as well as the existing .950 landing test. The focused harness
covered rolling, settled at .929, and settled at .980. The final Win64
binary `ca48069b667acd813a4385c3bd4684874713e2aec6d50610ea51d901435bf18b`
linked locally. Live gameplay for the final binary, field exit on the
revised map, second insertion, Covenant and human multiplayer are open.

Local comparisons are pinned in `build/black-echo-transport-baseline/comparison.json`.
It records the exact preserved `d113e9db` and surveyed `b947dc53` copies, the
unchanged Windows baseline, the occupied pad-brake variant and the prior
successful executable hash. Only the hash and receipt remain for that older
executable. Spark also reproduced a missed pad on the previously successful
build and map. A broad braking experiment stalled before field recall and
was removed. The replacement applies ground braking only to a powered AI
aircraft during an occupied evacuation inside its dedicated return pad.
The existing transport harness reproduced banking refusal at motion .0070
and accepted settlement only after the production brake force crossed the
native .0050 gate. Both faction-pad cases and 89 transport checks passed.
Reproduce the landing with the isolated native transport map before another
whole-mission run. Native flight/braking belongs here; the route and pad
geometry remain Spark authoring data.

### Authored field hover transfer

A runtime advertising `extraction.hover_transfer.v1` accepts the unique
static boolean declaration `gs_pelican_hover_field` or
`gs_spirit_hover_field` as a per-aircraft opt-in. Use an existing
`extraction_<aircraft>_landed` output and the authored field volume.
The field output now means transfer-ready for that aircraft. It requires
native hover after recording cleanup. Keep the aircraft in the low,
reachable transfer pose until the riders finish the ordinary seat cycle.
Use `recording_play_and_hover` on arrival, `vehicle_test_seat_list` to
confirm the crew, and release hover before the next leg. Native
`vehicle_unload` and the normal player exit both use seat animations and
the selected exit clip's capsule-clearance check. Use the supported
native plane flight model for each aircraft.

For an airborne hub departure and return, require
`extraction.home_hover_transfer.v1` and declare the additional unique
static boolean `gs_pelican_hover_home` or `gs_spirit_hover_home`. Keep the
per-aircraft named return volume (`pelican_return` or `spirit_return`),
landing and boarding outputs, and home BSP ownership. Author the hold
above the surface with clearance under the entire hull and a reachable
native seat entrance and exit. End the native flight recording in hover
inside the correct return volume. The landing output requires native
hover without the grounded flag after playback cleanup. Keep that pose
through boarding, occupied settlement and passenger exit, then release
hover for the next leg. Routes without the home declaration keep their
existing grounded banking gate.

For authoring without a captured controller recording, use the same
native pilot and command list that already fly the route. Author a
terminal waypoint and a tight transfer volume high enough for full hull
clearance and low enough for the native seat entrance and exit. Spark
compiled both programmatic controllers with zero recordings and a
terminal Wait for advance. The existing playable cache has the wait
atom at grounded stops. After the approach reaches the volume and the pilot's command list reaches
its explicit end or authored wait-for-advance atom, call native
`vehicle_hover` once. HaloScript `ai_command_list_status (ai_actors
<pilot>)` returns 1 for a finished list, 2 for a wait-for-advance atom,
3 while running, and 0 for no command list. Use the status matching the
authored terminal atom. Then wait for the runtime's existing landed
output before opening boarding or accepting exit. For an opted-in
hover that output tests native hover, absence of the grounded flag,
volume membership and playback cleanup. Keep the existing native
boarding and banking outputs and use the existing timeout and abort
handling. Waiting for the landed output before calling hover would
require touchdown on the old route and deadlock an opted-in hover.
Native hover holds the pose it receives. It does not raise the aircraft
or make a blocked seat reachable.

Local readback of stock A30 `4875fa10` found 63 recording rows, including
`foehammer_rubble_in` and `lz_cship_drop`. Stock B30 `a6e2ae62` had 34,
including `insertion_pelican_1` and `extraction_pelican_drop`. Use these
for stock behavior and the existing native playback implementation.
The compact world still needs site-specific flight and clearance
evidence. Spark can use programmatic AI approaches for both airframes
without supplying those stock clips or a physical controller recording.

#### Extraction join airlift

For a map that opens with a faction airlift, require
`extraction.hq_arrival.v1`. Add an oriented
`extraction_unsc_arrival` and `extraction_cov_arrival` as protected
staging volumes inside the corresponding native HQ volumes and BSPs.
Place faction starts inside their own staging area. Keep the one
visible console and the intended disembark point outside staging but
inside that faction's HQ. Use a separate scripted Pelican or Spirit.
The normal raid aircraft keeps its existing gear and boarding gates.

Use native continuous HaloScript on the authority to admit newly
spawned players from the respective staging volume, including late
joiners. Select each staged player and their reviewed passenger seat
through native campaign seating. Keep the staging area isolated from
ground access to the terminal until the ride has run. Fly to the
authored HQ hold and use native seat disembarkation with a clear clip.
Forerunner suppresses the initial HQ briefing and console waypoint
in staging, while attached, while airborne, and in the wrong HQ.
The existing native marker and Action prompt take over when the player
is on foot in their own HQ outside staging. Maps without the arrival
volumes keep the ordinary ground start.

Verify each faction's first join and late join, empty and occupied
state, native exit clearance, and the actual prompt on both peers on
one pinned cache. The existing private `c0837526` pair still starts
players on the ground.

For one-way Marine and Covenant reinforcement drops, give each aircraft
its own scenario object and dedicated pilot. Fly the approach, hold
native hover above the surveyed drop zone, and unload only the assigned
infantry with native `unit_exit_vehicle` or an unambiguous native
`vehicle_unload` seat label. Wait for those units to clear their seats.
Release hover and send the pilot down the authored outbound path.
After the craft reaches the out-of-play exit, destroy the empty aircraft
using native `object_destroy` and retire only its dedicated pilot. A
campaign recording can instead use `recording_play_and_delete` on the
departure leg after confirming the infantry and players are clear.
Keep the delivered actors active and keep these flights separate from
the player evacuation and paid passenger bindings. The two authored
troop routes still need native multiplayer acceptance.

Native recorded flight uses Bungie's playback, unit controls and collision.
Managed aircraft with a landing output now wait for playback cleanup before
publishing landed or crew-ready, accepting boarding or exit, and banking.
Starting native playback clears both outputs immediately on the host, so
HaloScript can wait on the next touchdown even when it starts the clip and
checks the device groups in the same tick. The Windows x64 build passed 96
focused checks and a native Extraction hub startup. The exact executable
and fixture hashes are retained in the same comparison record.
Boarding-only maps now also clear the crew output as playback starts and
keep it clear through native thread cleanup. Their authored landing rules
still govern boarding and exit. The focused two-leg regression reproduced
the stale group and then passed with the other 96 transport and recording
checks. Windows x64 SHA-256 `406051a5a8263d7ca6feb8f738bf2bf6f161ebc3028ac2c5c934a31e7ae4a1bf`
compiled. The combined recorded flight and crew-only route still needs a
live authored cache.
On return, the same native thread gate now protects passenger banking and
the successful or aborted aircraft callback even if only a boarded output
is configured. Existing route landing requirements still apply. Two
regressions reproduced premature inventory consumption and abort release.
Both passed after cleanup gating, with 99 focused checks in all. Windows
x64 built as SHA-256 `f80831ef378cd54c6d72ebb3f35a3374783ea33ccf73a1bb50370acd433b15eb`.
A final `recording_time` of zero alone can precede that cleanup. Spark should
use `recording_play_and_hover` for an authored clip ending with real ground
contact and wait for the faction's landed output. Release hover with
`vehicle_hover` before the next clip and preserve the native seat, cinematic,
pad and settlement gates. An airborne hover still cannot bank.
Crew-only transports now also wait for the native playback thread to
finish before voluntary boarding or exit. The existing authored seat
locks still control touchdown rules after playback. Landing-output
routes still require native touchdown, and damaged craft can release
passengers. The two crew-only regressions reproduced both gaps before the
fix. All 94 focused transport checks passed. Windows x64 SHA-256
`10f2792bb24bf7480d5d2451548f5c4ffe2295af716fdd1dc6266f7116b87002` compiled.

On that Windows build, the pinned Spirit fixture
`bc2b80b52d519e166c318bd1d8c24a585c1b94a7965222a3fb10524ddc2b5f25`
admitted a fresh Covenant profile. Near the landed hull, the native
readback identified unlocked seat 5 and its entrance at
(50.405, -106.966, 1.098). Normal movement toward that marker and E
boarded the Spirit at tick 5010. The player stayed seated as the aircraft
began insertion and reached (52.516, -111.847, 2.824) at tick 5070.
The process exited zero, input hashes held, and staging was removed.
This verifies ordinary boarding on the existing AI-scripted fixture.
Live authored recorded flight and Linux settlement remain open.

Insertion completion and new evacuation boarding receipts also wait for
native recording cleanup on crew-only transports. Older routes retain their
authored landing rules. The focused test reproduced a false field arrival
during a fly-through, then verified that arrival and boarding resume after
playback. All 77 native transport settlement cases passed. Windows x64
`08adb364b18a77e38f7bf024e9a88de1ef86376100fec2ddffa07f8777768f68`
admitted unchanged `fn_transq`
`23a8f945f5b0d056d7b693cc82651a66b40a8111c28b39abc82d9773ebcfa746`
and ran to tick 450 in a private hub smoke. Arrival timing is harness-verified.

On transports using an authored crew-ready group, successful native seat
entry clears the group immediately. Readiness and a new evacuation receipt
wait for the entry animation to finish. Maps without the crew-ready group
retain their existing evacuation receipt timing. Windows x64 compiled and
89 focused checks passed. The isolated E-key Pelican insertion observation
and exact hashes are in the existing transport comparison record.
When playback possesses a plane, native seat power and wake inputs take
priority over an attached suspended AI pilot's parking logic. Suspension
governs parking again when playback releases the plane. Windows x64 passed
39 focused checks and a bounded stock B30 passenger-flight control. Black
Echo's authored routes still need native acceptance.

Windows x64 compiled. 96 focused recording and transport checks passed,
including the final-frame/hover transition and both faction return pads.
The exact Windows executable, stock b30 and isolated be_native fixture
hashes are in `build/black-echo-transport-baseline/comparison.json`. Both
short runs exited cleanly, and the fixture exposed a native landed aircraft.
The combined recorded Extraction flight remains to be tested with authored
clips on the Black Echo map. No full mission was replayed for this change.

On the same pinned be_native map, both builds accepted boarding and landed
at the field. The handoff build also accepted a normal E-key disembark and
landed back at the hub empty at tick 3120 (52.437, -110.089, 1.832). The
readback in `build/native-isolated-empty-return-handoff.json` covers the
existing AI route. The same map and handoff exe also passed physical recall,
occupied evacuation, solo banking and disembarkation. The private gear record
read back two unique stashed weapons with a valid checksum. The sampled hub
pose after banking had ground contact but did not capture the settlement tick.
Receipt: `build/native-isolated-occupied-return-handoff.json`.
Spark 25a2cdc can assign recorded legs for both factions. Black Echo still
needs embedded Pelican and Spirit recordings and authenticated acceptance.

The same exe also passed Covenant selection, insertion, terminal recall,
physical Spirit evacuation, banking and normal hub exit on pinned be_spirit
bc2b80b52d519e166c318bd1d8c24a585c1b94a7965222a3fb10524ddc2b5f25. A
fresh process read the bank byte-for-byte and redeployed the same plasma
pistol item ID through the hub controls. Both processes exited cleanly.
Solo AI-route evidence: `build/native-isolated-spirit-redeploy-handoff.json`.

Stock Halo campaign co-op can spawn its second opening player before the
first script tick when a separate authored start is clear in the active BSP.
The existing wait still governs extra players, late joins and blocked starts.
The stock B30 script assigned two separate Pelicans. On two Windows x64
loopback OpenCE sessions, both boarded, rode and disembarked. The exact
tested map and executable are pinned in the transport comparison record.
Extraction uses its authored hub start policy.

Six independent loopback processes verified the stock B30 opening. The two
named players rode and disembarked, then the four additional players spawned.
The normal co-op teammate placement uses the native collision search and
rejects a placement supported by a player body. All six settled at separate
ground-level positions and responded to local input. Sixty focused checks
passed. The comparison record retains the hashes and two host movement
refusals seen during the run. Authenticated mission acceptance remains open.

The preceding UNSC split-return export is
`releases/black-echo-elite-unsc-split-return-20261123/be_native.map`, SHA-256
`571f9479c47c1105c5f4a1e7d10187b5b8996e613aa20ba6ec37084e1ae6dd0f`.
Spark verified two offline banks and byte-identical gear after restarting.
Their Windows build `eefe6b83` then refused deployment at profile resolution.
Forerunner independently matched the hash and verified a fresh profile launch,
3,680 tags, native Extraction hub admission and solo player spawn on Ubuntu
WSL2 x64 with software OpenGL. Cache unload now waits for the startup profile
scan, which was responsible for both the cache and lightmap draw assertions.
With the startup wait, an ordinary E-key deployment passed before and after
a clean process restart on fresh Windows x64 and WSL2 x64 builds. Each pair
reopened the same native profile and FRNG gear record in its private save root.
The initial restart checks began with an empty stash. Receipts:
`build/native-windows64-black-echo-restart-profile.json` and
`build/native-linux64-black-echo-restart-profile.json`.

A separate Windows x64 solo run on the exact split export banked the rifle and
technology after physical Pelican insertion, combat, collection, defense,
recall and evacuation. The occupied return took roughly three minutes after
boarding and had substantial drift. At tick 17490, the last recorded Pelican
sample before the bank was (59.561, -81.212, 1.912), landed but still moving.
After clean exit and fresh launch the idle, checksum-valid bank was
byte-identical. E at the hub moved both weapon entries from stash to
reservation (generation 4 to 6), and the technology was physically held
again. The item-ID check compared a tuple with a list and did not run the
ID comparison. Receipt: `build/native-black-echo-571f-banked-restart.json`.

The same exact export also reached solo combat, technology pickup, defense,
recall, physical evacuation and a checksum-valid two-item bank on WSL2 x64
using software OpenGL. Loaded boarding was at tick 10620. The Pelican passed
near the authored approach at tick 13470 and subsequently drifted to y -79
before the bank. The restart harness lost its PID, and its recovery copied
the bank and profile payload without native save-directory metadata. The
second process deployed a fresh profile and left the recovered bank
byte-identical. Linux reissue and item-ID continuity remain open. The
next run needs the intact private save root across both processes.
Receipt: `build/native-linux64-black-echo-571f-banked-profile-recovery.json`.
A bounded WSL2 x64 check also admitted the isolated Spirit cache
`bc2b80b52d519e166c318bd1d8c24a585c1b94a7965222a3fb10524ddc2b5f25`
on the same Linux build used for the split-export bank
(`0ea3bb127700dccb6d05c25d03c67d0c6ef4484f1f4b54e850a649fc69aef08c`).
With copied CE resource banks and a fresh native profile, normal input
selected Covenant at the live control and pressed E at Deploy. The
Covenant player started the run and held plasma pistol tag 243 at the hub.
Using its native entrance marker, a solo Covenant player boarded seat 5 at
tick 3960, landed in the field at 4500 and disembarked at 4560. E at the
field terminal called the Spirit at tick 5640. The player boarded again
at tick 6420 and returned aboard the aircraft. The game banked the
plasma pistol and two of each grenade, then E disembarked at the hub at
tick 7110. The Spirit reported ground contact and native landing there.

The first process exited zero. A second native process reopened the same
intact private profile and byte-identical generation-4 bank, SHA-256
`c6903bcd947293db7620b391ffc026fe642243d7c1a0a75d2d1db157018ecfd0`.
Normal Covenant and Deploy controls advanced the record to deployed
generation 6 with the exact same pistol ID `1fb32dcd30490a2f1319e2fc8e055a5d`
in its single issued slot. Both processes exited zero. The map,
executable and resource hashes held, and staging was removed.
This verifies the solo AI-scripted Spirit loop on the pinned WSL2 build.
The split-export bank and authenticated Black Echo mission remain open.

Reliable pad touchdown and two-authenticated-human acceptance remain open.

The compiled shared `extraction_return` covers x 36 to 76, y -119 to -81,
and z -1 to 7. The last aircraft center (-80.978 on Y) was just beyond its
north edge before banking. Keep that volume for player services. In the next
export, add a dedicated `pelican_return` around the clear touchdown surface
near the occupied target (55, -102.915, 1.8), sized to the settled aircraft
center. Point both Pelican hub arrival scripts at that pad, use the existing
native landing output, and measure the approach through touchdown. The
optional runtime binding raises the banking requirement only on maps that
author that pad. The flight path and deceleration still need native proof.

The preceding aligned UNSC route export is
`releases/black-echo-elite-unsc-hub-aligned-20261120/be_native.map`.
Windows x64 independently matched SHA-256
`40d2ce850682d1e3ed871e28481eadc0513251fe37e8b95987126cf1809299da`,
loaded all 3,680 tags and admitted the native Extraction bindings. Spark's
readback adds airborne waypoints (45.9, -100.95, 6.6) and (49.8, -101.77, 4.75)
and an aligned final approach. A separate Windows x64 run on that exact cache
used a temporary saved profile and normal keyboard/mouse input. The Spartan
deployed at tick 660, occupied Pelican seat 1 by 1320, reached native field
landing at 3030 and exited on foot at 3090. The empty Pelican reached native
ground, rest and landed at tick 5640, origin (52.399, -100.737, 1.546),
up.k 0.993 and zero motion. Its observed center (52.546, -100.546, 0.989)
is inside the authored return volume and outside both field volumes.
The run exited cleanly and the staged and protected hashes matched.
Receipt: `build/native-black-echo-40d2-aligned-flight.json`.
A follow-up Windows x64 mission on the same hash used a temporary profile
and native input. The Spartan reached the rescue rally with the Marine
alive, killed the facility guard, and collected the technology. The standing
pickup pass ended with the item unowned. From (54.276, -94.644, 0.005),
level aim and crouch gave swap action 6 for object 14 at tick 6120. E moved
the technology to player unit 11 by tick 6210. Invader independently found
byte-identical technology tags in `7026f5fa` and `40d2ce85`. Rifle fire cleared
defense. Native E at (70.628, -128.413, 0.747) activated the field terminal and
the countdown completed. The recalled Pelican landed at tick 10410 with
up.k 0.957. The Spartan physically boarded seat 4 and departed by tick 10860.
At the 135-second observation limit, the loaded Pelican was still rolling
near the hub at (50.341, -104.634, 1.815), with ground 1, rest/landed 0,
up.k 0.969 and motion 0.0444. No recovery was credited in that run.
Compact receipt: `build/native-black-echo-40d2-mission-pickup.json`.

A longer solo Windows x64 run on the same cache and executable completed
loaded return and native banking. The Spartan boarded at tick 10230. The
pilot trace reached `hub_route` command 11, `go to (p6) and face (p3)`,
and the aircraft circled the stop before settlement around tick 16950.
The host reported stash 2/32 and two frag grenades. Independent readback of
the actual checksum-verified gear file found version 1, idle phase, escaped
outcome, generation 4, the assault rifle and the technology, and zero
reserved or escrow items. The first E after banking did not disembark the
player. By tick 17250 the aircraft reported native ground, rest and landed
at (53.026, -100.860, 1.226), with zero motion and up.k 0.950. At shutdown
the player was still seated.
Compact receipt: `build/native-black-echo-40d2-mission-settlement.json`.

The subsequent uninterrupted solo run verified the rest of the native gear
loop on `40d2ce85`. The same parked pose repeated with native ground, rest
and landed at ticks 18240 and 18270. Normal Use detached the passenger by
18330. He walked to the hub terminal and used it at 19770. The verified stash
changed from idle generation 4 with two banked items to deployed generation 6
with those exact two IDs reserved and no duplicated stash items. Player unit
11 held the reissued technology at tick 19800. The engine and map were
unchanged and the private staging was removed.
Receipt: `build/native-black-echo-40d2-mission-redeploy.json`.

A second authored mission still needs authoring work and native verification.
Independent Invader readback found one wake of dormant `gs_mission`, in
startup `gs_mission_bootstrap`. The continuous Pelican settlement callback
sets only `gs_pelican_settled`. A repeatable Spark mission must rearm its
objective and encounter state after a new deployment, using the existing
native control signals or per-squad operation hooks. Leave banking and
equipment ownership with Forerunner. Loaded approach time, an exact
post-bank process restart, and two authenticated human runs remain open.

Spark's isolated run at `4249988` on the preceding UNSC cache `7026f5fa`
verified technology pickup, rifle selection, defense and field-terminal
activation. The empty Pelican circled the hub. Radius-only diagnostic
`3564bca8` stopped the circling but settled at (51.842, -101.543, 1.216)
with up.k 0.938–0.939, below the unchanged native 0.95 gate. Preserve the
authored near-pad, east-southeast approach and native contact checks.

The separate CE609 faction exports before the UNSC pickup correction were
derived from the preserved Elite start layout. The UNSC export at
`releases/black-echo-elite-unsc-20261120/be_native.map` has SHA-256
`700af26afbb9e7d63d86fb55b4683240187a0d4f6edecc8184a3b98e326a7b16`.
The Covenant defense-cover export at
`releases/black-echo-elite-defense-cover-20261120/be_native.map` has SHA-256
`88a13c271422a4f480f91e43ec31f8f1948e8ed6730969fbafbd03f188ad6e7f`.
Use the corresponding export for each faction route.

Forerunner ran the exact Covenant defense-cover export with one offline
player. Native seat 5 boarding, field landing, voluntary dismount, the
rescue rally and facility combat passed. The defender died near
(81.763, -93.901, 1.788). The Elite reached (55.276, -86.547, 0.061) at full
vitality, about 0.58 units from the authored technology at (55.846, -86.472,
0.078). The sampled aim and Use inputs did not obtain a native pickup offer.
Defense never spawned and the extraction control stayed locked. Spark can
check access around the parked Spirit and reuse its UNSC grounded-pickup
placement workflow on the Covenant route if another approach remains
obstructed. Keep the exact technology tag and its artifact-volume trigger.
The scoped native receipt is `build/native-black-echo-88a1-covenant-route.json`.

Spark's separate Covenant grounded-pickup export
`releases/black-echo-elite-covenant-grounded-pickup-20261120/be_native.map`
was verified on Windows x64 at SHA-256
`a051468999467f5c5e95e73b1215b6006da748a4cea7d684e6570487063e0fc0`.
One offline player selected the native Elite, deployed, rode the Spirit,
disembarked at the field, and reached the rescue rally. The player killed
the facility defender, obtained swap action 6 after a crouched approach at
(54.236, -94.629, 0.009), and acquired the exact technology on Elite unit 9
by tick 10080. Defense cleared and normal E started the field countdown.
The recalled Spirit landed at (93.938, -132.030, 2.104), up.k 0.991, at
tick 14340. From (89.440, -129.704, 0.769) the player received no evacuation
seat offer. Native seat 8's entrance was (89.785, -130.439, 0.482), about
1.05 units away by native readback. The approach needs to close that gap
before concluding a seat or animation defect. Loaded Spirit return and
banking remain open. Receipt: `build/native-black-echo-a051-native-spirit-route.json`.

The same `a0514689` export passed Covenant insertion from the normal Windows
Extraction → Play Solo menu on the installed executable
`cf6a00e01c2a7f586c2c39e3852961e0d0a9caa9c6ea2f21a148de16cf4917dd`.
The local profile used E at (37.50, -104.49, 1.00) to select Covenant and
at (40.466, -110.501, 1.442) to deploy with a plasma pistol. The near-side
approach at (53.99, -88.44, 0.14) offered “Press [E] to board.” E seated the
player in the Spirit and the occupied flight reached its field pad.
Voluntary E disembarkation put the player on foot at (91.320, -133.829,
0.741) at tick 11520 with full health and shields. The test used normal
movement and seat controls, with no placement or forced seating.
A later isolated Win64 run (executable SHA-256 `2519534acad4be0d65b7095239a2052afd7b7da53f0f774372c1a301e35be1f5`)
used the same map and displayed “Press [E] to board Spirit.” The normal
interaction seated the local Elite and the Spirit lifted off. The HUD fallback
uses the vehicle's authored icon-text when the seat label is absent, or the
bound `extraction_spirit` or `extraction_pelican` vehicle name when the vehicle
label is absent. Author both icon-text entries for localized vehicle and seat
messages. Screenshot: `build/windows64/screenshots/black-echo-spirit-boarding-prompt.png`.
Field objectives, return boarding and banking were outside this installed
build's smoke. The original staged UNSC map and resource banks were preserved.

On the Windows pad-discovery build, the same exact Covenant export confirmed
Elite insertion, on-foot disembarkation, recovery of the technology on unit 9
at tick 9660, and a usable field control after defense. The replay driver's
chase left its expected route during combat, and its subsequent straight-line
approach stalled at (53.882, -102.901, 0.005). No field use or evacuation seat
was attempted in range during this run. The first check remains the physical
approach to the recalled Spirit's seat 8 from the near side. The next replay
should keep the approach to the earlier verified field route and explicitly
track player death and respawn during pursuit.
Receipt: `build/native-black-echo-a051-native-spirit-loaded.json`.

An isolated replay from the normal Windows Extraction menu on installed
executable `cf6a00e0` defeated the facility guard and physically recovered
the technology after the swap offer at tick 16020. The defense guard killed
the player before the field control opened. An ordinary hub respawn and E at the deployment
terminal started a new gear transaction. The loss record at generation 3
was idle with outcome lost and zero stash, reservation or escrow items.
Generation 5 was deployed with the same prior outcome and zero stored items.
Both records passed their on-disk digest check.

After that second deployment, the native trace still showed the original
facility guard dead, the original defense guard at 0.189 body vitality,
and the field control locked at tick 20880. Gear redeployment works on this
export. The authored encounter state carried over. The exact cache carries
`gs_mission` and `forerunner_extraction_complete`; the
`forerunner_squad_01_begin` and `forerunner_squad_01_complete` names are absent
from its native string data. Spark should wire rearming of AI, technology,
mission progress and control state to the existing operation-start path and
demonstrate two distinct attempts in one session. Field recall and evacuation
boarding were not reached in this replay.
Receipt: `build/native-black-echo-a051-loss-redeployment.json`.

Forerunner independently ran the earlier UNSC export with one offline player. Normal
deployment, Pelican seat 4 boarding, field landing and voluntary dismount
left the Spartan at full health and shields. The Marine and player reached
the rally and the native `be_covenant` facility guard spawned near
(58.86, -89.41, 0.05). The field control at (70.928, -128.997, 0.820)
remained locked before the facility encounter was cleared. With the revised
crew-readiness check, a second run passed deployment, boarding, landing
and voluntary dismount. The input driver then stopped at (72.77, -124.191,
0.713) outside its 0.8-unit intermediate waypoint tolerance. That stop
did not demonstrate a collision or mission-script failure. Combat,
technology, evacuation, banking, redeployment and paired authenticated
play remain open. Native receipts are
`build/native-black-echo-700a-unsc-field.json` and
`build/native-black-echo-700a-facility.json`.

The preserved 20 November CE609 candidate (Spark `8e4f912`) is
`releases/black-echo-elite-separated-starts-20261120/be_native.map`,
SHA-256 `04d9ccd199fef0bba6d30a54e7c7f3682f9766ddc0f94ee347cde6c9677c113f`.
It combines the reviewed Elite faction placement with four grounded hub starts.
The exact cache admitted and deployed a fresh offline Windows x64 profile
through native movement, aiming and Use. The player spawned at
(43.002, -110.999, 1.076), walked around the terminal, and received the
native device offer from (40.313, -110.229, 1.428) while looking toward the
control center. Use opened one disposable gear record and advanced the
operation to deployed. The prior probes stopped farther away. This checks
the hub deploy control. Field calls, paired faction play, evacuation and
banking still require gameplay acceptance. See
`build/native-black-echo-04d9-close-terminal/result.json`.

Native test recordings can use `aim:<dx>:<dy>` for relative mouse input
through the existing input script. The original map currently supplies a
placeholder name for the deploy terminal. Forerunner's existing HUD
fallback now shows a usable device prompt for that case. The Windows native
readback shows **Press [E] to use device** above the deployed notice.
Evidence: `build/native-black-echo-04d9-terminal-label`.

A fresh offline profile used the Covenant control from
(37.423, -104.510, 1.028). The runtime changed the native body from the
Spartan to the authored Elite, then retained the Elite on deployment.
The native inventory trace showed the starter plasma pistol attached to
that Elite and the sampled player had full body and shield vitality.
Evidence: `build/native-black-echo-04d9-elite-selection/result.json` and its
native trace.

An offline Windows x64 input run walked to the Spirit and boarded seat 5
through the native passenger offer. The pilot flew to the field and landed
at (93.934, -132.037, 2.106) at tick 6150. The Elite used the native exit
and disembarked at (91.337, -133.815, 0.740) with full health and shields.
The Spirit began its scripted return after disembarkation. Evidence:
`build/native-black-echo-04d9-spirit-first-landing/result.json` and its trace.

The offline run confirmed `gs_spirit_player_arrived`. A player and the
living Covenant rescue actor both reached `be_survivors`, and the facility
encounter spawned one opponent. Native actor readback located the opponent
near (81.99, -94.00, 1.78). A rock face blocked the direct approach.
The verified foot route from the rally goes south via (55.6, -94.2),
(58.0, -96.6), (60.4, -98.6), (61.6, -99), (65.6, -99), (70.8, -95.8)
and (76.4, -95.8). Native combat killed the defender and spawned
`technology_grunt` at (55.84, -86.44, 0.07). The Elite returned, used
the physical pickup and acquired the exact tag, setting `gs_collected_4`
true. The pickup replaced the active pistol and the defense actor kept
full vitality while the technology occupied the equipped slot. The other
inventory slot retained the plasma pistol. The native keyboard switch
equipped it with full battery. The firing capture from the pickup position
shows the landed Spirit in front of the defender at (59.85, -85.47, 0.10).
The inner flank left the defender at full vitality. The outer route via
(58.17, -90.69), (62.13, -90.62) and (62.45, -87.78) exposed both sides
to fire. The Elite removed the defender's shields and took damage in
return. The bounded run ended with the defender alive and
`gs_extraction_armed` false. Field evacuation and banking remain open.
Evidence: `build/native-black-echo-04d9-elite-bsp-approach` and
`build/native-black-echo-04d9-elite-defense-keyboard`.

The follow-up outer flank via (58.14, -90.79), (61.93, -90.68) and
(62.44, -87.90) reached the fight at full vitality. The defender moved
from (59.72, -85.31, 0.10) toward cover near (58.25, -85.47, 0.06);
the Elite damaged it to 72% health. One defender survived and
`gs_extraction_armed` stayed false. Evidence:
`build/native-black-echo-04d9-elite-outer-defense/result.json`.
Both faction routes still need two consenting players using independent
Delta identities and physical controls. This local run did not exchange
account proofs or reach the field call, banking or redeployment.

A follow-up offline input run cleared the facility, collected technology
and approached the defense guard from south (62.36, -88.20, 0.50) and north
(61.67, -83.46, 0.43). The guard lost its shields and retreated to
(58.44, -85.25, 0.06). It recovered to full shields at 95% health. The
field terminal remained locked. Readback of the exact Spirit root collision
mesh with native center-of-mass adjustment and the recorded parked pose
(59.04, -84.50, 1.52) intersects both tested torso-height firing lanes in
the static reconstruction. Spark should check the guard’s fallback firing
positions against the parked hull and place them in reachable cover with
a clear approach. Preserve the native guard-death and boarding gates.

The same exact cache also admits native default UNSC deployment. An
offline Spartan boarded Pelican seat 1, landed at (78.091, -124.922, 1.633),
and voluntarily disembarked at (78.549, -124.952, 0.409) at full health and
shields. The player walked into the compiled be_survivors bounds and stayed
there at (50.492, -89.956, 0.185). The living Marine remained at
(78.170, -124.909, 0.472), the facility encounter was absent, and the field
terminal was unusable through tick 6495. Compact native receipt:
build/native-black-echo-04d9-unsc-objective-readback.json.

Invader recovery from this exact cache independently confirms that gs_mission
waits exclusively on gs_spirit_player_arrived, then starts the Covenant rescue
encounter. gs_pelican_insertion_complete reports the authored troop sequence.
Spark needs a UNSC mission entry that observes the living Pelican passenger’s
grounded disembarkation, using the existing Spirit passenger check as a
reference, and drives the Marine rescue route before the field terminal is
powered. Keep the Covenant branch and native gear/boarding requirements.

The managed Pelican/Spirit call checks incapacitation before accepting a
completed request from outside the landing zone. Revival can restore that
request without a new countdown or gear write. The regression failed before
the repair and passed after it. Windows x64 and 38 focused checks passed.
The exact cache spawned a healthy offline player in the native smoke run.
Chupathingy source 9990568 has native map and vehicle paths. Forerunner
owns this map’s Extraction aircraft signals and gear settlement. A native
Chupathingy run of this exact cache is unverified.

The preceding Grunt CE609 candidate was
releases/black-echo-native-covenant-technology-grunt-20261120/be_native.map,
SHA256 d4ca73c8f3250501efc1448b81f86fa5e150e53f9833125f366977b91fd15213.
The compiled weapon forerunner/be_native/technology_grunt uses pp and the
native unit_has_weapon objective tests that same definition. Two Windows
clients joined the private session and matched the exact cache. The hub
admitted the map. Account proofs were not exchanged with profile sharing
off. Live technology pickup and authenticated banking remain unverified.

Black Echo's large HUD is present in the cooked CE609 tags. At 960x540,
the radar is about twice the width of stock CE with the same runtime.
The candidate ui/hud/cyborg shield background and health background have
scaling flags 0 and offsets (0,2) and (-10,36). The stock tag uses the
high-resolution scale flag (4) with (0,1) and (-5,18). On the assault
rifle HUD, the candidate static and meter flags are 0 at (0,42) and
(-2,40), where stock uses 4 at (0,20) and (-1,20). Match the radar panel
and blip positions together. The candidate's single-player blip anchor
is (104,103) versus (41,41) in stock. Preserve the artwork and align the
native placements and scaling flags for the intended on-screen size.
The 960x540 captures are build/black-echo-hud-before.png and
build/stock-ce-hud-reference.png.

The same cache has one native player start at (40, -110, 1.43069).
After a controlled two-client wipe, the original engine reused it for both
bodies. At tick 4020 both bodies had zero health and the same XY at Z 6.331
and 6.431. They continued rising six world units per second. Hub respawn now
waits for a free native start and preserves base health when the authored
equipment profile has two zero vitality modifiers. The exact-map retest
spawned both at full body health after the first moved clear. Spark should
place separate, grounded hub starts for all intended players, with clear
routes to the controls and passenger doors. Isolated controlled wipe evidence
is in build/native-spark-black-echo-d4ca-hub-repro/checkpoints.json and
build/native-spark-black-echo-d4ca-hub-respawn-fixed/result.json.

The hub deploy control is at (41, -110, 1.42002). The field call control is
at (71, -129, 0.78456). Check the actual control model bases against the BSP
and verify the front markers are reachable from the routes players use.
The visual terminal floor gap and the first unexpected death are unverified
in the controlled run. Normal input from either probed position produced no
host touch offer. Persistent deployment needs two bound Delta accounts, with
each participant opting into Share My Profile in Delta Profile > Privacy.

The compiled gs_mission powers extraction_activate off and sleeps on
gs_spirit_player_arrived before starting its objectives. A UNSC Pelican
insertion cannot satisfy that transition. The Pelican's existing
gs_pelican_insertion_complete tracks the authored troop disembarkation.
Use the existing Spark passenger-arrival tracking for both craft and start
each faction's objectives from its own living, previously seated passenger
after grounded disembarkation. The field controls must remain reachable
and become usable when their faction's objectives are met. Use the existing
operation and transport callbacks to rearm repeat deployment.

For reusable insertion, use native passenger seats and the existing Spark
transport controller for the Pelican or Spirit approach, landing and exit.
Opening the mission from the occupied craft can use its current passenger
view or an optional aircraft-relative camera. Support creator-supplied
briefing, radio, pilot, landing, departure and extraction cues through
native sound tags, subtitles and timed HaloScript. Missing cues and skipped
shots must leave the same aircraft, selected gear, physical arrival checks
and gameplay outcome intact. Keep each cue optional and keep camera cleanup
independent of flight. Use original or user-supplied media. Verify both
faction paths with two authenticated people using their own controls.

Spark's previous facility-cover CE609 cache is
releases/black-echo-native-covenant-facility-cover-20261118/be_native.map,
SHA256 ce892c715ccdb5eaaccb9c44a1a60b6148bc52b092244e12bc4632489a89b7bf.
The facility guard moved. The compiled technology weapon still uses hp,
which the Covenant player cannot equip with the supplied Grunt graph.
This candidate has compiled-cache readback only. The Covenant strand still needs
the compatible weapon definition and matching objective described below.
The extracted gs_mission begins by waiting on gs_spirit_player_arrived.
For a shared two-faction delivery, author a UNSC entry that follows the
Pelican insertion and live disembarkation, then use the correct faction's
rescue and objective flow.

Spark's Covenant rally and Spirit return CE609 cache is
releases/black-echo-native-covenant-rally-return-20261118/be_native.map,
SHA256 dfa84b9590929393e16a36b59a568b7ec0b1420e7cd7e2526505fb4a7a36d0b0.
Two authenticated Covenant players flew in and exited alive. The parked
Pelican stayed at (53.339, -102.537, 1.348). The empty Spirit traversed the
revised route and both clients saw it landed in spirit_return at tick
13680, near (59.049, -84.495, 1.535).

The living Covenant ally executed be_covenant_rally, reaching
(49.312, -87.728, .088) inside be_survivors. The host's arrival opened the
facility objective. Both peers saw the Armored Marine defender spawn and
fight. During the first attempt the guest was still approaching from
(54.010, -92.068, .170) when the defender's bullets and explosion killed
that player at tick 16170. The ally and host remained alive. Evidence:
build/native-spark-black-echo-dfa8-facility/result.json and both peer logs.
The paired approach then brought both living players into be_survivors at
tick 15390. Host readback confirmed the escort gate and living facility
opposition. While the guest was still turning to aim, the Marine
incapacitated and killed the guest near (56.493, -89.446, .077) at tick
15600. Both peers saw the ally survive and the same hostile actor. The
paired run is recorded in build/native-spark-black-echo-dfa8-paired-facility.
With both controllers aimed before contact, the next paired run cleared
be_cov_facility at tick 14910. Both players remained at full health. Both
peers saw the unowned technology at (55.84, -86.44, .07). The guest
reached (55.797, -86.632, .055) with no native pickup action. The item
stayed unowned and gs_collected_4 remained false.

The compiled forerunner/be_native/technology weapon uses the hp label.
The compiled Grunt standing graph accepts pr, ne, pp and fr. The
Spartan standing graph accepts hp. Native unit_can_use_weapon checks
the seat and weapon animation labels before offering pickup. For the
Covenant export, use a distinct authored technology weapon with the
animations and label of a supported weapon such as pp. Point the native
object and unit_has_weapon objective at that same definition. A
dual-faction candidate needs animations compatible with both bodies
or each faction's own correctly tagged objective. Preserve the native
eligibility and ownership checks. Defense, recall, boarding and
settlement remain open. Paired combat and pickup evidence is in
build/native-spark-black-echo-dfa8-native-mission.

Spark's pilots-hold CE609 cache is
releases/black-echo-native-both-pilots-hold-20261118/be_native.map,
SHA256 eed5856bc7d785522130b1b633a59266d1d23724ff1c7a5452a81cf180e47ef9.
The first two-account run found the old short walking line obstructed near
the parked Pelican, at (54.341, -103.839, .014). Both clients took the east
side around the hull in the next run, boarded the Spirit, flew and landed
at (94.063, -131.952, 2.170), and exited at full health. Both peers saw the
Pelican remain at (53.339, -102.537, 1.348) through the Spirit insertion.

The arrival latch spawned the Covenant ally. Both players reached
be_survivors on foot at (50.746, -89.466, .152) and (50.361, -89.568, .153).
Host readback showed one living Covenant ally, players inside the rally,
the ally outside, and zero facility defenders. The ally stayed in native
Guard with no movement destination at (58.811, -89.541, .046).

The compiled be_covenant encounter has a single native_squad, eight zero
firing-group masks, and one firing point near its spawn at
(58.846, -89.472, .078). ai_follow_target_players selects players for
native squad migration in encounter_update_follow. With these masks it
has no destination. Author a Covenant return squad with compiler-derived
ground firing positions inside be_survivors and native guard/attack
groups, following the existing be_marines/be_return pattern. Alternatively
attach an authored ground command list that physically leads the ally
into the rally. Retain the living-ally and player-volume checks.
Facility combat, collection and evacuation remain open. Evidence is in
build/native-spark-black-echo-eed5-east-corridor, including both peer logs
and the host console readback.

Spark's previous Spirit occupancy CE609 cache is
releases/black-echo-native-covenant-spirit-occupancy-20261118/be_native.map,
SHA256 7b3940f61ee960a158ee2281219a92cead6709a90f9b36b6c11bd950a1f0ba9d.
The extracted script now checks player bodies in the actual seat labels.
Two authenticated Windows clients selected Covenant, deployed as Grunts
with plasma pistols, and physically boarded seats 5 and 6. Both saw the
Spirit fly and land in spirit_zone at (88.563, -130.765, 2.070).

The host used the native exit from seat 5. At tick 11370 they were outside
at (85.221, -132.173, 3.549) with full health. At tick 11400 both clients
reported zero health near (85.056, -133.194, .396). The guest stayed in
seat 6. The Pelican had left its berth around tick 8100 without a logged
native flight command. At tick 11400 it was near the exit corridor at
(85.993, -128.701, 2.153), with its pilot and Marine still seated. The
trace does not identify the lethal damage source.

Spark should suspend the staged Pelican pilot using the same native
ai_braindead pattern already used by the Spirit, wake it for its own
departure or recall order, and keep its hull, approach and parking area
clear of both Spirit exits. Verify the route with both Grunt passengers
disembarking alive using native seats and collision. Retain the revised
player-seat checks. The failed exit is recorded in
build/native-spark-black-echo-7b39-west-approach. The initial automated walk
stopped before boarding at (55.703, -103.951, .003). The west-side route
cleared that approach.

A targeted replay on the same SHA enabled native player damage logging.
Both clients saw the Spirit land at (94.684, -131.898, 2.180). Both exited
with full health at (91.388, -133.917, .731) and (91.441, -132.490, .803).
gs_spirit_player_arrived became true, spirit_home began, and be_covenant
spawned one living actor. At tick 11130 both peers saw that actor alive near
(58.827, -89.509, .046), with the host on foot at (68.668, -117.017, .558).
The automated walking route stopped there before the rescue rally. The
compiled terrain block matches the earlier 0541 rally export byte for
byte. Its successful native footpath used (69.346, -120.815, .028),
(68.098, -117.549, .320), and (66.152, -114.892, 1.637) through that slope.
No damage was logged, so this replay does not identify the earlier lethal
effect.
Both live logs and the capture are in
build/native-spark-black-echo-7b39-exit-damage. Rescue completion, facility
combat, collection and evacuation remain open on this export.

Spark's elevated Spirit route CE609 cache is
releases/black-echo-native-covenant-spirit-flight-20261118/be_native.map, SHA256
8e8d33127c1ca3936e9f0c907f894884ccec3f8ba4d843ae3e55bb2d180e3121.
Two authenticated Windows clients selected Covenant, deployed, physically
boarded, and observed the native Spirit climb and fly the revised route.
The host reported the native landed signal inside spirit_zone at
(94.026, -131.955, 2.170). Both passengers physically exited alive at
(90.871, -134.083, .750) and (90.806, -132.688, .812).

The script never reached its passenger-arrival latch or spirit_home order.
At tick 9270 both players were on foot inside spirit_zone, the hull was
landed, the pilot occupied seat 0, and the built-in turret occupied seat 9.
The retained actor handle e2770008 resolves through its definition
e2ff018b to vehicles/c_dropship/cd_gun/cd_gun.biped. Native vehicle_riders
includes every seated unit, so list_count stays above the authored 1
after all passengers leave. Filter out installed vehicle components
when checking occupancy, for example by intersecting the current riders
with the current player bodies. Keep the existing live pilot, native
landing and actual former-passenger checks. Review the recall and return
waits that also compare the raw Spirit rider count to 1. Covenant rescue,
combat, extraction and settlement remain open. Evidence is in
build/native-spark-black-echo-8e8d-spirit-flight.

Spark's pilot-hold CE609 cache is
releases/black-echo-native-covenant-pilot-hold-20261118/be_native.map, SHA256
88ff10400e68b6e6773bdcf20f90f7228c0392c2d591d0721190e79e07a0091d.
Forerunner fe0a2a4f5c keeps a suspended native pilot seated while the
aircraft settles under gravity. Both authenticated Windows clients deployed
as Grunts with plasma pistols and saw the Spirit hold (57.281, -87.291, 1.415)
through the foot approach. They physically boarded native seats 5 and 6 on
both peers. The host confirmed the live pilot, crew-ready group and Spirit
return pad.

The resumed native pilot rejected both spirit_field movement atoms from
(57.281, -87.291, 1.416). The compiled BSP ray to p0 (65, -105, 1.825)
meets surface 2868 at (61.185, -96.247, 1.623). The direct ray to p1
(94, -128, 1.228) meets surface 2827 at (62.436, -93.006, 1.390).
Spark's newer grounded-pilot cache 77682fd39675886ae3efefaaf5744538cc7805a386f11f8fb8e5cce9ac593a5c
keeps these same points and intersections. Author a clear climb from
the parked berth, an elevated transit leg and a separate landing approach.
Check the hull clearance on the return legs too. Preserve the actual
boarding, landing and settlement gates. Spirit flight, field disembarkation
and Covenant mission completion remain open. Two-account receipt and
command trace are in build/native-spark-black-echo-88ff-boarding.

Spark's troop-standby CE609 cache is
releases/black-echo-native-troop-standby-20261118/be_native.map, SHA256
a5bf668050e6470e750dc20b75b1ccfe458c52de1b9d8b50782f792a4457f9f2.
It uses native AI suspension on the Pelican Marine before seating, then
resumes that same living Marine on his first field exit. The previous build
loaded it with two authenticated clients and confirmed both pilots and the
Marine in their native seats. The Covenant host had no native deploy prompt
at (40.620, -108.908, 1.273). The rebuilt runtime on the exact same cache
then verified both authenticated players deployed as Grunts with their own
attached plasma pistols. Both stayed at full health through the approach.
The guest stopped at (50.839, -102.842, .047), before a boarding attempt.
The landed Spirit was already outside both its authored pad and the shared
hub when both players deployed. At tick 8940 it was at (49.170, -71.942,
1.590) with its pilot seated, alert and at zero throttle.
Evidence from build/native-spark-black-echo-a5bf-spirit-return.

Forerunner now preserves the native rest state of a landed, idle,
AI-flown plane while its driver remains powered. Flight orders and
collision wake-ups retain the normal path. Windows64 built and 117
focused checks passed. On the exact a5bf cache, two authenticated
clients reported the same parked Spirit origin (57.335, -87.223, 1.446)
from tick 300 through 6270, after both players had deployed. At the
approach the host read the Spirit landed inside both return volumes.
The pair reached (55.451, -89.254, .111) and (56.196, -88.868, .087)
via the east side of the Pelican apron.

The parked Spirit still held at tick 7560. The Pelican pilot entered
native Charge at tick 7530, and the Spirit pilot entered native Fight at
tick 7620. The Spirit then moved while still reporting landed. The host
came within 1.131 world units of the nearest available passenger marker
and received no native boarding prompt. Both players remained alive and
neither boarded. Keep both standby pilots out of autonomous combat during
the shared approach and leave clearance to the actual passenger entrance
near (54.2, -87.7, .64). Use the native authored crew controls and preserve
the flight and passenger checks. The separate Covenant mission entry,
Spirit flight and settlement remain open. Evidence from
build/native-spark-black-echo-a5bf-parked-rest.

A separate two-account exterior approach reached the west side of the
authored berth at (53.425, -89.000, .169) and (53.516, -88.287, .116).
Both clients had verified a stationary Spirit during deployment.
The Pelican pilot entered Charge at tick 4530 and the Spirit pilot entered
Charge at tick 4620. By the exterior approach the Spirit had landed at
(55.899, -99.385, 1.333), inside the shared return volume and outside its
authored spirit_return. The host had no eligible seat marker. Test
passenger clearance after both standby pilots stay in their authored
berths through the walk. Evidence from
build/native-spark-black-echo-a5bf-exterior-seat.

The optional-Flood predecessor 70641e813f97e4e8bf741489425ebe3bcd41b5053e3c3adcf8acf3f0f0bcecae
puts be_containment east of the technology and records visits during the
ownership poll. Both native two-account attempts boarded, flew, landed,
disembarked and reached the living Marine rally. Foot movement stopped
before Covenant clearance at (52.089, -88.013, .092) on the direct approach
and (51.521, -90.375, .238) on the southern approach. A native screenshot
records a solid face on the southern approach. The exact obstacle is open.
Spark's compiled rays for the direct approach cleared the BSP and its
approximate parked Spirit hull. The Spirit pilot entered native Charge
while the UNSC players flew and later died. The grounded Spirit settled at
(51.076, -84.398, 1.476) in the first run and (51.770, -86.585, 1.521) in
the second. Review the Spirit standby route and park away from both foot
approaches. The optional branch, defense and settlement remain unverified.
Evidence from build/native-spark-black-echo-7064-direct and
build/native-spark-black-echo-7064-southern-route.

Spark's Covenant-body predecessor is
releases/black-echo-native-covenant-body-20261118/be_native.map, SHA256
2c8990af61f091ab524413cdc0ae41b0c1c5f2861955836ba96a9c8ba06569ec.
Two authenticated Windows clients selected Covenant at the native control
and deployed. Both peers read the actual Grunt bodies and each player's
plasma pistol attached to that body. The Spirit pilot occupied its native
driver seat. The Spirit reported ready, landed and inside spirit_return
when the pair began walking. The first player died near (49.432, -104.133,
.094) by tick 4650 and the second near (48.298, -103.584, .216) by tick 4980.
Both clients saw the deaths and the host reported both runs lost. The damage
source was not captured. Neither player reached a Spirit seat, and the
landed Spirit drifted to (52.684, -76.772, 1.562) by tick 5280.

Review the foot approach past the Pelican apron at those casualty coordinates
and the Spirit's touchdown surface. Keep armed standby crews out of combat
along shared hub approaches while preserving normal field allegiance. Author
a Covenant objective entry after Spirit field touchdown and disembarkation.
This cache's gs_mission waits on gs_pelican_insertion_complete. Preserve
the existing UNSC objective gate. Evidence from build/native-spark-black-echo-2c89-spirit-pair and peer logs.

On the same export, a UNSC run boarded the first player before the alert
Pelican pilot's facing reversed at tick 1530. The pilot had zero throttle
and no route. The hull rolled and settled by (56.866, -100.654, 1.491).
The guest stayed outside the second seat's native interaction range.
Forerunner now applies the parked hull heading after native AI look orders.
Windows64 built and 119 focused actor and vehicle checks passed. The exact
map on the rebuilt executable held its heading through tick 1530, when
the previous build turned. At tick 2070 both peers saw both players in
native seats 4 and 1. The Pelican took off, landed (78.656, -125.629, 2.011)
inside the field volume, and both players disembarked.

The host reached the authored rally with a living Marine. Both clients saw
the cleared Covenant encounter and the technology attached to the same
player by tick 6990. The Flood spawned, survived the attempted player fire,
and the collector died before the defense and extraction gates opened.
Physical evacuation, settlement and redeployment remain open on this map.
Evidence from build/native-spark-black-echo-2c89-flood-defense and
build/native-spark-black-echo-2c89-parked-look-override.

Spark's primary CE609 rally cache is
releases/black-echo-native-rescue-rally-20261118/be_native.map, SHA256
0541509920a71bbd753fd279e6650542d967fc70628b3b2b9ebb415b2e76bede.
Its rescue script waits for a player to share be_survivors with the living
Marine before the Covenant encounter. The first authenticated run boarded
both players. The Pelican's idle pilot look reversed before its hull did,
with zero throttle and the Spirit still far away. The Pelican rolled and
both pilot and Marine left their seats at tick 1320. The authored departure
gate stayed closed. Evidence from build/native-spark-black-echo-0541-rally-operation.
Forerunner now uses the hull heading when a grounded alert pilot has no route.
Windows64 and 30 focused checks passed. On the repaired build, the exact same
candidate held its heading through tick 1320 with both crew members seated.
Both authenticated players boarded, flew, landed at (78.670, -125.638, 2.008),
and exited normally. Both clients still saw the Marine alive at the rally at
tick 6000. The collector stopped before entering the authored volume.
Evidence from build/native-spark-black-echo-0541-parked-look and peer logs.
A follow-up on the corrected build reached the rally with the host at
(49.830, -88.968, .123), rescued the living Marine, cleared the Covenant
encounter and picked up the technology at tick 7410. Both peers reported the
same weapon attached to the collector. The authored pickup gate advanced,
then spawned the optional Flood encounter. The collector died during that
fight. Defense, physical evacuation, banking and redeployment remain open.
Evidence from build/native-spark-black-echo-0541-native-rally and peer logs.

Spark's alternate CE609 cache is
releases/black-echo-native-field-alignment-20261118/be_native.map, SHA256
539f6fa01a219ded36a412551248c3948fe11f1fa5fe239ad020d270c28c6303.
Both authenticated players boarded and took off. The pilot stayed on the
new airborne go-to-and-face waypoint (76, -121.75, 6.2). Its closest sample
was 1.780 units away while airborne. The touchdown command and landing volume
remain open. The final observed position
was (79.245, -118.817, 9.992). Command status 3 means an active native
command. Evidence from build/native-spark-black-echo-539f-paired-approach.

## Prior Covenant terminal candidate

Spark's revised Covenant terminal is in CE609 cache
releases/black-echo-native-covenant-terminal-20261118/be_native.map, SHA256
833f708130008508caab07fe2c6dd899a28b96e328c60039282d9c0e3a5a3648.
Both authenticated players used the revised control at (38.003, -104.528, .999),
deployed, and saw Covenant allegiance and plasma pistols on both clients.
The current cache uses cyborg bodies. Author a nonautomatic
extraction_covenant_body placement to exercise Covenant biped selection.
The Spirit reported ready, landed and inside both hub volumes at deployment.
The walk stopped at (46.371, -101.147, .774) before boarding. The Spirit
had settled near (55.565, -80.870, 1.550). Evidence:
build/native-spark-black-echo-833f-spirit-pair/result.json and both peer logs.

On the same export, two authenticated UNSC players boarded, flew, landed
and disembarked. In the settlement run the host read one living Marine in
be_survivors and zero remaining Covenant. Both clients saw the technology at
(55.84, -86.44, .07) by tick 6570, and both saw the living Marine beside the
rescue area. At (56.165, -86.769, .057) the collector had no native pickup
action and the item stayed unowned. The extracted weapon and cyborg bounds
read .10 and .45 world units. The older accepted cache offered a normal weapon
swap from the closer (56.003, -86.664, .052) approach. Pickup, evacuation,
banking and redeployment remain open. The authored gs_mission waits at
gs_pelican_insertion_complete. The Spirit path needs its own authored
objective entry for Covenant operation acceptance. Evidence:
build/native-spark-black-echo-833f-settlement/result.json and both peer logs.

One later insertion marked its cleared path as arrived at
(77.023, -115.954, 1.856), more than eight units from (79, -124, 1.85)
and outside the field volume. HaloScript command status 3 was still active.
Forerunner now checks the authored arrival radius for a configured aircraft's
stop before reporting completion after a cleared path. Windows64 and 28
focused checks passed. On the corrected build both clients landed and exited,
and the host confirmed the living rescue and Covenant clearance. The native
replay did not encounter the early-clear branch. The collector stopped at
(51.322, -87.272, .080) while the technology remained unowned at its authored
position. Evidence in build/native-spark-black-echo-833f-physical-pickup
and build/native-spark-black-echo-833f-arrival-fixed.

Previous Black Echo handoff: Spark's CE609 apron cache
releases/black-echo-native-apron-20261118/be_native.map, SHA256
7074cffcd9b637912c0f0b947fe83d0ee40b41fdb7a43393b6a3bf10249d2714.
In the first paired approach with a seat marker, the Pelican turned sharply
around tick 960 while its pilot had zero throttle. The Spirit's pilot began
native Charge at tick 1110 and later reached (53.214, -101.711, 1.391).
The guest saw a seat prompt at tick 4860 while the host reported the guest alive
below the hub volume. Departure then locked the seat before the guest's loss.
Keep the standby Spirit crew out of autonomous combat until its authored route.
Review dynamic clearance at the apron with both players approaching slowly.

Forerunner now keeps deployed teammates in the hub crew until field arrival
or loss, even across the return volume edge. The existing regression reproduces
the early departure on the old code. Windows64 and 73 focused checks passed.
On the fixed build, two authenticated clients physically entered seats 4 and 1,
flew to (78.746, -125.713, 1.991), and exited normally. Both clients saw the
living Marine, Covenant combat and death, and the technology spawn at tick
6660. The empty Pelican landed near the apron at (53.233, -100.705, 1.520).
The guest's input route stopped at (53.021, -92.560, .203); the live run ended
before technology collection. Continue with one collector and one player
near the field call point. Mission settlement and redeployment remain open.
Evidence: build/native-spark-black-echo-7074-apron-approach/result.json and
build/native-spark-black-echo-7074-crew-gate/result.json with peer logs.

Earlier Black Echo handoff: Spark's CE609 cache
releases/black-echo-native-escort-20261118/be_native.map, SHA256
51ba08d64c12c2ea27f0eeb3e79b5b75db2ff5710c37443547251e5c82dcfa0b.
On the existing Windows build, two authenticated clients boarded, flew, landed
at (77.706, -125.025, 1.878), and exited on foot. The living Marine followed the
new native be_rescue_route into be_survivors. Both peers saw the live Covenant
actor at tick 4260, its subsequent death and the technology pickup at
(55.84, -86.44, .07) from tick 4590. The late observer timed out waiting for
a live Covenant actor after the encounter had cleared. The host's true rescue
volume and living-Marine readback, the actor history and the authored pickup
spawn establish progression through the Covenant objective. Pickup remains open.
Evidence: build/native-spark-black-echo-51ba-marine-escort/result.json,
client-0.log, client-1.log and mission-console.txt.

A second run exposed intermittent staging interference. The Spirit pilot entered
native Charge at tick 930 before its authored deployment and left its pad.
At Pelican boarding the Spirit rested at (50.159, -103.640, 1.427), next to the
Pelican at (50.016, -104.082, 1.536). The Pelican's first leg stopped short.
Native navigation then rejected field points 1 and 3 from
(50.323, -101.451, 2.003). Both players remained seated. Spark next should
keep staged pilots and armed crew out of autonomous combat while awaiting
their script command, and verify pad separation through a slow two-player
boarding sequence. Retain native command-list, collision, boarding and
landing rules. Technology pickup, defense, evacuation, settlement and
redeployment are still open on this export.
Evidence: build/native-spark-black-echo-51ba-technology/result.json,
client-0.log and debug-0.txt.

Preceding Black Echo handoff: Spark's CE609 cache
releases/black-echo-native-pelican-route-20261118/be_native.map, SHA256
0ec05e4139e4f9a910eaee0527c6c25574ab363ee21b0aa4e8f49acb62d8bfd6.
Two authenticated Windows clients loaded the exact cache, deployed as UNSC,
boarded in native seats 4 and 1, and saw the Pelican lift off near
(49.871, -104.219, 1.558). The original executable orbited the intermediate
(72, -118, 6.2) waypoint at a minimum throttle of .325. The existing plane
controller now separates minimum turn thrust from aligned cruise in
source/ai/actor_moving.c. Windows64 and 27 focused actor checks passed.
The turn fix reached the final go-to-and-face command at (79, -124, 1.85),
radius 1.8, but the pilot kept rolling outside the stop. Forerunner now applies
native low lift and level steering on the close, grounded approach to a stop.
The authored radius, native collision and physical landed check are retained.
Two subsequent runs of the unchanged cache reached the field volume with
landed and gs_pelican_insertion_complete true, at (77.729, -125.122, 1.870)
and (80.789, -124.342, 1.884). The named Marine left the aircraft alive.
The host and guest each used normal exit input, and both replicas showed
both players alive on foot. A later paired run completed the empty hub_route. At tick 8250 both
clients reported landed 1 and the Pelican at (53.318, -106.21, 1.678), inside
the compiled extraction_return bounds. Both players walked into be_survivors
but the living Marine remained at (77.790, -124.739, .545) after disembarking.
The host reported be_return squad, Alert, no active path and no Covenant spawn.

The 0ec0 rescue handoff called for a ground guard state and an authored
sequence of compiler-resolved ground firing positions from the field toward
be_survivors. The compiled be_marines encounter has only two firing points,
(54.846, -85.472, .078) and (50.846, -86.472, .078), both near the rescue end.
Verify a reachable first guard position from the actual disembark point and
intermediate migration groups along the walked corridor around
(70.97, -122.72), (64.56, -113.66), (58.98, -102.94) and (51.79, -93.42).
Use native collision and keep the existing living-Marine rescue gate.
Rescue, combat progression, evacuation, settlement and same-session
redeployment remain unverified on this export.
Evidence: build/native-spark-black-echo-0ec0-paired-disembark/result.json and
build/native-spark-black-echo-0ec0-marine-escort/result.json, client-0.log and
client-1.log in the latter.

The Covenant terminal is powered at (37.997, -105.072, 1.105), radius .350.
At the tested front approach (38.140, -104.482, .784), the engine still
reported no Use target before faction admission. Check the front marker,
reachable standing area and native interaction bounds in the next export.
The Spirit pilot and parked landed state passed startup readback. Paired
Covenant deployment and Spirit flight remain open. Evidence:
build/native-spark-black-echo-0ec0-spirit-native-use/result.json and client-0.log.

Preceding Black Echo handoff: Spark's CE609 build e0264213-06ba-499a-a70e-0e29fa8a752d
is releases/black-echo-native-pilot-landing-20261117/be_native.map, SHA256
dee2d9a79a6e9ca3cb13828852c340896d6ceba7985f798f6e97a9c5efb8dc94.
Both authenticated clients loaded the exact cache. The new spirit_driver
occupied c_dropship driver and the Spirit registered landed at
(57.362, -87.189, 1.441), up.k .987. The Pelican pilot and Marine occupied
P-driver and P-riderLM.

On maps with an explicit UNSC faction control, Forerunner now assigns the
native Human team to a confirmed default UNSC deployment, matching explicit
UNSC selection. Windows64 and 131 focused checks passed. Both authenticated
clients agreed on both players' Human allegiance, and both players stayed
at full health in the hub.

Paired boarding is now verified on dee2. With the aircraft displaced from
its authored pad, the guest used the southern ground approach around
y = -114 to reach P-riderLF, while the host took P-riderRF. Both peers agreed
on the same Pelican and seats 1 and 4 for 49 samples from ticks 2130 to 3570.
That run did not reach the field.
Evidence: build/native-spark-black-echo-dee2-south-approach/result.json.

The follow-up paired run verified gs_pelican_insertion_started, the live
P-driver and P-riderLM occupants, exact Marine identity, the hub volume and the
native landed signal. gs_pelican_insertion_complete stayed false. The Pelican
remained grounded near (54.032, -112.004, 1.913). The pilot stayed Alert
with no movement destination and zero throttle. The native command trace confirms that gs_pelican_trip
issued field_route to pilot/source_squad after both passengers boarded.
The radius commands ran. Native navigation rejected both go-to atoms from
(54.075, -111.809, 1.900): waypoint 0 (66, -121, .123) and waypoint 1
(76, -128, .587). The list then had no active command. Author a stable parked
pose and a short, clear initial climb from that pose before the low field
waypoints. Validate each leg against the compiled BSP and the aircraft
footprint, and retain the existing native boarding and landing gates.
Keep both normal boarding approaches clear. Flight, rescue, combat and
settlement remain unverified on dee2.
Evidence: build/native-spark-black-echo-dee2-command-atoms/result.json and
debug-0.txt in the same folder.

Previous Black Echo crew handoff: Spark's CE609 build b3c5bc47-159c-4b05-a109-79197fbe232b
is releases/black-echo-native-crew-20261117/be_native.map, SHA256
fdc6ec89f9aac3e4068c3cbeee55fa391514988995bf2e70765425b63731ea39.
Two verified Delta accounts loaded this exact map. Native seat queries confirm
the Pelican pilot at P-driver, Marine at P-riderLM, and no Marine at P-riderLF.
The Spirit pilot is in c_dropship driver. Its hub touchdown at
(64.624, -87.927, 5.729) registered landed with up.k .982. These are actual
startup results for fdc6 and supersede the 7ec2 crew and landing findings below.

Both players deployed on foot. Before boarding, the Pelican pilot entered
native Fight and the Pelican moved from (54.423, -107.867, 1.858) at tick 1350
to (42.915, -111.107, 3.138) at tick 1500. The guest was incapacitated near
(45.427, -110.080, 1.108), and neither player flew. Damage attribution remains
unconfirmed. In the shared hub, keep the pilots and armed crew out of combat
and the craft stationary at their authored pads through crew preparation and
boarding. Use the existing HaloScript AI controls and retain the native
boarded/landed gates before issuing the route command lists. Verify both front
Pelican seats with live passengers before measuring the Marine's route from
the LZ into be_survivors (45.846, -90.472, -1.922), dimensions (7, 7, 6).
The released source enables both migration flags. Their gameplay outcome,
Spirit flight, combat, extraction and banking are still open.
Evidence: build/native-spark-black-echo-crew-fdc6-shared/result.json.

17 November grounded Spirit handoff: Spark's exact CE609 map is
releases/black-echo-spirit-routing-20261117/grounded/be_native.map, build
3339d69c-f68b-4789-acad-bc4adcfdbc1d, SHA256
7ec2a25af96ce53db421b875458b3b256166ad53ba7aa34f54f4302ca4ee1cb7.
Two authenticated Windows clients matched the cache, spawned with equipment
and admitted both transports. The Pelican produced a native landed signal.
The Spirit stayed grounded at (64.818, -87.908, 5.082) with up.k .918.
Author a level, clear hub touchdown surface and route inside spirit_return
(55, -94.472, -1) to (75, -80.472, 7) to reach up.k >= .95.

The Spirit's native driver seat is c_dropship driver. The spawned Grunt at
tag index 0x849 uses the graph
gs_assets_dbc466fb114a4fa7b92243697f64b4d4/characters/grunt/grunt.model_animations,
which lacks that driver label in the compiled cache. It stayed on foot from
tick 30 through 5700. Seat 9 belongs to cd_gun, the built-in turret. Bind the
actual encounter actor to a graph with the driver's animation and usable
weapon-class/type entries. Confirm the actual pilot remains seated and keep
it from engaging UNSC players while the hub crew is preparing. The host took
damage and died in the hub in this run. Exact damage source is unconfirmed.
The Pelican Marine still uses P-riderLF and both rescue migration flags
remain zero. Apply the existing P-riderLM and rescue requirements below.
Faction selection, physical insertion/evacuation, objectives and banking
remain unverified on this export. Evidence:
build/native-spark-black-echo-grounded-authenticated/result.json.

17 November actual revised Black Echo handoff: retain the delivered cache
releases/black-echo-review-20261117/Spark-d9ba1102-014a-4223-804c-e06bf7000ac3/be_native.map,
SHA256 c388d3d69219ba5b99f53729905b81d9baa43a57582eb016cd1c636f2c636649
(110,033,988B), unchanged. The revised Pelican rests inside its hub gate at
(49.031,-109.844,1.754), up .952, native landed 1. Older .942-attitude results
describe the previous candidate and are not a current landing failure.

Forerunner source/hs/hs_runtime.c::{hs_ce_unit_vehicle_cast,hs_can_cast,hs_cast}
repairs its rejection of 24 CE-compiled (unit aircraft) expressions used as
vehicles. The real pilot/trip scripts now survive load. Wrong/stale live object
types still return none; no general type-check bypass. In the existing private
launch profile, set network.coop_enemies_mode = "none" for this fixed-count
mission. Default per-player scaling created two pilots while the authored
startup correctly waits for exactly one. Forerunner's native/Extraction menu
paths now apply that existing setting through gametype_option_setting_write;
ordinary co-op menus retain optional scaling. Retain native encounter control
with network.firefight_encounter=false.
Spark must pass the no-extra-enemies setting on its own launch path. The
in-game Spark Missions > Host Extraction path starts this unchanged map through
the native map, difficulty, setup and lobby screens. Its hub admission is
verified in build/native-forerunner-spark-black-echo-launch/result.json.
The runtime now latches native script actions for game.extraction=true even
when the saved legacy co-op adaptation setting is true. Older builds still
need the explicit network.coop_script_adaptations=false setting.

build/native-spark-black-echo-authored-crew/result.json PASSES two actual Delta
accounts: one pilot and one Marine, native p-driver/p-riderlf occupancy and
gs_pelican_ready all true. Windows64 binary SHA256
e4de3ea12160e156745b2e4f8b18815dfb391f72b20845c1fdd72711cb0179b6.
This is crew readiness, not complete mission acceptance. Retained full-operation
attempts stop during input-driven faction selection. Do not infer a terminal or
collision defect from that route; human boarding, flight, authored objectives,
combat/audio, physical escape, banking and redeployment still need proof on
this exact candidate. The later native readback below identifies two authoring gaps.

Black Echo c388d3d6 needs two authored changes before two-player acceptance.
The native shared-flight run got both players deployed, then player 1 boarded
seat 4 (P-riderRF) at tick 6150. The host reported no eligible seat afterward.
The pilot occupies P-driver; the Marine occupies P-riderLF. The shipped Spartan
animation graph characters/cyborg/cyborg supports only P-riderLF and P-riderRF
among the Pelican's passenger labels (entry/exit indices 18/19 and 21/22).
Move the Marine's scripted load and its matching seat tests in gs_pelican_pilot
and gs_pelican_trip to P-riderLM. The Pelican has the passenger left middle
marker and the shipped Marine graph has matching entry/exit clips 16/17.
Keep both player seats open and retain the actual boarding/landing checks.

For rescue, enable automatic migration on both be_marines/native_squad and
be_marines/be_return. Both flags are zero in the delivered cache. The native
encounter_update_follow only considers squads with that flag. Retain valid
firing groups and check the ground route from the native field touchdown
around (73.760,-125.796,2.178) to be_survivors. Verify the Marine reaches the
rescue area by normal movement. The previous one-passenger flight delivered
and disembarked the living Marine; it remained at the LZ. Runtime escort
selection now excludes opposing players in Extraction, using existing
allegiance. The runtime still uses the cache's authored squad flags.

Native shared-flight evidence: build/native-spark-black-echo-shared-flight/result.json.
298 seconds, 596 synchronized player observations, zero divergences.
Two-passenger departure and the full mission did not pass on this cache.
The newer Spark export 530f12c0-2a02-4ef4-abc5-bce979c0526d (CE609,
SHA256 09bb4034f0bdc40f26b2c9977ae08aec7a0dba18c1fcf5c0e6bf743cc19ae4d4)
revises the seat-test expression types. Readback still finds the Marine
loading into P-riderLF and both rescue squad migration flags equal to zero.
The same two authoring changes apply to that export.

Spark's subsequent CE609 Spirit pilot export, build 09b19c08-47a9-4670-aebc-e70179c1c32a,
SHA256 ef98e780c041a95c7014f60a4bc68dcb86fefe0ef073e14a2768a174013004b2,
loads on two authenticated Windows clients (2,887 tags, 10 scripts and 15 globals).
The test observer stopped on a log-location mismatch before native crew queries.
Direct scenario readback still finds P-riderLF and no P-riderLM script reference.
Both be_marines squad migration flags remain zero. The new Spirit pilot is a
deferred encounter. The previous seat and rescue requirements still apply.
Evidence: build/native-spark-black-echo-spirit-crew/result.json and
build/native-black-echo-spirit-rescue-flags/result.json.

17 November startup repair, Forerunner `21603426c4`: the Windows64 binary
SHA256 `6744161c52be41a0c0d73cc8d83bba7245bc869ee8eaef00d37e2a8044e1cc09`
passes fresh native profile creation followed by `HALO_START_MAP=be_native@ce`
on Spark's unchanged `31505afb…3ebab` CE609 candidate. The preceding
`b428588d…e1a9` binary reproduces `DeLa`/`schi`, offending datum `e28f0119`,
in `process_ui_widgets` (the stale index resolves to
`vehicles\pelican\shaders\lights flashing` after replacement):
closing the saving-profile screen opened difficulty selection on old-map tags.
`source/interface/ui_widget.c::{ui_widgets_close_all,ui_widget_delete}` now
retains deletion cleanup without opening successors during close-all. Ten focused
checks and the native rendered-hub repeat pass; full Black Echo/other targets
remain unaccepted. Exact evidence: `build/native-campaign-profile-crash/result.json`.
Spark next: review this executable through its existing registration/identity
checks before launching it; do not bypass those checks or reuse the old frozen
binary for this startup regression. No schema, capability or network change.

Windows64 integration milestone: the enabled OpenXR/bgfx Vulkan executable compiles
and passes the existing contract-1 reference discovery client. A private native
Vulkan/x86-peer comparison and missing-loader desktop fallback pass; headset
behavior remains unverified. `source/hs/hs.c::main_set_map_name_evaluate` now decodes
the native string address on x64 using the same `xbox_pointer` boundary as other
string evaluators. Existing script/console ownership remains unchanged. No schema,
editing operation, native-map authoring requirement or protocol version changed.
Spark can consume the x64 discovery response; this is not VR/editor-map acceptance.
Exact source/binary identity and sparse-sample rejection are in `TEST_EVIDENCE.md`.

Historical native gameplay checkpoint, 15 November: two real Delta accounts complete
the owned CE fixture's combat/escape/bank/process-restart/redeployment path, with
matching final equipment on both clients. One host/five independent clients also
pass bounded player/AI/item encounter checks. Spark's finished map, independent
squad objectives and broad recovery acceptance remain open; see `TEST_EVIDENCE.md`.

Earlier verification baseline: the owner's Development & Verification Directive
authorizes focused compilation/tests and isolated native smoke checks. Historical
source-only entries below retain their original evidence limits. On base
`87521711b` plus tracked repairs, Windows x86 compiles; 58 focused inventory/
campaign/co-op checks and one private two-peer Blood Gulch combat/death smoke
pass. See `TEST_EVIDENCE.md` for source identity, tolerances and observed drift.
This does not validate Spark's authored candidate, persistence, VR or Linux.

`port/linux/game/network_objects.c::{network_objects_handle_inventories,
distributed_client_forget_retried_ownership}` now prevents a deferred old unit
inventory from reclaiming a weapon transferred by a newer host update. Existing
authoritative host refresh repairs its remainder. No packet, protocol version,
capability, authoring format or personal-inventory file changed. Spark must
continue providing native pickups/encounters and the existing Extraction controls/
volumes; it must not implement a competing inventory authority or award a stash.
Forerunner now implements durable owner/item/run identity, reservations and
settlement, with the bounded native evidence below; broad recovery acceptance
remains open. Spark's next handoff remains a compiled native Zombie Apocalypse/solo
encounter with its required resources and valid hub starts/Extraction markers;
no editor rewrite or new launcher/interface is requested by this repair.

Review baseline: Forerunner gameplay `21a809b0`, shared-life source `c8196f81`,
repository reconciliation `3347a00c2`; Spark inspected read-only at
`3329a4a5ab12b6f02c75b82e054f75b0896f1e2a`, clean at inspection, including its
receipt-backed owned Forerunner solo staging source. Forerunner source was reviewed
at `7732e61dd` before the startup-profile continuation change. Spark's
source changes remain untouched. Forerunner changes after the accepted gameplay build
are source-only/unverified; source discovery metadata is not gameplay acceptance.

## Discovery and feature negotiation

Run the compiled engine with `--spark-capabilities 1`. It exits without loading
maps or starting a game and writes one JSON document plus a newline to stdout.
Diagnostics may appear on stderr. No settings, save, log or cache file is written.
Tests verify this with no game data, an existing configuration and `--server`
also present. Missing or unsupported contract versions exit **3** with a clear
stderr diagnostic and no JSON response; no downgrade is attempted.

The response has these fields:

| Field | Version 1 meaning |
| --- | --- |
| `schema` | `spark-forerunner.runtime-capabilities` |
| `contract_version` | Integer `1` |
| `engine` | `Forerunner` |
| `build` | Upstream version, exact build commit/snapshot identity, platform, architecture |
| `simulation_hz` | Classic simulation rate, currently 30 |
| `network` | Compiled advertised version 45 and native layout 44; preserve the accepted 44/45 bridge |
| `operations` | Currently only `runtime.discover` |
| `native_features` | Optional native desktop CE feature identifiers. These include `extraction.squad_objectives.v1` and `character.biped_hands.v1`. Older or unsupported builds omit features they lack. |
| `map_targets` | Optional native build-target list with `cache_version`, `tag_space_bytes`, `invader_engine`, `default` and, for expanded MCC13, `required_feature`. The MCC13 target can report `max_player_starts`, `max_netgame_equipment` and `max_netgame_flags` from the native loader. The optional `max_sky_references` field reports the scenario sky-slot limit. Treat a missing field as eight. Include `maps.mcc13_sky_slots_16.v1` in `requiredNativeFeatures` for an MCC13 cache with more than eight sky slots. |
| `process_entrypoints` | Inherited CLI entrypoints listed below; not live-edit RPC operations |
| `startup_map` | Optional desktop CE startup metadata: setting/environment, `basename@ce`, cache version 609, solo scenario, native-menu profile creation, fresh start and no network hosting. Windows64 fresh-profile/native-hub startup passes on the exact binary above; other targets remain unverified. Older and non-desktop/server builds may omit it. A build can advertise optional loaded revision readback with `ready_log`. |
| `upstream_projects` | OpenCE, ChupathingyCE, FractumSeraph/OpenCE attribution |

Network numbers describe the compiled code, not universal peer compatibility or
an acceptance result. Read [test evidence](TEST_EVIDENCE.md) for actual runs.
An additive response field may be ignored by a version-1 client; changing the
meaning of an existing field or operation requires a new contract version.
Clients must refuse unknown versions and required operations absent from the list.

When `startup_map.ready_log` is `spark-playtest-ready-v1`, the runtime writes
`spark-playtest-ready-v1 <basename@ce> <sha256>` to its diagnostic log after the
requested CE map is loaded and local simulation has begun. The digest uses the
opened cache bytes. Accept the event only from the current owned process or its
fresh private log, and require an exact match to the staged selector and
compiled SHA-256. A missing or mismatched event leaves the revision unconfirmed.
This records which revision started. Gameplay acceptance still requires play.

The reference client is [tools/spark_runtime.py](tools/spark_runtime.py):

```powershell
python tools/spark_runtime.py --engine '<compiled-engine-path>' --require runtime.discover
```

It first checks the runtime's `--help` advertisement, so an older engine that
ignores an unknown flag is refused before it could accidentally launch a game.
It validates the response schema/version and required operation names. Requiring
`world.object.create` currently fails explicitly; no object edit is attempted.
Maps requiring squad objective gates must also use
`--require-feature extraction.squad_objectives.v1` (or require that exact string
in `native_features` in Spark's existing discovery client). Missing fields mean
unsupported; the actual preceding executable is refused. Contract version and
RPC operations are unchanged. Version-1 clients may ignore the additive field.
The separate Spark session can use this contract without depending on private C
structures. Standalone server/mobile/browser builds have their own adapter
acceptance gates.

Use the declared capability IDs and the existing native input formats
together. The process entrypoints cover discovery and launch. Supported
creator data enters through native scenario tags and script, Spark mode
receipts, and the HMV/HREC workflows documented below. Whole-match
Theater playback, arbitrary live operations and general network launch
require their own acceptance.

## Existing engine entrypoints

The inherited native runtime supports process launch and these command-line
entrypoints in source: `--version`, `--help`, `--config <file>`, `--server`, and
`--probe [invite]`. Local compilation has verified `--version` and the dedicated
server's missing-data rejection. Native headless local simulation is also verified.
These are existing engine interfaces, not a completed lifecycle or editing RPC API.
The current `--version` still reports the upstream engine identity.

Do not bind a Spark client to private C pointers, chat-command payloads or an
unversioned debug console. Do not infer feature negotiation or undo support from
the ability to launch a process.

An invalid modifier shader in a native playtest reports its shader tag,
type and object tag in the normal runtime log, once per shader in the
loaded map. The existing object draw continues with its regular material.
Use the named modifier field for authoring diagnosis. Shader log output
requires no new cache field or discovery revision.

## Actual Firefight integration boundary

| Operation / input | Current support |
| --- | --- |
| Contract `1`, `runtime.discover` | Implemented. Accepted Windows/x86 executable reports 30 Hz, network/native layout `44`, and only this operation. |
| Process launch / `--config <file>` | Existing CLI, not start/stop/connect RPC. Spark may own its launched process and private data/save folders. |
| `game.start_map` / `HALO_START_MAP` | One-shot desktop selection of an installed `basename@ce` solo cache through the normal campaign path and current difficulty. With no engine player profile, retains the validated request while the user creates one in native menus, then starts in the same process. Windows64 native startup passes on the exact repaired binary above. Skips loading an older saved checkpoint; ordinary human input and native HaloScript remain. Not hosting, a live RPC or JSON import. |
| `network.firefight_encounter` / `HALO_NET_FIREFIGHT_ENCOUNTER` | Opt-in host setting. Unverified menu source exposes OFF/ON under Server Setup → Co-op Options → Firefight. Leave OFF for authored wave controllers. New source also yields when compiled `gs_firefight`, `gs_ff_reset` or `gs_ff_bootstrap` is present; that prevents a second finite director without pausing general HaloScript. Recognition is not validation, generic controller discovery or native co-op acceptance. Historical B40 evidence predates this repair. |
| `network.firefight_lives` / `HALO_NET_FIREFIGHT_LIVES` | Host source, 0–99, frozen at map start. Deaths spend available lives for player-bound respawns; failed native spawns retain grants and departed/reused player slots cannot transfer them. `coop_enemies.c::firefight_check_defeat` now holds progression for incapacitated bodies or pending paid respawns; exhausted actual deaths receive a fresh three-second defeat grace. Focused real-source ownership/last-life checks pass; native paid-respawn acceptance remains open. Two authenticated native clients verify the all-downed hold, recovery, victory, durable gear and lobby return; exact bounded evidence is in the current master checkpoint. A full world revert still restarts wave one, score and initial lives; not saved mid-wave continuation. |
| Built-in Firefight arrivals (`campaign.firefight_airlift.v1`) | Discover under `firefight_host.airlift`. This campaign capability indicates runtime support only. Host settings select the director and its airlift policy. The loaded scenario supplies the actual routes. The host keeps Flood at least four world units from each living player and retries occupied placements without consuming wave quota. For UNSC, bind a dedicated not-initially-placed Pelican named ff_pelican and unique recorded animations ff_pelican_in and ff_pelican_out. For Covenant use ff_spirit, ff_spirit_in, ff_spirit_out. Both need native hover-capable aircraft, compatible passenger seats, nonempty recordings, a level airborne inbound endpoint with safe dismount clearance, and an outbound endpoint out of sight. Before replacing the encounter, the host checks only factions that can spawn, including wave growth and leader substitutions. Both modes reject a named craft that is already active, automatically placed, unable to hover, lacks passenger seats or has invalid recording bindings. Each leg must run for its recorded duration and has one extra second to finish. An interrupted approach cannot trigger unloading by entering hover early. Throughout unloading the craft must hover off the ground with up.k at least 0.95. Native playback holds hover until disembarkation and removes the empty transport after departure. Invalid bindings abort the encounter. Firefight > Enemy Settings > Airlift maps to network.firefight_require_airlift. Auto (false, default) allows ground waves when the craft is absent. Required (true) checks the selected factions’ craft and both flight legs before replacing the encounter. Enemy Mix 8 selects hostile UNSC while preserving authored allegiance. Flood avoidance includes passengers in world space. Script-owned waves keep their own insertion logic. Flight state transitions tested with simulated engine calls only. |
| `network.firefight_resupply` / `HALO_NET_FIREFIGHT_RESUPPLY` | Optional built-in-director host setting, off by default and frozen at map start. Uses native inventory admission for readied and owned stowed weapon reserves/battery charge before each continuing wave. Keeps native magazine/reload state and equipment; refuses stale ownership and pending deaths. Windows64 and focused checks pass; bounded native combat/refill evidence and remaining acceptance limits are in the current master checkpoint. Does not enable Spark's native HaloScript resupply option or import JSON. |
| `network.firefight_actor`, `network.firefight_spawn_encounter` | Runtime Waves uses the loaded actor-variant path and an optional exact native encounter name. The nearest valid squad start in the current BSP is tried first. Runtime Waves holds queued reinforcements while another BSP is active and resumes on return to the original arena without spending the queued quota. Existing aircraft still receive flight updates. If Flood placement is blocked, the host tries the next valid start in authored order after one second, wrapping to the first. Each retry preserves the queued enemy and four-world-unit clearance from living players. Scripted waves retain their own spawn rules. |
| `network.firefight_waves_per_round` | Built-in director only. Host Firefight Options groups waves into rounds. Accepted values are 1–32, or 0 for continuous waves (default). The total wave limit still determines victory. |
| `network.firefight_rounds_per_set` | Built-in director only. Host Firefight Options groups rounds into sets, 1–32. Zero (default) leaves rounds ungrouped. Requires Waves Per Round. Round/set breaks use existing host notices and preserve shared lives, score and resupply behavior. |
| Spark `FirefightConfig` schema `1` | Authoring/preview only. **Forerunner has no importer for this JSON.** |
| `game.solo_skulls` / `HALO_SOLO_SKULLS` | New unverified, empty-by-default source reuses the existing 17 implemented skull hooks for local native solo content, including CE. Applied at map start/restart; cleared on disposal. Unsupported names warn and are skipped. No automatic mapping from Spark rules, network support, scoring multiplier or new discovery operation. MCC retains its separate existing setting. |
| Standard actor palettes, encounters/squads, player profiles, HaloScript | Existing native authoring/runtime boundary. Spark emits source; the inherited engine executes supported compiled caches. Specific generated maps still require gameplay acceptance. |
| `network.coop_script_adaptations` / `HALO_NET_COOP_SCRIPT_ADAPTATIONS` | Host setting, default true for legacy campaigns, frozen at map start through `network_coop_new_game` / `coop_scripts_new_game`. Extraction uses native actions automatically. For other authored modes, Spark may set this to false in its private launch configuration: native player lists/ALL gates, visibility recipients, individual transport/equipment actions and script save safety retain their authored semantics. Host script execution, existing replication, explicit native teleports and empty-player wait protection remain. Source: `port/linux/game/coop_scripts.c::coop_scripts_adaptations_active`, existing `source/hs/hs_library_external.c` callers, `port/linux/src/port_config.c`. Connected source checks and Windows64 compilation pass; specific authored mission/squad acceptance remains unverified. No new RPC, quest executor, squad membership or discovery capability. |
| Firefight combat/late-join status text | Changed host wave/phase, enemy/pending-spawn counts and score/lives, at most once per second. `coop_enemies.c::{firefight_notice,firefight_equipment_reports}` reuse `extraction.c::{extraction_notice,extraction_player_notice}` for chat, per-controller reports and the existing native-HUD fallback, independent of gear being enabled. Two authenticated native clients' wave/equipment rendering and focused hidden-chat fallback checks pass. Existing ready-message summary/terminal replay remains; late-join gameplay is unverified. No persistent panel, query RPC or structured HUD protocol. |
| Tracked Firefight AI kill credit | New unverified host source credits the last damaging player's existing native kill counter once on final death. AI/environmental/no-statistics damage clears individual attribution; departed/reused player handles are refused. Existing statistics transport only; no individual point totals, assists, medals or new discovery operation. |
| Live edits, runtime-state query, transactions/undo | Not implemented by this adapter. No private-memory/debug-console fallback. |
| Native console `forge_target` and `forge_clone` | A living local host can select a visible loaded object by aim and call `forge_clone (forge_target)`. The existing clone uses native creation and console quotas. Map scripts cannot call either tool. Network scenery creation remains refused. Scaled copies use existing native co-op appearance sync on supported peers, and stay refused in ordinary multiplayer and with original Xbox peers. Windows64 native two-account selection and Pelican clone passed. The console command `forge_clone_at (forge_target) x y z` validates the active BSP position and creates the copy there using the same quotas and authority. Both native clients observed the same separately placed Pelican, with the source unmoved, in `build/native-forge-positioned-clone/result.json`. The host can run console-only forge_undo for the last unused copy. Map changes and checkpoint restores clear selection and undo handles. Console forge_pick selects by aim and forge_place creates a copy over clear active BSP ground using native vehicle contact checks. Windows64 two-account pick, rest and undo evidence: build/native-forge-crosshair-copy/result.json. Two authenticated Windows clients observed the removal with the originals intact in build/native-forge-undo/result.json. Desktop Forge Tools save and restore the base-map placement subset below. Spark write operations remain open. |

Accepted discovery identity: `7c65d0865c34-dirty.d990a0d29b19`, Windows/x86,
upstream version `0.9.1-dev`; exact executable/source hashes are in TEST_EVIDENCE.md.
Matching contract, cache version and peer network version are separate checks.
No version-1 discovery field grants gameplay, live editing or universal cross-play.

Personal operation feedback already sent by `extraction_player_notice` uses its
existing `P1 | ...` host-notice envelope. `network_chat.c::network_chat_host_notice`
now applies that controller to every wrapped line and drops missing recipients;
hidden-chat personal receipts reuse `hud_messaging.c::hud_print_notice`. Ordinary
chat, global host notices and native HaloScript `sv_say` retain their own scope.
No new authoring command or packet is required. Native Windows two-view operation
feedback and an authenticated hidden-chat client receipt pass in the current
master checkpoint; this does not provide general squad-scoped HSC cinematics or
audio, and other runtime/platform clients require their own acceptance.

Reviewed private CE-map distribution reuses the native approved-map index and
map-sharing path. `tools/map_torrents.py make --maps <reviewed.map> --torrents <private-output> --index <private-index.txt>` now accepts one compiled cache,
without approving neighbouring files or editing that cache. Explicitly select
the reviewed local index with `HALO_MAP_TORRENT_INDEX`; for isolated private
sessions use `HALO_MAP_INDEX_URL=` and `HALO_MAP_SEED=off`, with normal
`HALO_NET_MAP_SHARE=true` / `HALO_NET_MAP_DOWNLOAD=true` and the owner's chosen
download prompt policy. Do not derive approval from an untrusted host's offer,
replace the bundled/public index or publish private torrent metadata. Native
default approval, signed-list and content-hash checks are unchanged. Spark's next
integration is to present this reviewed-cache choice through its existing private
launch configuration, not a new launcher or an automatic trust bypass.
`build/native-delta-map-handoff-approved/result.json` verifies two real Delta
accounts: client starts without the mission cache, receives the exact CE609 bytes
and spawns in native co-op. The preceding unapproved attempt correctly refuses.
Local Halo resource maps were supplied separately; complete Black Echo, other
platforms and Internet transfer performance remain unverified.

The same native path now passes a fresh Win64 LAN guest on Spark CE609
gsmegaroad (bb36c99c, 77,695,844 bytes). Join Game in the LAN lobby
showed native transfer progress from the host. The installed cache matched
the reviewed file, retained its downloaded-map classification, and showed
the correct lobby name and image before both peers entered Slayer. The
existing refresh hook retries the cached missing name. Supply matching CE
resource banks locally and preserve the published map's bytes when
generating the private index. Spark Online's validated Build-to-Share and
ZIP recipient adoption remain their own workflow. That ZIP carries no
native peer-transfer approval. See
[the Win64 evidence](TEST_EVIDENCE.md#fresh-guest-ce-map-transfer-and-lobby-refresh).

Spark f9f1b0e7 verified a ZIP round trip and Forerunner menu startup for
stock MCC Blood Gulch 1b712ba7. Both the handoff and the Forerunner
608c71f7 follow-up refused the exact cache before gameplay. The follow-up
supplied the official MCC standard sets. The singleplayer bitmap bank
74e2436e matched, and the installed multiplayer sounds bank 81658a8d did
not satisfy native resource admission. Keep the exact cache hash in
the handoff and identify a locally owned matching sound bank or a
reviewed self-contained export. The current Win64 runtime shows the
existing refusal text during the host's setup flow, and retains the
requested cache identity and failure reason in the native log. A setup
screen, fallback lobby or launched process does not establish that
the requested revision entered play. Use the current private session's
exact map identity and observed gameplay for the invitation gate. See
[the candidate evidence](TEST_EVIDENCE.md#product-completion-v3-win64-owner-review).

The newer three-donor CE609 package `e77bd4c4` (Blood Gulch `5f9e9ee7`)
passed fresh recipient installation and exact-hash System Link gameplay
in the extracted Windows owner-review runtime. Use the existing
reviewed-runtime registration with the installed build and network
versions filled in. In this package those fields are 0.9.1-dev and 44.
Supply owned Xbox UI and the matching CE bitmaps, sounds and loc
resource banks locally. The install reused existing matching bytes and
refused a stale requested hash. A stock cache with the same filename
was refused on native join.

Spark's invitation check prepared the exact native client and blocked
the incompatible MCC route and unconfirmed launch. System Link used
the runtime's native join flow. Keep the end-to-end invitation gate
open for a live opaque host link. The game readback must show admission
of the intended cache and joined player ticks. The existing
`nativeHandoffUnobserved` result still describes launcher evidence.
The Windows local restart returned the guest to the active match with
a third peer present. For dedicated rotation use the existing
`custom_maps\bloodgulch:slayer` syntax and install the exact cache and
owned CE banks on the server and clients. Win64 d696f8c0 resolves that
entry to the validated CE family name internally. Private dedicated
Slayer passed matching-cache admission and gameplay. A third client
also restarted into the continuing dedicated match while both other
players stayed active. Independent computers and live invitation
delivery remain separate acceptance gates.
Authenticated Extraction needs two authorized
test profiles and an exact authored objective through award, complete
process restart and redeployment. Carry the existing reward and gear
readbacks into that test. [Forerunner evidence](TEST_EVIDENCE.md#spark-ce609-recipient-and-local-session-recovery)

### Enhanced Zombie Apocalypse handoff

Keep original Zombie Apocalypse on its existing native weapon-driven
carrier and multiplayer rules. The private MCC13 legacy export a203742e
has a zombieSurvival receipt with the finite director disabled.

Spark delivered the separate private `D:/Spark Private Playtests/zombie_apocalypse_enhanced`
test arena. Cache SHA-256 is
`b482f8176976ab0ea415fcb5ae0635108962289de8ecc8357bd9436a46638eb2`.
Mode SHA-256 is
`a9fc75d58edf918e7ad7462edd3a1a099086cb5c52d5bfa4ecc3640198af6e8e`.
Use Firefight → Authored Encounter → MCC Singleplayer. The receipt sets
`network.firefight_encounter=false`, so the map's HaloScript owns the waves.

Compiled readback confirms the original Standard Zombie actor in native
encounters of one and two actors, the authored starts, stock pistol loadout
and zero carrier vehicle placements. The adjacent authoring receipt lists
the native actor reference and coordinates. Win64 f0b51b57 loaded the
exact pair, spawned the first wave, saw native attacks and player defeat,
and restarted through the pause menu. On the same b482f817 / a9fc75d5
pair, two independent MCC co-op clients also cleared both waves with
Extra Enemies None and the built-in director disabled. Ordinary host
pistol fire cleared all three authored Standard zombies. Both clients
observed all three deaths, displayed Victory and showed team wave-clear
score 400 in Mission Objectives. See the [kit-pistol evidence](TEST_EVIDENCE.md#enhanced-zombie-apocalypse-kit-pistol-over-lan).

The original-pistol derivative is
`D:/Spark Private Playtests/zombie_apocalypse_enhanced_orig`.
Cache SHA-256 is
`3de182c78cf1994d06f17f086fc1fca1a73d6c06e09e3ef9eb2c4a6c30581d74`.
Mode SHA-256 is
`ef1ce906b08d1530cc4a28dae106b36fe0bbb1e9faa9a694240ee3a3c9dd8486`.
The same Authored Encounter route applies. Independent H1A readback verified
the original starting pistol, 400-point melee, flash intensity 3 and the
original Flood pain sound now linked directly. The source repair is opt-in
and only changes imported tags. Win64 f0b51b57 loaded the exact pair and
displayed the original starting pistol. The same runtime later opened the
exact pair through Authored Encounter with two independent LAN peers.
Native pistol fire damaged the imported actor and the team cleared one
then two authored Zombies. Both peers saw Victory and a team wave-clear
score of 400. The actor comparator passed for all three matching bodies.
See the [native evidence](TEST_EVIDENCE.md#enhanced-zombie-apocalypse-original-pistol-over-lan).
Ordinary original-pistol melee killed the same original Standard zombie
for both LAN clients with ammunition unchanged. The repaired Flood pain
permutation pain2 reached the 48 kHz final audio mix after the swing. The
private melee readback has SHA-256
46e5952e19e7b7d7270a5a013298dae047f5e4d79c249115261c3b14bbc5581a.
Broader rule and content acceptance remains open.

#### Enhanced arena with native resupply

Spark delivered D:/Spark Private Playtests/zombie_apocalypse_enhanced_kit.
The MCC13 cache SHA-256 is
4f916e2bb1b63189ac8d063f3cb31a6a6ea9426159de66dc36bca730a26f56bf.
The paired mode SHA-256 is
710d7ada82655b1e1c418c2d7bce9d347167b6e2c8887459b0b2ad323d561398.
Use Firefight → Authored Encounter → MCC Singleplayer. The mode keeps
network.firefight_encounter=false, with Extra Enemies None so the
compiled gs_firefight controls the one-then-two Standard Zombie encounters.

The native starting profile equips the original pistol (12 loaded, 72
reserve) with two frag grenades. The existing one-shot Logic / Events
sequence releases three hidden native weapon placements after wave one.
Two original pistols at (-3.9, -4, 0.2) and (-5, -2, 0.2) each supply
12 loaded and 108 reserve rounds. The original shotgun at (-2.9, -3, 0.2)
has 12 loaded and 188 reserve. The existing score is 100 for wave one
and 300 for wave two. Use the pause menu’s Restart Level to replay the
cache and reset the profile, encounters, score and hidden pickups.

The private authoring readback has SHA-256
2e83b8399bd057b79fbd9ee41aca36bdba9d29447a7d1d44df97bff9417542fc.
Win64 f0b51b57 verified wave-one release, consumption of each pistol on
both peers, separate ammunition changes from 83 to 191 total rounds,
and the guest’s original shotgun pickup. Normal restart restored each
starting pistol and hid the supplies. This test covers two independent
LAN processes on one PC. Native resupply readback SHA-256 is
78c7db800a0cc3468048783886fbc394cbd3680844e8c599fff8e5765ce6db10.
A second playback of the same private pair verified all three native
actor deaths at matching ticks 360, 495 and 585. Both clients showed
Victory and team score 400. Normal post-Victory restart restored
Wave 1, both starting pistols and the first-round objective. Exact
Victory and restart readback SHA-256 is
81163a09b098cd281ff7d3a9567656c7c028b9c09652ed6e7d324d331576debf.

Forerunner completed the defeat path on the same cache and runtime.
Both clients showed Defeat after a team wipe during wave one using ordinary
movement and frag grenades. Both peer logs showed the wipe at tick 2820.
The host used Restart Level. Both peers re-entered the same arena with
zero deaths, full health and shields, the starting pistol loadout and
both frag grenades. This completes the bounded two-client LAN run for
the configured Enhanced cache. The original map keeps its own baseline.

The native solo validator continues to refuse authored multiple lives,
difficulty scaling and automatic resupply overrides. Runtime Waves LAN
coverage uses native host settings and is separate from this authored-map
receipt.

## Companion check-in: current source and the missing connection

Spark has implemented the first registration/discovery connection in existing
modules: `src/runtimeWorkbench.ts`, `src/components/RuntimeRegistration.tsx` and
`src-tauri/src/runtime_connections.rs`. Forerunner is an installed OpenCE-family
profile, not a guessed download or a new runtime manager. Its opt-in query uses
the saved executable SHA, checks `--help`, requests contract 1, bounds time/output,
validates the response and rechecks executable identity. Source inspection matches
Forerunner's current response fields. These Spark changes have not been built or
queried under the owner's no-tests instruction.

Spark also has source for equipped native solo rounds, per-group spawn-zone
assignments and full prepared-round source export through its existing QuickForge
pipeline. `src/components/Firefight.tsx::includeSourceAssets` now reuses the
existing source-import path for actor/weapon closures, retaining source SHA,
namespaced dependencies and stale-project/Save guards. The current native
scenario reader exposes actor palette, squad/start overrides and firing positions;
`firefight.rs::verify_native_round` checks the planned actor/count/state/positions.
`forge_build.rs` applies current readback to retained build reuse too. These are
unverified source improvements, not proof of extraction, compilation or gameplay.
Recent source-only changes are described in Spark's `docs/FIREFIGHT_ENGINE.md`;
its offline preview remains authoring feedback, never runtime AI authority.

Spark now has unverified source for preserving encounter appends using one actor
variant, in `crates/spark-core/src/native_operations.rs` and
`src-tauri/src/native_operations_native.rs`. It appends after existing encounter/
palette indices, checks dependencies and uses the existing preview/accept/source
recovery path. Its current worktree adds 1–32 authored starting positions and a
shared grid helper; this is one squad, not a multi-group wave controller.

The entrypoint still calls `runtime_workbench::compiled_tags`, whose
`source_context_for_build` requires `mcc-cea`. It also requires a solo scenario in
both compiled readback and working source. This is not an admitted CE append route
or a legitimate conversion of the original Demo multiplayer Zombie map. Existing
`runtime_workbench::collaboration_tags` shows edition-specific checks around
`owned_source_context`; reuse the relevant CE receipt/source checks in a scoped
append route instead of removing the general MCC tools guard.

Spark now has unverified source for reviewed controller-module attachment in
`crates/spark-core/src/working_tags.rs`, `src-tauri/src/runtime_workbench.rs` and
`src/components/RuntimeDock.tsx`. It retains original source-module inventory and
signatures, checks the reviewed attachment hash, refuses name collisions and
refuses existing script bytecode without recovered source modules. The UI and
working-tag admission still target MCC/H1A. This progress does not provide CE
recovered-source attachment or an accepted original-Zombie conversion. Do not
apply fresh-source index-zero commands to the recovered scenario, or treat an
actor append as a complete authored round.

The current uncommitted `src/haloScript.ts` and `src/components/Firefight.tsx`
also bind wave groups to exact source-cache encounter names, checking actor
variant, normal/insane counts, starting-location count and not-initially-created
state. Groups require distinct encounters and explicit ownership review; manual
or startup activation is selected deliberately. Bound controllers retain scenario
equipment. This reuses the existing exporter rather than creating an engine JSON
importer. Navigation, script interaction, visible score/outcome and gameplay are
not established by those source checks. All these changes remain untested.

Forerunner's useful companion role is execution of the resulting standard CE
content: native actors, physics, combat, saves/profile isolation and authoritative
co-op replication. Spark keeps conversion, encounter/script editing, source
identity and build readback. Reuse its authoring work; do not copy its preview
simulation or map writer into the engine. Native authored controllers still run
with `network.firefight_encounter=false`; the finite engine director is a separate
choice, not an automatic interpretation of Spark's broader rules.

Two concrete restrictions remain in Spark:

- `crates/spark-core/src/firefight.rs::native_round_plan` admits fresh CE,
  Chupathingy and MCC source; it refuses recovered/native documents and OpenCE
  documents. `forge_build.rs::authoring_preflight` also explicitly refuses OpenCE
  compilation. Registration/discovery does not make this a supported build route.
- `runtime.rs::shared_content_interface` now admits the recorded Forerunner
  executable through its exact-hash `forerunner` profile. New source in
  `src-tauri/src/runtime_rebuild.rs` stages validated self-contained CE609 solo
  receipts through the existing owned playtest registry: private executable/SDL,
  Xbox UI, exact cache, CE banks and isolated settings/saves/logs/cache. Launch
  clears inherited overrides and sets `HALO_NET_FIREFIGHT_ENCOUNTER=false`.
  This is untested source, and its admitted old binary still requires native menu
  selection. It deliberately does not send `HALO_START_MAP` or claim loaded-map
  confirmation, automatic revision reload, live editing or multiplayer acceptance.

The smallest connection uses a reviewed **CE content build target** and a
separately selected **Forerunner executable profile**. Reuse the existing compiler,
receipt and launch plan; do not enable every OpenCE build, remove recovery guards,
or create a JSON importer merely to connect these two choices.

Forerunner's existing source provides `paths.data` / `HALO_DATA_ROOT`,
`paths.saves` / `HALO_SAVE_ROOT`, and `paths.custom_maps` /
`HALO_CUSTOM_MAPS_ROOT`. Use private owned configuration/data/save folders with
`--config`; retain exact executable/cache/resource identities. Standard CE caches
go in `maps_ce` with their own required CE resource banks; required Xbox UI data
stays in `maps`. `map_families.c::map_family_list_campaigns` and
`menu_functions.c::custom_campaign_map` supply the existing CE solo-map chooser
and launch route. There is no advertised direct-map launch RPC. Documented path
settings are source facts, not acceptance of Spark's current launcher with this
executable. Do not bypass its identity checks through a debug console.

The new `game.start_map` setting closes the source-side menu-selection gap for
the initial solo gate. Spark can put `start_map = 'gs_firefight@ce'` in `[game]`
of its private `--config` file (or set `HALO_START_MAP`) after compiling/staging
that standard CE solo cache and its resource banks. Use private data/save roots,
an engine player profile created through its normal UI, and the existing build
receipt/hash checks; a scenario's equipment profile is not the engine player
profile. Invalid paths, truncated names, wrong-family/multiplayer/missing caches,
missing resources and competing session/test/server startup are refused without
leaving an existing session. An empty private profile folder now leaves the menus
available and retains the already validated map request. Creating a normal profile
continues that request in the same process, without repeated cache checks or log
spam. One successful selection per process; returning to menus does not replay it.
The repaired Windows64 setting has compiled/native fresh-profile startup evidence
above; full mission acceptance remains separate. Discovery still advertises only
`runtime.discover`, not a live map-control operation.

The solo startup sets the existing local campaign connection. The finite director
only updates for a network co-op host, so it does not run on this path even if an
unrelated host preference was enabled. Spark should keep its explicit director-OFF
setting for clarity and any future co-op route. Native HaloScript owns encounter
placement and wave rules; no private `gs_ff_*` global reader or rules importer is
added. A native `game_won` on a custom solo cache has no Xbox campaign successor;
the existing main-menu path handles completion. Restart Level resets that same
loaded revision, not a newly written cache.

The authored solo source path already has profile guards:
`main_get_solo_level_from_name` rejects `@ce` names and
`player_profile_save_level_completed` refuses unknown/out-of-range campaign
levels. `main_reset_map_private` resets the loaded world; it is not a content
revision loader. Spark must stop only its owned process and launch a fresh one
against the newly reviewed cache for the revision gate. These are inspected
source paths, not new native acceptance.

Spark's `src/haloScript.ts::exportHaloCeFirefightRound` currently records team
wave-clear points and terminal states in `gs_ff_score` / `gs_ff_state`, then waits
for another start request. Forerunner does not interpret those names as a HUD,
session-result API or restart command. The HUD-enabled exports use native
objectives and HUD messages for round feedback and the existing pause menu for
restart and exit. These globals remain separate from negotiated runtime
operations; discovery remains read-only.

Spark's Build & Playtest export can place a schema-1
`<basename>.spark-mode.json` beside an installed CE609 or MCC13 map. The
native CE and MCC catalog previews show the authored mode after checking the
receipt filename, cache version, scenario type, exact cache SHA-256, and the
supported native requirements and mode settings. Original descriptions follow
the Spark annotation. An invalid or stale receipt shows the reason in the
preview. Receipt fields do not change configuration or bypass native admission.
Classic maps without a receipt still use their existing catalog and loader.
Choose the corresponding gameplay menu to start the map.

MCC Win64 runtimes advertising `playtest.regional_transition_log.v1`
write host-owned continuous BSP handoffs to the existing native diagnostic
log. The `regional transfer:` line includes the result, simulation tick,
player slot, scenario switch row, trigger volume row, source and destination
BSPs, world XYZ, root datum, root definition tag index and blocking object
datum when known. The blocker is `ffffffff` when unavailable. Match the run
against the staged cache and resolved native map identity before resolving
indices in Spark. Failures are sampled at most once per five seconds per
player. Successful transfers are always recorded. An approach that never
reaches a switch volume can produce no transfer record.

Use the staged playtest's existing retained log tail for this readback.
The optional feature describes runtime diagnostics. It is never a required
map receipt feature, an indication that a map loaded, or evidence of
successful traversal by itself. No commands, network messages, or receipt
changes are needed for this log. Native Win64 testing recorded ordinary foot
crossings both ways at the repaired Ice Fields and Carousel switches on the private
b5178c77 cache. See the exact pairing and log path in [TEST_EVIDENCE.md](TEST_EVIDENCE.md).
Spark editor presentation and full vehicle traversal are pending.

A pooled MegaWorld receipt declares `extraction.regional_pools.v1` or
`extraction.regional_pools.v2` and supplies `extractionPools` records.
Version 2 adds equipment and encounters with per-category draw counts.
Promotion through the managed Windows
playtest requires nineteen distinct logical region IDs. Use
`--production-megaworld` to require the complete receipt in the staged release. Each needs two
authored starts, at least three candidate weapon rows, and at least one
candidate vehicle row. Rows within a category cannot be shared between
regions. Several logical regions may share one physical BSP. Check the roster
against Spark’s authored region identities and verify each binding against
the exact native map before promotion. The runtime still accepts partial
receipts in private staging, and the existing ground preview can load without
pools.

Native Win64 checks identified renamed CE `ash bridge` and renamed MCC
`dust echo` as Firefight and displayed a hash mismatch on the deliberately
stale CE receipt. The renamed MCC map spawned with its own HaloScript wave
controller. The renamed CE Black Echo `26be7e13` displayed Spark Extraction,
and Win64 `c164e287b82e1825721aa480a5676659d35476d8662a42515787be3626065137`
entered its native hub through Extraction → Play Solo with internet play off.
This was map discovery and startup coverage, not mission or co-op acceptance.

Spark's authored Firefight CE609
`95599caa307aa24fd29fe5ed069a8c91986287ee57703673af0a364963a434f1`
appeared as Native Solo Firefight Acceptanc [CE] on Win64
`d0ae6548263ed9f963386c5b34031a88170236cacc99a1a84d683776defedda6`.
Firefight → Authored Encounter → Custom Singleplayer reached the
ordinary private lobby with internet play off. That build first loaded
stock carousel alongside ui.map and the three owned CE banks. The actual
round loaded eight
scripts and ten globals. The log confirmed `gs_firefight` suppressed
the built-in director. The player spawned at (-5, -4, 0) and saw the
authored pistol with 12 loaded and 72 reserve.

Wave 1 placed exactly one living Grunt. At tick 1860 it was still at
(3.992, 2.973, 0) with full body vitality, while the player was alive
at (0.108, -4.015, 0). The actor disappeared by tick 1875 with no
second wave. This matches the generated 60-second wave timeout and
cleanup. Review line of sight and approach from the spawn, plus visible
timeout feedback and restart. This run demonstrated menu admission,
loadout and authored spawning. Wave 2, victory and the MCC13 gameplay
path remain open. The mode sidecars were staged with the caches.
Menu admission used the existing CE discovery path.

The authored-operation lobby now uses an installed campaign cache if
its usual multiplayer starter is missing. On a data root without
carousel.map, Win64 `c39903f5dc2d5ca476877cb3988457cf12616b154443aa19458cde381fb8d931`
opened the CE chooser and spawned the player on the exact CE609 export
above. With the CE scenario absent, Win64
`58762fe93add80448d3a6cf09c4acf7c199b1a4ec19f959097cb791ff0ac5e64`
opened MCC Singleplayer directly. The private client matched the exact
MCC13 map identity, SHA-256
`ed1627befc7680e6646980a3a15eba3dacaebe195d7e013f9a3d9f443e417358`,
and spawned the player and one live authored Grunt. Both admissions
used the regular menus and existing catalogs. The MCC run took the
east-side floor route via (4.97, -4, 0) and (5.476, 1.715, 0).
Pistol fire killed the first Grunt by tick 1740. Wave 2 spawned two
actors by tick 1830 with the engine director still disabled. One
second-wave Grunt remained alive when the disposable game reached its
time limit. Victory and replay remain open.

The HUD-enabled exports were tested on Win64
`c9831b1d348e9a5f5c26d0bec4468276fde9ecf3677ceae535b2efbe95d83efe` through
the normal Firefight menu on a private offline profile, using scripted movement,
aim and fire through ordinary game controls. MCC13
`8bc1c9df0fdc463dd0250e1bc95470a750588b9bca16afdee135c777d88154b7`
cleared one Grunt in wave 1 and both Grunts in wave 2. The HUD displayed
Victory and the pause menu displayed a team wave-clear score of 300.
Restart Level reloaded the same map, reset the player to the starting loadout,
and spawned a new wave-1 Grunt. A separate no-fire CE609 run on
`77681074de155ee68ecf8cdcb1eb83a83663b98bd7e65c5e3778fd066b8e0109`
displayed the wave-timeout message and cleaned up the remaining actor by tick
1890. Its pause menu showed score 0 and Restart Level. The long timeout message
initially clipped at 4:3. Win64
`b9e3fbbde242c340e5dd155a9f845a9b79725660121401246c769bc81bb17d1a`
replayed the same CE export at 900x675 through the normal menus and showed the
complete message at a word boundary. Both maps kept the built-in
director off. These checks cover offline native play; co-op and human-player
acceptance remain open. Menu admission still uses the existing cache catalogs.

Win64 `b11c49b6e7` verified the Spark-authored CE609 cache
`87b6401da8afb785437dea16682acb9e6b02417ddb63b311178b1b0e6e327dd1`
on two private co-op peers. Use the existing native encounter/squad editor
for actor variants, starts, facing, counts and patrols, and the compiled
HaloScript controller for wave activation. An authored controller owns those
spawns. The built-in Firefight director must be off. For fixed authored counts
use the existing Extra Enemies setting None (`network.coop_enemies_mode=none`);
Firefight's Authored Encounter entry already selects None. A directly launched
private co-op test must opt into that same setting. With the normal co-op
per-player default, the configured one-Grunt opening produced two.

Keep the existing mode receipt and identify the exact native cache, variant,
encounter/squad, owning BSP, starts and chosen scaling policy in the handoff.
The paired test used a D3D11 host and OpenGL guest, one opening Grunt, then two
in the second wave. Native actor identity, live movement, damage and death
agreed within the existing comparator's limits. Both displayed Victory.
See `build/spark-authored-ai-fired/actor-agreement.json` and the victory frames.
This accepts one authored co-op workflow. Other authored maps and modes need
their own gameplay check. Legacy Zombie Apocalypse keeps its existing owner,
settings and regression evidence.


Forerunner's finite host director may select an original loaded Zombie variant
and native spawn location once compatible source exists. It remains separate
from Spark's `gs_firefight` HaloScript controller: select exactly one wave owner.
The director still requires a network co-op/solo scenario. New unverified source
allows one ready host to start; every present player must be alive/on foot and
the opening cinematic finished. This is separate from the ordinary solo
HaloScript route above. The original Demo multiplayer cache still does not
satisfy the director's scenario requirement.
Native final-death notification now has unverified source so a destroyed wave body
can be credited before removal. A subsequent unverified source increment adapts
Faber's Outbreak gate for tracked parents: native children join that wave's same
32-slot tracker, and a dead carrier's pending native spawn delays wave completion.
Partial, unsupported or over-capacity child creation aborts explicitly. This is
neither a converted Zombie map nor accepted carrier gameplay.
Later unverified source keeps dead tracked carriers off the native garbage list
until `unit_test_spawning` finishes, then restores normal garbage eligibility.
Native direct destruction and valid zero-child rolls retain their behavior;
this does not establish a repair for the historical Zombie physics crash.
Carrier child variants now also have an unverified prerequisite check adapted
from Faber: missing actor/unit references report the variant path and reject the
spawn before native placement; tracked Firefight requests abort. Optional empty
tag fields are not a runnable actor definition. No source tag is rewritten.
The finite terminal return also has an unverified ordering repair: its existing
same-arena co-op lobby path runs before MCC package or Xbox/CE campaign completion,
so a finite result does not enter campaign progress/next-mission handling.

## Reuse audit and ownership

Paths below are relative to Spark. No code was removed or moved.

| Useful existing code | Decision |
| --- | --- |
| `crates/spark-core/src/firefight.rs`: config/asset validation, `available_enemies`, `presets` | Keep in Spark; reuse its source-bound rules, actual Zombie actor paths and terminology instead of another editor model. |
| Same file: `native_round_plan`, `verify_native_round`; native controller generation | Keep source/profile/encounter/script emission and build readback in Spark. Forerunner must not grow a duplicate map compiler. |
| Same file: `Director`, `simulate`, `preview` | Offline authoring preview, not live gameplay. Virtual spawn/death commands must never become Forerunner's AI authority or acceptance evidence. |
| `legacy.rs`, `source_recovery.rs`, conversion/resource modules | Keep source-preserving conversion and reviewed recovery in Spark. Engine loading, actor lifetime, combat and replication repairs belong in Forerunner. |
| `runtime.rs`, `runtime_adapters.rs`, native launch/rebuild/observation modules | Keep editor process management and evidence-based capability UI in Spark. Reuse concrete native fault findings rather than rebuilding its observer. |

The inspected production modules do not implement native `actor_create_for_unit`,
`unit_control`, Firefight engine updates or OpenXR. Upstream source links are not
duplicate gameplay implementations. This audit warrants no runtime-code deletion
from Spark. Spark is MIT-licensed; preserve its notice for code actually reused,
independently of the engine's AGPL and content licenses.

## Required gameplay data and next shared gate

Use Spark's existing project/config and native build receipt, not a new manifest
service. The handoff needs:

- Original source/resource hashes and format; derived cache hash/version/scenario
  path; source revision and reviewed conversion deviations.
- Actual actor-variant paths/dependencies/factions, encounter/squad/group counts,
  spawn positions/facing/BSP/navigation and equipped player starting profiles.
- Finite wave/round rules, point values, lives/respawn and victory/defeat policy;
  selected executable identity and required capabilities. Reject unsupported rules.

These are requirements, not implemented runtime JSON fields. Spark's native solo
export currently permits one player/life, finite waves and a reviewed native
loadout, and only fresh QuickForge source. It refuses recovered/native documents.
Its simulation is broader than that native exporter; do not silently relax the guard.

The user selected **Zombie Apocalypse**, not replacement stock enemies. Available
Demo input: `D:\Project Guilty Spark\Runtimes\Zombie Apocalypse Halo Demo PC\maps\bloodgulch.map`,
SHA-256 `b38f35508188872b2535888193de80f766d92d3b8d53a8ada7be4fc9808a996d`.
It is version 6, not a Forerunner-specific cache. Use Spark's existing native CE
conversion path for a separate version-609 candidate; do not flip its header.
Earlier experimental recovery has missing original audio, reviewed placement/carrier
deviations and native spawner/physics faults. Preserve its credits and mechanics;
do not call that recovery faithful or gameplay-accepted.

The recorded automatic-release counterexample is CE609 `1d6bb622` and the
commanded-exit control is `79589da5` (Spark C51). Spark’s preservation index
places both and the C57 Timberland–Sidewinder cache `c84a1ed4` in
`recovery-archives/C62-expanded-cold-history/payload-003.zip`. The
archive volume was unavailable in the inspected checkout. A read-only
handoff of those caches would let Forerunner run the original carrier
comparison and attempt Timberland–Sidewinder on foot and in a Warthog.

Spark 19633a6 compiled the recovered tags with the official MCC H1A Tool.
Cache SHA-256: 4b8c1dea007ef8ed7dd3915309db571cdfa20b820b84c64a17eb5e38f4ff84f0.
Readback preserved the Pistol melee flash and damage. Forerunner regenerated
the exact cache and pinned it with the x86 executable under
`build/zombie-mcc-baseline`. The native run admitted one player and passed
HUD, script and geometry conversion after preserving the custom title in
score-hint slot 100. Audio conversion then refused double_kill (codec 3,
tag 1158, first range/permutation), before spawn. CE609 remains a separate gate.
Forerunner reconnected Milenko's inherited 64-bit MCC loader (upstream
`9e19b2f744`) and its map catalog. The pinned Windows x64 executable
`halo-x64-mcc.exe` has SHA-256
`0039b82749430fb1978330729d9ed54f3383b2489c91b2d8602fa0546861e058`.
It admitted the same cache on loopback and reached the same audio rejection.
Stock MCC controls rejected unmatched sound banks. Successful MCC spawning
and cross-platform acceptance remain open.

The 31,651-byte `double_kill` permutation is identical in the Demo and MCC
cache (SHA-256 `04c3946a26f8b2cef14b27f683d1f574faa2a755c7e427d8d70f432e027d8769`).
The production decoder accepted 847 of the 852 local Vorbis permutations.
Recomputing only the final page CRC did not recover `double_kill`. The following
are the longest complete prefixes accepted by the same decoder when closed at
their last verified page. Each failure is range 0, permutation 0 under
`sound\dialog\multiplayer1`.

| Cue | Tag index | First failing CRC page at byte | Accepted prefix bytes |
| --- | ---: | ---: | ---: |
| `double_kill` | 1158 | 31420 | 31420 |
| `30_seconds_to_win` | 1528 | 271644 | 267259 |
| `blue_team_30_to_win` | 1532 | 16639 | 16639 |
| `slayer` | 1545 | 24995 | 12214 |
| `capture_the_flag` | 1546 | 24995 | 12214 |

Spark owns audio review and re-export. Retain every original stream. These
prefixes are diagnostic evidence and require listening and source comparison
before any recovery is accepted. The runtime still checks every page CRC.

A disposable prefix-only MCC copy, SHA-256
`43142d4383d692efe7a689ac88591447385c105bc84c7bc286bce37aaea982d5`,
converted all 852 Vorbis permutations and exposed two independent engine
faults. A map without authored HaloScript can now use native console threads
when MCC's expanded stack array cannot fit after the reserved checkpoint
regions. Scripted maps still require the expanded array. The three carrier
variants share `fzero\zombie\zombiephysics`, whose compiled inverse inertia
was entirely NaN. The native tag validator now reconstructs a finite inverse
from that tag's authored mass points and center of mass, leaving valid matrices
and source files untouched. The diagnostic map spawned one native player and
sustained 16 actors through tick 315 after both repairs.

In Windows x64 loopback the same diagnostic copy then spawned two players
on separate native processes. The guest walked about 3.6 world units, and
both peers reported the same final player positions and 16 living actors
through tick 780. Both exited cleanly after repairing optional HUD-font
and model-shader references and keeping mounted actor placement host-owned.
The exact executable SHA-256 is `5b59a9ec2e1c292d2322c9b49bd5750d5806a40c470c59eed12993ce90d8929c`.
The standard zombie container (vehicle tag #1251, `mgm\fonzie\sparky\tags\zombie container`)
is refused by native `unit_new` because its animation graph reference is NONE.
The Evolved and Alpha variants retain their graphs. Spark's existing C45
same-hierarchy animation binding must reach the next compiled handoff.
Keep the original tags and all five audio findings above.

Spark `711aa74` supplies the original standard carrier's rig repair.
Rebuilding the audited Demo inputs with its opt-in recipe and the pinned H1A
Tool reproduced MCC13 cache SHA-256
`d520d509aa6a23a3fa67d37c28cc74459835ae53c0a4dae615f910e87b60b958`.
Forerunner Windows x64 SHA-256
`b84fab8268b13adfdf7425d36a06cb49041426b1dfb5101bb20bba96a490fdcb`
admitted the exact cache, then refused the existing `double_kill` codec-3
failure before player spawn. A disposable copy with only the five audited
Vorbis prefixes and corrected header CRC hashed
`7a496b9f908d54743373fc8f902ff8a9156d188d8a861555cf0010f6ac3861e5`.
Two native Windows peers joined on the MCC map's negotiated OpenCE version
43. Both spawned and agreed on 18 standard carrier objects across initial
delivery and the 40-second refresh. They matched 27 living actor, carrier,
and seat tuples and 12 of those actors on foot after automatic release,
within three ticks across peers. Their last full player sample at tick 1770
matched. Both exited zero, input hashes held, and staging was removed.

For the standalone CE609 handoff, preserve the reviewed direct spawner
behavior, the reconstructed inertia and the five-node standard carrier
binding. Strict Invader still rejects the original Pistol's active lighten
flash intensity of 3. Keep that authored behavior and separate damage
values when selecting a CE compiler or compatible equivalent. The five
damaged cues and two missing cues still need authoring review. The
audio-prefix copy verifies native carrier delivery and synchronization
only. Standalone CE, a complete survival round, and mixed Forerunner and
Chupathingy play remain open.

Spark's standalone CE609 Zombie Apocalypse export
`8e8b0a59b566de29502738ddf67ad0350603aba4a360cdfba2fd2b59e18520a7`
loaded 2,114 tags on both private OpenCE peers. The initial host halted
at first spawn in the observer with FOV 4.5 radians from
`mgm\fonzie\sparky\tags\player\survivor.biped`. Forerunner now substitutes
the existing stock view for invalid unit camera angles and keeps the
valid base view if weapon zoom produces an invalid result. The map
bytes were unchanged. Spark separately authored the stock Survivor
angle in derivative `0a677fbc48e268daa99ef0a32a37e2518d8dab08882c332b6f250a180241a2be`;
its Forerunner runtime comparison is recorded below.

On Win64 executable `3e42b68f177e15c405d1339cfd8f34b9451d6c9e5e6cd44df4635a719fab0790`,
both peers spawned, agreed on guest movement and weapon fire, and
sampled 24 matching live Standard exits from carrier seats through tick
3720. Both sampled Alpha and Evolved riders aboard three carriers each,
with no observed living exits for either class. This was a private
native Slayer run with Delta disabled. Full survival victory, restart,
and Chupathingy interoperability remain open on this export. The installed
MCC13 candidate and executable were preserved and staging was removed.

The corrected CE609 map `0a677fbc` and Spark's collision comparison
`3bf94b1642fe70b45be9053f247c4eb081c270059b11a3192b211df7037ef49c`
both spawned on two private OpenCE peers using the same Win64 executable
`100709e39196b8e4c880e4376ddd5dd4435ddefa30a7908909053081e79990e2`.
Independent byte comparison found changes only in the Alpha and Evolved
collision references and the checksum. Through tick 3447, both maps showed
the same six living unseated Alpha actors in each session, three at the
60-second refresh. Only the compact-collider map had a matching living
Evolved and a matching living armed Alpha on foot at the first sample
(tick 9). The samples captured 30 matching live Standard seat exits
with the collider and 33 without it. Neither session captured a live
Alpha or Evolved seat-to-foot transition. Retain the compact collider
for the next playable candidate. Grounded rollover still needs targeted
verification before changing engine physics.

Both maps also reproduced requests failing in the 16 MiB desktop sound
cache. A native dump showed `sparky\sound\sparkmusic\v1_hit_themes\killer_tracks_invaders`
locking 4031 of 4096 pages, leaving no room for the 228-page Slayer cue.
For Spark's authoring pass, split that music permutation into the native
linked permutation chain while retaining its full decoded audio. Installed
files were preserved and disposable staging was removed.

Forerunner's native 64-bit desktop sound cache now tries 32 MiB and
falls back to 16 MiB if the larger allocation fails. On Win64
`6d9fdffff274f04f0f31d0e96ca73561d56061f38f6c85c1eee6d8a3be1a35d7`,
two private peers on unchanged CE609 `0a677fbc` reported zero allocation
misses through tick 1740. An 18-second local mixer capture recorded the
full-sized music sample, the Slayer cue, Flood idle calls and Molotov
effects. Fifty-five focused audio checks passed. Retain the linked-sound
authoring path for smaller caches. Other platforms and the low-memory
allocation fallback still need native verification.

Spark's music-only linked CE609 export
`31861dad5d9d72ec867a469b7e0154862339f388809300cd2aba6dcf77a17ecf`
and the earlier `0a677fbc` both played on the same Win64 executable
`053d7082242adb80e31a97115d1983623b9f40894a4e7771b9a4fa163a7d0ebe`.
Both 18-second mixer captures recorded the music start, the Slayer cue
and nearby native effects with zero sound-cache misses. The music's
first permutation used 65,520 bytes on the linked export versus 16,508,364
on the original. These captures cover the opening mix. The subsequent
three-cue export `d29437a7` also splits Game Over and Ghost to cover
the match-end pressure found in Chupathingy.

Zombies → Play Solo now opens the existing loopback-only multiplayer
picker with Delta disabled. Win64 `67ce9a0b82ff2a3f48467dee66a24249d77fb100851b6bf94bea2631f29b1db5`
discovered Spark CE609 `d29437a7ead1a63425a7bd64854d87f764194ea304a452223131b73ace0ae568`.
Normal menu input chose that map, selected Slayer and started with one
local profile. The Survivor spawned, moved and fired. End Game reached
native game over with no logged sound-cache refusal. This run does not
establish full survival victory, replay, or audible Game Over playback.
Installed files were preserved and disposable profiles and audio removed.

On exact CE609 `d29437a7`, two private OpenCE peers on Win64
`7c7237a90de2230c9d9fbea5c9977e01a8ce9e4be48491c0a649212f57d2dad8`
reproduced the authored fragmentation grenade raising the same Survivor to
166,666.02 vitality on the host and 4.00 on the guest. Forerunner now applies
negative biped damage within the existing packet range on the authority.
The grenade still heals and the packet layout is unchanged. On
`694be0b76ab31184ae9825e2a1fdf61d9455423534721a162fff5dbab3908172`,
both peers saw the healed Survivor rise from 1.00 to 4.00 by tick 1260
and drop to 3.35 after a pistol hit by tick 1860. The same map bytes and
normal movement, pickup, throw and fire controls were used. Win64 compiled
and 39 focused checks passed. A legacy Chupathingy host still needs its own
authority-side fix. This is a combat exchange, with full Survival
acceptance still open.

The Win64 postgame layout on CE609 `d29437a7` clipped the host's
`[Enter] =pick game` prompt. Forerunner now measures the complete line
before moving it into the viewport and uses the same shifted bounds for
clicks. On `da68fdc3bcbe348006680716fd6ba73d1ce8dbf0a185b475acfadd92f4b78785`,
a private Play Solo match with Delta disabled reached End Game, showed
both prompts in full, accepted a click on Pick Game and loaded the same
map again with the same local profile. Both rounds reached tick 30 with a
living Survivor. No sound-cache error or exception appeared. This verifies
local replay after a manual end. Survival victory and audible Game Over
playback remain open.

Two private Forerunner OpenCE peers on CE609 `d29437a7` reproduced
native seat-exit placement refusals. Executable SHA-256
`695463627c9256cf4628ce430ba800c008a0e76d9425425ce309f612b0ba4676`.
The added native diagnostic identifies the rider, carrier and search
center. The host logged 16 Standard and six Alpha refusals. The guest
logged 12 Standard refusals. The first Alpha refusal was for
`alpha zombieorig` from `alpha zombie containerorig` at
(71.432, -150.723, 4.250). A repeated Standard refusal from
`zombie container` clustered around (51.85, -137.94, 4.75) on both
peers. No Evolved carrier emitted this warning in the run. Evolved
release needs its own seat-to-foot evidence. Native clearance and
unloading rules are unchanged.

Spark `8005860` restored the original five Vorbis payloads at full length.
The audited recipe reproduced the exact MCC13 export
`126491917a68c50e14a9465a8b066c40f56a9cd3eb933b66f5ee188f36ebedb1`.
Two current Forerunner Windows x64 processes used an unchanged copy on
OpenCE version 43. Executable SHA-256
`e82a58dbddb0f65ae603961c81090e01ab46052e55f614eb29b9298905723b9c`.
Both converted all 852 permutations to 39,912,660 ADPCM bytes and spawned.
The peers agreed on 18 standard, 6 Alpha, and 4 Evolved carrier objects,
including nine Evolved riders in the same native seats. Both saw at least
nine standard riders leave their carriers alive and the same three Alpha
zombies alive on foot at tick 1806. The guest walked, fired two rounds and
took damage. Both peers agreed on the player positions through tick 2280,
exited zero, and retained the original hashes. Disposable staging was
removed.

This verifies engine audio conversion and native network gameplay on the
full-length export. The run used muted output. Evolved egress, completion
of a survival round, both absent external cues, standalone CE609, and
Chupathingy interoperability remain open.

Spark `8d3ac06` supplied typed projectile/effect spawner wrappers. The
native compiler reproduced its MCC13 witness
`2620136544a8118ffe6ac05c21ec453705c59e6de8bef1c6ecad131669612917`.
Applying the previously audited five complete audio repairs, title
termination and finite inverse inertia in a disposable copy gave SHA-256
`19188689239f92441f8e2ba6e1a10ec98b6ff044c4254b8fbbbe66e3f8578186`
with matching native CRC.

Chupathingy `c16096a8` hosted on OpenCE version 44. Forerunner `e82a58db`
joined the same cache. Both converted 852 audio permutations, spawned, and
saw the same 18 standard, six Alpha and three Evolved carrier slots.
The guest saw three new living Alpha bipeds on foot at tick 1821.
The legacy host did not expose individual actor samples. Native guest
movement synchronized to (97.460, -158.993, -0.287) on both processes, which
exited zero without the earlier projectile-group assertion. Original hashes
held and disposable staging was removed. This verifies scoped mixed-runtime
MCC play. Standalone CE609, matching individual zombie exits, Evolved
egress and a complete survival round remain open.

On the exact full-audio cache `126491917a68c50e14a9465a8b066c40f56a9cd3eb933b66f5ee188f36ebedb1`,
both native peers observed 33 matching live Standard releases through tick
2670. Both also saw nine Evolved riders in four carrier slots and no observed
Evolved exit. With the host nearby, Evolved carrier `e3460072` settled at
(40.28, -78.54, 0.05) with native up.z 1.000 and zero angular speed.
The stock rollover rule correctly kept the upright riders aboard. The next
Spark handoff needs a native automatic Evolved placement or launch that causes
a physical rollover and grounded contact. Validate the wrapper's initial pose
and motion against that result. Preserve the original carrier definitions and
full audio. Full Evolved egress and a completed survival round remain open.

Original Demo tag readback confirms a native `human_jeep` Evolved carrier.
Its `W-driver`, `W-passenger` and `W-gunner` seats contain the built-in
Evolved, standard and Alpha variants, respectively. The original weapon
directly references that vehicle, and the Alpha carrier shares its physics
tag and animations. The Demo's malformed unused syntax-table capacity was
normalized on a disposable copy for extraction. Independent readback found
zero scripts, globals, source files, encounters and AI command lists.
OpenCE `fa752834f` and the Fractum snapshot `872f338ca` both use
`vehicle_scripting_unload` through native seat exit. Both also check
ground contact for automatic rollover ejection. Preserve the existing
native paths when authoring an automatic Evolved release.

MCC hosting now honors a valid OpenCE announcement pin with a known MCC
layout. A direct two-peer launch of the same Zombie cache at pin 43 matched
both player positions through tick 420 and both processes exited zero.
Windows x64 SHA-256
`87606ab108d796632914925d6e22d25f2c7ffbe4aeca0fef3df3f31732270d51`.
The run used the normal pin setting. This is scoped native admission evidence.
The exact full-audio cache is held privately under `build/zombie-mcc-baseline`
for the next targeted test.

A finer two-peer capture sampled nine living riders in the valid carriers.
Six stayed in their native seats on the host but never attached on the
guest. Forerunner now publishes AI seat transitions and keeps idle seated
actors in the existing actor stream even when optional deck walking is off.
Both peers matched all nine unit, parent and seat tuples through tick 612 on
the same diagnostic cache. The Windows x64 executable SHA-256 is
`cff418e234acf3f37256862f332c967f419c126d6a315256b5647776a05d4d75`. Both processes exited normally.
No living rider release, combat or round completion was observed.

The co-op checkpoint path also restores tracking for already-seated AI.
In stock B30, two local native peers matched all nine passenger, vehicle and
seat tuples after a tick-62 save, AI erasure and a tick-212 revert. The B30
map SHA-256 was `a6e2ae628f96b666922d6429541068c3e117e8aa5031d00d187b3c853630be0f`
and the Windows x64 executable SHA-256 was
`6946f41bc97a86bff42079a9d4a9068ea5f3276105bf648d99f06a4ee4aca3dc`.

A two-process native Windows test loaded the original Evolved spawner into
Slayer's normal starting slot on a disposable copy of the audio diagnostic
cache. Guest fire created carrier `e3600095`. Native grounded rollover
released its three authored actors at host tick 71, and the guest observed
the same three living handles on foot by tick 73. Both peers also saw the
carrier, and both processes exited normally. The original cache was unchanged.
The loadout probe SHA-256 was
`f50dfbb76c6f99f73a89e8bc157a303beb68b2bf5936bb78cac2c3401da0b4d0`
with executable SHA-256
`6946f41bc97a86bff42079a9d4a9068ea5f3276105bf648d99f06a4ee4aca3dc`.
The unchanged authoring handoff still needs the standard carrier graph and
five repaired streams. The original spawner pickup, full survival round
and Chupathingy acceptance remain open.

On the original audio-prefix diagnostic cache, without loadout changes or
player fire, the three Alpha carriers released living actors at their
authored 60-second interval (tick 1801). Both native peers matched the
three salted actor IDs on foot through tick 1899 on the same executable.
The standard 40-second weapon collection refreshed at tick 1200 but
reproduced the missing-graph carrier refusal.

A separate native combat run kept the same audio-prefix map and used the
fixed x64 executable below. The released Alpha `e35d00e1` advanced from
(73.07, -152.06) into melee range and injured the guest. Guest fire and
melee made the Alpha feign death at tick 699, recover at 750, then die
from a separate hit by tick 948. Both peers observed the same actor,
recovery and persistent corpse through tick 1218. Both exited normally.
This verifies the combat exchange using scripted player input in two
native processes. It leaves survival victory, restart and human play open.

Joining the original diagnostic after the initial release exposed a client
access violation near tick 3240 on Windows SHA-256
`f80831ef378cd54c6d72ebb3f35a3374783ea33ccf73a1bb50370acd433b15eb`. Fault offset 0x1f315d resolved
to the model pill probe in native biped placement. A carrier with no
collision tag left that probe uninitialized. Egress now honors the existing
constructor result and still checks world clearance and both sight lines.

On the same pinned audio-prefix map, Windows SHA-256
`98593413e8900251fca7e3fa77be6ff4d9db2cd79c7075fffe21d931a9e46edd` let the guest join
after host tick 1854. The guest saw the three existing Alpha handles on
foot at tick 2097 and matched twelve carrier seat assignments. The guest
ran through tick 3492 and both processes exited zero. The follow-up did
not sample the same second rollover transition, so its physical release
still needs live confirmation. The standard carrier graph rejection
persisted. Original hashes held and the staged copy was removed.

A second Windows loopback test kept this exact audio-prefix cache on
executable SHA-256 `c135fe65ccb78cf583fafcf127f9a1251f70298a5367f4095694fda5c534497d`.
A guest launched at host tick 1863. Both peers observed the authored
120-second Alpha refresh at tick 3603, with actor count rising from 18 to
21. The three new living Alpha handles matched at tick 3606 (e68c010a,
e68d010b and e68e010c), already on foot in the first sample. This verifies
timed spawning after a late join. Individual seat-exit frames were outside
the sample. Both processes exited zero after tick 4458, pinned hashes held,
and staging was removed.

On that same cache and executable, two weapon probes selected the moving
Evolved spawner object 127 and failed to collect it. The other original
Evolved spawner, object 128, stayed at (40.51, -78.99, 0.95).
After camera-based staging with the camera settled, the guest observed the
host's weapon-swap target 128 at ticks 333 and 336. The test issued E but
neither peer observed an inventory transfer or a shot from that weapon.
The follow-up placed the host at (40.419, -79.079, 0.999). The target
appeared only at ticks 330 to 336, before camera control was restored at
tick 344. Holding E from tick 387 while standing and then crouched never
produced another target or a transfer.
That probe stopped at the transition from the brief native
swap prompt to actual ownership. The held-start Evolved firing result
above remains valid. Both peers exited zero, hashes held, and staging
was removed.

The host now checks that a proposed weapon still exists on the ground
before dropping the player's held weapon. Focused cases reproduced a
second player losing its weapon after a shared pickup was claimed, and
a player losing its weapon after the target was removed. Both now pass,
with 15 focused pickup checks in all. In a private Windows x64 Blood
Gulch Slayer session, ordinary E transferred the rocket launcher object
77 to the same guest body 53 on both peers at ticks 540 and 541.
Executable SHA-256 `9298630f9265f3dfb0bc6aaaf5c39946c64a2483876468af470acc8320f936fe`.
Stock map SHA-256 `50fe52406f075d975e24100a65b26ff696458023dd3509878953052ab0ef858f`.
Both processes exited zero, pinned hashes held, and staging was removed.

The rebuilt executable above also verified the original Evolved pickup
on the same audio-prefix map. The guest held E from tick 630, before
the existing staging helper moved the guest into reach. Both peers
observed authored object 127 held by the same guest body 224 at tick 720
and again through tick 1590. No loadout grant was used. A follow-up used
the same executable and map. Both peers showed zero rounds in weapon
tag 0x534 from the first held sample at tick 720, before the bound fire
key was sent at tick 750. The recovered tag has one initial reserve round,
a one-round magazine and a native trigger that toggles and sticks when
dropped. Its projectile reference names the Evolved carrier vehicle.
This explains the spent pickup and preserves the authored automatic
carrier behavior. A fresh held shot is covered separately above. Both
processes exited zero, protected hashes held and staging was removed.

ChupathingyCE 0.9.1a, source `2e5eac00`, Windows x64 SHA-256
`c16096a841422b2597a3c5f26d8b16be7dd6a2914f678c7ea4b36e31ec3a3050`,
listed and hosted the same audio-prefix diagnostic at OpenCE version 44.
It stopped at MCC tag conversion. Native readback found `ui\multiplayer_game_text`
tag 1597, slot 100, contained a custom 40-byte UTF-16 title with trailing
space padding and no terminator. The inherited score-hint parser at that
revision rejects the payload. Replacing its last padding byte at file
offset 89032460 with zero in a disposable copy yielded SHA-256
`1c25fc9c419c98095d8934bdece351cdbce195f6402b633ca358e2042ec02d38`.
The same Chupathingy executable converted all 2164 tags and spawned a
player through tick 570. Both processes exited zero. The next export
should include a terminated title alongside the audio and animation
repairs. Original hashes held and all staging was removed.

On that exact title control, the same Chupathingy host and Forerunner
Windows x64 executable `9298630f9265f3dfb0bc6aaaf5c39946c64a2483876468af470acc8320f936fe`
joined a private OpenCE session. The Forerunner guest spawned at tick 360
and used ordinary movement. Both peers reported the same guest position
(99.015, -157.204, -0.287) at tick 1530, approximately 2.59 units from the
guest's first observed position. Both exited zero. This verifies mixed
runtime admission and movement for the diagnostic copy. Original map
release and full cross-runtime survival acceptance remain open.

A longer private run on the same one-byte title control used Chupathingy
host `c16096a8` and Forerunner Windows x64
`10f2792bb24bf7480d5d2451548f5c4ffe2295af716fdd1dc6266f7116b87002`.
Both peers agreed on the guest's position through tick 2640 and exited
zero. Forerunner's guest trace through tick 2643 contained no living
on-foot Alpha with definition `e6fd0589` in the 60-second release window.
The host had no per-actor trace in this build. Protected hashes held
and staging was removed.

The Alpha carrier (tag 1414) references `fzero\zombie\zombiephysics` tag
1007. Rebuilding just the nine non-finite inverse inertia floats at file
offset 86351418 from the tag's original mass points and center of mass
produced diagnostic SHA-256
`1d08e177faeee32ba8fece2e571a0aacee70f4be71c38f9a2b46452c824e9a89`.
This was the sole authored change from the one-byte title control.

The same Chupathingy host and Forerunner guest then observed matching
initial carrier indices 208, 209 and 210, and matching refresh indices
196, 197 and 200 at tick 1950. Forerunner observed three living Alphas on
foot on join and three more at tick 1821 (e37800ca, e37900cb, e37a00cf),
still living at tick 2646. Both processes exited zero. Protected hashes
held and staging was removed. The next standalone export needs a
finite stored inverse inertia alongside the title, audio and standard
carrier animation repairs. Full mixed-runtime survival remains open.

In the reverse hosting direction on that same diagnostic, Forerunner
Windows x64 SHA-256 `6f02d8a8fab2687b24a83da8ca79e06c516a54a0938701137a55c4afaeb3b5a5`
hosted with the pinned Chupathingy guest. The host observed three newly
released living Alphas on foot at tick 1806. Both processes agreed on the
guest's position through tick 2190 and exited zero. The legacy guest has no
per-actor trace and logged tag-group and invalid-index assertions
(`cache_files.c` 298 and 522), so mixed-runtime combat is still unaccepted.

The exact legacy executable and map also reproduced the tag-group assertion
while hosting alone, then reported invalid block access at `tag_groups.c`
3089/3090 and exited with Windows status `0xC0000005` before its first
sampled tick. The tag-group failure occurs without a Forerunner peer.
Separately, standard carrier tag 1251 references five-node model
`weapons\gravity rifle\gravity rifle` (node checksum `5029bde0`) with no
animation graph. This cache contains no five-node animation graph. The
authored C45-style same-hierarchy binding is still required. Original hashes
held and all staging was removed.

Legacy native debugger readback resolved the group assertion to
`weapons.c::weapon_precache_projectile_trails` at Chupathingy RVA `0x73c972`.
The first trigger on spawner tags 1332 (Evolved), 1413 (Alpha), and 1419
(standard) points directly to vehicle tag 996, 1414, and 1251 respectively.
Chupathingy `2e5eac00` reads those references as `proj` and gets `vehi`.
The same run subsequently stopped in collision-model node lookup.
Forerunner already type-checks the projectile-only path in `34af72440`.

A disposable control cleared only those three trigger handles. Cache
SHA-256 `6c2bdfb44d9c2bf595163859a4083455b6e059c88086111269354e35642126cd`
loaded in the same legacy executable, reached tick 150 with zero assertions,
and exited normally. Clearing the handles disables the three carrier
launches. For a legacy build, Spark can test its existing native projectile
wrapper with a real effect location and the C46 hierarchy and collider
repairs. The wrapper's carrier delivery and legacy round remain unverified.
Original hashes held and both debugger stages were removed.

The initial egress-fix executable also passed native seat exit in solo
and loopback co-op. A disposable CE609 copy of the existing Spirit fixture
cleared only its named Pelican's collision-model reference and updated the
header checksum. Its SHA-256 was
`8585e7506543d6b373ac63e6b924eaee8654fa166ee8905dd36b94c588a362d2`.
After scripted seat setup, normal E put the solo player on foot by tick
180. The co-op guest launched at host tick 98. Both peers matched Pelican
e2710002 seat 1 at tick 330 and the on-foot guest with the same kit at
tick 390. The final guest positions agreed to the displayed precision.
All processes exited zero, protected hashes held, and staging was removed.

A separate capacity comparison reused the valid Alpha weapon in the
standard collection, leaving its nine placements and timer intact. On
the identical disposable cache SHA-256
`0b214f0c101061f1d6ae2e90fcd63af28741a5c384494473e03f11c35bf5e057`,
the prior build dropped mounted requests and both peers saw 19 living
actors. The existing native queue now retains overflow in saved unit
flags. Both peers saw 25 living actors and the guest saw all 15 riders
released through native rollover. Both processes exited normally. The
fixed Windows x64 executable SHA-256 was
`baee970f04530fce9e02f22141a5361efe8ffdd790038d0efb7a4dede9096d4f`.

Smallest intended end-to-end gate, still unimplemented/unverified:

1. Spark imports the exact Zombie source/resources and produces a separately
   identified CE candidate through its existing reviewed conversion workflow.
2. Extend its existing native-authoring path legitimately to the derived scenario:
   preserve the map, choose one reviewed zone, two finite waves of original Zombie
   actor variants and an equipped start. Do not replace the map with a stock arena.
3. Compile/read back the scenario, actor references, loadout and native controller.
   Start with the existing one-player source limit; two-peer authoring is a separate gate.
4. Forerunner executes that map. For native HaloScript-controlled waves, keep
   `network.firefight_encounter=false` so the B40 director does not replace or
   double-spawn the authored encounter.
5. Observe real combat/score/completion, revise a wave in Spark, rebuild and observe
   the change. Compiler/preview success is insufficient. Execution is deferred under
   the owner's current instruction to do code only, with tests later.

**Spark implements next:** owned receipt-backed solo staging now exists in source.
Keep its native menu route for the currently admitted executable. After an exact
new Forerunner build is reviewed and authorized for validation, admit that identity
and preserve the optional `startup_map` discovery object in the existing capability
parser (the current struct discards it). Only then send the receipt's exact
`basename@ce` through `HALO_START_MAP` or private `[game].start_map`; absence retains
the menu fallback. Keep private ownership and native director-OFF settings, and do
not treat startup metadata/logs as loaded-map or gameplay confirmation. Reuse conversion/native source generation
for the chosen Zombie candidate and support a reviewed derived-source encounter
handoff without dropping the existing recovery guards. Do not advertise live
editing, JSON import or multiplayer authoring as ready. For the chosen recovered
Zombie map, extend the existing Source Guardian/working-tag build path to append
reviewed encounters, actor references and the controller while preserving original
tables/scripts and dependencies. Reuse the new actor/weapon closure inclusion and
native layout readback. Extend the new preserving append operation through a
reviewed CE-specific source admission, multi-group authoring and the existing
controller-attachment implementation; its current MCC-only admission does not
close that gap. Keep native
HaloScript/encounter ownership separate from the finite host director: an authored
controller runs with `network.firefight_encounter=false`.
Include visible score/outcome feedback and deliberate restart/exit behavior in
that controller handoff; do not assume its private terminal globals drive engine
menus or the finite director's notices. Revised cache acceptance uses a fresh
owned process, not only Restart Level in the old one.
The first authored solo loop is a content/runtime handoff gate, not acceptance of
the synchronized Firefight milestone. Two-peer execution remains a separate gate.

**Forerunner owes:** the actual Zombie actor/spawner lifecycle, relevant Faber
HUD/lives/configuration integration and safe loading of the resulting content.
Actor/spawn selection and carrier-child tracking now have unverified source beyond
the Grunt default, but the co-op/solo restriction, carrier gameplay acceptance,
full wave composition and missing rules
importer remain open. Spark need not duplicate engine simulation to hide them.
New structured multiplayer data must
use negotiated Delta support, not raw native-struct packets or silent protocol-44 changes.

## Adapter requirements retained for implementation

Discovery is the first adapter operation. Explicit supported protocol profiles,
compiled rendering modes, current-session authority and gameplay-tested capability
must remain separate facts when those fields are added; they are not inferred
from the current numbers or process entrypoints.

Subsequent operations require session identity, host authority, request/transaction
identity, expected object or configuration revision, bounded validated payloads,
structured errors and observable completion. Undo/redo must apply complete
transactions and reject stale revisions. Object handles must survive safe
inspection without exposing raw addresses; deleted or reset objects invalidate
their prior handles.

Required groups remain: lifecycle/connect; object inspect/create/transform/delete;
AI encounters; Firefight and Extraction configuration; gametype markers/rules;
supported environment parameters; diagnostics/performance; preview/validate/save/
export; conflict detection and undo/redo. None is silently declared implemented.

## Timerless Extraction and connected MegaWorld requirements

The flagship is timerless Extraction inside Spark's full 19-region MegaWorld.
Standalone maps are useful for testing native controls, combat, loot, flights
and settlement. Final acceptance requires both faction bases, independent
squads, physical evacuation and durable redeployment inside the same world.

### MegaWorld multiplayer handoff

**Spark export.** Keep MCC13 (`cacheVersion: 13`, `scenarioType: 1`) and the
same multiplayer scenario, BSP indices and traversable connections. Use the
existing hash-paired `.spark-mode.json` schema with mode `extraction`,
`game.extraction: true` and `network.firefight_encounter: false`. Preserve the
default plain multiplayer export. The reviewed 19-region world cache
`456db7543ba50947e89af894785221957b648b75f9915fe82071e2bb302d2ca9`
is the geometry and placement baseline. It has no Extraction operation.

Author each base, route and objective using the native controls, faction
profiles/body templates, squad controls and HaloScript interfaces below.
Keep names unique within the scenario. In the MCC13 Extraction variant, place
each eligible native player-start row inside exactly one of the oriented
`extraction_unsc_hub` or `extraction_covenant_hub` trigger volumes. Starts
outside both volumes are ordinary multiplayer placements. Use the native
UNSC/Pelican and Covenant/Spirit profiles and explicit body templates. Use
`extraction_pelican_zone` and `extraction_spirit_zone` for field transfer,
and `pelican_return` and `spirit_return` for the grounded home pads. Include
each volume's BSP, each accepted start row/index and each terminal's native
object index in the existing readback. For stacked regions,
record each link's source and destination BSP, 3-D trigger box, and clear
continuation for a player or its vehicle hull. Vertical position and collision
belong to the authored BSP. Crossing requires a matching native link.

For separate bases, author auto-placed touched-by-player controls named
`extraction_unsc_deploy` and `extraction_covenant_deploy`. Optional paired
base services use `extraction_unsc_loadout`, `extraction_covenant_loadout`,
`extraction_unsc_debrief` and `extraction_covenant_debrief`. Place each
service and the existing faction-choice control inside its own hub. Keep
the shared deploy, loadout and debrief names for the shared-hub layout.
The runtime validates the native scenario placement and control tag even
while a base's live objects are absent. Keep each service`s power and
position groups separate from squad-ready and aircraft output groups.
Once the control is live, the host checks faction, hub and usability
before granting gear. On-foot settlement also checks the returning faction's
hub. Use the distinct field and aircraft return volumes for physical transport.

With Extraction selected in solo-cache co-op, the launcher recognizes both
faction Deploy names together. The existing authored activation controls and
native hub, start, BSP and device-tag admission still apply. Focused tests cover
an unloaded control, malformed paired layouts, an ordinary start outside either
hub and a guest whose control and body share the resident BSP. Ordinary native
co-op gameplay on an exact paired solo cache remains an acceptance gate. The
released MCC regional ground preview has its own map and mode receipt.

**Original standalone admission checkpoint.** At this checkpoint the catalog
and authoritative Extraction entry admitted solo scenarios. For authored solo Extraction, the optional
paired hub volumes now filter first spawns and respawns through the existing
native start scorer. Each hub needs at least one eligible start and a faction
control. Malformed or overlapping assignments fail Extraction admission.
The existing shared return zone still applies to solo maps. Keep MCC13
Extraction launch unavailable
until the runtime validates the named controls and faction-owned hub starts
without treating stock multiplayer starts as hub starts. The host owns
HaloScript objectives, seating, loot and settlement. The enhanced regional
network capability must be agreed by each remote peer. Solo uses a saved
local profile. Authenticated owners keep their existing Delta namespace.
In a private LAN game with Internet Play disabled, unauthenticated direct
guests can use the existing gear transactions in memory until disconnect or
match end. The host's local profile remains persistent. A name, address or
temporary machine slot cannot own a persistent stash. An authenticated room
still requires verified Delta owners. Reserve `extraction.megaworld.v1` until
the MCC13 admission, host capability gate and deployment loop can be tested
on the authored multiplayer map. Plain multiplayer keeps its existing rules.

Win64 12d31bedb25a0d1c47179cdc8953b72d2b3f8309c72170f8843d3c6160de1d69
hosted two direct loopback peers with OpenCE protocol and Internet Play off.
The guest used E at the physical deployment terminal, got the session-only
stash notice, and deployed in both peers' native state. The host wrote no
guest gear file. Focused gear tests cover settlement and redeployment within
the match and clearing the stash on disconnect. Native LAN evacuation and
banking still need a full playtest.

Ground Extraction uses the existing `gs_unsc_*` and `gs_cov_*` cutscene
flags. Keep resupply and numbered `exit` flags in the faction field control's
BSP. Keep numbered `return` flags in the faction hub's BSP. From another BSP,
the HUD points to the field call or bank flag. Only the corresponding local
scene advances its route, including when floors overlap. Use existing native
transition volumes to connect the stages.

**Acceptance.** Play the same exact staged cache through the ordinary menu
with both faction profiles. Verify solo saving, death and redeploy across a
restart. Verify private and authenticated two-client settlement, including a
disconnect before banking. Keep one squad on the surface and another
underground while the other travels, fights and extracts. Check projectile
collision, lighting, aircraft clearance and local audio at the connected
layer boundaries in both directions. Replace previous-good files after this
candidate passes the applicable playable-delivery checks.


`game.extraction` remains off by default and uses the existing native solo-map
path, locally or on the native co-op host. The existing Server Setup -> Co-op
Options -> GAMEPLAY selector offers CLASSIC, FIREFIGHT and EXTRACTION.
`tools/port_settings.py::COOP_SETUP_SCREENS` generates the existing menu asset;
`menu_functions.c::{gametype_option_setting_index,gametype_option_setting_write}`
read/apply `game.extraction` and `network.firefight_encounter` exclusively through
the existing settings writer. Classic keeps native authored encounters, including
authored Firefight, without the separate wave director. Native offline save,
reopen, Cancel and mode transitions pass; Windows64 and 14 focused cases pass
(`build/native-operations-mode-menu/result.json`). No capability, launch handoff,
wire format or Spark authoring interface changed. Bounded native transport and
earlier on-foot mission acceptance are recorded below; complete combined
Spark-authored aircraft/mission gameplay remains UNVERIFIED.

Optional squad hub binding: native controls named `extraction_squad_01`,
`extraction_squad_02`, etc. select transient host-owned membership in existing
Extraction runs (`extraction.c::extraction_squad_choose`). The bound is
`EXTRACTION_SQUADS`, derived from the runtime's existing player capacity, with at
most six connected members per squad. This is not 128-player acceptance. Each
choice must uniquely resolve to a live touched-by-player control with usable
native power/position groups, distinct from the other hub controls and transport
output groups. Put it on reachable ground in the return hub, clear of aircraft
and cabinets. Duplicate/missing/aliased bindings refuse hub admission.
When any such choice is authored, players must join a compatible faction squad
before deployment; maps with none retain the existing ungrouped path. Normal use
of one's selected terminal leaves the squad when its operation is finished.
Selection consumes the action without toggling a shared device group. Existing
verified identities and gear locks remain mandatory; membership does not transfer
stash ownership. Active operations lock membership and faction selection for the
squad. Choose a squad before its first member deploys. Members already selected
can deploy in sequence, and a settled squad can admit members and redeploy
independently of another. In the same live Delta match, Deploy can restore the
returning verified account's prior selection if the squad is idle, has room,
and matches the player's native faction. Offline players free their places.
A fresh match clears these choices. Disconnect equipment loss still applies.
Native Windows evidence: build/native-delta-squad-choice-reconnect-ready/result.json.

`forerunner_squad_01_complete`, `forerunner_squad_02_complete`, etc. are optional
native void callbacks after that operation's survivors physically return and
finish durable banking. Other squads and hub members who have not deployed in
that operation are excluded. A member with unsettled banking or a pending loss
keeps the squad open. A durable bank counts after its owner leaves the return
area or disconnects. If the remaining members lose their runs, the callback
can fire with nobody left at the return point. An operation with no durable
escape never produces success. The map-wide forerunner_extraction_complete
callback requires the living players to be physically at the return point.
Native two-account evidence includes departure from the return area
(build/native-squad-return-roam/result.json) and disconnect after banking
(build/native-squad-bank-receipt/result.json). Reuse a continuous script beginning with
`(sleep -1)` for later operations, as in the existing
`tools/fixtures/extraction_factions_native.hsc`. These callbacks never award gear.
`extraction_update` uses the same active squad membership gate as redeployment.
The optional void callback `forerunner_squad_01_aborted` (and the same
pattern for other squads) lets the author reset objectives after a failed
operation. It fires once after all members finish and no member banked. An
escape escrow that could not finish writing before a disconnect suppresses
the abort. Existing bank, transport and map-wide callbacks retain their
own gates. This path is compiled and harness-verified; native scripted
acceptance remains open.
A reconnect's Deploy interaction can close the previous player slot and
finish escape escrow before the next host update. Starting another squad
operation in that interaction used to erase the prior outcome before its
authored callback. Deployment now waits for the host to report the closed
operation. The regression first reproduced the missing callback, then
verified a single completion followed by redeployment of the same banked
item ID. All 124 focused squad, objective and transport checks passed.
Windows x64 SHA-256 `928ad339b7a2775bb69edd64346cb3fa6773eb33f3d192cc2774d8c933aa8421`
admitted the squad fixture `25d28447a49aa4ddf849729f1890b1ccaad78bb4b9c55be30c2bbc4ba1a45196`
in private co-op startup and ran to tick 390. The ordering fault was
exercised in the harness. Originals held and staging was removed.
If the escrow still cannot finish at disconnect, the map remembers its
exact run ID with the verified owner's existing squad choice. Reopening the
stash can report that escape once if its receipt matches the current
operation. An older receipt or already-reported escape cannot change the
current result. The 127 focused checks include deferred recovery, stale
operations and duplicate completion. Windows x64 SHA-256
`b84fab8268b13adfdf7425d36a06cb49041426b1dfb5101bb20bba96a490fdcb`
loaded the same squad fixture in private native runs. Without a profile,
the Deploy device reached the saved-profile requirement. A fresh run
created a profile through the native menus, opened `fn_squads@ce` via
`HALO_START_MAP`, and used the Deploy device at tick 120. The native
save root held one profile and one gear record, and deployment waited
for squad selection. The run reached tick 1095 and exited zero. Escrow
recovery was exercised in the harness. Original hashes held and all
staging was removed.
The same pinned Windows executable and CE609 squad fixture verified physical
solo deployment and recovery with a fresh native profile. Walking and Use
selected squad 1 at device 9 and deployed at device 3. The live stash was
FRNG v1, generation 2, deployed. The player walked to the field device,
activated at tick 2910, and waited until extraction was ready at tick 3210.
Walking back into the authored return volume banked one weapon and two
frag grenades. The stash checksum matched, generation 4 was idle, and the
authored squad completion woke once. The first run's time limit expired
while the player walked back toward Deploy. A repeat with a longer limit
kept the same map and binary hashes. It activated at tick 2940, recorded
the checked bank at tick 3870, displayed the debrief, and used Deploy at
tick 5280. At tick 5370 the checked generation-6 record was deployed with
one reserved weapon, whose ID exactly matched the generation-4 bank. The
process exited zero at tick 5925. Originals held and disposable staging
was removed. This verifies the solo on-foot fixture loop.
The two-account native fixture proves separate selection, callbacks, banking and
same-ID redeployment (`build/native-delta-squad-settlement/result.json`). It does
not add alliances, scoped presentation or multiple aircraft per faction. Existing discovery version
1 and legacy clients do not imply those capabilities; maps requiring this binding
must target a runtime containing these helpers. No new packet/save format or
editor subsystem is requested. Spark's next full mission handoff remains below.

Squad objective extension (`extraction.squad_objectives.v1`): declare an ordinary
`(script static object_list forerunner_squad_01_players (list_get (players) 32767))`
for each authored squad's two-digit number. `hs_runtime.c::hs_script_evaluate`
delegates those exact static/object_list names to `extraction_script_players`;
unrelated scripts and `(players)` are unchanged. The fallback selects beyond the
bounded player list; negative indices select its first object. Extraction now
latches native script actions at map start. Older runtimes require `network.coop_script_adaptations=false`, otherwise queries return
NONE with one diagnostic. Guard ALL objectives with a nonzero `list_count`.
Queries are snapshots: requery after deployment, respawn or membership changes.
Native object-list element positions, including `(players)`, are not network
player indexes or authenticated owner identities. Use the scoped membership
queries for squad objectives; never infer an account from list position.
They include living current-operation participants, including downed players and
returned survivors for callbacks; exclude unissued hub members, lost/old runs,
stale bodies, pending death and changed/unverified owners. Allocation failure
refuses partial lists. A restored world cannot query.

Forerunner advertises `extraction.squad_begin.v1` for optional native
`forerunner_squad_01_begin` and the matching two-digit script names for
other supported squads.
Use a continuous void script that starts asleep and sleeps again between
operations for repeatable
setup. The first confirmed deployment of each squad operation wakes that
script after the operation roster is visible and its previous objective
gate has cleared. Further deployments into the current operation keep its
state. Spark supplies the reset body for that squad's actors, objectives,
terminals and transport. The established ready group still belongs to
objective completion. Map-authored reset and Black Echo acceptance
remain open.

Optional native `extraction_squad_01_ready` groups (and corresponding numbers)
admit extraction only at exactly 1. Each requires its squad terminal; duplicate
groups and aliases to other squad-ready groups, known hub inputs or transport
outputs refuse admission. The runtime clears readiness on binding and a new
confirmed squad operation. Native HSC sets it to 1 after real objectives.
Revocation cancels activation/ready escape before escrow; native consumption
already in escrow finishes its existing durable transaction. Missing groups retain
previous maps' behavior. Native globals, triggers, actors, rescue and terminals
remain the mission tools; no quest format or reward writer is added. Two real
Delta clients pass separate HSC volume objectives and gated banking/redeployment
in `build/native-delta-squad-script-objectives/result.json`. This is a fixture,
not full Black Echo or scoped presentation acceptance. Spark next: require this
feature through existing discovery and emit these declarations/groups through
its existing mission HSC path for independent squad objectives.

For optional objectives, the ready group should represent the earliest
safe evacuation authorization. Keep it at 1 while optional work remains.
If all objectives are optional, the map can omit the ready group and open
its native extraction control as soon as the authored landing zone is usable.
The normal countdown, physical boarding, arrival and per-player settlement
still apply. A subsequent deployment uses the existing stash and squad begin
callback. This is an authoring option in the current contract. Early escape
and same-session rearm remain unverified on the staged Black Echo export.

On maps with a managed aircraft crew signal, an authorized call or recall
starts the ten-second activation for eligible deployed squadmates on foot in
the same faction landing zone and current operation. The ready caller keeps
their completed countdown. Each countdown cancels
independently on leaving the zone. Each player still needs a valid native
passenger seat and a durable bank in their own stash. Other operations and
unmanaged maps retain their individual calls.
The focused harness covered one call through two separate banks, another
squad in the same zone, and a squadmate leaving during the countdown.
Windows x64 compiled and the existing `fn_sqops@ce` fixture admitted the
managed hub through tick 330 in a private native smoke. Live two-account
activation and flight on the final Spark mission remain open.

17 November connected native reference:
`tools/fixtures/extraction_transport_objectives_native.hsc` composes with the
existing `extraction_transport_native.hsc` controller; its companion HMT contains
scoped field-contact/recovery notices. Two verified clients now pass actual Flood
combat, distinct corpse-weapon pickups, these per-squad readiness gates, physical
Spirit evacuation, independent durable banking and same-session exact-ID
re-equipping. Evidence: `build/native-delta-squad-combat-salvage-roundtrip/result.json`.
This is one bounded owned fixture operation, not Spark Black Echo or a second
mission playthrough. Spark can reuse the original HSC pattern through its existing
authoring path: native initially-unplaced Flood encounters, navigation, compatible
loaded weapon tags, existing squad terminals, distinct zero-initialized readiness
groups and HMT. Native co-op scaling remains active; do not grant/bank equipment in
scripts or enable a second encounter director. Its native control-name text source
is `tools/fixtures/extraction_transport_controls_native.txt`; use standard native
Unicode strings, not a competing placement/save format. Original assets remain
private. No editor/source dependency or new runtime interface is introduced.

**Creator mission text and map requirements**

Use the existing scenario HUD message tag, numbered squad selector and
ready group. Require `extraction.mission_text.v1` in the existing
`requiredNativeFeatures` list when the design depends on these cues.

* For Squad 01, write unique HMT entries `sq01_title` (up to 24 characters)
  and `sq01_brief` (up to 80). Substitute the two-digit selector number.
  The terminal displays the title and briefing. The Field Kit starts each
  operation with that briefing. Existing maps retain default guidance.
* To change the task, evaluate an ordinary static HSC helper on a stage
  transition, for example
  `(script static hud_message forerunner_squad_01_objective gs_mission_obj_2)`.
  Reuse Spark’s generated objective HMT entry or return a conditional HMT
  reference from this helper. Call it once per change with eligible players.
  A normal squad notice remains transient. Use one nonempty plain text
  element, printable ASCII, up to 80 characters for a task. Follow Spark’s
  existing percent and control character restrictions.
* The host uses the same player policy as squad notices below. Invalid updates
  leave the current task intact. Later members share the active task. The
  next operation resets it. Insertion, readiness and return prompts retain
  priority. Only native objective groups and settlement can grant progress.
  The task is session guidance and does not enter profile storage.

The desktop picker now shares its map feature list with discovery.
`character.biped_hands.v1` and the four OpenXR marker features below are
cross-mode cache capabilities. Require VR features only on OpenXR builds
when indispensable. `campaign.allied_weapon_exchange.v1` requires campaign
mode and the separate opt-in setting above. Extraction keys remain scoped
to Extraction. These declarations never enable player settings. Forge
tool capabilities are outside the map requirement list.

Spark handoff remains open for emitting the numbered HMT bindings and
helper from the existing mission editor, compiled readback and ordinary
host/guest terminal and Field Kit verification. Existing generated
`gs_mission_obj_N` messages alone do not imply a squad number.

Squad-authored text extension (`extraction.squad_notices.v1`): require this
optional feature through existing version-1 discovery for private mission cues.
Declare an ordinary zero-argument native HSC helper:
`(script static hud_message forerunner_squad_01_notice sq01_recover)`.
Author `sq01_recover` in the scenario's native `hud_messages` HMT tag. A helper
may return a conditional message, as in the existing faction fixture's ready-group
example. Call it at actual deployment/objective transitions, not every tick.

`hs_runtime.c::hs_script_evaluate` delivers after reserved static/hud_message
evaluation, preserves its return value and respects disabled scripts.
`extraction.c::extraction_script_notice` reuses `extraction_script_players` for
host authority, admitted map, native co-op policy, operation epoch, identity and
living-body filtering, then `extraction_player_notice` per participant. Temporary
native lists are freed. Ordinary scripts/global campaign objectives stay native;
there is no new opcode, script parameter, quest state, reward writer or packet.

The existing carrier accepts one nonempty plain-text HMT element, printable
ASCII and at most 127 characters. `hud_messaging.c::hud_messaging_notice_text`
validates indices, bounds, termination and complete capacity before copying.
Icons, non-ASCII, empty, overlong or malformed text refuse delivery with one
per-map diagnostic; global objective/help state is unchanged. The two-account
Windows/OpenGL fixture passes distinct recovery/completion cues on host chat and
remote hidden-chat HUD (`build/native-delta-squad-notices/result.json`, eight
inspected PNGs, 109 synchronized seconds). Full Black Echo, older clients,
localized/icon text and other platforms remain unverified. Spark next: emit
these standard HSC helpers, native HMT text and transition calls through existing
mission authoring; the complete combined aircraft mission handoff stays open.

Squad mission-radio extension (`extraction.squad_radio.v1`): require this feature
through existing discovery and emit a standard zero-argument static sound helper,
e.g. `(script static sound forerunner_squad_01_radio "sound\\dialog\\owned_cue")`.
Call it at the authored mission transition, alongside the corresponding notice.
Native HSC evaluates the tag normally; `hs_runtime.c::hs_script_evaluate` then
calls `extraction_script_radio`. The return value remains the original sound tag.
Other scripts and ordinary `sound_impulse_start` remain unchanged. No new opcode.

The existing living/verified/current-operation query owns recipients. Each full
remote-machine handle receives one existing numbered impulse event, not one per
member. Every active local player on a receiving machine must be in the eligible
audience; mixed split-screen machines are withheld with one map diagnostic.
This is a shared audio-output limit, not independent audio per local viewport.
Invalid/unloaded sound tags and unavailable audiences do not play.

`network_coop.c::{network_coop_private_sound,host_send_events}` keeps audience
metadata host-only, preserves ordinary broadcast's fast path and the existing
three-send bounded event queue. Nonrecipients receive an empty impulse with the
same number, preserving sequence wrap without exposing the sound tag. Existing
clients ignore it. Reused/disconnected machine handles cannot inherit private
cues. This is the inherited best-effort event transport, not a new acknowledged
audio protocol. `game_sound.c::scripted_sound_new_internal` remains the one native
playback/timing implementation. The host updates native per-tag script time for
remote-only cues without playing them locally. Native per-tag timing is shared;
this does not create separate per-squad copies of one sound's script timer.

Two authenticated Windows/OpenGL processes pass actual recovery/completion cue
routing and native sound-instance creation (two intended instances per machine,
none on the opposite machine, 119 synchronized player seconds):
`build/native-delta-squad-mission-radio-final/result.json`. The trace is enabled
only by existing `debug.network_test`. SDL dummy output was used; physical audio,
final faction dialogue, other platforms and full Black Echo stay unverified.
No microphone, capture, voice settings, renderer or inventory path is added.

Latest actual Black Echo handoff: read-only Spark `54c1984` documents the complete
combined source/native milestone in `docs/RUNTIME_INTEGRATION_20261107.md`,
parent `5a7a53a29f803a8832bf0008efa10a164473b049`. Production revised CE609 hashes:
Pelican `31505afb15da14ff32af694afecc28362ff911bd6df6b79778195493c6c3ebab`;
Spirit `2d6b31b57f43a33a244884a0e1dbfd702b1df9ae26e24f3358e03d989df0b176`.
Spark records QA28356/run-tRm24j as closed with its root absent. Those caches and
saved browser build inputs were disposable; no retained final export path is
identified in that checkpoint. This does not establish a delivered runtime candidate. Spark next: make the reviewed final cache plus its exact
mission/controller source and build inputs available through the existing native
export/handoff, with those hashes or a clearly identified newer reviewed revision.
Forerunner must load that delivery; it must not recreate Spark's editor, rebuild
Spark or substitute its regression fixture for the complete mission.

Squad guidance reuses native unit-targeted nav points, not team markers (two
squads may share a faction). For example, after checking the query is nonempty:
`(activate_nav_point_flag default (unit (list_get (forerunner_squad_01_players) 0)) sq_artifact 1)`.
Apply this to each returned member, at most six; remove the matching flag/object
marker at the objective transition and durable-return callback. Requery after a
body changes. Builds exposing `hud.scripted_nav_64.v1` share 64 slots across
all native markers on a viewer. For older builds budget four per viewer.
Use a stable scenario cutscene flag for a shared location objective. A marker
on a collectible weapon follows that object and may disappear when another squad
collects it; a location flag survives that pickup. Movable aircraft and other
live targets may still use native object markers.

`hud_nav_points.c::hud_unit_activate_nav_point_with_flag/object` and their native
deactivation functions own local presentation; `network_coop.c::network_coop_note_nav_point`
retains/relays the existing events. The current cache accommodates the configured
player and native team budgets instead of the previous 16 bindings. Existing
`host_send_hud_state` replays at most eight bindings per tick, retaining its cursor
when the shared event queue is busy. Packets, protocol 44/45 compatibility,
the original four save slots and ordinary script execution are unchanged. These
markers are presentation targeting, not secret mission data or scoped audio/
cinematics. Earlier query-capable builds still have the 16-binding cache; the
current runtime checkpoint is required for larger authored marker sets.
`source/objects/object_deleted_procs.c` now calls
`network_coop_nav_point_object_deleted` for exact native viewer/target deletion.
This retires dead bindings without discarding flags or a new salted handle;
`coop_remove_nav_point` preserves bounded replay across compaction. Scripts must
still requery changed bodies and reactivate markers on recreated targets.
`send_nav_point` / `client_apply_nav_point` reuse existing optional event name/
definition fields and `object_find` for named scenery/devices, whose local
handles can differ. Unavailable targets wait for existing host replay; native
deactivation/deletion clears local bindings. Earlier receivers retain their
previous behavior; protocol compatibility does not supply this repair.
Forty focused checks and Windows64 compilation pass. Final-source two-account
native replacement/remote-marker evidence is
`build/native-delta-nav-named/result.json`; deletion/reconnect/requery evidence
and its explicitly retained pre-ready item-comparison failure are in
`build/native-delta-nav-lifetime/result.json`. Native same-tick ordering, full
mission composition and other-platform acceptance are not claimed.
Normal in-process campaign checkpoints now retain the last successfully saved
guidance in existing runtime checkpoint metadata. `network_coop_reverted` restores
it after roster repair; both inherited checkpoint hooks use
`client_clear_nav_points` before replay. Failed saves/new maps do not inherit a
discarded timeline. Native two-account save/change/revert evidence is
`build/native-delta-nav-checkpoint-fixed/result.json`. No save/packet format or
authoring interface changes. This does not make saved-world gear bankable;
Extraction's existing suspension after world restoration remains mandatory.
Windows64 compiles; the existing marker harness covers 24 independent unit
bindings and bounded full-cache replay under congestion. Two authenticated native
clients show separate objective-stage markers in
`build/native-delta-squad-guidance-flag/result.json` (inspected host/client PNGs).
The preceding object's-pickup failure and accepted banking/redeployment evidence
are retained in `build/native-delta-squad-guidance/result.json`. This is not
full Black Echo, six independent clients, scoped audio/cinematics or another
platform's acceptance. Spark next: emit per-member calls through its existing
HSC authoring path, using a stable flag for a shared location objective and
deactivating the old marker when that squad advances.

For campaign checkpoints and insertions, Spark supplies native HaloScript save
and cinematic commands together with the scenario's appropriate animation graphs,
vehicle seats, recordings and trigger volumes. The co-op host owns save, revert
and campaign restart. Joined players follow the existing native restore or lobby
transition. Forerunner's patched campaign pause menu hides the host-only actions
on the guest. Use the existing HSC and tag workflow for those operations. The
separate Extraction and Firefight outcomes retain their own mode rules.

A candidate needs the native Use control `extraction_deploy`, the
`extraction_return` hub volume, and a field route. The shared route uses
`extraction_activate` and `extraction_zone`. Controls must be powered, usable,
reachable and have `triggers_when = 0`. `extraction.c::extraction_control_touched` rechecks native power,
usability and one-use locks on the host before reserving gear or activating.
Accepted deployment and activation continue through
`device_controls.c::control_touched` / `control_toggle`, so HaloScript can observe
their authored device-group transition and native effects. Refused actions and
stash management do not toggle the controls. A deployment signal means its native
loadout grant succeeded; an activation signal starts the cancellable countdown,
not a completed escape or banked reward. Keep rearming/toggle behavior in the
authored control groups/scripts. Source and focused native-function checks cover
this handoff; acceptance on Spark's authored map remains unverified.
An optional native `(script dormant forerunner_extraction_complete ...)` returning
`void` now receives a one-shot wake after every living, owned survivor is back in
the return volume and has finished durable gear settlement. Pending native death,
incapacitation, field players and incomplete banking prevent notification. This
reuses `extraction.c::extraction_players_returned` and `hs_wake_by_name`; disabled
scripts remain disabled. It is not a reward writer, repeatable event, per-squad
quest API or proof that authored objectives were completed. Spark must keep the
activation control unpowered/unusable until its objective conditions permit
escape. Its dormant wrapper may then call its own `gs_complete_7`. No hardcoded
Spark objective index, arbitrary console call, new packet or save format is used.
Source and bounded native fixture callback/banking checks pass; complete
Spark-authored operation acceptance remains UNVERIFIED.
Put the deploy control inside the safe hub's return volume, outside
the activation zone, and the extraction control inside the activation zone.
Put every native player starting location selectable by this solo map inside
the safe hub's return volume and outside the activation zone. Supply the normal
native starting-equipment profiles; Forerunner does not invent a replacement
loadout or inject missing tags. `players.c::players_respawn_at_start` shares
native player creation/equipment with checkpoint respawn but skips checkpoint
and teammate relocation. `players.c::players_respawn_network_coop` uses those hub
starts for individual deaths. The first-life late-join path now also retains those
starts and skips campaign teammate relocation, leaving live field players alone.
An admitted hub does not need room beside a field teammate to admit a new player;
the level-opening/cinematic holds still apply.
`extraction.c::extraction_respawn_after_loss`, called from
`main.c::main_lost_map_private`, settles failed deployed reservations and
uses that path after a real team wipe, without world/save rewind.
Allocation failure retries through the existing native loss timer. Scripted
failure with live players retains campaign handling. Finite Firefight keeps
its existing death owner; combined finite-director outcomes remain unfinished.
The owned two-account native fixture verifies hub placement on live reconnect;
Spark's actual map, other platforms and broader Extraction acceptance remain open.
Spark must supply and
eventually validate its native starts, collision clearance and equipment.

For Extraction store acceptance, supply one private compiled map and its mode
receipt, with one powered touched-by-player terminal in each faction's safe
hub, a drop zone and clear payload placement per participating faction, the
exact native vehicle, weapon and equipment paths, and a reusable HaloScript
aircraft route. Include a compiled readback of the zone, placement, approach and
departure and the script/device names used to request and acknowledge delivery.
The handoff must identify successful arrival separately from abort so Forerunner
can verify fulfillment before charging the player's wallet. The installed
MegaWorld cache already has a stock Warthog, rocket launcher and overshield.
It lacks the store delivery route. The installed Be Native cache lacks these
three native payload definitions. Keep existing deployment and evacuation
aircraft bindings independent of the supply routes. Forerunner owns the
player-facing terminal. A single Use opens the same hub console for stash,
loadout, squad selection, deployment, reports and supply orders. The store should
show Buy, Sell, quantity where applicable, prices, balance, confirmation and
delivery status. Keep existing gear ownership and deployment checks. Field
evacuation controls stay at the pickup site. Existing maps can keep their
legacy controls and required script bindings.

Spark's compiled dde3710e / 47d65936 supply-aircraft pair passed the three
catalog payloads across both faction cargo BSPs and a cancellation before
release in private LAN. It uses native pilots, script dispatch, delivery and
abort signals and the host wallet. Reuse those verified bindings for related
candidates.
[Supply evidence](TEST_EVIDENCE.md#extraction-supply-store-on-the-megaworld-aircraft-handoff).

Native use begins a run or a cancellable ten-second signal activation. Leaving
cancels it; death/replaced player handles, a different local saved profile or
any checkpoint/disk/core restore invalidate the run. The restore callback also
disables banking until a fresh map, even when native load paths preserve the
clock: restored objects must not recover already banked gear. After activation the
same live player must physically reach the return
volume outside the activation zone. Keep a real bidirectional player/vehicle
route and native safe-hub geometry; the engine adds no teleport or map switch.
Arrival must successfully capture actually owned native equipment before a
return can complete; failure leaves it pending without publishing a result.
A valid return persists escape escrow before consuming the exact native weapons
and grenades, banks it once, and shows a post-run summary. Use the deploy control
again to reserve a compatible native-cache loadout before restoring its original
ammo/battery quantities. Native
personal debrief is optional: author a unique touched-by-player control named
`extraction_debrief` in the safe hub, with usable native approach/aim geometry for
each supported biped. Keep its power/position groups separate from transport
outputs and its object distinct from the other Extraction controls. Ordinary
Use pages through the owner's completed-run summary, recovered/lost loadout and
native personal kills/deaths. The first summary appears after durable settlement,
on foot at the hub and outside cinematics. Pending writes never claim recovery;
reading a report neither grants nor consumes equipment. Detailed run pages last
for the session; restart fallback shows only the persisted outcome/current stash,
without inventing previous-run item history. Maps omitting the control retain
their existing notices. Older runtimes do not implement this optional name.
Faction-specific debrief controls use the same automatic personal
result as the shared debrief, after the owner settles and returns on
foot to their own hub. Regional maps using only the gear bank offer
a private one-time prompt to view the existing Report action. A LAN
session stash is still identified as temporary at settlement. The
report uses the same native bank and requires no new marker or tag.
[Post-run evidence](TEST_EVIDENCE.md#extraction-post-run-report-and-ground-redeployment).
The same terminal now appends per-owner stash pages, also after restart, covering
all stored items rather than only currently compatible loadout choices. Native
Use advances pages; crouch-use on a displayed item requests its explicit discard,
then a separate crouch-use after one second confirms within ten seconds. Ordinary
Use cancels the uncommitted preview. Deletion requires the same owned idle record,
generation and living native body on foot in the hub; active runs/reservations
remain protected. A stale page requires review again. Unavailable weapons can be
deliberately removed from owned storage without becoming deployable or imported.
`gear.c::gear_item_available` is the shared read-only compatibility predicate;
`gear_discard` retains its locked atomic owner/ID/generation transaction. Pending
published deletion retries finish that exact write. No save/protocol/schema or
new Spark operation/marker. Two authenticated native clients verify separate
stash rendering, one confirmed unavailable-item deletion and unchanged other-owner
gear; fresh processes reopen zero/two stored weapons without item resurrection.
Exact binary/cache, capture-step failure and scoped verification are in the
current master checkpoint. Other platforms and full mission acceptance remain open.
Source: `extraction.c::{extraction_bind,extraction_control_touched,
extraction_report_stage,extraction_debrief,extraction_update_run}`. No new save,
network packet, launcher, asset format or discovery operation.
Windows64 compilation, 12 connected report cases, three defect controls and
49 transport regressions pass. `build/native-delta-debrief-complete` verifies two
real bound owners reading native recovery/loss pages, unchanged gear while
reading, same-item redeployment and one casualty without altering the other
stash. Player/item comparisons pass (275 seconds/279 snapshots). The discovered
plasma battery/placeholder-magazine display correction is compiled/automated;
its final visual recheck, full aircraft loop and platform parity remain open.

Native
campaign `game_won` calls do not leave an admitted Extraction map:
`extraction.c::extraction_owns_map` gates both `main.c::main_won_map` and its
deferred transition. This includes wins scheduled by first-tick scripts before
control binding. Unrelated HaloScript updates remain enabled; missing/invalid
bindings and ordinary campaign maps retain native completion. This is
not complete gameplay acceptance: rarity/upgrades, armor/equipment, full hub UI
and native multiplayer Extraction validation remain unfinished. There is no new
discovery capability. Spark must not
advertise playable Extraction from these bindings alone. Retain native AI,
collision, encounter and equipment source; the engine does not import authoring
JSON or run a second Firefight director for native scripted encounters.

Spark source inspected read-only at clean local master
`73c1041439a92ae623a70081ba158cb366bf82f6`: `megaworld.rs` identifies regions as
`<cache_sha256>:<bsp_index>` and retains source bounds, translation and yaw;
`MEGAWORLD_SEAM_ROUTES_20261108.md` uses the existing assembly/native compiler
for tunnel, vehicle and ridge routes. Preserve those identities and transforms;
do not define another editor/layout format. The first handoff needs two owned
regions in one connected compiled scenario, source/compiled collision and portal
identities, a continuous common coordinate frame and independently usable
forward/reverse player and Warthog routes. Include their real materials, native
dependencies and explicit region-to-source mapping, without reducing source
geometry or substituting teleports. No proprietary map data is to be distributed.

Forerunner's current `scenario_switch_structure_bsp` unloads the old BSP and
reconnects global collision, objects, AI, renderer and audio state. The existing
loader can restore the source BSP after a refused destination load. Players'
`players_reconnect_to_structure_bsp` now discards a pending switch whose index is
invalid or whose destination differs from the actually loaded BSP: that recovery
must not eject or relocate passengers. Player clusters are still invalidated;
matching successful classic transitions keep their gather behavior. Real-source
loader/player harness coverage and Windows64 compilation pass; native failed-load
passenger preservation, complete world/AI rollback and multi-region gameplay
remain unverified. No authoring format or discovery capability changed. It is not
multi-region streaming or simultaneous residency. OpenCE main inspected at
`1519c65facbb068e44b956da2769198a83a17847` is already inherited; community
multi-BSP reports do not prove a newer implementation here. Two joined regions
within current limits are the first native traversal candidate, not proof of
19-region capacity. Concurrent residency, bounded resource loading/unloading,
cross-region authority/replication, persistent world state and portal-aware
render/audio contexts remain engine requirements. Keep all limits and original
installations intact; no stock Xbox support or seamless BSP switching is claimed.

The loader now refuses an invalid destination reference before disconnecting
the current region. It clears the pending gather while preserving the live BSP,
objects and cluster activation. Twenty-five focused checks passed. A private
Windows x64 stock B40 run switched 0 to 1 to 0 through the native console at
ticks 0, 15 and 30 and exited cleanly. Executable SHA-256 `7f24bdd8e46d1650fb5dc239deab147267a1494b87bf82ba0641d25a83bdfca6`.
Control map SHA-256 `0a7b26d6d828e7b773d36d9d5c798b9bf4b143332301a0c0e7a3d685782eab48`.

A newer accepted host snapshot now cancels an obsolete queued client switch
when the called-for BSP is already loaded. The message format and checkpoint
ordering are unchanged. Thirty-five focused checks passed. Two Windows x64
loopback processes using OpenCE protocol followed the same B40 console round
trip at ticks 0, 15 and 30 and exited cleanly. Executable SHA-256 `8b7f4b0432d0f706d9fd7ae6410a5ce78e1835a120053f68995763fdfb9edd85`.
The map hash is the B40 control above. The test switched during the opening
cinematic and logged a flying diagnostic. Physical connected-region traversal
remains unverified.

For a continuous co-op crossing, Spark can leave the native switch's
cutscene flag unset and place its trigger in the shared collision overlap.
Already-arrived infantry and vehicle roots must be inside that trigger and
classified in the destination BSP. Forerunner keeps their positions, seats
and gear. A vehicle root also provides the gather anchor when its occupied
seat straddles the seam. Explicit gather markers and stranded recovery keep
their existing behavior. Windows x64 compiled and 41 focused checks passed.
Physical testing still requires the connected native map.

Continuous co-op admission also tests the vehicle root. This aligns the host
switch, dedicated-server vote and client waiting hint with reconnect. The
focused suite checks root-inside/seat-outside, the inverse, infantry, local
play and marked transitions. Windows x64 compiled and 43 checks passed.
The stock B40 fallback loaded BSP 2 on both peers but the camera-based setup
left both players at the opening coordinates. No physical crossing was run.
The B40 hash is recorded above. The tested executable SHA-256 was
`4fd0fa96437af30380c2a2f12e0487a7a947ac43e639533967969aaaf0d1db67`.

An unmarked crossing now also rejects a stranded vehicle as a gather
anchor when its passenger seat overlaps the destination. A focused
regression first reproduced that bug, then passed along with 43 existing
checks. Arrived riders keep their seats and gear while stranded players
recover beside a valid destination root.

On unchanged stock D40 (`7c6dccc9f928f4a44db992c4d6f5fa6191e9cfd331bb0d0b631540f0fc9bc796`),
the native co-op skip vote admitted both players. Setup placed the host
at authored flag `s2`. Physical input then walked x=-24.651 to -31.326
and back to -24.726 at y≈21.4. BSP 1→0→1 switched on host ticks 204/372
and guest ticks 207/378. Both peers retained the crossing player's body
handle and weapon tags, and the host's ammo stayed unchanged. The guest
observed zero rounds for the host's stowed secondary. Both processes
exited normally and staged assets were disposed. Windows x64 executable
SHA-256 `3f9c74bd55f89fe76b8adc2af2aced5b2df829551746b14762446cb50623c1a5`.
This verifies one host walking through the stock passage with a connected
guest. Stock vehicle traversal is covered below. Independent regions and
Timberland–Sidewinder remain open.

D40's stowed tag 734 is the plasma rifle. Its native magazine has zero
initial, maximum reserve and loaded capacity. The previous 100/0 display
compared an unused counter. Shared gear now banks native battery charge and
ignores the placeholder when reissuing older records or granting authored
faction equipment. Real magazines still enforce their authored capacity.
The focused Extraction harness reproduced the failure and then passed
85 checks, including reopen, reissue and rebank with the original charge.

Windows x64 SHA-256 `8a75fda064117a81a61bb194ee72745fbefdf9a32bd2d32e11b20c97365217a6` built successfully.
The local Spirit smoke used a disposable CE609 fixture SHA-256
`28edb09683dc5d6b31d575f051e9295b040b3a636b682206d6b7e26face631b6`, with the Covenant plasma starter’s
unused reserve changed to 100. Native profile creation, map launch and
Covenant selection passed. Aiming at the deploy control's live bounds
(center 49.624, -87.469, 0.714, radius .350) offered use at tick 791.
Keyboard E started deployment and the player held plasma pistol 243:0
at tick 840. This verifies a native starter grant. Banking and reissuing
an older battery stash remain covered by the focused harness. The process
exited zero, protected map and bank hashes held, and staging was removed.

Stock A30 vehicle staging used the same executable and unmodified map
`4875fa105e6c517589a796cfdcc7fcaa07e98df13d14e601bfc9eb1eab7e30b5`.
Both native peers kept the same Warthog `e62a00ed` and distinct driver
and passenger seats after setup at (-338.003, 20.501, 37.0) in BSP 1.
The alignment check withheld throttle because the seated driver's aim
stayed at -142 degrees after the scripted forward-facing setup.

HaloScript object_set_facing now uses the native player-input frame for seated
local players. Third-person seats retain world heading. First-person seats
invert the same vehicle-up rotation that native input applies. Windows x64
executable SHA-256 `73a9af5f05626bd4a2848face3cdff134b450b40c6b8dcb36e3ea1f33c903644` on the same stock A30 map
put the driver camera behind the 0-degree approach. Ordinary throttle moved
both seated players from (-338.008, 20.503, 37.001) along the upper approach
and both peers showed the driver at 0 degrees. The Warthog turned south to
about (-331.37, 15.60, 35.35) and stayed in BSP 1. Aligning the Warthog
during setup kept the intended
heading and reached (-325.559, 15.319, 35.353), still outside the authored
BSP 1 to 0 volume whose minimum y is 18.442. Both peers kept their seats,
exited cleanly, and the unmodified map and executable hashes held.

The stock named light bridge is at (-189.350, -5.000, 30.162), well east
of the seam. Cache readback identified a flat lower route near y=14. With the
same pinned A30 cache and Windows x64 executable above, two Forerunner peers
on OpenCE protocol used scripted staging at (-338.005, 14.002, 35.354).
Normal throttle and mouse steering then drove through both authored switch
volumes, with no further position changes by script. Host BSP 1→0→1 was
observed at ticks 1026 and 2007, and client at 1029 and 2010. Both kept
Warthog e62a00ed with driver seat 0 and passenger seat 1. Both players retained
weapon/ammo readings 47f:180 and 731:76. The host stopped at
(-341.400, 18.489, 35.537). Both processes exited zero, the pinned hashes
held, and staging was removed. Timberland–Sidewinder remains open.

On the same stock A30 cache, Windows x64 SHA-256
`b84fab8268b13adfdf7425d36a06cb49041426b1dfb5101bb20bba96a490fdcb`
verified guest driving on OpenCE protocol. Two local network
processes staged the Warthog at (-338.000, 14.000, 35.309). Once the staging
flag was restored, ordinary guest throttle and mouse steering drove across
the native BSP 1 to 0 switch with the listen host riding as passenger.
At tick 930 both peers reported BSP 0, Warthog `e62a00ed`, guest seat 0
and host seat 1. Their positions were within .014 world units. Both
retained those seats and agreed at (-315.860, 22.225, 35.843) at tick 1200.
The car traveled farther north after crossing. It did not reach the test's
eastward stopping target. Both processes exited zero, the pinned inputs
held, and disposable staging was removed. Guest-driven return and the
authored Timberland–Sidewinder route remain open.

### Authored Timberland–Sidewinder road traversal

Spark's `fabf859` authoring recipe regenerated the three-route CE609 map and
its native Warthog trial. Parent cache SHA-256
`81e3c047987c5d5a5752ff63805a29e9734079a22502f1373496f15926d8c664`.
The trial preserves its single resident BSP byte-for-byte and independently
verified 68 native starts. Its separately pinned SHA-256 is
`ce043863cd80e26ce0b95f5449a33d80c6e796909f90ce1ae668bae817a993c2`.
The test input is retained privately at
`build/native-megaworld-inputs/gsmegaroad.map`. Windows x64 executable SHA-256
`e82a58dbddb0f65ae603961c81090e01ab46052e55f614eb29b9298905723b9c`.

Two local OpenCE network peers launched from the authored trial starts. The
guest walked the road from Timberland (37.472, 34.431, -21.293) to Sidewinder
(73.280, 34.505, -21.075) and back (37.103, 34.394, -21.305). The listen
host's matching samples were within .075 world units. In the vehicle trial
the guest used the native seat interaction to enter Warthog `e26f0000` as
driver. Normal throttle drove from (38.134, 33.599, -20.753) to
(72.341, 33.993, -20.723) and reverse returned to (38.047, 34.507, -20.838).
Both peers matched the driver, vehicle and seat at the crossing samples
and agreed on the final occupied position at tick 2910. Both processes
exited normally and all input hashes held.

A second two-peer session on the same executable and cache verified both
side routes at the same time. The listen host walked the ridge from
Timberland to Sidewinder and back, reaching the raised plateau near
z -19.108 in both directions. The guest walked from Sidewinder through the
cave to Timberland and back, following both interior corners near y 47.449
at z -21.075. Both peers recorded all 15 ridge and 11 cave waypoints. The
worst position deltas were .094 and .076 world units, respectively. Both
processes exited normally, inputs held their hashes, and staging was removed.

The Warthog tests used opposing Slayer teams and only the driver rode.
Teammate passengers, AI and objectives across regions, and the complete
19-region world remain open.

### Three-region Blood Gulch connector

Spark's reviewed CE609 extension at `099a63e` adds Blood Gulch while
preserving the Timberland–Sidewinder routes. The exact cache SHA-256 was
`4733768fb91989cc5db1edb96dfc49091946da0198de3e51c92fa2617b33a286`.
Windows x64 executable SHA-256
`6929b8d3ffb7bf80f713b6094bcdf25989bdb9fe8f50aa4d5fca210579af2226`.

The debug camera placement command now selects the same first local player
as the camera loader. In the previous native attempt the host was slot 1
and the guest was slot 0, so placement changed neither player's position.
With the fix, one local placement staged the host at each approach while
the guest retained the original spawn. Ordinary keyboard movement then
took the host from (167.292, 27.139, -17.975) to
(278.507, 27.142, -18.543), and in a separate session from
(278.229, 27.141, -18.172) to (164.587, 27.140, -18.369). Both peers
matched 50 outbound and 51 return samples with maximum position deltas
of .0290 and .0381 world units. The guest stayed at its spawn while the
host traversed. Both clients exited zero in both sessions. The protected
handoff, staged caches and executable kept their hashes.

This establishes two-way infantry traversal of the new connector on one
resident BSP. Vehicle traversal, AI, objectives and the four-region
candidate remain open.

### Four-region Battle Creek connector

Spark `90c784a` adds Battle Creek to the same resident BSP. The exact CE609
cache SHA-256 `f66931cdd82bb15655868a39d3b1a5682d8baa088f1da01bd3efafd47a280251`
ran on Windows x64 executable
`6929b8d3ffb7bf80f713b6094bcdf25989bdb9fe8f50aa4d5fca210579af2226`.
After one native placement at the approach, ordinary keyboard movement
took the host from (370.834, -33.779, -17.912) to Battle Creek
(460.093, -33.778, -18.274), then back to (369.064, -33.670, -18.250)
in the same session. Both clients matched 86 traversal samples with a
maximum position difference of .059 world units. While the host crossed,
the guest moved independently by 4.5 units near (60.500, 34.124, -21.075).
Both processes exited zero. The 2.2-unit-wide Battle Creek connector has
infantry evidence. Its vehicle clearance, persistent AI and objectives
remain open.

The vehicle-ready Timberland–Sidewinder cache was also used to check
a shared Warthog in Team Slayer. Native team change refused the host as
the last player on its team. The stock seat check admitted the guest only.
Both clients agreed on the guest's occupied position and exited zero.

A later private three-client Team Slayer trial used that same road cache
and Windows x64 `6f3129053c03d645d8b79b9efe4ac1dda5c65ca07aabff02441d62659b51074e`.
Two separate clients on team 1 occupied Warthog `e2710002` in driver seat 0
and passenger seat 1. The inherited seat diagnostic staged both riders at
the Sidewinder entrance (68.099, 36.049, -20.689). Normal throttle and
mouse steering then drove to Timberland (38.525, 36.455, -20.807) at
tick 630 and reversed to Sidewinder (72.761, 35.278, -20.725) at tick 1050.
All three clients, including the opposing player, observed the same Warthog
handle and both seats at both crossings. All exited zero and the pinned cache
held its hash. Physical boarding and a shared guest-driven crossing remain open.

### Five-region Rat Race connector and cross-runtime traversal

Spark's reviewed CE609 cache SHA-256
`b88e52011c8cd513b5f5f9741a0fa49f67e8bf8c9b6940ebd3c26adb278d4bfe`
was hosted by Forerunner Windows x64 SHA-256
`87606ab108d796632914925d6e22d25f2c7ffbe4aeca0fef3df3f31732270d51`.
The Chupathingy guest used SHA-256
`c16096a841422b2597a3c5f26d8b16be7dd6a2914f678c7ea4b36e31ec3a3050`.
On private OpenCE 44, one debug placement staged the host at the approach.
Normal mouse and keyboard input took the host through the tunnel from
(-17.568, 65.034, -17.752) to Rat Race (-62.831, 143.432, -17.752)
and back to Timberland (-16.071, 62.437, -17.752) in the same session.
The peers matched 42 samples in each direction. Maximum differences were
.1245 outbound and .0458 returning. Both exited zero and the exact map
and executables held their hashes. This verifies infantry traversal on a
single resident BSP with the legacy guest. Vehicle clearance, AI and
further regions remain open.

### Six-region Wizard traversal with a guest in Timberland

Spark revision `68392cd` adds Wizard to the same resident BSP. Exact CE609
map SHA-256 `ee2c7b1fc264cdba0f55233ff0b77dffd5455dfdbd079034e3caa489cd982995`.
Forerunner Windows x64 SHA-256
`cb1063473de096a952c83f32fa946efb08d0e70ab2678af8ece0d91e957d6f4b`
hosted private OpenCE 44 with Chupathingy Windows x64 SHA-256
`c16096a841422b2597a3c5f26d8b16be7dd6a2914f678c7ea4b36e31ec3a3050`.
One debug placement staged the host at the approach. Normal input walked
from (-39.828, -58.680, -12.437) to Wizard (-82.796, -133.306, -12.437)
at tick 1290 and back to Timberland (-38.073, -56.251, -12.672) at tick 2550.
The guest independently moved 6.75 units in Timberland and stayed there
through the host's crossing. The peers matched 40 position samples in each
direction. Maximum differences were .0278 outbound and .0386 returning.
Both runtimes exited zero, the map and binaries retained their hashes, and
the disposable staging was removed. The run covers native infantry and
simultaneous player locations on one resident BSP. Wizard vehicle routes, AI,
objectives and independent play across multiple active BSPs remain open.

### Seven-region Wizard–Longest round trip and reverse hosting

The exact Spark CE609 cache SHA-256
`1d05ce00c146f6f7a7d7ba0cb0bbe714ba86eda792455ca9d04884f925f08705`
ran on a Forerunner Windows x64 host SHA-256
`374fdf0073a9ec65f43d2279c6606ade9bfd3e0929a923aefc4f3bb0dbee2c60`
with Chupathingy guest `c16096a8` at private OpenCE 44. One debug placement
staged the host inside the Wizard approach. Native keyboard and mouse
input then took the host from (-98.565, -130.385, -12.437) to Longest
(-171.694, -130.385, -12.437) at tick 1080 and back to Wizard
(-95.857, -130.024, -12.437) at tick 2160. The guest moved 6.64 world
units independently in Timberland. Across 33 outbound and 34 return
samples the maximum peer position differences were 0.119 and 0.1231.
Both runtimes exited zero, the map and binaries retained their hashes,
and disposable data was removed.

A separate private session reversed the host and guest using the same map
and executables. Both players spawned and moved under native input, with
maximum peer position difference 0.075 across five matched ticks per player.
This verifies reverse hosting and movement in Timberland. The round trip
verifies the Longest infantry route on one resident BSP. Vehicle traversal,
regional AI and objectives, and simultaneous play across native BSPs remain open.

### Eight-region Rat Race–Chill Out round trip

Spark's CE609 cache SHA-256
`d2f2b2e6c0da30120d323d86efb459182d783d547b3084f2386456a0fb12bac3`
ran on Forerunner Windows x64
`6f3129053c03d645d8b79b9efe4ac1dda5c65ca07aabff02441d62659b51074e`
with Chupathingy guest `c16096a8`, using private OpenCE 44. One debug
placement staged the host in the approach. Normal input walked from
(-72.714, 168.469, -14.731) to Chill Out (-111.225, 235.179, -14.731)
at tick 1170 and back to Rat Race (-71.215, 165.872, -14.731) at tick 2310.
The guest moved independently by 6.75 units in Timberland. The peers
matched 36 position samples each way with maximum deltas of 0.1165 and
0.1223 world units. Both exited zero and the tested map and executables
retained their hashes. This proves infantry traversal on one resident BSP.

### Nine-region MegaWorld cache targets

Spark's nine-region CE609 export uses 16.92 of 23 MiB for tag and BSP data.
Keep CE609 as the default. The optional Forerunner target uses the existing
MCC13 format and 64 MiB tag window. Build the same authored scenario with
Invader's `-g gbx-custom` for the legacy target or `-g mcc-cea -T 64M`
for the expanded target. Keep each target's native resource banks and
package identity. Report actual tag data, largest resident BSP, remaining tag
headroom and raw resource bytes separately. [Invader compiler options](https://github.com/SnowyMouse/invader/blob/696830ff80af227e84e7237c2ef26eb2301ed110/src/build/build.cpp#L1574)

Spark can match the cache header version to each selected runtime's
`map_targets`. For expanded builds require the advertised
`maps.mcc13_tag_space_64m.v1` feature, or specific verified support recorded
for an upstream runtime without Spark discovery. Treat unknown runtimes as
unverified. Forerunner opens the result through its existing MCC catalog and
package path, including existing multiplayer package checks. The private
`game.start_map` entry remains CE609-only. Spark already exports both targets and reports their compiled budgets.
Its existing compatibility display still needs to consume the selected
Forerunner executable's discovery metadata.

OpenCE retains its linked CE609 arena and refuses maps requiring OpenSauce
memory upgrades. OpenSauce declares those upgrades in its Yelo header.
Chimera's CE map caching and Large Address Aware check retain the CE tag base.
Forerunner reuses the inherited Chupathingy MCC loader with its independent
window at `0x50000000` for this cache, clear of the legacy CE window and
conversion scratch. [OpenCE loader](https://github.com/wxm0394/OpenCE/blob/main/docs/custom_edition_caches.md) · [OpenSauce header](https://github.com/HaloMods/OpenSauce/blob/40c7715a82a3b438d5e04f4f5e5a9edeb59e2618/OpenSauce/shared/Include/YeloLib/Halo1/cache/cache_files_structures_yelo.hpp#L59-L71) · [Chimera loader](https://github.com/SnowyMouse/chimera/blob/e0b13af4d02a6b8b36191e585e7885cd6a2ef878/src/chimera/map_loading/map_loading.cpp#L203-L228) · [Chupathingy loader](https://github.com/ChupathingyCE/chupathingyce/blob/fa752834f2528e6b9021812d1dcf4a7aa08ad00f/port/linux/game/mcc_cache.c)

Invader's nine-region MCC13 build used 11.58 MiB of tag and BSP data.
A disposable pressure fixture retained the same geometry and added valid
native Unicode tag data. Its SHA-256 was
`078bc6c779f9dfcb8ac415f4e32e879689c3c2032ab2288992465e85e3f1b86d`.
Invader and independent readback verified CRC `784bc2cf`, 24.05 MiB of tag
data, 4.99 MiB of resident BSP data, and 29.04 MiB combined. Both Forerunner
Windows x64 peers, executable SHA-256
`4a4474d5a5361f2f5f12e38984eaa97d0369e6ada451340f238c4e5fad50a23d`,
matched the cache identity on private OpenCE 43 and loaded 25,647,424 runtime
tag bytes. Both independently moved 4.124 world units. Four matched samples
per player differed by at most 0.075 units, and both processes exited zero.

The first native load exposed insufficient space in the inherited MCC
checkpoint tail for 256 script stacks at 4 KiB. MCC now retains 4 KiB when
it fits and falls back to 3,456 bytes each when it needs room. The session
retains 256 threads, the existing checkpoint slots, and the same native
bounds checks. CE state and on-wire layout are unchanged. A focused test
covered capture, restore, overflow rejection and cleanup. Native proof is
Windows x64 on one resident BSP. Independent active BSPs, regional AI,
vehicles and objectives require separate gameplay acceptance.

### Nine-region CE609 and guest-driven traversal

The original nine-region cache `548e3c1c99b2032e7fbd72204b900139cee829d94bbe1e9978e0f343240a4c1c`
ran on the same Windows x64 Forerunner binary above with Chupathingy guest
`c16096a841422b2597a3c5f26d8b16be7dd6a2914f678c7ea4b36e31ec3a3050`
at private OpenCE 44. After one debug placement at the Beaver Creek approach,
normal input took the host to Prisoner at (569.760, -34.512, -18.326) and
back to Beaver Creek at (487.542, -34.512, -18.206). The guest moved 6.75
units independently in Timberland. Outbound and return position differences
were at most 0.044 and 0.032 units across 36 and 37 samples. Both peers
exited zero and the pinned cache was unchanged.

On the preserved Timberland–Sidewinder road CE609 cache
`ce043863cd80e26ce0b95f5449a33d80c6e796909f90ce1ae668bae817a993c2`
with Forerunner Windows x64 `6f312905`, a guest driver and host passenger
physically boarded the same Warthog using E in a private three-process
session. The guest drove from the authored Sidewinder approach (x=68.100)
to Timberland (x=37.218) and back to x=68.628 in Sidewinder. Seat and vehicle
identity persisted, and the passenger and observer agreed within 0.082 world
units. The run ended before the harness's farther x=70 destination.

### Danger Canyon and safe MCC region loading

Spark's separate nine-region CE609 branch
`7d2039da75783b138b9b796cf1adf84535f98d572a6eac49cb28ea1d72960445`
adds Danger Canyon to the Chill Out branch. Windows x64 Forerunner
`3b8aef6c2dd37168f04f5f680ba8c762d17aefea4dc83a1db708ae0c7f4ab26d`
and Chupathingy `c16096a8` verified both directions in separate private
OpenCE 44 sessions. After staging at each tunnel approach, native input
reached Danger Canyon (-151.361, 320.591, -17.122) and Chill Out
(-108.813, 246.899, -17.113). On the return leg, 39 matched ticks
differed by at most 0.0492 world units. The Chupathingy guest also moved
independently in Timberland during the outbound run. This branch and the
Prisoner branch remain separate, each with one resident BSP.

MCC now checks a destination's geometry header and native visibility budget
before disconnecting the current BSP. Focused regressions cover oversized
cluster counts, incomplete visibility, short reads and out-of-range report
offsets. The checks leave active players, vehicles, equipment, and visibility
state intact. On the same Windows binary, two native peers loaded the
full-audio MCC13 cache `126491917a68c50e14a9465a8b066c40f56a9cd3eb933b66f5ee188f36ebedb1`
and synchronized regular movement within 0.0765 world units under private
OpenCE 43. This exercises valid native loading. Separate active native BSPs
and a live transition into a deliberately invalid second BSP remain unverified.

### Combined ten-region CE609 and MCC lobby admission

Spark revision `3dfc79e` supplied the combined Prisoner and Danger Canyon
CE609 map `34776aa34e9ee7c0dd280ae4af3431e249739bd8fef903359bb73c98debc3c62`.
On Windows x64 Forerunner `3b8aef6c2dd37168f04f5f680ba8c762d17aefea4dc83a1db708ae0c7f4ab26d`
with Chupathingy `c16096a8` over private OpenCE 44, the host walked from
Chill Out to Danger Canyon (-151.361, 320.592, -17.122) at host tick 1230
and back to Chill Out (-109.706, 248.444, -17.113) at tick 2490 in the same
session. One debug placement staged the host at the start. The guest moved
6.675 units independently in Timberland and saw both ends of the crossing.
Both games exited zero. The runner's final synchronization check missed its
sample minimum because the clocks sampled different ticks. Four matched
outbound ticks differed by at most 0.0264 units. This proves the route
round trip on one BSP and leaves full tick-matched verification open.

Both synchronous and asynchronous MCC admission now share the native
initial BSP geometry budget check. On Windows x64
`590fb19d2ba9062a18d7ba28c1954f6109f13f1f2825c4deb3ef0966287d4b2b`,
two Forerunner peers admitted Spark's nine-region MCC13
`04940e2873e3b707c69fa9bcdb3e7e129d5e1e4937bfd4dc39d31add55e63f9c`,
loaded 3,332 tags each and moved with a maximum measured position delta
of 0.15 units on private OpenCE 43. A disposable copy with an empty first
BSP cluster count was rejected by the runtime and the lobby kept Carousel.
This checks native admission scope. Independent active BSPs, region AI and
objective persistence remain open.

MCC13 BSP validation clears the previous BSP's claims in bulk and keeps
the base tag claims, including a shared boundary byte. The native Windows
x64 build `4e036f6165a33b972f3ddfb9e53005e749fc2928dfbd08a2975afab23baa9643`
loaded the same nine-region MCC13 map on two private peers. Both loaded
3,332 tags and 7,840,752 tag bytes and synchronized movement within 0.15
units. Both exited zero. The median bitmap reset in 12 paired samples
decreased from 32.144 ms to 0.102 ms for a 64 MiB arena. This measures
bitmap reset time only. The 134 focused tests include repeated BSP loads
and preservation of an unaligned base-tag boundary.

During native BSP switches, the engine relinks world objects before
evaluating activation with the destination's player visibility. The
existing activation pass runs once even when both regions have the same
numeric visibility mask. Focused checks verified that a visible projectile
survives, an off-screen disposable object is removed, and an attached
child stays attached. The native D40 smoke used stock cache
`7c6dccc9f928f4a44db992c4d6f5fa6191e9cfd331bb0d0b631540f0fc9bc796`
and Windows x64 `e7aa4d212e8be16fc9824d3e6b8d62fc8b6152c047067abc1bda7ec6fdd1b397`.
After staging, normal input crossed BSP 1 to 0. Both OpenCE 44 peers
reported BSP 0 by tick 366 and exited zero. This verifies the native
transition. Projectile survival during live replicated play remains
unverified.

### Actor snapshots and cross-region combat

After a co-op client receives the host's BSP announcement, periodic actor
and player snapshots wait until that BSP is loaded. The receiver rejects
movement packets older than the transition tick and releases held actor
controls from the previous BSP. This uses the existing message timestamps
and sequence handling, with no wire layout change. A repeated announcement
leaves the transition tick intact. The focused BSP and actor suites passed
79 checks.

Native Windows x64 `83a626f4255539a8635b7af008ec94caad100a1b692b694370c1071e8df1da97`
ran two private OpenCE 44 peers on stock D40. After staging, normal input
crossed BSP 1 to 0. Both peers reported BSP 0 by tick 366 and exited zero.
The native run verifies the transition. The delayed actor packet case was
verified with the focused harness.

On the same Forerunner build and the reviewed CE609 road map `ce043863`,
normal mouse aim and trigger input fired from (64.000, 34.774, -21.075)
on the Sidewinder approach to the Chupathingy `c16096a8` guest at
(45.712, 34.774, -21.075) on the Timberland approach. Both peers reported
the guest's shield at 0.67 and body at 1.00 at tick 90. Both exited zero.
This verifies native projectile damage between authored regions sharing
one resident BSP. Projectile/actor persistence across separately active
BSPs and authored regional AI remain open.


Projectile ownership is captured when each native round spawns in a
regional match. A round can transfer at a markerless seam when its
destination leaf is valid, including when it has left its source leaf.
The focused regression reproduced the failed handoff and then passed.
Win64 executable
`e0a779ae8df45ee81367208ad5f56f58ca9a8588713b06ce68f2dc24dfc94b0a`
threw a grenade in BSP 0 on exact cache `f0835f5e`, walked into BSP 1
by tick 780, took blast damage there by tick 810, fired again and shut
down normally. The test used native input with Delta Peer disabled.
Combat with players active in separate BSPs remains open.

### Twelve-region Hang 'Em High tunnel

Spark `7f6d360` added the Hang 'Em High infantry route to the connected BSP.
The pinned native caches are CE609
`da222bf1524ec69cc53eae8bd6fe50f63e1ffd830966efd3655eaace6c298388`
and MCC13 `040b5da5de0a0e0bb7e03285933eaf807940e3c83c1fa1b76955d2982202d691`.
The connection links (-178.228, 377.958, -23.882) to
(-201.227, 463.793, -23.882). Authored width is 2.0 and clearance is 1.6.
Both formats share one resident BSP.

On private OpenCE 44, Windows x64 Forerunner
`512878b3aeab5d3088ae6718758dcf3ddd5e7c32beab8bc5bc244c9ed977e93a`
and Chupathingy `c16096a8` verified CE609 outbound to
(-201.942, 466.455, -23.882), with the guest independently moving 6.750 units
in Timberland. A separate reverse run on Forerunner
`09c9f353582a4269dabc612e280ed4d7d4a05b7fdc8deb611518c7543e0cf0f1`
and the same Chupathingy build reached (-176.614, 376.822, -24.073).
The reverse match reached 44 exact ticks with at most 0.0444 unit difference.

Two Forerunner peers on the latter executable walked the MCC13 route
both ways in one session. The host reached (-201.960, 466.524, -23.882)
and returned to (-176.838, 377.279, -24.121). Host–guest position difference
was at most 0.1279 outbound over 42 samples and 0.0488 returning over 45
samples. The other player moved independently in Timberland. Both native
processes exited zero and disposable copies retained their pinned hashes.
These runs verify infantry travel on the Hang 'Em High connector.
Independently resident BSPs, regional AI/objectives and later regions remain open.

The BSP reconnect path now preserves alternate markerless arrivals to the
same destination. It checks the actual vehicle root or infantry body and
keeps **marked** or differently routed players on the existing gather path.
The same check keeps AI passengers aboard equivalent routes. Both new
infantry and vehicle cases reproduced displacement before the fix. All 54
focused BSP checks passed afterward.

A resting pickup's support surface now belongs to its original BSP.
The native item update wakes mobile pickups that reconnect inside a
different BSP and leaves off-region and immobile pickups in place. All
55 BSP checks passed, including a test that previously read another
BSP's plane. A private two-peer stock D40 smoke at executable SHA-256
`4bd6e157368068a88e7e2b556363bfa933ba9c7fb5b613f96d6fc0e6700a13e7`
placed an unowned assault rifle at (-22.23, 22.22, 0.01) in BSP 1.
Both peers loaded BSP 0 at tick 195 and returned to BSP 1. They saw the
same unowned, resting rifle in slot 5 at (-22.15, 22.32, 0.01) and exited
zero. This used scripted BSP selection to exercise the native unload
and reload, since the manual input fixture did not reach the switch.
Live seated AI traversal remains open.

### Independent BSP residency

Use a native two-BSP scenario for the first separate-region handoff. Keep
each BSP's clusters, portals, collision, lighting, weather and sound data.
A weather palette entry can leave its wind tag empty. The native sampler
handles that case when switching BSPs and restoring checkpoints. Keep
each region's authored weather palette indices local to its BSP. The
incoming region begins sampling its own wind on the next wind tick.
Use matching world coordinates at the road or foot seam and paired native
markerless switch volumes. Verify the two CE609 and MCC13 builds independently.
H1A Tool can import and compile native content, and Invader documents its
separate cache builder and the newer CE Tool's BSP generation improvements.
[H1A mod tools](https://learn.microsoft.com/en-us/halo-master-chief-collection/general/overview-tools)
[Invader](https://github.com/SnowyMouse/invader/blob/master/README.md#the-hek-says-my-bitmap-tag-is-too-large-when-opening)

The stock D40 cache above links BSP 0 at [0x814fa000, 0x819a6000) and
BSP 1 at [0x8121b800, 0x819a6000). Both cannot occupy those linked
addresses at once. The native runtime first needs disjoint or validated
relocated BSP ranges. The MCC geometry adapter now owns buffers by BSP
handle. Two disjoint linked ranges can hold geometry at the same time.
The geometry adapter refuses overlapping runtime ranges before copying
bytes. Failed conversion releases only the candidate's buffers. Cold
switches release the exact active cache reference and any retained neighbor.
The validator retains claims of other live BSPs and clears only the released
or rejected range.
Geometry checks are restricted to the BSP handle being walked. Model
allocations retain their shared owner. The native collision trees accept
explicit BSP pointers. Higher-level location,
collision, AI, visibility and network snapshots still use the currently
selected BSP. Independent occupancy requires region ownership through
those callers and per-peer replication. The legacy global switch path
remains available. The present 16-BSP scenario ceiling also requires
explicit budgeting if authoring maps one region per BSP.

The geometry verifier covers two disjoint native cache references,
overlap refusal, partial buffer failure, and unload/reload without
touching another BSP or shared model buffers. The focused Windows suite
passed 49 checks. The optional read-only test also converted the exact
twelve-region MCC13 above. Two native Windows peers on executable
`26f8d6c01c716862c7110f074b165dbade425a80a856be865073324178cb9dad`
loaded 3,517 tags and 8,019,232 tag bytes each from that same cache.
They synchronized native movement within 0.15 units and exited zero.
This native smoke exercised a single active BSP.

The next Windows build, SHA-256
`28857e676f93dd9aaf86aa2ebf4d17eb60a71fe4f1a72eeb6483d9daf5544fb8`,
passed 184 focused schema and geometry checks with one POSIX-only skip.
The tests cover adjacent BSPs sharing a bitmap byte, failed validation,
release and reload, and foreign geometry rejection. Two Windows peers
loaded the same twelve-region MCC13 revision and synchronized movement
within 0.075 units. Stock MCC D40
`51b4a64993e4f2a02a6c942af628270edb3abb42e69fc25c42d10efb710940e0`
passed geometry readback, but the private lobby stayed on Carousel because
the installed assets lacked a compatible `sounds.map`. That prevented
native MCC D40 switch acceptance.

The native scenario switch now prepares and validates a disjoint MCC13
destination before disconnecting the active BSP. Refusal restores the
clock and cancels the pending gather while the active scene and cache
header remain intact. After successful preparation, the switch publishes
the destination and retains the former BSP's validated geometry with its tag
binding cleared. Returning to it reuses geometry and validation claims.
Preparing a third BSP evicts the inactive neighbor first. Cold switches,
checkpoint reloads and map teardown release both.

The Windows x64 executable
`de6da5376ecb3ae01935c4d7c5cf5eb83053434f8d4890baa75166d89278990a`
passed 59 focused switch tests. These cover the preparation transaction,
early refusal or budget rejection, and overlapping fallback. Two native
D40 Xbox-cache peers agreed on BSP 1 at tick 45, BSP 0 at tick 60 and
BSP 1 at tick 75 using scripted switches. Separate twelve-region native
smokes verified synchronized movement on MCC13 within 0.049 units and
on CE609 with Chupathingy within 0.075 units. All peers exited zero.
The disjoint preparation path was exercised by the focused harness.

Windows x64 executable
`788d90d2836451a1fecf913a09f3157cb6a06031863cd11797cd29ee58ca55a4`
passed 60 focused switch checks, including cached return, third-region
eviction, cold cleanup and refusal while the active scene remains bound.
Two isolated native peers switched stock Xbox D40 in order 1, 0, 1.
Two peers also loaded and moved on the exact twelve-region MCC13 cache
`040b5da5de0a0e0bb7e03285933eaf807940e3c83c1fa1b76955d2982202d691`,
with observed position differences up to 0.075 units. All peers exited zero.
Disjoint neighbor reuse is covered by the harness. Each native session
still simulated one selected BSP at a time.

On a prepared markerless co-op crossing, the host now tests crossing
players and vehicle roots against the destination's native leaf and cluster
data before disconnecting the source. An invalid destination keeps the source
active and the validated neighbor cached for retry. Windows x64 executable
`104debd5eaaaced06af656c837957d5e7a3668d10eeb52ec4b4b44df3316e95c`
compiled and passed 61 focused switch checks. Two native stock D40 peers
agreed on scripted BSP 1, 0 and 1 and exited zero. The physical approach
smoke stalled at the same host coordinates on this build and on the
comparison with the previous scenario and player objects. That run
did not exercise a live prepared MCC13 seam.

The MCC13 loader can now prepare an overlapping neighbor in the unused
arena space above converted static tags and below the lowest linked BSP.
Geometry conversion uses the on-disk offsets and schema validation
translates BSP-local block/data addresses. Actual resident addresses own
buffers and validation claims. The cache identity and references remain
unchanged. When there is insufficient space or optional relocation fails,
the original cold switch is available. CE609 keeps its existing loader.

The MCC13 loader can now use free space on either side of the active and
destination-linked windows. It still reserves the converted static tags
and rejects overlap with live geometry. A cold markerless MCC13 co-op
switch tests the crossing roots against the loaded destination before
publishing it. If a root misses, native rollback reloads the source
and cancels destination gathering. The occupied vehicle stays attached.
Windows x64 compiled. The 69 BSP and four geometry checks covered both
relocation directions, full arenas and cold rollback/retry. On executable
`5374d94e06bf5b844e84280cb3ed54a2a7664c47c86f22afbe1b08bf884bb5ad`,
two private peers joined the existing synthetic MCC13 two-BSP fixture
`154074ed26aee9938095d59a65ee9e6657fd9a21a419295055e47a84fa9be43e`.
The host loaded BSP 1 at tick 45. Both peers exited normally. That native
test exercised the loader. Cold physical crossing is covered by the focused
harness and still needs a playable authored route.

Windows x64 executable
`66691caaf73c98c54ccef1d530c73b2a86cb732da860106bd0f72b823cd44783`
passed 244 focused switch, conversion and validation checks with one
platform-only skip. The fixtures exercised relocation of an overlapping
BSP, retained return, insufficient space, and pointer bounds. Two private
native peers loaded and moved on the exact twelve-region MCC13 cache, with
observed position differences up to 0.075 units and zero exit statuses.
That native map exercises a single BSP.

Spark revision `9d89bfc` compiled both Chiron corridor BSPs with native
two-way switch volumes in CE609 and MCC13. The probe used overlapping BSP
windows and its outputs were disposable. The next runtime handoff needs
the lit, playable caches for physical traversal. The ordinary overlapping
MCC13 export can exercise native relocation if its converted static tags and
both BSPs fit the arena. Simultaneous regional simulation remains open.

The existing MCC13 pressure fixture loaded 25,647,424 tag bytes on two
native Forerunner peers, while the twelve-region CE609 and MCC13 traversal
is verified separately above. Both currently exercise one resident BSP.

The Chiron gameplay handoff uses Spark's retained MCC13 export and its
dependency receipt from the existing Guilty Spark traversal handoff.
The receipt must identify the cache path, SHA-256, Spark revision and
required resource banks with their hashes, or record that resources are
self-contained. Preserve that exact package through Forerunner's
forward and return traversal acceptance. The verified Normal Build
`73aadc284e134ed1e11c01eadaf5623194ff5c2875dfc3bd34dbdd7f5c666fdc`
was retired after Spark's readback. The retained package is recorded below.

#### Regional native teleporter flags

Spark's reviewed base and Chiron source have 284 native netgame flags.
Forerunner now admits up to 4,096 rows in MCC13's existing
`scenario.netgame_flags` block. Larger blocks are rejected. CE609 keeps the
classic 200-row limit. Forerunner discovery reports MCC13's `max_netgame_flags`
as 4,096 when that target is available. Spark can consume the optional value
alongside the target's Invader schema. Where a runtime omits the field, retain
its reviewed schema budget.

`scenario_uses_regional_gameplay` scopes native teleporters, starts, pickup
pads and vehicle homes to MCC13 multiplayer scenarios with multiple native BSP
references, regardless of flag count. Teleporter endpoints need to belong to
exactly one BSP. Reuse channels in separate BSPs with a unique target for each
local channel. The host and incoming multiplayer corrections use the same
lookup. CE609, campaign and single-BSP maps retain global teleporter pairing.

Readback of the exact nineteen-region MCC13 cache `f0835f5e` checked all
136 native teleporter markers against the collision BSP leaf and cluster
rules. Each marker has one BSP owner and every source has one destination
in its own BSP. The cache contains 68 such pairs across seven BSPs, using
30 numeric channel IDs.

Private Win64 executable
`a086a1cdb47e8fe4e8bcee9014f889b47073d00088293155572aa00ec36fa3d3`
tested Chiron channels 0 and 1 on that exact cache. After a native
markerless walk into BSP 1, same-BSP staging put the player outside the
source radius. Normal movement activated the first pad and placed the
player at (729.287, 87.762, -16.906) at tick 2010. The player stood at the
arrival without bouncing back, then walked off and back onto the pad
and returned to (723.255, 72.201, -16.806) at tick 2520. Both actions
remained in BSP 1 with the OpenCE protocol and Delta Peer disabled.
Other pads and multiplayer blockage and synchronization remain open.

The start (256), equipment (200) and BSP (16) ceilings are scenario-wide.
CTF has two team slots, Race has 32 checkpoints, King has 64 hill IDs and
Oddball supports 16 balls. These are game-mode limits separate from the
flag block's capacity. Native desktop and constrained profiles have 8,192
and 2,048 object slots respectively. Network object allocation shares datum
indices across peers and uses the upper half for local effects. Per-BSP
placement does not increase these budgets.

Windows x64 `e40fdbf5da349e3b4d1a7b2482942d1f6ee8a7ef14ce47ffa2798b498a24370b`
passed 200 focused checks. A disposable single-BSP copy of Spark's twelve-region
MCC13 cache had 284 flags and Invader-checked CRC `900619c6`. Both private
native peers reported slot 0 at (68.049, 34.124, -21.075) on tick 90, then
(55.250, 35.424, -21.075) on tick 120 after using rows 282 and 283 (zero-based).
Both processes exited normally. The runtime trace captured the player after
they continued moving, past the smoke wrapper's target-radius assertion.
The fixture SHA-256 was
`5d928df40009586bf56a89ab34e3f8ac78d7b4fb911ce45cc32385225dd9b5a8`.
The revised gate passed the BSP harness with five flags, including reused
regional channels, and kept global pairing in the CE, single-BSP MCC and
campaign cases. The BSP and vehicle harnesses passed 162 checks. The Windows
x64 discovery check reported 4,096 for MCC13 without writing files. Spark
now records a complete Chiron pickup import in the retired collision
probes CE609 `f87759f9` and MCC13 `bcea054d`. Readback found all 42 donor
equipment placements, the all-powerups collection, and unique collision
membership for the MCC13 endpoints. Spark `94967e2` reports lit diagnostics
CE609 `bb310615` and MCC13 `64e3feca`. The next handoff is one retained lit
MCC13 candidate with those placements and all 127 reviewed regional starts.

Native MCC13 multiplayer maps with multiple BSPs and authored switch rows
now share the campaign BSP announcement and input acknowledgment. Existing
packet layouts are unchanged. Remote peers still negotiate Delta
`regional_bsp` before the host tries a physical crossing. Local split screen
can cross with Delta disabled. Use markerless native switches and a collision
overlap large enough for every living
player and occupied vehicle root. The host checks that all roots are inside
and uses the existing crossing preflight. It leaves players seated and
does not gather them by teleport. Only the host can schedule the switch.
Regional matches use the seam triggers for live transitions. Campaign and
ordinary single-BSP multiplayer keep their original path. A room without
the capability can play BSP 0. A peer without support cannot stay in a
match already on another BSP.

Windows x64 executable
`58f0775de2da4ff8ee657ec7a2b323b77363f199132f7eae43db34f63b0e8f48`
passed 71 BSP, 14 input and two Delta registry checks. Two private native
Delta peers on the disposable two-BSP fixture
`9341679f0fd4d6e248d5055c87512997a588c37f3bec7bacd85677b96bb519be`
stayed in BSP 0 with one player outside the seam. Automated keyboard
movement brought that player into it. Both peers reported BSP 1 at tick
165 and agreed on the new and stationary positions. The OpenCE-protocol
control with both players inside the seam stayed in BSP 0. Both runs
exited normally.

For an active independent-region match, the host can admit another
machine once the room has negotiated regional revision 1. The newcomer
must negotiate both regional BSP support and revision 1 before its player
enters the game. A pending or incompatible newcomer cannot downgrade the
running room. Ordinary pregame negotiation still supports shared regions.
This uses the existing Delta handshake and needs no change to a map or
mode package. LAN readmission alone does not authenticate a profile.

For a regional late join, the host sends its BSP reliably before the initial
object snapshot. A client with negotiated support waits for that announcement
and the local BSP load before applying spatial snapshots or predicting
movement. The host waits for the existing input acknowledgment before
spawning the newcomer in a noninitial BSP. No packet layout changed.
Windows x64 executable
`6494a6e3c9713ec472a38087b4340fbfe587e279950f364c14d577ae62080863`
passed 86 focused BSP and queue checks. On disposable fixture
`9f126a7619ef699e28b2e8f3c98d3cdd1d94881b06b63bb64792d9cbe8a3ad59`,
a third private Delta peer loaded BSP 1 at tick 496 and all peers agreed on
its spawn at tick 540. After it left, a replacement reused slot 2 in BSP 1
and its normal aim input reached the host at tick 1080. The two original
players stayed in the match. All processes exited normally. Live Chiron
and independent simulation of occupied BSPs remain open.

On a negotiated regional switch, the host applies the existing BSP
announcement tick to incoming hit reports. Reports stamped in the old
BSP or on the switch tick are skipped before collision and moderation
checks. The shooter must have acknowledged the active BSP before later
reports resume. Resends and late-join announcements leave the room's
boundary in place. The packet layout is unchanged. Windows x64 executable
`06277526476e0c3accfb98eaa9d6d8359c43b86c04009a1e62a6e346f53e0d26`
compiled and passed 75 focused BSP checks. This verifies report
admission in the harness.

On a real regional switch the host also clears its position and sight
history before recording the first tick in the new BSP. This prevents
current hit reports from rewinding into the previous collision world.
Periodic announcements, late joins and classic co-op preserve their
history. Existing packet layouts are unchanged. Windows x64 executable
`4a8c78cc03b3de0312a1095a915edaca350d2966e3bd777538aa0a9093ec375a`
passed 106 BSP and stale damage checks and 117 checkpoint checks.
On the exact Chiron cache below, both native peers loaded BSP 1 at tick
896. Normal guest fire damaged the host after the switch. The host
recorded three guest reports applied with zero refusals. Both peers
exited zero. The regression harness checks rejection of older spatial
history. Independent regional combat remains open.

Forerunner now records the simulation BSP for each host combat history sample.
Rewind checks both BSP and the latest entry tick before reusing positions, vehicle
contacts or sight. Returning to the same BSP starts a fresh visit. This replaces
clearing both history rings at every switch. Windows x64
`2b74c044228ecf83202f2e337db0469c8f0209a1358a9bb5e4d7ec2ed28dd109`
passed 94 focused checks. On the exact fourteen-region cache, two private peers
traversed BSP 0 → 2 → 0 and the host applied three fresh guest hits after returning,
with zero refusals in that check. Both peers exited normally.

The host's terrain sight check now uses the sampled BSP's resident collision
geometry and breakable-surface state. An unavailable BSP cannot supply a clear
line, and tracing a retained BSP does not switch the scene or use another BSP's
object partition. Windows x64
`5e9e18f18b78a2aecca98df2157c9d4ecb97cf8a110dc6f221bbf4a0d6b1f7c2`
passed 96 focused checks. Two private peers crossed into Chiron on the retained
fourteen-region cache. The host applied three guest hits with line-of-sight
validation enabled, and both peers exited normally. This verifies the live
terrain path in a shared scene. Independent regional combat remains open.

For a warm regional multiplayer crossing, the host checks each unseated
biped's native collision capsule against the source and destination BSPs
using their own breakable-surface state. A destination-only obstruction
refuses the switch. Seated players continue to use their vehicle's native
point membership.

Windows x64 executable
`7192848e8fb89ff693041fbfde4e1d6664c544e447cf992cc832fee0a493a14d`
passed 82 focused BSP and object collision checks. Two private Delta peers
on disposable MCC13 fixture
`9bfbf4b97b5cbb9a5ce56f2a8df68fcf5262d5f6477d9646d8198bd5c9e724d6`
saw the same Warthog and driver seat at tick 60 in BSP 0, entered BSP 1 at
tick 75 and still agreed on the vehicle and seat at ticks 90 and 120. The
driver was staged by the native diagnostic and both processes exited
normally. Both BSPs used the same geometry. Guest driving, a live Chiron
crossing and combat in independently occupied BSPs remain open.

When only one BSP fits, the host measures each on-foot unit's source
capsule before releasing the old BSP. It compares that result against
the destination before activating it. A new obstruction restores the
source through the native rollback. Shared terrain contact still permits
the switch.

Windows x64 executable
`407d38d80f0526ec6cb19636729291c7ab4741ff0f1f4b7426e4dd49969375d6`
passed 74 focused BSP checks, including obstruction rollback and retry
with shared contact. Two private Delta peers loaded the disposable MCC13
cache `1b9187fed53e96ba19230497cca71317e74e426dca9a45c823ab70b03f8c9f8a`.
Its 58,408,480 runtime tag bytes and two 7,334,552-byte BSP windows could
fit only one window in 64 MiB. Both peers switched at tick 75, matched both
live players at tick 90 and agreed on the guest's keyboard-driven position
at tick 150. Both BSPs used the same source geometry. Both peers exited
normally. The separate guest vehicle approach showed no native seat action
at the sampled position 1.153 units from the driver's entrance. Physical
guest boarding and driving across the seam remain open.

Occupied vehicle roots use the native physics mass points against both
BSPs. Existing contact can carry across the seam. A destination-only
contact at any individual mass point refuses the shared switch. A cold
load keeps the source contact mask and exact root identity through the
existing rollback path. The Windows x64 executable
`cbf42951d423987d11e45e87371cf81194d3b56205719cdebe380c53515eb888`
compiled and passed 76 focused checks, including warm refusal and cold
rollback with a separate new mass-point contact.

Spark's retained MCC13 Chiron handoff is
`%TEMP%/GuiltySpark-Traversal-Handoff/thirteen-mcc13-YTz6Uc/ready`.
Its self-contained `gsmegaroad.map` is 118,840,788 bytes with SHA-256
`ba57480a30c5121da3be111acc7d605a277b6809f5604b6e182bbf97c3f205af`.
Forerunner retained matching copies and both authoring receipts under
`build/native-mcc-chiron-ba57480a`. Both peers loaded 3,890 tags and
9,293,888 runtime tag bytes. No external resource banks were needed.

The previous seam checks rejected both players inside the outbound
trigger. Native diagnostics found that the destination capsule contact
disappeared with a 0.001-world-unit upward probe. Regional clearance
now ignores contacts up to that depth only on near-horizontal support.
Walls, ceilings and deeper contacts still count. The normal collision
selector and the native position and trigger tests retain their rules.
Windows x64 executable
`73a9e7d61fbad6a285350f27879a938c4842ec9ca24f4671b3948a2228be04f3`
passed 76 focused BSP checks and five contact selection checks.

Two isolated native Delta peers used the exact cache on that executable.
Debug staging placed them on the base approach. Normal keyboard
movement triggered both switches without moving either player across
a seam by command. The host and guest reported BSP 1 at ticks 889 and
896, and BSP 0 again at tick 1281 on both. Both exited zero. This is
automated native gameplay with a shared active BSP. Independent regional
occupancy and human acceptance remain open.

The same exact Chiron map passed the guest-driven Warthog round trip on
Windows x64 `6406abe7424c194acfca4a9a367b63f55d03fa6dd8d2c5f89d3142773bb23da7`.
The host used normal E boarding, then staged the map's original Warthog
entirely within BSP 0. The guest used E to take the driver seat and
drove the native vehicle through both switch volumes. Both peers saw
BSP 1 at tick 1512. The host and guest saw BSP 0 again at ticks 1862 and
1869. Both retained Warthog handle `e26f0000` with the guest in seat 0
and exited zero. The host walked to each shared switch. The map,
same-build executable and native logs are retained under
`build/native-mcc-chiron-ba57480a`. Passenger and independent
regional acceptance remain open.

Spark's fourteen-region Derelict cache is
`%TEMP%/GuiltySpark-Traversal-Handoff/fourteen-mcc13-ubQ0YV/ready`.
The self-contained MCC13 map has SHA-256
`71fc164876cafcece4de49c2b0563c79c6f772abfff308c7dc61d5a411b79e2b`.
Its three original BSP slots and four switch rows were left intact.
Using the same Chiron executable, the private peers stepped through
the new authored switch to BSP 2 at tick 889. The host and guest
reported BSP 0 again at ticks 1274 and 1281. Both exited zero. The
same debug approach staging and normal keyboard movement apply.
Retained copies and receipts are in `build/native-mcc-derelict-71fc1648`.

Spark's fifteen-region Death Island MCC13 handoff is
`%TEMP%/GuiltySpark-Traversal-Handoff/fifteen-mcc13-AeCOsE/ready/gsmegaroad.map`
with SHA-256 `4bb73ace7d1b381b627d4fd019e87a98f0d35e2dc580c6a0306169d8b0824a47`.
The installed Windows executable `cf6a00e01c2a7f586c2c39e3852961e0d0a9caa9c6ea2f21a148de16cf4917dd`
loaded the exact copied cache on two private loopback peers. Both loaded
4,808 tags and 12,305,856 runtime tag bytes. Delta negotiated regional
BSP capability. Debug placement only staged the players before the switch.

On foot, the host and guest approached `bsp0,3`. Its authored box starts
at (-205.28694, 490.27420, -24.08208), extends 0.9 × 2.1 × 2.0, and faces
(0.246108, -0.969242, 0). The peers reached (-203.654, 489.756, -23.882)
and (-203.838, 490.141, -23.882). Both floor positions were inside the
box. The native per-object trigger query returned true for one player and
false for the other, and the host stayed in BSP 0 through tick 14460.
Check the native trigger sample for each replicated biped before changing
destination clearance or the authored box. Death Island traversal and return
remain open. The installed fourteen-region map retains its original hash.

A follow-up on the exact fifteen-region map used the installed build's
objects and a disposable trace-only Windows executable
`e1af4fd04546bc4a833150e4241b371ea04c85a8dae2fecd25dd3e9ebb5d0ab3`.
On the replayed approach, feet and collision-center trigger tests agreed
for both peers. Normal walking brought both collision centers inside the
0.9-unit switch. The host reported BSP 3 at tick 2016. Both peers walked
the approximately 491-world-unit connector up to the island. The host
reported BSP 4 at tick 11606 and BSP 3 again at tick 12656 after both
walked into the island-side return switch. The guest rebuilt matching
corridor, island and corridor collision geometry at each transition and
both players stayed alive. The test timer ended the run before the long
walk back to BSP 0. Shared traversal is verified for 0 → 3 → 4 → 3; final
base re-entry, independent occupancy and gameplay acceptance remain open.
No map, crossing rule or installed executable was changed.

A separate short return test used the exact same cache on the installed
Windows executable `cf6a00e01c2a7f586c2c39e3852961e0d0a9caa9c6ea2f21a148de16cf4917dd`.
Both peers walked into BSP 3 near the base at host tick 1771, turned back
under normal input, and crossed `bsp3,0` at tick 3010. Both rebuilt matching
base collision and continued walking. Taken together, the two sessions
verify all four handoff switches and the full outbound corridor on foot.
One uninterrupted round trip, island equipment/device use and independent
regional gameplay remain separate checks.

The separate 6-unit Death Island land-bridge cache is
`bff59561f8125338b28a781791e3792bdb013be0b1229355d72cfebd1ad507b1`.
Win64 `066b038ed095a93982867cff18b997fb8845961a379c18d64b32d733fdc77979`
boarded Warthog `e26f0000` with E, staged it inside BSP 0, then drove the
entire 0 → 3 → 4 route without a seat change, sampled at ticks 2040 and
6480. It reversed through 4 → 3 at tick 7560. A separate short return
crossed 3 → 0 at tick 2464 and remained in the same vehicle and seat.
These local native runs used Delta Peer disabled and left multiplayer
and the same-match return open for the later check below.

Normal driver-view captures show the neighboring connector before entry,
the dark-walled bridge, the island approach, and the base re-entry.
A farther island-side turn at (-79.796, 1.244, 91.668) drifted east of
the return lane. Native BSP readback at the recorded path shows the
floor dropping from Z 92.3 at (-77.848, 11.781) to Z 82.0 at
(-73.939, 13.076), where the vehicle fell. Retain this candidate for
a marked, safe return approach before applying it to other regions.
Four historical local screenshots are in `build/evidence/megaworld-death-island-bff59561`.
The later private `abc29c35` placement derivative completed one LAN
round trip on `ad6960b2` with the guest in the same Warthog seat through
0→3→4→3→0 and the host holding BSP 0. The bridge, switch, and collision
data match `bff59561`.

Spark can reproduce the island-side contact mismatch on switch 6
(3→4). At refused origin (-86.062, 13.955, 93.326), the bridge floor is
Z 92.9719 and the island sample is Z 93.0727. The middle lane passed
at (-83.673, 14.558, 93.324). On switch 5 (3→0), the sample around
(-204.011, 493.300) rises from bridge Z -23.8821 to base Z -22.9558.
The center return approach was refused just south of that raised
surface. The west half passed at (-205.605, 491.843, -23.532).
For full-width vehicle clearance, align the overlapping native collision
through the wheel contact bands at both mouths and recheck both
directions. The native contact check was preserved. See the
`native-island-floor-*.json` and `native-return-floor-*.json` readbacks
under `build/megaworld-death-island-warthog-lan`.

A six-unit floor readback of bff59561 confirmed missing shared floor on
3→0 near (-204.226, 493.204) and a +0.211 rise on 3→4. Spark tried
the existing terrain-matched apron path on the retained bridge plan.
The source trials with a tree and boulder moved to supported ground
still fail the 25% grade check near (-209.759, 488.636, -23.882).
Other island offsets reach donor pickup 16. Keep abc29c35 as the
center-lane witness. A full-width replacement still needs a native build
and ordinary two-peer occupancy on both sides of each landing.

Spark replayed the exact retained bridge plan. A bounded taper cleared
the 26.2% joined span and exposed a 27.0% cross slope in the native
island edge near (-86.069, 18.774, 93.143). The 25% vehicle bound
cannot be met with that edge fixed. Full-width work needs a localized
terrain reconstruction or a separately proven landing. Existing
center-lane evidence remains accepted.

Seam clearance now checks nearby vehicles, machines and controls with a known
destination BSP before committing the shared switch. It takes contact from
native object models and vehicle physics, even while those blockers are
parked. Windows x64
`6cdeca16c0648ddd436654890b3e1b344a6bd25def23c411cedf65b3cc64e84a`
passed 81 focused checks, including refused infantry and vehicle crossings
against a parked destination door. Two native peers on the fourteen-region
cache took the same guest-driven Warthog through Chiron and back, keeping
handle `e26f0000` and driver seat 0 on both machines. Both exited normally.
Independent occupants and simulation still require their own regional scenes.

MCC13 multiplayer object references now store both the BSP and its local
cluster in the existing object reference pools. Collision lookups reject an
unbound BSP even when its local cluster number matches, and visibility still
receives local cluster numbers. The Windows x64 executable with SHA-256
`a5ceb94524983d4a2864c45d6d000ca2f4cdf79e9870101c1e6a65e9bec6173d` built
successfully and passed 82 focused BSP checks. The pinned fourteen-region
cache reached BSP 0 on the host. The guest joined too late to reach gameplay
before the test ended, so this build has no new Chiron round-trip result.
The partition still binds one BSP at a time. Independent two-player movement
and combat across BSPs remain open.

Regional MCC13 multiplayer scenarios with three or more BSPs can keep the
active BSP and up to two previous BSPs inside the existing 64 MiB tag
window. The loader selects disjoint ranges for retained geometry and can
reuse the oldest window. If there is only room for two BSPs, the loader
uses the existing two-window path. Only the active BSP is bound to native
simulation.

If a disjoint window fits within the existing tag arena, preparation
converts and verifies a new BSP while leaving the active BSP and both
retained neighbors in place. A refused candidate releases its own
geometry. A successful switch can then evict the oldest neighbor to
stay within the existing retention count. The shared-switch fallback
can still reuse an inactive window under a tight budget.

Windows x64 `4b0c7962ce8291b778225963427957ddb6a45755e2d83285c6fe3831e556f29d`
passed 77 focused BSP checks. The fourth-region regression verifies
failed preparation, a successful retry, and final resource release.
The original whole-cache rejection path fails that case. On the exact
fourteen-region cache above, two native peers traveled BSP 0 → 2 → 0 → 1
in one session. Both the Chiron and Derelict crossings used normal
keyboard movement after debug staging within BSP 0. Both peers exited
zero. These checks verify retained geometry and shared switches.
Independent simulation of occupied regions remains open.

The layered Derelict cache cec966dc2c258bc37e2756c078fc8507d83bb6bb71c9bc3e4db1a27d52dc7df8
reached BSP 2 with native walking. The native pill hit metal_tall scenery
placement 550 near (783.9871,104.0056,-31.6987) and deflected into BSP 2
sidewall surface 8. Compiled placement mask 0x000C includes both BSPs 2 and 3.
The player stopped before switch 2 to 3, so the full round trip is open.
Spark received the exact placement, pose and contact for a content clearance
correction. The current Forerunner physics and retained cache were preserved.

The corrected component cache
5df5d9ba0f7559da9de2a71b0eaf0e6bb22f8803dfd698ef4dc184fc86858b8e
passed one uninterrupted private offline Win64 walking round trip on
12d31bedb25a0d1c47179cdc8953b72d2b3f8309c72170f8843d3c6160de1d69.
After staging before the first switch, native movement crossed 0 → 2 → 3 →
2 → 0 at ticks 240, 1950, 3990 and 5700. The player returned at
(689.160,8.148,-18.199) with full health and shields. Use this correction in
the full-world build. That build still needs its own traversal checks.

MCC13 regional scenery and light fixtures now retain a valid compiled
membership mask across BSP reconnects. Unassigned and invalid masks still
use the native origin and model bounds check. Five focused checks and the
Win64 build passed, and the updated build spawned at BSP 0 on the full
456db754 cache. This checks normal startup for the updated build. The
completed Derelict round trip above used the earlier executable.

Forerunner records which BSP owns loose equipment and empty vehicles when
they leave the active scene. Objects stay with their source BSP even when
the destination has geometry at the same coordinates. Carried gear and
occupied vehicles continue to follow native crossings. This uses the
existing host object synchronization and requires the same Spark cache
format and authoring data.

Windows x64 `ca308c72236b5f380ab8e7232b1506451c58414de8c1abbfba43f65010d3b50d`
passed 78 focused BSP checks. Two private peers on the exact fourteen-region
cache saw a staged rifle disappear from the guest in Derelict and return
at the same position in BSP 0. The host retained the same rifle throughout.
Both processes exited normally.

Native machines and switches use the same regional ownership when reconnecting.
Each peer keeps its local native devices with the BSP where they were connected.
A parked device contributes no collision to the active BSP and rejects native
touches until its BSP returns. Windows x64
`d096ba1e2bedf199d685f942ac0005340cd7f05af14faf1f6c5b2fc543a7b6e5`
passed 80 focused BSP checks including device touch isolation and resumption.
Two private peers crossed into Derelict on the retained cache. Native
cross-region device interaction still needs an authored two-region device test.

Native scenery now keeps its recorded BSP on the host and guest. Seam
preflight tests destination scenery with the existing biped pill and vehicle
mass-point collision checks. The 82 focused BSP checks covered legacy
behavior, scenery parking and re-entry, and refusal of blocked infantry and
vehicle crossings. Two private Windows peers on the exact sixteen-region
cache `3946c47e` loaded BSP 0 and synchronized both players' movement.
See `build/native-megaworld-3946c47e-scenery-smoke.json`.

A follow-up Win64 run on that cache observed the same BSP sequence
0 → 1 → 5 → 6 → 5 → 1 on both private peers. They crossed all four Boarding
Action switches on foot and stayed alive. The disposable test build
(`1191524c31dd48958fffb4a9215cc429c03e2c6a456cff2761b17f89d4f14c45`)
staged the two players in the current BSP outside the switch volumes.
An earlier attempt walked 201.6 world units of corridor with both players
alive before a concurrent test displaced the guest's loopback session.
The full-length continuous round trip remains open. See
`build/native-megaworld-3946c47e-boarding-action-seams.json`.

Spark's full nineteen-region MCC13 cache is retained at
`%TEMP%/GuiltySpark-Traversal-Handoff/nineteen-mcc13-PJaU6n/ready/gsmegaroad.map`
with SHA-256 `f0835f5e10aebf05e3db0696c60821ad669a3c0981c0d5dfba8e2fb5368876c6`.
The authoring receipt reports 13 BSPs, 563 starts, 485 pickups and
25,430,200 bytes of packed resident tag space. Both private peers loaded
6,805 tags and 19,002,000 converted runtime tag bytes. They physically
crossed the four Infinity switches on foot after same-BSP approach staging
and agreed on BSPs 0 → 11 → 12 → 11 → 0. A single local System Link client
using OpenCE protocol with online access disabled also loaded the cache,
spawned and walked in BSP 0. See
`build/native-megaworld-f0835f5e-infinity-seams.json`.

On the same nineteen-region cache, a native local match with two virtual
controllers, the OpenCE protocol and online access disabled spawned both
players in BSP 0 and rendered both viewports. Keyboard movement advanced
player one while player two held position. The local test entry now resolves
the Xbox pregame widget path with escaped C path separators. Before and after
runs with two local controllers both spawned, and the repaired entry cleared
the malformed widget lookup. The ordinary Xbox menu reached Multiplayer,
Split Screen and Select Profile. Selecting this map and starting it through
that menu, full-length routes and simultaneous regional simulation remain
open. See `build/native-megaworld-f0835f5e-split-screen.json`.

Placed sound scenery and light fixtures now keep the same regional ownership
as other native scenery and devices. Two Win64 peers on `f0835f5e` both saw
40 clustered emitters in BSP 0, all 40 parked without a destination-cluster
reference in BSP 11, then all 40 reconnected on return. The 83 BSP checks
cover fixture ownership and refusal of a crossing into solid destination
fixtures. That exact map had no live light fixtures in this run. See
`build/native-megaworld-f0835f5e-environment.json`.

The MCC13 cache now protects BSPs held by the native simulation within
the existing tag budget. If the next BSP would overwrite held geometry,
the load is refused before the current scene disconnects. The cache can
reuse a free or unheld window after a hold is released. The current
gameplay path holds its shared active BSP. Independent player occupancy
and per-region collision, AI and networking remain open.

Windows x64 `4de0028172d008d142109f223abc3d13e5e4f71828309700065e1dc9c6de5926`
passed 79 focused BSP checks, including the full-cache refusal and retry
with two held neighbors. Two private native peers on the retained
fourteen-region cache crossed BSP 0 → 2 → 0 and both exited normally.

Windows x64 executable
`0ea3d89d42682873e1387da0412f88e92b6d47c040b59bfbda513220b286b57c`
passed 73 focused BSP checks. The cache regression verifies reuse, a tight
budget fallback and unloading all three regions. Two private Delta peers
followed native switches 0 → 1 → 2 → 0 on disposable MCC13 fixture
`136d31a88423758fbbd61012da8fd3587e776d0289987c35e802cb1ff75c4cd4`.
The three BSPs used the same source geometry and linked address. Both
players began in a shared test volume and both processes exited normally.
Independent simulation and Chiron gameplay remain open.

#### Region-bound encounters

MCC13 multiplayer encounters with a valid compiled BSP assignment retain their
actor attachments and remaining activation window during the native global BSP
switch. The existing boarding path carries AI physically seated in a crossing
vehicle. On return, the encounter resumes through native actor activation.
Campaign and unbound encounters keep their native follow paths. The encounter
harness passed 21 checks including the park-and-resume case. Stock Xbox D40
completed BSP 1 → 0 → 1 with two private native peers on Windows x64 executable
`801b16423799bc44775d1492263dddd9be71a22f106dfb60d54a876b9b74ca26`.
That legacy smoke and the focused harness leave authored MCC13 AI combat and
simultaneous squad occupancy open. Host physics, AI updates and general world
snapshots still follow one active BSP.

Native on-foot actors and swarm bodies now use their attached encounter's
authored BSP for collision parking and host damage validation. This prevents a
parked actor from reconnecting into overlapping geometry. Players, riders and
detached actors keep their native crossing behavior. Spark uses the same native
encounter assignment. Windows x64
`ab5fe2d8f79442a60913b38fa47c882c8db11232896c668cb69ba2a39bebfbf5`
passed 101 focused checks. On the retained fourteen-region map, two private peers
crossed into Chiron and the host accepted the guest's hits. Native AI combat
with independent players in different BSPs remains open.

Forerunner can query the active and retained MCC13 geometry by scenario
BSP index without activating the neighbor. Retained lookup is enabled for
MCC13 campaign co-op, where glass refresh uses the native per-BSP fracture
tables. The existing
surface event carries the BSP index. A fracture in a retained region changes
only its collision state and produces effects only in the active region.
Refreshes continue to send both resident regions' fracture state to peers
that missed an update. This uses the existing wire format and requires no
new Spark data. Windows x64 compiled and 66 focused BSP checks passed,
including same-index glass in two regions, resend and eviction.
A private stock Xbox B40 smoke let the native insertion finish and observed
both player slots. Both peers held BSP 4 then BSP 0 across refreshes and
exited normally. The B40 map hash is recorded above. Windows x64 executable
`d757a5c8312c57d2623801ab1aefa3b7304b87864fd815f03797defba86610ae`.
Full simultaneous simulation and native two-BSP fracture playback remain
open.

Negotiated regional MCC13 multiplayer now uses the same BSP-qualified
fracture event and refresh path. Regional clients accept only the fracture
kind from that stream. The 105 focused co-op event and BSP checks cover
negotiation, duplicate suppression and retained collision state. Two private
Win64 peers on `f0835f5e` delivered and accepted one native probe without
changing the packet layout. The exact export has no authored breakable
surfaces, so actual glass damage and playback across a crossing still
need a map containing breakable geometry. See
`build/native-megaworld-f0835f5e-fracture-wire.json`.

Ahead of a markerless seam, the Windows renderer can draw opaque terrain
from one adjoining BSP within 48 world units using that BSP's native
materials and baked lightmaps. It uses a spare cache slot and at most 4,096
surfaces within the existing frame budget. The preview does not activate
collision, lights, or objects in that BSP. At frame start it may replace an
older preview after a one-second cooldown. Split-screen and stereo views
borrow resident geometry during submission. Gameplay holds and ordinary warm
BSPs have priority over a preview.


The host also requests a bounded neighbor preview at a markerless
crossing. When available, the checked geometry provides clearance before
the foreground switch is queued. The native switch rechecks admission.
With no preview capacity it retains the existing cold-switch path.
Five focused checks cover a waiting player, blocked destination and
absent preview. On exact cache `f0835f5e`, Win64
`9b299c87d6352ea3897545ad3de28181b2749ae98777d509efc6df67d3f747d4`
walked into Chiron in a local headless game at sample tick 570
(`renderer=none`, Delta Peer off) and exited normally. This does not bind
neighbor geometry for general projectile or multi-region simulation.

On exact MCC13 `f0835f5e`, private Win64 OpenGL executable
`f3c03d4ec8dfe7732fe2624d8fa97c6d1d1b8151f692f3f39e152391ffea9c82`
prepared 68 Infinity connector surfaces while still in BSP 0 and crossed
on foot to BSP 11 with Delta Peer disabled. Fifty focused regional checks
passed. The view near (46.170, 36.220, -21.075) and the active passage at
(39.603, 36.336, -21.075) both had large black surfaces. Read-only native
cache inspection found 68 rendered triangles and 120 lightmap vertices in
BSP 11, using `levels\spark\assembly_709db2bb\region_11` page 0, a 128 × 64
RGB565 bitmap. All 272 interior UV samples were RGB565 `0x0000`, including
all 24 on the BSP 0 side. The cache's scenario has zero placed light
fixtures. Spark should provide a separately baked connector and compare
the same views on entry and inside. The baked page explains the reproduced
darkness. Dynamic regional lights need a native fixture containing an actual
light. Cross-seam combat, vehicle and LAN play still need acceptance.

On Win64 `97b6b616492390f6c65cddede34b94ccf79b8a081de274bacb499f302439eee8`,
frame-start prefetch again produced 68 neighbor surfaces in BSP 0. Ordinary
test input walked into BSP 11 with Delta disabled and consumed the preview.
The focused regional harness passed 45 cases, including preview replacement,
cooldown, memory pressure and protection of simulation geometry.

On the exact nineteen-region cache, the isolated Win64 executable
`33cd0aafb3176472ff7a7f6dd16280018faf3333ff034ee12d9ba227ff5b68ca`
completed one uninterrupted offline infantry round trip. Native BSP readback
showed 0 → 11 → 12 → 11 → 0, with normal look and forward input from spawn.
The player reached Infinity at (-313.882, -93.836, -21.083) and returned to
the base at (46.309, 36.422, -21.075), with full health and shields at both
ends. The session ran OpenCE protocol with Delta Peer disabled. This covers
the complete Infinity walking route on the pinned map. Driving, other
routes, regional teleporters on the donor terrain, and separate occupied
BSPs did not run in this session.

Pickups in the active region now fall when their resting prop belongs to a
parked region. The existing item support test reproduced the stale-prop
hold and passed after the native item-physics change. It also checks that
an active prop continues supporting a pickup and that a parked pickup
keeps its support. The round trip used this Win64 build. The specific prop
and pickup interaction remains a separate native test.

Negotiated regional MCC13 multiplayer now uses co-op's native device group
and position messages. The host decides switch use and device movement.
Physical snapshots remain bound to the announced BSP and omit parked
devices. Existing device groups can link switches and machines across the
scenario. No new content format or packet layout is required.

Win64 candidate `7d54225cb42e7e2e8526947edb8607d33c1fcbcab9e3f0272387f4061be9c896`
passed 106 focused checks. Two private peers loaded the exact 19-region
`f0835f5e` cache and agreed on the guest's movement. The surveyed starting
BSP reported no controls, so live switch activation, door collision and
late-join device recovery still need a regional cache with an authored
switch and linked machine. Independent regional simulation remains open.

#### Expanded MCC13 scenario placements

Spark can use the MCC13 discovery fields `max_player_starts` (1,536)
and `max_netgame_equipment` (1,024). These are validated counts for the
native `scenario.players` and `scenario.netgame_equipment` blocks.
The MCC loader refuses larger blocks before reading their entries.
CE609 and Xbox keep 256 starts and 200 equipment rows. If those fields
are absent, keep the selected runtime's verified limits. Equipment uses
the existing host scheduler, regional ownership and object budget.

Windows x64 `6406abe7424c194acfca4a9a367b63f55d03fa6dd8d2c5f89d3142773bb23da7`
passed 143 MCC validator, 76 BSP and 15 discovery checks. The MCC
validator preserved 563/485 and 1,024/512, rejected 1,025/513 and
verified the original legacy limits. On a separate disposable test
cache `fec0447b87b69b7757553be5053ad4a1c1148ad0deebd12ada28f1e1cc4c8915`,
two private native peers agreed on spawns from rows 562 and 563 and
the same assault rifle from equipment row 485 (object 608 at tick 30).
Both exited zero. The test placed only the high rows needed for proof.
The complete populated 19-region world still needs gameplay and
performance acceptance.

#### Regional native player starts

On multi-BSP MCC13 multiplayer maps, a player start must belong to the
active BSP. Set its native `structure_bsp_reference_index` to the authored
BSP, or use `NONE` for a start classified by its position. Team-spawn
selection and solo preview fallback honor the same rule. A membership probe
just above the floor admits starts and native teleporter markers authored
exactly on a collision plane while retaining their coordinates. Classic
and campaign spawn rules remain unchanged.

Windows x64 `edaf5b56726390297d33760a447e09a66c2ad4b3997cb6e47881c09e0dc27736`
passed all 64 focused BSP cases. Forerunner also loaded a disposable two-BSP
MCC13 layout derived from the verified twelve-region cache. Its two BSPs
shared linked address `0x53901568` and used the same source geometry. Two of
68 starts belonged to BSP 0. Both private peers agreed on those two spawns
at tick 30 and recorded the floor-level regional teleporter at tick 60.
The host activated BSP 1 at tick 75, and both processes exited normally.
The fixture CRC was `481a70fa` and its SHA-256 was
`eca7b415df4fb503b333565b6898c148dd09e8efbed1b292fa6b4a9a6d065d1d`.
This verifies the placement rules and a host switch on the overlapping
layout. Chiron traversal and simultaneous regional occupancy remain open.

#### Regional native equipment pads

The host binds each multiplayer equipment row to the first active MCC13 BSP
that contains its position. A pad in a shared seam keeps its first owner.
The first visit stocks newly bound pads and later restocks use the map's
native timer in that BSP. An unclaimed pickup near its pad keeps its object
identity and avoids age-based cleanup while the BSP is parked. Carried and
displaced items return to the normal ownership and cleanup paths. Single-BSP
and legacy maps keep the original item scheduler.

Windows x64 `99d7d2129607ecbef12ee0f648536cfe85559d01632f61f16ff1db7519fddd39`
passed 65 focused BSP cases. On the disposable two-BSP MCC13 fixture
`a7538d9603877e1cffdc5fcbda8670f4eb2ff9d839eae034d7c0998f0eb83072`, both
native peers reported one unclaimed rifle (slot 552) from tick 30 through
210 despite the one-second interval. The host activated BSP 1 at tick 135.
The out-of-world control row never appeared in either peer's item trace.
Both processes exited normally. Independent log readback verified the
post-switch samples because the wrapper's fixed interval excluded tick 210.
The BSPs in this fixture use the same geometry. First activation in a
distinct region, shared-seam ownership, and carried-item restock are
covered by the focused harness. A live Chiron crossing remains open.

An unclaimed pickup still at its bound pad belongs to that BSP even when
a neighboring BSP contains the same coordinates. On a shared BSP switch,
the host disconnects the parked item from collision clusters and withdraws
its replica using the existing object lifetime messages. It restores that
same host datum when the owning BSP becomes active. Carried and displaced
gear follows ordinary item rules. No authoring field or packet changed.

Windows x64 executable
`2b7ff657738542c3298bb3779c534f4f67bd6fe8d9ea2b3d8a623400ef7aeb24`
passed 73 focused BSP checks. Two private Delta peers on disposable MCC13
fixture `8ecb01644739f8dbd038a993ada9b89b82e2f7522d948b15ac452f065cd3a1ff`
saw rifle slot 552 on its pad at ticks 30 and 60 in BSP 0. The host kept
slot 552 while the guest saw no rifle on that pad at ticks 90 through 180
across BSPs 1 and 2. At tick 210 in BSP 0 both peers saw slot 552 again.
The three BSPs used identical source geometry. Both processes exited normally.

#### Regional native vehicle homes

On hosted multi-BSP MCC13 multiplayer maps, each vehicle home binds to the
first BSP containing its pad. An armed timer stays recorded while that
BSP is parked. The host checks the vehicle's condition again before
respawning it after returning to the home. A vehicle with a living seated
player follows the shared crossing. AI-crewed vehicles keep their original
region when players leave. A failed replacement allocation leaves the old
vehicle and its scenario name intact.

On exact nineteen-region MCC13 `f0835f5e`, Win64 executable
`9ba51579ac1c4bf8d13b3645186ccf1543ae3d8ce9f34fea06cc1bd32d9d56cc`
verified a private offline Chiron round trip. The driver used E to board
the authored MP Warthog in slot 0. A camera command staged it inside BSP 0
at (707.800, 26.900, -17.550). Forward and reverse input then crossed
0 → 1 → 0. The driver stayed aboard, and the same vehicle slot returned to
(708.470, 27.042, -17.840). Delta Peer was disabled. Seven focused checks
passed, including an AI-only vehicle remaining with its original region.
That AI case and an independent passenger still need a native session.

A private three-peer Win64 check on exact `f0835f5e` used executable
`b8aacebdd58381859a1a5edbfbd4efefcfc2538be1cd2b48976dbd631f5e65f1`.
No account sign-in was used. The native lobby formed two teammates and one
opponent. All peers agreed on Warthog `e2710002`, driver seat 0, and BSP 0.
The passenger still had no Use action at (67.061, 36.096, -21.075), with
the Warthog at (68.099, 36.049, -20.689). No shared seam was attempted
with the passenger on foot. Use a reviewed native passenger entrance in
the next run. Free-for-all refuses an enemy passenger. Team Slayer requires
two teams at start, and its last player cannot change teams in play.

The exact nineteen-region cache `f0835f5e` passed a private Chiron Warthog
round trip on Win64
`fe4edde41235b71dd2573d883bc017ed1f8818b8d63b12b4b54d3dde27f78396`.
Three separate local processes formed a normal Team Slayer lobby with two
allies and an opposing observer. The host boarded passenger seat 1 and the
guest boarded driver seat 0 using E. The vehicle was staged wholly within
BSP 0 at (711.500, 29.000, -17.550). Guest keyboard throttle and reverse
then carried Warthog `e26f0000` through both markerless switches without a
seat change. All peers recorded BSP 1 with both riders at tick 2700 and
BSP 0 with both riders at tick 3480. There was no Delta account sign-in.
This verifies automated native shared-region traversal. The opposing
observer was in the respawn cycle at each switch. Independent occupancy
and human acceptance remain open.

The native seat gate now refuses new authoritative NPC boarding of a parked
vehicle, as it already does for players. An NPC seat attachment received
from the host can still replay on a client. The change passed twelve
focused transport-admission checks and Win64 compilation.

The Windows x64 vehicle harness passed all 97 checks, including an occupied
vehicle and allocation failure after returning to a home. On executable
`0ce46b08787d6d4909745fd28c039f3d058ea3e8eff9c35a6e7968e8809cc670`, a
private Windows dedicated server and native guest used a two-second vehicle
timer. The guest saw the Warthog move from its active pad at tick 60 and
its replacement (slot 545) appear at tick 120. The replacement retained
its scenario name and moved again before the host activated BSP 1 around
tick 150. Slot 545 stayed away through tick 270 with no replacement at its
parked home. A typed scenario object-name row was required for the scripted
moves. The disposable fixture uses identical geometry in both BSPs and has
SHA-256 `d4a1608374db71be93acda9106b7f9a58ed52e0dc804c655612402fd96a88c8f`,
CRC `ff631a4e`. The guest exited normally and the harness stopped the
dedicated process after sampling. Physical traversal and live return to a
parked home on the authored Chiron corridor remain unverified.

Regional vehicle homes also register when the gametype disables respawn.
An empty vehicle still at its assigned home stays out of the neighboring
BSP's collision and object replication, even in overlapping geometry.
Player boarding checks honor the same ownership. The vehicle keeps its
host identity and returns through native object reconnect. Occupied,
carrier-attached and displaced vehicles continue through the native path.

Windows x64 executable
`bbc47830a33e15d6ff4bfc5bfdf36d8b7b1195ed122a4b16e3608b646dfa8f22`
passed 13 focused vehicle and seat-admission checks. In the three-BSP
equipment fixture above, the host kept Warthog slot 0 across BSPs 1 and 2
and the guest received slot 0 again on return to BSP 0 at tick 210. The
rifle also retained slot 552. In the two-BSP occupied fixture above, the
native diagnostic staged the host driver. Both peers saw Warthog
`e2710002` and driver seat 0 at tick 60 and after the BSP switch at tick
75. Both runs exited normally. Guest-driven traversal and independent
simulation in distinct BSPs remain open.

Windows x64 executable
`407d38d80f0526ec6cb19636729291c7ab4741ff0f1f4b7426e4dd49969375d6`
passed a native guest-driven crossing on disposable MCC13 fixture
`e99d077d507ee1feb804d8ec76ed76e53b08f73545bb7846a2991d89d441b1d9`.
At 0.482 units from the driver entrance the guest received the enter
action and used E. Both peers saw Warthog `e26f0000` and guest driver
seat 0 at tick 150. The host stayed on foot in the seam. Guest keyboard
throttle carried the Warthog through the markerless switch at tick 343
on both peers. Both recorded the same vehicle, guest and seat at tick
360. The host saw it at (60.853, 34.880, -20.723) and the guest at
(61.228, 34.922, -20.723). Both processes exited normally. The fixture
used identical BSP geometry and two modified test starts. Return attempts
drew the farther guest start and stopped at the approach before boarding.
Guest-driven return, teammate passengers across a native BSP seam and
the actual Chiron map remain open.

### Eleven-region Damnation route and regional object state

Spark revision `8750c40` expanded the ten-region CE609 build to Damnation.
Exact cache SHA-256 `9531f157ddb0ff429e738a5b6f77835f3d18348194908556ecec9f0716101b53`.
Its single BSP uses 21.15 of 23.00 MiB of native tag memory and contains
54,188 collision triangles. On Windows x64 Forerunner `83a626f4` and
Chupathingy `c16096a8` (private OpenCE 44), one placement staged the host
before the Prisoner entrance. Normal input reached Damnation at
(659.370, -26.734, -18.206) and returned to Prisoner at
(579.410, -26.732, -18.206) in the same session. The guest moved 6.675 world
units independently on the main road. Maximum peer position differences
were 0.121 outbound and 0.113 returning over 35 and 34 samples, with guest
interpolation bounded to 31 ticks where exact ticks were unavailable.
Both processes exited zero and staging was removed.

The host now announces its BSP before streaming periodic world positions.
The client waits for the announced BSP before applying object, vehicle and
device snapshots, discards interpolation history from the previous BSP
and stops recording vehicle predictions while loading. On acknowledgement,
the host resends changed scene transforms and device positions that may
have settled during the load. The focused tests cover delayed packets and
duplicate acknowledgements. Native Windows x64
`46eb09e3b47b52e94d01414fe7ff3bea720c051f52b5351b05be812391c48dee`
ran the stock D40 foot crossing in both directions with two private OpenCE 44
peers. Both agreed on BSP 0 by tick 366 and BSP 1 by tick 432 and exited zero.
The native run verifies round-trip co-op on a real BSP switch. Live moved
devices across a boundary and independently resident BSPs remain open.

Continuous co-op BSP transitions now include native AI in the same vehicle
as a living player when the vehicle enters the selected switch volume.
The host uses the existing encounter detach/reconnect path. All 49 focused
BSP checks passed, including an unrelated vehicle, an unseated or dead
player, and a marked classic gather. Windows x64 build
`512878b3aeab5d3088ae6718758dcf3ddd5e7c32beab8bc5bc244c9ed977e93a`
ran private two-peer A30 on the unchanged stock cache above. A native Marine
occupied the Warthog gunner seat in BSP 1. A separate attempt put both
players in driver/passenger seats, but vehicle staging stopped before the
switch volume. A later disposable A30 copy put both players and a Marine
in the same Warthog, outside the approach. A corrected marker setup did
not keep the crew seated through staging. Live synchronized AI passenger
traversal remains open.

Stock D40 late-join playback used the unchanged cache above and Windows x64
executable SHA-256 `c135fe65ccb78cf583fafcf127f9a1251f70298a5367f4095694fda5c534497d`.
After the host walked through BSP 1→0→1, the first guest occupied slot 1.
A replacement guest reused slot 1 with a different biped after the first
guest disconnected. The replacement loaded BSP 1 at tick 1366 before its
first observed spawn at tick 1380. Normal guest input moved the biped from
(-24.501, 21.410, 0) to (-24.240, 21.019, 0), matching the host.
The host then walked across the seam into BSP 0 at tick 1536 and the guest
loaded it at tick 1539. Setup used scripts once to stage the host. The
crossings and guest movement used ordinary input in private loopback.

On a player queue slot change, the host clears the prior owner's pending
controls, input history and BSP acknowledgment. The client clears relayed
actions for that slot. Repeat registration of the current owner preserves
its active state. Both slot-reuse regressions failed before the fix and the
focused queue and BSP harness passed 49 checks afterward.

Co-op clients now skip periodic player snapshots while a host BSP change
waits for the existing main-loop load. The regression reproduced application
of destination state in the old BSP. The 36-case BSP harness then passed,
including snapshot resumption after load and after host cancellation. On the
same stock D40 cache, Windows x64 executable SHA-256
`9d77a862dc8aa0026cb45da0de23358422a7862fd805e68a8b49d00af265597d`
loaded BSP 1 before the late guest spawned. Ordinary movement took the host
across the next seam. Both peers switched to BSP 0 at reported game tick 741,
and the guest stayed on the floor near (-26.942, 21.399, 0). Both exited zero.
Map and executable hashes held and disposable staging was removed.

If a client load fails and rolls back to the source BSP, periodic player
snapshots now stay gated until its loaded BSP matches the host again. The
existing BSP and checkpoint harnesses passed all 46 checks, including failed
load and retry. Native loopback on the same stock D40 cache with Windows x64
SHA-256 `6f02d8a8fab2687b24a83da8ca79e06c516a54a0938701137a55c4afaeb3b5a5`
crossed normally at host tick 426 and guest tick 429. The guest remained on
the floor. Both exited zero, pinned hashes held and staging was removed.
The forced load failure was covered by the harness.

The host also checks queued infantry and vehicle prediction ticks against
each player's first input from the current BSP. A late source-region
prediction can no longer pass on the strength of a newer acknowledgment.
The packet layouts are unchanged. All 60 focused queue, BSP and checkpoint
checks passed. Native loopback on the same stock D40 cache with Windows x64
SHA-256 `c95f79a3fe88bde0fae08d3b1c08b60b7f2f1f9c5106fc9cb6ffa61c3ed6e70b`
switched both peers to BSP 0 at tick 450. The guest then walked from
(-26.942, 21.399, 0) to (-29.192, 21.417, 0), which both peers reported at
tick 570. Both exited zero, hashes held and staging was removed. The
late-sample rejection was exercised in the harness.

A later regression exposed the native fatal error before BSP rollback. Failed
destination loads now reach the existing source reload or return to the menu
if neither BSP is usable. Initial load policy is unchanged. Three refusal
cases failed with a fatal-aware harness before the fix. All 38 focused cases
passed afterward and Windows x64 linked.

The current Windows x64 engine (`6c935c9c6a7f11171f48f4a41e1ed3b1c6c2f0352b61b65545edb03227255db3`)
also exercised the refusal in a private native D40 co-op session. A disposable
copy with only the decoded BSP 1 header signature cleared rejected the request,
restored the opening cinematic BSP 8, advanced through tick 90, then loaded
valid BSP 0 on request. The engine exited zero. Stock D40 retained its hash.

The multiplayer HaloScript selector now records a requested BSP only after a
successful load or an explicit selection of the resident BSP. A failed menu
choice leaves the previously selected region available. The existing BSP
harness reproduced the first-selection failure and then passed all 39 checks.
The Windows x64 build linked. Competitive recovery is covered by the harness.

When authored exit volumes overlap, the co-op host now keeps the first
accepted route in scenario order and its gather marker through the deferred
load. A refused route still allows a valid alternative. The focused harness
reproduced replacement of the queued route and passed all 40 checks after
the fix, including legacy local priority. A Windows x64 build
(`abc5b2b1b4da3c46c1be48c9d3585407318ed0fb325d9508696d6f3b218cd3e4`)
also passed an unchanged stock D40 crossing with two private peers. After
one approach placement the host walked from x=-24.378 to -27.377. Both peers
reported BSP 0 at tick 366 and exited zero. The stock crossing exercises
the normal native path. Overlapping exits were exercised in the harness.

Dedicated co-op majorities now count any occupied route to the proposed BSP.
An overlapping exit to another BSP no longer hides that player's vote. The
existing vehicle-root, away-player and loaded-BSP checks still apply. The BSP
harness reproduced the missing vote and passed all 41 checks after the fix.
Windows x64 `58a684cbf62780cd2b81531da5637060693aa7d599facd476c8b08fcf753e855`
also started a private dedicated D40 campaign. One native client reached
tick 90 in BSP 8, and both processes exited zero. A live dedicated majority
crossing remains open. The inherited majorities are from `cf9fad600`.

The dedicated `coop_bsp_switch` event and player notice now follow a
successful native load. The host keeps the vote roster with its queued
destination and drops it on refusal or rollback. The existing event schema
is unchanged. All 41 focused checks passed, including no event on invalid
references or failed loads and one event on success. Windows x64
`6f3129053c03d645d8b79b9efe4ac1dda5c65ca07aabff02441d62659b51074e`
also passed a stock D40 listen-host crossing. Both native peers reported
BSP 0 at tick 366 after normal host movement and exited zero. The dedicated
event timing is harness-verified.

Development order remains two-region traversal, state preservation, bounded
multi-region residency, all 19 regions, then timerless Extraction across the
finished world. No gameplay acceptance exists for these new stages.

Both flagship modes also require one engine-owned persistent gear foundation:
weapon/ammo/armor/equipment loot, rarity/upgrades/capacity, stash/loadout choice,
authoritative pickup and loss, and crash-safe duplicate-resistant settlement.
Firefight may bank at defined milestones or evacuation; Extraction banks only
after successful escape and has no mandatory raid timer. Compatible recovered
equipment can cross modes. Spark authors discoverable loot and mode rules using
supported native tags; it must not write player stashes, invent awarded gear or
advertise a persistence endpoint that Forerunner has not implemented. Extraction
now consumes the shared weapon/grenade bank below. Finite built-in Survival can
opt into that same bank at its actual victory milestone; native authored Survival
can use the existing hub/evacuation controls with the built-in director OFF.
Endless built-in Survival also consumes the same native activation/return controls,
without a mandatory match timer. Windows/OpenGL owned-fixture evidence at
`build/native-delta-endless-evacuation-ready/result.json` records two authenticated
clients' physical on-foot returns, four unique banked weapons and a team outcome
only after both recovered. Its driver FAILS on a stricter occupied-point approach
after banking; validated records/native logs prove those scoped results separately.
`build/native-delta-endless-redeploy-ready/result.json` PASSES fresh-process
redeployment of the exact IDs and actual native weapons/grenade ownership.
Player/item/AI movement comparisons pass; original identity/seed files are
unchanged. Native aircraft evacuation in endless Survival, full Zombie outbreak/
progression, Spark mission composition, other platforms and human/hardware
acceptance remain open. This changes no authoring format or capability token.

The shared native gear reader in `game_modes.c` now feeds both Extraction return
reports and Firefight wave-clear reports before optional resupply. It reads real
host/local ownership, tag paths, slot selection, loaded/reserve magazines, battery
age and grenades; it refuses duplicate object references and excludes objective
weapons. Map name/checksum are provenance, not cross-cache content admission.
These snapshots are not a sidecar, disk format or client claim.

Persistence reuse review: pinned Faber `e4ffe0fe` has per-profile statistics in
`port/linux/game/firefight_stats.c::{get_active_profile_index, save_profile_records}`.
Its `write_xbox_text_file` uses an in-place Win32 `CREATE_ALWAYS` write; the record
tracks stats, not owned item reservations/settlement. Reuse the existing native
saved-profile boundary, not that writer as a crash-safe cross-platform stash.
Forerunner binds an offline/local-profile run to `player_ui_get_active_player_profile_index`
and the native enclosing directory returned by
`player_ui_get_path_to_local_player_profile_directory`. The index is an
enumeration slot (`saved_game_files.c`), so `extraction.c` also compares that
directory before publishing a return. Deployment needs an available saved
profile; losing/changing that identity settles the deployed run as lost. Remote
players and the local host of a Delta session require the inherited
`delta_peer_game_player_identity(machine,controller)`
with verified host-bound proof (`identity.bound`), not player names or self-reported
account claims. It already exists in `delta_peer_game.c`; the declaration is now
shared through `delta_peer.h`. The host now uses its verified account too, so
hosting versus joining does not select different account stashes. A missing or
unbound host proof cannot fall back to profile storage. The local host uses its
native `network_player_data.machine_index`: `distributed_player_machine` deliberately
maps remote clients only. Two distinct verified accounts now complete native
regression-fixture banking and process-restart reservation of the same equipment;
exact readback and remaining acceptance limits are in `TEST_EVIDENCE.md`.
Local profile and verified account owner domains
are distinct; this does not promise portable client-managed or cross-host stashes.
`xbox_files.c::CreateFileA` currently ignores `share_mode`; Faber's sharing-zero
open therefore supplies no process exclusivity here. `port_config.c` now checks
flush failure before its existing atomic replacement, but settings replacement
does not provide item reservations or competing-runtime ownership.

The owner approved native gear records and locking. `gear.c`/`gear.h` now provide
one bounded version-1 binary record per owner under the existing private save
folder (`private/gear/<owner-hash>.gear`), a stable separate OS lock, explicit
little-endian codec and SHA-256 integrity check. `posix_files.c` and
`win32_files.c` flush staging data and atomically replace the record; linked or
nonregular staging files are refused before truncation. No database, second
inventory network protocol, profile-path export or personal save migration.
`gear_reserve` now saves unissued phase 3 before native application;
`gear_confirm_deployment` records phase 1 after the grant, before any tick/input
can use it. Failed confirmation reuses `game_modes_inventory_revoke` to remove
only that grant's objects/grenades before refund. An unissued preparation refunds
on reopen even after an outage survives disconnect; a confirmed deployment
retains death/disconnect/abandonment loss. The version-1 layout and existing phase
0/1/2 values are unchanged; older readers reject phase 3 safely, so pending
preparations require the updated runtime. Legacy deployed records retain their
old loss policy. Spark never edits these private records. Saved escape escrow
rolls forward once on reopen;
published-but-uncertain writes retry the same intent rather than minting rewards.
These are implementation/automated checks, not power-loss or gameplay acceptance.

Native `unit_kill`, `unit_kill_silent` and `unit_kill_no_statistics` requests
block new equipment grants, recovery settlement and medical treatment until
Halo resolves them. Spark can keep using these native calls; operation helpers
cannot turn their requests into a living casualty or a successful gear return.
Death and eligible drops still belong to Halo, including
survivor pickup through native ownership. Bounded desktop co-op demonstrates
forced-death treatment interruption and replicated drops. The existing Windows
fixture now also proves two verified accounts choosing opposing native factions
and separate squads, actual projectile kill/death/loss, the victim's physical
weapon pickup, on-foot extraction/banking and fresh-process same-ID redeployment:
`build/native-delta-pvp-loot-fixed/result.json` and
`build/native-delta-pvp-loot-redeploy/result.json`. The weapon's native ownership
trace distinguishes it from another item with the same tag. This is not full
Spark Black Echo, simultaneous AI PvPvE, aircraft or six-client acceptance.
The starter-kit baseline is now extended by
`build/native-delta-owned-gear-transfer/result.json` and
`build/native-delta-owned-gear-redeploy/result.json`: verified accounts reverse
host/client roles, deploy a real previously banked pistol, transfer that exact
serialized ID through native PvP/drop/pickup/escape, then redeploy it under the new
owner after process restart. The defeated owner's incompatible stored rifle stays
byte-identical and all three owned IDs remain unique. Existing native owners,
account binding and record locks remain authoritative; no editor reward writer.
Source: `extraction.c::extraction_unit_pending_death`,
`extraction_update_run`, `extraction_medical_update` and
`game_modes.c::game_modes_inventory_capture`. No new authoring interface.

`game_modes.c::{game_modes_inventory_grenade_room,game_modes_inventory_weapon_compatible,game_modes_inventory_loadout_valid,
game_modes_inventory_apply,game_modes_inventory_consume}` reuse native tag lookup,
object creation, weapon drop/attach/delete and actual owned snapshots. Old carried
weapons are dropped as loot, not erased. Capacity is 32 stored weapons and two
selected deployment weapons; grenades withdraw only into native capacity.
Exact source cache name/checksum remains the default admission policy. Optional
host `game.shared_gear=true` / `HALO_SHARED_GEAR=true` lets
`gear.c::gear_item_available` select stored weapons from other maps or rebuilt
caches through the same native `game_modes_inventory_weapon_compatible` check.
Spark must compile the matching weapon paths into the target map with magazine
limits that accept the exact saved ammunition; absent tags, native objective
flags or incompatible quantities leave items safely stored. No tag import, save
version change, editor inventory format or new discovery operation. The current
target definition owns weapon behavior: matching paths do not prove identical
mod assets, damage, effects or upgrade semantics. Compatible choice, discard,
reserve/refund and recovered identity use the existing owner bank. Connected
source checks and Windows64 compilation pass; actual authored cross-map
deployment/recovery/Survival acceptance remains unverified. Rarity, armor,
equipment upgrades and arbitrary cross-cache asset equivalence remain open.

Spark may optionally add a powered touched-by-player `extraction_loadout` control
inside the return hub, outside activation. It cycles compatible stored weapons
through native player notices. The host saves the choice by ordering only
available items through `gear.c::gear_cycle_loadout` and its existing locked,
atomic version-1 record: the exact-cache subsequence by default, or the native-
compatible subsequence when shared gear is enabled. Reopening and Survival reuse the choice;
failed grants restore it and returned carried gear stays ready for redeployment.
An uncertain published choice is flushed on retry rather than cycled again.
Reload + Use, or the bound Flashlight + Use, cycles the compatible secondary subsequence, preserving
the selected primary; ordinary Use keeps cycling the lead pair. The first use
previews without changing either choice. Two available weapons have only one
secondary for the current primary, so the alternate gesture changes nothing and
writes no redundant save. `gear_cycle_loadout(session, slot)` reuses the same
locked record/order; no version, reservation policy or inventory packet changed.
`player_queues_new.c::update_client_loadout_modifier_held` reads the native queue's
existing full-player held Reload/Flashlight state after action latching; device interaction precedes
the body's current control publication. No duplicate input snapshot remains.
The terminal displays the pair and controls. Native keyboard interaction and
two-account ownership/reopening are checked separately from larger-stash
combination/deployment tests; physical-controller/VR acceptance remains open.
The existing Deploy control accepts either alternate gesture to leave all stored weapons
and grenades banked. Ordinary Use and automatic finite-Survival deployment keep
the selected stored loadout. `extraction.c::{extraction_loadout,extraction_deploy}`
passes that choice to the existing `gear.c::{gear_loadout,gear_reserve}`. A prepared
reservation always wins over a changed retry gesture. The version-1 record,
locking, settlement, death/disconnect loss and host identity requirements remain.
Native authored faction profiles still supply their ordinary kit; maps without
those profiles retain carried native equipment. No missing starter is invented.
Spark needs no new control, schema or writer: preserve its existing native kits,
pickups and objective/boarding/return gates. Successful escape can now accumulate
new carried items alongside the weapons left in the stash.

Bounded Windows64 native checks now cover two verified accounts protecting their
stored gear, a real three-item secondary choice and actual selected weapon tags,
independent objective/escape outcomes, accumulation and process-restart reopening.
The first bank and second-account continuation span separate sessions after two
driver failures; this is not uninterrupted Black Echo or aircraft acceptance.
Exact scopes and failures are in the current master checkpoint. Larger-stash
combinations and both faction-kit rollback remain automated evidence; controller,
VR and other-platform acceptance remain open. A later bounded Windows64 check
uses actual SDL virtual controller LB + X through both verified accounts, including
secondary choice, release/ordinary X, protected deployment and fresh reopening.
This is native controller-action evidence, not physical controller or headset
acceptance; approach still uses the existing keyboard/stick driver. The existing
`xinput_sdl.c::openxr_gamepad_read` reaches the same native actions without a new
XR binding/polling layer. Flashlight keeps its native toggle behavior; only a held
button modifies these two hub interactions, not a lamp merely remaining lit.
Default controller Flashlight is the white/LB action, but current native bindings
remain authoritative. Spark supplies no new marker/schema or controller state.
The same optional control now supports bounded stash management: crouch-use
previews the chosen stored weapon and ammo, then release/use again after one
second within ten seconds to discard exactly that item. Stand-use cancels a
preview. A previously confirmed, published save is finished on retry, never
presented as undone. Identity/body/life/hub changes invalidate previews. This
uses `gear_loadout_choice` / `gear_discard` and the existing atomic owner record;
it awards nothing, changes no grenades and does not touch deployed reservations.
Spark needs no new marker/schema or editor subsystem for this interaction.
`extraction.c::extraction_control_touched` / `extraction_loadout_notice` own the
terminal interaction and error/readback. Existing four-marker maps use the saved
compatible order, or the first pair for a new record, without requiring that
optional control. No new cache/schema field, inventory packet or Spark discovery
capability was added. Focused source compilation/workflows pass; native gameplay
acceptance remains open. Spark must include its native
`triggers_when` readback alongside deploy/activate, preserve all hub starts and
hand off a compiled native solo cache plus required resource caches. Do not import
personal stash records, synthesize grants, require a raid timer or run the built-in
Firefight director over authored encounters.

## Current code-reuse and ownership checkpoint

Current resupply ownership supersedes the historical parent-only rule below:
`coop_enemies.c::firefight_resupply_players` uses `game_modes_inventory_capture`,
including native unparented stowed items. During the built-in director only,
`players.c::player_add_equipment` treats a reset profile with both vitality
modifiers zero as equipment-only, preserving the biped's native vitality.
Classic and explicit-vitality profiles retain their old semantics; authored
HaloScript waves still own their rules and must not enable a second director.
No tag schema, authoring operation, gear record or packet changed.

Historical shared-equipment follow-up on `c6f9255c2`: native optional Firefight resupply
(`coop_enemies.c::firefight_resupply_players`) now requires actual weapon-parent
ownership, matching `game_modes.c::game_modes_inventory_capture` rather than
trusting a stale slot and generic attachment flag. Six focused checks, Windows
x86 incremental compilation and a private two-peer B40 one-wave/resupply smoke
pass; the stale-transfer path itself has fixture evidence only. No Spark schema,
native script, packet, authoring operation or persistent inventory file changed.
Authored encounters still own their waves and native pickups; Spark must not
enable this built-in director alongside its own. Durable inventory ownership/
settlement and the compiled Zombie Apocalypse candidate remain open handoffs.

Spark inspected read-only at `d56354bee4813ea3a311afe0ac48a9b378505c3a`, with
unfinished `World.tsx`, `GpuLightmapDraft.tsx` and `gpuLightmap.ts` work present
and left untouched. Its MIT license remains its own; no Rust/editor source was
copied into Forerunner or linked across repositories. The responsibility review
uses the already pinned OpenCE/Chupathingy foundation, Faber `e4ffe0fe`,
OpenH1 `baed7757`, and Mota's initially inspected `2467e708` sidecar source
(refreshed to `91099ce3` below) in the upstream matrix.

| Responsibility | Existing implementation and handoff |
| --- | --- |
| Native Firefight | Spark `crates/spark-core/src/firefight.rs::{native_round_plan, verify_native_round}` authors/checks encounters, profiles and the three `gs_*` scripts above. Forerunner's existing `source/hs/hs.c::hs_update` executes native scripts; `source/game/game.c::game_tick` no longer suppresses them during finite Firefight. `coop_enemies.c::firefight_update` disables its optional director once it finds any of those compiled bindings. The finite director's terminal-result gate prevents unrelated campaign wins from skipping its waves/result notice; native-script-owned rounds retain normal mission results. Other controllers still require the finite setting OFF. |
| Loadouts and shared equipment | Spark `firefight.rs::{native_player_profile_arguments, verify_native_player_profile}` emits/checks standard native starting profiles. Forerunner uses native inventories and `game_modes.c::game_modes_inventory_capture` for both mode reports. Reuse that boundary; do not import Spark's preview director or turn a starting profile into a persistent stash. Durable owner-bound reservations/settlement, rarity/upgrades and full inventory UI remain open. |
| Extraction | Forerunner `extraction.c` owns per-player host/local control/volume state and consumes `gear.c` reservations/settlement through native equipment helpers. Spark authors the four required names through `src/nativeLogic.ts::extractionLayout` and `crates/spark-core/src/native_logic.rs::{scenario_commands,compile}`. Optional `extraction_loadout` cycles a compatible pair. Supply all hub starts, powered touched-by-player terminals, continuous physical route and compiled cache handoff; no editor or launcher is duplicated. Native pickups/AI and inherited co-op replication remain owners. Compiled/automated source behavior is not native multiplayer Extraction acceptance. |
| MegaWorld and baked content | Spark `megaworld.rs`/`megaworld_build.rs` own source identities, assembly and native output. The earlier inspected `gpuLightmap.ts::bakeGpuLightmapDraft` produces a direct-light draft, not native lightmap tags; that historical finding is not current native-lightmap acceptance. Forerunner keeps its native BSP/cache/collision/renderer/resource paths; simultaneous bounded multi-region residency is unfinished. A preview/GPU draft is not a new accepted engine format or proof of 19-region traversal. |
| VR, voice and Forge | Continue the existing OpenXR/bgfx renderer adapter using pinned OpenH1 transforms/interactions, the inherited Delta/Opus/Halo sound path, and compatible Faber/Mota placement behavior. Do not remove OpenCE browser/guest voice paths as duplicates of native Delta voice: they still have distinct callers/build gates. No second renderer, VOIP stack, sidecar format or cross-repository build dependency was added. |

The existing network co-op host director in `coop_enemies.c::firefight_update`
also supports optional map-start `network.firefight_wave_growth` (default zero,
valid 0..32). Each cleared built-in wave adds that many initial enemies up to
the existing 32-body tracker. Wave arithmetic is bounded before multiplication,
including endless runs; carrier children still share capacity and native
placement/allocation failures abort. This is UNVERIFIED source in the same
director/AI/replication path, not a new population capability. Spark's native
scripts still disable it and retain their own authored composition/progression.
No export format, network field, global pool or supported discovery changed.

The same director
now reads map-start `network.firefight_wave_limit` (default 3, zero repeats until
defeat/exit) and `network.firefight_initial_enemies` (default 2, valid 1..32).
Zero-limit progression adapts pinned Faber `firefight.c::firefight_update`'s
`set_limit` policy without adding its separate round/set engine or packets.
Native script ownership still disables this entire director, including these
options; Spark's authored scenarios retain their own HaloScript rules. Larger
counts need native room/resources and share the unchanged 32-body tracker with
carrier children; failure aborts rather than dropping untracked enemies.
`coop_enemies.c::coop_enemies_firefight_track_spawned_unit` can now reuse a
completed dead entry when the table fills. It preserves the currently spawning
parent, every living entry and every pending native carrier burst; death/damager
metadata resets without repeating score or removing native corpses. Windows64
compilation and focused real-source checks pass. Two authenticated Windows/OpenGL
clients now exercise reuse in the intact owned native Library cache: seven
carriers, 26 native children, 33 cumulative tracked births/final deaths, score
3,300 and two independent banks/four unique weapons. Existing player/item/AI
comparisons pass. `build/native-delta-carrier-reuse/result.json` distinguishes
those native results from its FAILED observer regex (which counted `c` in
`child` as a parent). This does not prove 33 simultaneous tracked bodies or
large-horde performance. A preceding two-carrier run also preserves native
casualty loss with no reward. Neither encounter was rerun to hide driver failures.
Carrier authoring still needs real unit/actor tags, native death-animation spawn
behavior and infection/swarm dependencies. The retained CE609 fixture lacks that
complete set. Installed Invader cannot reconstruct the native Library carrier's
`characters\floodcarrier\effects\body destroyed.particle_system`; that conversion
failure was preserved, not bypassed/substituted. A valid target-specific compiled
CE609 handoff remains required for Spark carrier acceptance; no authoring/engine
format or discovery capability changed, and no Xbox hardware support is claimed.
Two authenticated Windows/OpenGL clients do pass native combat-form fighting,
final deaths, finite victory and four unique banked weapons in
`build/native-delta-flood-combat/result.json`; the existing aim diagnostic is used.
This is not full Zombie, huge-horde, human or other-platform acceptance. No new
authoring format/capability or global native population limit is introduced.
Dead bipeds no longer count as standing occupants in the reused spread helper;
full queries remain conservatively occupied. No bodies/loot are deleted by
this placement check. Loaded Flood variants can use existing actor selection,
but this is not accepted Zombie outbreaks, dynamic objectives or huge-horde/
128-player proof. Optional desktop host `network.firefight_gear` now reuses
`extraction.c`'s owner sessions, native grants, loss and escape escrow. It is
frozen at map start. Finite rounds keep victory recovery without a hub. With the
existing valid Extraction hub, players may also activate, hold the ten-second
signal zone, return alive, bank carried equipment and redeploy using the native
deployment control while others continue. Zero-limit endless gear requires this
valid recovery interface before opening/reserving any stash. Use repeatable,
touched-by-player `extraction_deploy` / `extraction_activate` controls, optional
`extraction_loadout`, and `extraction_zone` / `extraction_return` volumes. All
authored player starts must lie in the return hub outside the activation zone;
keep the existing named spawn encounter/actor placement safely away from it.
No new marker, authoring format, JSON importer or RPC is needed.

Source: `extraction.c::{extraction_bind,extraction_control_touched,
extraction_update_run,extraction_survival_evacuation_ready}` and
`coop_enemies.c::firefight_try_evacuation`. Only completed native recovery and
physical return of every living player may give the existing director an early
team-evacuation result/lobby return. Individual banking does not end other active
runs or automatically redeploy that owner. Pending writes, zero survivors,
incapacitation, stale ownership and restored worlds cannot complete evacuation;
finite defeat/abort during activation never awards gear. Actual finite victory
still recovers living players, including an in-progress activation. Shared
lives, owner identities, native inventory consumption, escrow, records and packets
are reused. Source workflow checks and Windows64 compile pass. Native stock B40
endless combat passes through two clears/third wave with gear requested, but
stock B40 has no recovery hub: it does not prove the authored evacuation loop.
Spark must supply that compiled native hub/encounter for gameplay acceptance.
Specific Zombie/Survival evacuation, bank reopen, hardware/platform and full
Survival acceptance remain open; this is not an independent squad quest system.

## Persistent operations: next native handoff

Graphics requirement clarification: retain Spark's native GPU-baked BSP/material
content and its target limits. Forerunner's reused Faber `display.shadow_limit`
changes only native runtime shadow selection; it requires no new authoring field
or cache conversion. OpenH1's reviewed ray-query/world-space AO and enhanced
lighting remain pending runtime integration, not advertised Spark capabilities.
The owner has explicitly authorized that adaptation in the existing renderer.
The current native Video presets and shared per-pixel model-lighting connection
require no new Spark schema, compiled-map handoff or lighting asset. They have
focused compiled-source evidence, not native map/stereo/target acceptance.
bgfx still lacks HDR. Its inherited model Light effects now have a source
connection to the native selected-light mask, shaders and volume-texture cache,
with capability/resource/async fallback; actual GPU/stereo output is unverified.
No new Spark lighting data, fields, asset conversion or authored-map requirement.
The new shared pre-HUD FXAA pass uses native render targets and requires no
authoring/cache change. Its source/lifetime checks pass; rendered/stereo output
is unverified. Optional OpenXR MSAA now resolves two owned eye targets through
that same renderer, with capability/resource fallback; compiled lifecycle checks
use GPU fixtures, and headset output/cost remain unverified. No authoring change.
SMAA/SSAA and World/ray-query AO remain separate unfinished work.
Its ambient-only AO must preserve baked self-occlusion rather than darken native
lightmaps twice. No new editor, lighting asset format or dependency on an upstream
checkout was introduced. See `UPSTREAM_FEATURE_MATRIX.md` and `TEST_EVIDENCE.md`.

The owner's [complete operations directive](docs/forerunner/PERSISTENT_SPARTAN_OPERATIONS_2026-11-14.md)
adds **Operation Black Echo** as the first operations acceptance map: deployment,
rescue, native enemy encounter, technology pickup, escalation, physical extraction,
durable reward and redeployment. It then requires independent squads of at most
six, agreed temporary alliances/PvE/PvPvE rules, interruptible downed-but-alive
revival, true-death looting and reconnect-safe ownership. 128 players and two
concurrent connected regions before all 19 remain proof targets, not capabilities.

Read-only review of Spark `d50b6fa35c747498036a31ba830670665585aee7`
finds Black Echo in `src/creatorStudio.ts::blackEchoMission` / `addBlackEchoDraft`,
ordinary HaloScript in `src/haloScript.ts`, native logic/readback in
`crates/spark-core/src/native_logic.rs`, and encounters in `firefight.rs`.
Its 15 November native milestone in `docs/RUNTIME_INTEGRATION_20261107.md`
records an MCC13 cache with SHA-256
`1773f672708b0aecb629517874f0c143e6ca48bdfc388b653ad91eb4d25d4d2b`,
four compiled groups, normal 1 / insane 2 actors each, five scripts, seven globals
and nine HUD messages. Spark removed that disposable compiled cache and SDK;
Forerunner has no retained playable Black Echo package from that milestone.
That MCC13 compilation also does not satisfy the current CE609-only
`game.start_map` interface by renaming the cache. Supply a retained CE609 solo
cache and its native resource banks for that existing startup path, or review
the existing MCC launch path separately; do not advertise format compatibility
from the disposable CE fixture alone.
This supersedes the older statement that Black Echo authoring was absent.
Read-only refresh at Spark `ac3f1440fad9d7a854f1627202efeb481b2b996c`:
`src/haloScript.ts` implements `weaponOwned` by scanning actual native
player inventories, and `forerunnerExtractionSettled` by a guarded dormant
`forerunner_extraction_complete` callback. It powers `extraction_activate` off
until earlier objectives finish. `creative.rs::verify_native_mission` requires
CE609 for that callback, actual placed technology with the exact weapon tag ID,
and nonempty starting profiles with technology absent from every initial loadout.
These source interfaces match Forerunner's current native ownership/settlement
path; Spark need not implement its own stash writer or revive a manual volume
substitute. Its actual native editor/build candidate is now
`08389ed43814960ddfdfcb401746f277f6a038e2e413e2a26ac8339703cec514`, CE609 solo,
106,368,008B. Forerunner reproduced the exact cache and independent scenario/HSC
readbacks using the committed `scripts/test-firefight-native.mjs` recipe. The
two-account operation in `build/native-spark-black-echo` passes native combat,
rescue, ownership-based collection, optional Flood, defense, escape/bank/callback
and process-restart equipment redeployment. This supersedes the missing-CE-cache
blocker above, without certifying the older MCC package or full expanded mission.
The current candidate has no vehicles or vehicle palette. Next authoring gate:
native transport/seat/pilot/flight/camera content, then actual faction gameplay.
Spark's
scenario globals are shared world state, not independently scoped squad quests.
Do not substitute editor-only JSON, shared global scripts or a second quest VM
for independent authoritative squads.
Faction guidance uses existing `activate_team_nav_point_flag/object` and matching
deactivation calls. Forerunner now retains received markers in its existing
co-op cache and refreshes the changed local viewer after faction selection:
`network_coop.c::{network_coop_note_nav_point,coop_refresh_nav_points}` and
`hud_nav_points.c::hud_clear_player_nav_points`. No packet or authoring schema
changes. Windows64, 12 connected cases/four defect controls and two real Delta
owners' native selection/swapping pass; the final 54-second/58-item comparison
has no divergence. First attachment, same-team respawn and recovery preserve
native guidance (focused checks; native restore acceptance remains open).
Team markers are shared by faction; this does not provide independent six-member
squad membership, separate quest globals or squad-specific objective text.
Native authoring requirements demonstrated by the disposable CE mission:
transplanted multiplayer content does not automatically make human-team Marines
friendly to player-team Spartans. Supply native `(ai_allegiance player human)`
unless the inherited campaign already establishes it. Escort encounters also
need reachable navigation/firing positions inside their actual rescue volume;
`encounters.c::encounter_update_follow` also requires migration-enabled squads
with firing-group masks and a nearer destination squad. A single default squad
with zero masks does not follow merely because `ai_follow_target_players` was
called. An explicit native `ai_migrate` to a return squad is another supported
authoring route; it must still physically reach the volume. Preserve native
allegiance, combat and movement; do not globally force factions friendly or
replace rescue/technology ownership checks with volume entry.
Native faction-team handoff now preserves authored `ai_attach <unit> <encounter>`
and `ai_set_team <encounter> <team>` assignments in co-op. Exact runtime paths:
`source/ai/actors.c::{actor_attach_unit,actor_set_team}`,
`source/game/players.c::{network_player_reconcile_coop_team,network_player_attach_unit}`
and `port/linux/game/network_objects.c::{distributed_host_update_objects,distributed_client_apply_change}`.
The existing reliable description carries the native team; no new packet or
editor save format. The two-account native command smoke in
`build/native-delta-allegiance-rejoin` verifies assignment, live changes, rejoin
and restoration of ordinary co-op, not a finished faction mission. Spark must
use valid native encounters/actor dependencies and host-owned player references;
`(players)` list order is not a network-slot identifier. A reconnect creates a
new body requiring the operation's role assignment. These calls do not select
a biped, grant faction equipment, establish independent squad objectives or
choose a dropship. The full selection/role policy and those gameplay gates remain
engine work; do not expose this as completed UNSC/Covenant operation support.
Optional transport contract (verification is scoped below):
name native vehicles `extraction_pelican` and/or `extraction_spirit`. Declaring
either enables mandatory boarding for Extraction evacuation; invalid/duplicate
vehicle bindings refuse admission. Native player/human teams use the Pelican;
Covenant uses the Spirit; a missing faction craft never falls back to foot escape.
`extraction.c::{extraction_player_dropship,extraction_return_ready,extraction_at_return}`
requires a live, correctly named vehicle and a valid actual native seat while
the craft is in `extraction_zone`, then continued boarding until the craft reaches
`extraction_return` outside the LZ and the native cinematic has ended. Ship identity
uses the full salted handle; leaving/changing ships or factions cancels boarding
credit. The existing escrow/consumption/bank path then runs once per player.
Spark owns the real approach, usable seat entry, pilot/flight, camera/audio and
insertion/objective scripts. Keep the craft alive at the return hub through the
cinematic and settlement. Optional void scripts `forerunner_pelican_complete`
and `forerunner_spirit_complete` receive a wake after an actual boarded passenger
has durably banked and the connected crew has settled. The banked arrival
survives its owner's disconnect. The ship must be at the hub with the cinematic
finished and satisfy the native landing check if a landed group is authored.
Unrelated field players and another craft do not delay release. Full salted
handles prevent replacement ships inheriting completion. Actual LZ boarding
rearms the next trip. Authored
handlers must remain wakeable for repeat trips; a finished one-shot script is not
restarted by native `wake`. These crew handlers may be dormant, or continuous
with `(sleep -1)` first on each pass. The whole-operation callback remains
dormant-only and one-shot. The optional `forerunner_pelican_aborted` and
`forerunner_spirit_aborted` callbacks rearm a living aircraft after it returns
from real field boarding with no successful bank or unresolved connected crew.
Use these callbacks to release the flight script after the loss or departure of
the entire boarded crew. The aircraft waits for physical boarding at the field
landing zone while a completed managed call is active. The template uses
sleeping continuous crew/
camera handlers, one startup pilot setup and a continuous trip coordinator. It
keeps boarding closed at return until the previous passengers have disembarked;
the next insertion follows actual gear/seat readiness rather than a stale shared
deployment-control position. An already-cleared player on foot at the LZ may
reuse the powered native call control to recall a transport after the host
checks its current gear owner. Use an on-button call control for an idempotent script
signal; ordinary native switch behavior is preserved.
Source: `extraction.c::{extraction_transport_completions,extraction_wake_completion}`.
Windows64 compilation, six connected crew cases/two defect controls and native
fixture HSC compilation pass. Native insertion/boarding evidence is recorded below;
evacuation flight, durable aircraft-return callbacks and full repeat trips remain
unverified.
Missing faction craft bindings now refuse selection/recall without reserving gear
or promising a hub escape. Hub-only prototypes retain their existing role choices.
The repeat-trip continuation passes 19 focused workflows/two defect controls and
Windows64/native script/cache compilation. `build/native-delta-crew-cycle` verifies
two-account insertion plus three explicit presentation-only camera wakes: insertion
repeats and departure plays twice, with both clients entering/leaving cinematics.
Native settlement remains parked/false and gear stays at risk. Comparisons pass
for 73 player seconds/77 item snapshots. These camera probes do not prove aircraft
departure, return banking or a complete second flight.
Final missing-craft guards are compiled/automated only. Spark read-only revision
`d8136fabadb342725b652cb0e1dd387660a56549` adds native camera/patrol authoring and
rebuild workflows; its `src/nativeCutsceneCamera.ts` preserves native radian
orientation/FOV. Forerunner consumes native cameras through the existing path;
authored approach/landing/departure content is still required for flight acceptance.
Release/unload a returning craft after its crew callback; the owned Pelican script
now uses it. No new JSON, launcher, camera system or quest/reward writer. Current
hub-only prototypes retain their old path and are not finished dropship Extraction.
Optional native device groups `extraction_pelican_boarded` / `extraction_spirit_boarded`
provide host-derived boarding readiness to ordinary `device_group_get`. Author
unique dedicated groups, initially zero, with matching named ships; do not share
them with deployment/activation/loadout/faction controls' power or position groups.
At the hub, deployed members of the participating crew still there must occupy the assigned
craft. At the LZ, requesting members of a participating crew must finish
activation and hold valid boarding receipts/seats. With authored squad selection,
the actual passengers identify participating squads and their current operation
epochs. An unboarded independent squad of the same faction cannot hold this
departure at either pad. Squads that actually share the craft still participate;
stale operation passengers refuse departure. Unsquadded crews retain the previous
whole-faction wait. The runtime derives this through existing run/seat state,
without a flight registry or new packet. Other factions and unrelated
field operations are excluded. Empty crews, pending death, incapacitation, invalid
ownership, cinematics and flight between pads do not authorize a new departure.
The signal only coordinates flight; it grants no equipment or banking authority.
A ship with this group also reserves its native passenger seats for players with
a confirmed deployment. At the hub the player must deploy before boarding. At
the matching field landing zone, the player must complete the extraction
countdown and any authored squad objectives before boarding. If a matching
landed group is authored, the craft must satisfy the native landing check.
Keep the named hub, field and return volumes distinct. Managed ships reserve
seats marked Driver in the native vehicle tag for the authored AI pilot.
Players receive boarding and recovery credit from valid passenger seats.
Halo still checks occupancy, animation and physical access. Native AI crew
can board through ordinary scripts.
Seventy focused transport cases and Windows64/native HSC compilation pass.
`build/native-delta-squad-transport-seat/result.json` now verifies two authenticated
one-player squads' separate insertions and both serial evacuations/banks. The
first banks while the second stays ready in the field, then the pilot serves
the waiting pickup without another insertion. Both owners bank two distinct
items each and their own squad completion callbacks fire; 398 player seconds/
402 item snapshots pass existing synchronization checks. Earlier fixed/replan
attempts remain partial input evidence. The corrected controls preserve their
initial route and approach the actual native seat point for evacuation; native
`units.c::unit_find_nearby_seat` accepts either that or the entrance-animation
point within the unchanged range. No boarding, collision or bank gate bypass.
The second crew's final hub disembark/redeployment, full Black Echo, six clients,
Spirit serial dispatch and private presentation remain unverified in this run.
Optional dedicated groups `extraction_pelican_landed` / `extraction_spirit_landed`
publish actual native ground contact (five ticks before parking), upright attitude
and settled linear/angular motion. Native hover preserves the actual grounded
collision flag and parked pose; it does not manufacture a touchdown. They are host outputs, initially zero, with the same
unique matching-vehicle and control-group isolation rules. Binding one also
requires that faction's aircraft to be landed for native player seat admission,
credit for field boarding, and seated hub banking. The landed and crew-ready
outputs use the same native craft and landing sample. Crew-ready also requires
the eligible passengers to be aboard. Maps without the optional landing
group retain their existing crew-readiness contract.
Managed crew readiness checks each still-attached player before authorizing
departure. At the hub it waits for any banked passenger from the prior trip
to disembark. At the field it waits for a seated passenger whose operation
became ineligible to recover eligibility or disembark. Boarding and exit use
the inherited seat state and native `vehicle_unload` path.
Both premature-departure cases reproduced and passed after the fix, with
142 focused checks in all. Windows x64 admitted `fn_sqops@ce` through tick
330 in a native smoke. Live two-account Black Echo remains open.

Spark must wait for both the correct pad volume and this landed output before
opening doors or reporting arrival. A volume, hover command or elapsed timer
does not establish a landing. Source: `source/units/vehicles.c::vehicle_is_landed`,
`extraction.c::{extraction_return_ready,extraction_at_return,
extraction_transport_crew_ready,extraction_transport_readiness}`.
No packet/save version or second pilot system is added. Native pilot support is
opted in through existing human-plane tag AI throttle (>0..1), positive avoidance
distance and pathfinding radius (at most 12 units): authored hull clearance,
slower final approach, bounded pitch and native stop/descent controls. Legacy
fighters and unconfigured/recorded planes retain their previous control.
Use native keep-moving cruise points followed by a stop-at-point landing route;
author cruise/final coordinates for the configured aircraft's native world origin,
not its offset pilot seat. `actor_moving.c::actor_move_sample_plane_position` is
called from the current native driver-input update; eyes/perception stay native.
Final grounded arrival uses the existing native `actor_destination_tolerance`,
horizontal aircraft-origin distance and actual collision contact. Idle descent
does not cancel a valid native recovery path. Author final stop radii appropriate
to the physical hull (four units for the owned Pelican), without enlarging hub/LZ
settlement volumes. The tracked `tools/fixtures/extraction_transport_native.hsc`
reuses its insertion and extraction legs as native static helpers. At the hub its
existing loop serves a seated insertion crew or a pending field call, allowing
another insertion while a squad remains deployed and a later pickup without a
new insertion. Keep the call control available to deployed squads; do not reset
it every time another trip starts. Native readiness still precedes departure,
and durable banking plus actual disembarkation precede reuse. This is a shared
aircraft sequence, not concurrent per-squad aircraft or private cinematics. It
uses native object-relative insertion/departure cameras. Invader angle/FOV inputs
are radians; derive orientation using Halo's `matrix4x3_rotation_to_angles`
convention for the desired forward/up vectors rather than assuming yaw/pitch/zero
roll preserves a level camera. Spark's existing `engine_machinima.rs` and
`scenario_logic_readback.rs` already use native radian camera data.

Live Machinima uses the native local director and one private save-root
bookmark. On supported desktop sessions the operator can fly the camera,
park it while controlling the character, and recall the saved pose. The
director releases the view when a second machine connects. Spark can
continue using the existing native cutscene point and HREC import workflows.
In Network Setup > Recordings, enable Record My Games and Player View
before starting a solo campaign, joining or hosting. The desktop player
view is off by default. For private solo campaign capture, the first
local view supplies the clock. No server or network game is needed.
Record My Games alone captures the detached Machinima camera while
active. Return to the recorded mission and BSP and press Alt+P to
finish and review a take. A checkpoint rewind, campaign BSP change or
reader capacity boundary starts a new file. Multi-BSP campaign takes
carry record 21 on every camera sample and require that BSP to be active.
Unlike a multiplayer regional preview, playback never requests a campaign
BSP change. See camera_recording.solo_campaign in the desktop catalog.

Camera Recording also reports automatic splitting in
`camera_recording.private_segments`. Private multiplayer hosts and guests
start a new HREC at a tick boundary before the decoded byte or frame limit
is exceeded. Each segment contains its own map identity, tags and snapshots.
Open each file separately with Older film or Newer film. Do not concatenate
binary blocks across files. Server archives retain the original lifecycle.

Spark can discover the option as camera_recording.player_view_setting
(network.record_player_view). It records the first local player's actual
camera during ordinary play, including on a joined client. With Player View
off, the original detached Machinima host capture remains available.
The engine writes the native operator view into the player's opt-in private
HREC v2 recording as optional record type 20. A 44-byte little-endian
payload contains a u32 game tick followed by ten f32 values in this order:
world position XYZ, forward XYZ, up XYZ and the rendered vertical FOV in
radians. A four-byte payload contains the end tick of the shot. A gap can
also end a shot when the render loop misses a boundary. Values are captured
from the rendered camera, including roll and effective vertical FOV.
Spark can map each contiguous shot into its existing Director timeline
when record 20 is present. Keep the basis vectors and distinguish the
rendered vertical FOV from the native script camera's input lens.
Network Setup > Recordings > Actor Poses (off by default) adds private
model snapshots to Player View or detached Machinima takes. Discover
camera_recording.actor_setting (network.record_actor_poses) and actor_record
(22). The writer samples every three ticks when a camera is available and
on cuts, including missed renders, camera restarts and region changes.
Playback and timeline seeking respect tick spacing across missed renders.
Cut navigation skips these gaps unless the pose or BSP also changes abruptly.
An explicit camera
stop excludes the inactive interval. Extra poses increase size and reduce the
duration that fits within the existing file and decode limits.

Record 22 follows the corresponding camera tick and its optional BSP.
The little-endian header is u32 tick and u16 actor count. Each actor starts
with a 44-byte header. Fields in order are u32 object handle, u16 model
name reference (record 5), u8 node count, u8 object type (0 biped, 1 vehicle,
2 attached weapon), four f32 values for world bounding center XYZ and
radius, eight region permutation bytes and four RGB8 change colors.
Each 16-byte node contains three signed i16 offsets from the center in
1/2048 world units, four signed i16 quaternion components XYZW divided
by 32767 and a u16 scale divided by 4096. Resolve models by name on the
exact loaded map. Object handles only associate poses between snapshots.
Never resolve a recorded handle against the live game. Playback interpolates
matching nodes between snapshots and stops interpolation at cuts. No actor
track is needed to read older camera takes. A consumer that only imports
camera tracks can skip record 22 by its payload length. This describes
runtime playback and the wire format, without claiming editor actor import.

Optional private record 24 (`camera_recording.loose_weapon_record`) follows
record 22 at the same tick when Actor Poses is enabled. It uses the same
layout for unowned type 2 weapons, including weapons in flight. A zero count
clears the floor. When absent, preserve the map's live loose weapons as for
older films. All pose records share the existing 192 KiB snapshot budget.
Interpolate each track independently so pickups never blend into hand poses.
Export take retains both tracks. Public recordings exclude both.

Private record 25 (camera_recording.projectile_record) uses the record 22
layout with object type 5. Actor Poses captures modeled projectiles on
each available camera tick, independently of the three-tick unit cadence.
Actor and weapon snapshots get first use of the shared space. A zero count
clears the flight track. Never carry a projectile across missing samples,
cuts or regions. Export take preserves this track. Public copies omit it.
Older films without this track preserve the previous rendering behavior.
These are historical model transforms. Particle trails, explosions and
simulation events are outside the track.

Private PC takes optionally include Game Audio under Network Setup >
Recordings. Discover camera_recording.audio_setting (network.record_game_audio,
default off) and audio_record (23). Enable Record My Games and Player View
or use the active Machinima camera. The source is the native game mix
before player voice chat, with no microphone or desktop capture. The public
record filter omits this track. It can add 5.76 MB per minute before compression.

Record 23 follows its camera sample at most once. Its payload is a matching
little-endian u32 tick then 1 to 6000 signed PCM16LE stereo frames (left
then right, 24000 Hz). Each packet ends at its camera tick. Right-align it
within the preceding interval, leaving missing audio silent. Ignore unknown
record types by length. Review follows camera playback speed with pitch
changes, clears pending audio on seek and pauses the track with the camera.
This is a recording of the original mix, not spatial re-rendering.

**Exporting a private take.** On PC open the matching Solo map, press
Alt+P and click Export take. Keep Camera Review open until it reports
Saved in recordings / exports. Closing early cancels the export. The
camera_recording discovery object exposes take_export, take_folder and
take_scope. Keep exports private. They can contain identifiable performances
and the game soundtrack. No publishing or transfer is automatic.

The HREC v2 export is a separate file under recordings/exports. It contains
the map identity, a new game header with empty server and game-type fields,
model references, operator camera and optional BSP, actor and game-audio
data, and a normal end marker. It excludes chat, player records, addresses,
match telemetry and moderation. A recovered film exports its readable
samples without rewriting the original. To reopen in Forerunner, place
the exported .hrec in recordings with a unique name and enter Camera Review
on the identical map. The recent-film selector considers eight files.
Spark's camera importer can use the operator track and skip unknown records.
Its 64 MiB input limit and camera key limits still apply.

Regional takes add optional record 21 after each pose. Its six-byte
payload is the same u32 tick followed by a u16 compiled BSP index.
Native Camera Review uses that index for the view and treats a BSP
change as a cut. Older readers can skip record 21 and still import
the poses from record 20. The recorder omits both records from public
copies. For the record 16 map identity, family 5 identifies
a locally loaded MCC cache and carries the exact 32-byte map SHA-256. The
other family values keep their established hash conventions.

**Regional import handoff, 12 December.** Spark 79276723's existing
`src/hrecTake.ts` read the real private take in
`build/regional-camera-review-verified`, SHA-256
`e6de4709e9a6c66b5cee05a006b70c4559e9c5b0cb8a1c278cdf01524b9a3071`.
The map identity matched fcfe9d44 and all 2,020 operator ticks had a
matching record 21. Native Camera Review cuts between BSP 0 (44–1473)
and BSP 12 (1474–2063). Spark's full operator import produced one
63-key track with zero cuts. Its existing trim and key routines produced
64 and 60 keys separately with matching endpoint positions and finite
lens and basis values. Spark should associate record 21 by tick and split
before key reduction even on a continuous camera path. Preserve both
boundary poses and the existing fallback for older takes without BSPs.
This is importer evidence. The ordinary editor round trip remains open.

**Regional camera import, 20 December.** Spark's HREC v2 importer now
attaches optional record 21 to the corresponding record 20 pose by tick,
including across blocks. Reject unmatched, duplicate and invalid region
records. Preserve both endpoints of a regional cut before thinning the
operator track. Set cut easing on the outgoing key. If the required keys
exceed the budget, trim the source range. Legacy operator takes without
regions retain position and orientation detection. The editor requires
100 ms per key, so closely spaced cuts can still stretch short takes.

Reopening the same e6de4709 take via Spark's camera serializer and parser
preserved 63 keys and one cut at 47,667 ms (tick 1474). Seeking to the
cut, back one millisecond and forward again matched recorded positions
on both sides. This covers the import and timeline APIs. It does not
establish desktop UI acceptance or regional actor playback.

On supported Solo maps, Pause > Camera Review or `Alt+P` opens native
camera review. The director selects a recent private HREC whose
map identity matches the loaded cache. The active shot renders in the
native scene with the simulation paused. The panel selects older or newer
compatible films and scrubs by clicking the timeline. The controller
uses A to play or pause, the D-pad to step or adjust speed, the bumpers
to change film, X to toggle the panel and B to return to the game.
Keyboard controls are `Alt+K` for play or pause, `Alt+Arrow` for step or
speed, `Alt+Home` and `Alt+End` for the endpoints, `Alt+Page Up` and
`Alt+Page Down` for film selection, and `Alt+T` for the panel.
`Alt+P` returns to gameplay. An interrupted write can be reviewed
through the last fully validated block. The panel marks that take
`RECOVERED`. Playback leaves the original file untouched and does not
finalize it for Spark import. Bad compression, invalid records and map
mismatches still fail. Regional review requires BSP metadata for every pose. The camera uses the recorded BSP
while the player stays in the current simulation region. Optional actor
poses replay third-person models. Historical particles and the
first-person weapon view are not reconstructed. The camera_recording catalog in
--spark-authoring describes the supported operator track and its limits.

Windows64/GL `build/native-delta-transport-complete-crew/result.json` passes two
distinct authenticated players' normal boarding, seated insertion, native pilot
return/recall/landing, evacuation boarding, departure camera, durable four-unique-
item banking across two owners and same-ID redeployment after fresh processes.
CE609 SHA256 `dccd58c9d9703ae5702aaf6df363d163f38b7dc4c7b28940fd6a417447ab2c2b`;
binary `54414ece225094553a99beb42345fcfc21eeaa4b120aa5ca1736e1d8951f10cd`;
source base `a3c820a142` plus the grounded-arrival/camera changes. Existing
comparison: 244/9 player seconds, zero divergences; 248/13 item snapshots, zero
out of step. Both departure PNGs were inspected; original credentials are unchanged.
This accepts the owned Pelican transport fixture, not Spark's full mission,
Spirit, other platforms, human gameplay or headset acceptance. No settlement
volumes, physics/boarding rules, owner identity or durable settlement gates were
bypassed. Current checkpoint and hosted CI/billing limits are recorded once in
`FORERUNNER_MASTER_LEDGER.md`.
The same tracked HSC now configures the craft, AI squad/team, exact driver-seat
label and matching boarded/called/landed groups without a second controller. Its
native vehicle getter resolves the name after placement and on later calls; do
not cache a vehicle in a global initializer before objects exist. Single-aircraft
arrival uses native `volume_test_object`, avoiding temporary object-list casts.
Both native bindings compile; Windows64/GL `build/native-delta-spirit-normal-controls`
also passes two authenticated Covenant/Grunt players' complete physical Spirit
trip, durable banking of two distinct items and fresh-process same-ID redeployment.
The current checkpoint records exact cache/binary hashes, synchronization figures,
the transient aiming mismatch and the distinction from full mission acceptance.

Pilot admission remains native `source/units/units.c::{vehicle_scripting_load_magic,
unit_set_or_test_seat_and_weapon_label}`. Its animation graph must contain the
vehicle's exact driver label. Stock Grunts have Spirit passenger poses, not
`c_dropship driver`. The owned probe uses an isolated pilot biped/actor variant
and a native passenger-seat animation alias in its copied graph, leaving original
tags and player Grunt animations untouched. Author an equivalent compatible pilot;
do not force players into seats or bypass graph compatibility. The owned Spirit's
AI throttle budget is 0.30 after measured coast at 0.65; tune each real aircraft/
route against its physics and actual pads instead of copying a universal speed.

Unarmed player exit now uses `units.c::unit_adjust_for_seat_change`'s existing
native standing-class lookup when the graph lacks a named unarmed ground type,
matching native seat entry. No Spark graph rewrite, granted weapon, tag format
or capability change is needed. Windows64 and focused checks pass; the two-account
Spirit squad fixture now verifies two normal hub exits and both players'
uninterrupted same-ID re-equipping after separate native insertions/evacuations
and independent banks (`build/native-delta-spirit-return-footpath/result.json`).
It uses the unchanged reviewed cache/controller and the observed outward footpath
in reverse, preserving collision and every boarding/ownership/settlement assertion.
The older departure failure is explained by its own retained host chat: activation
near tick 10,350 was cancelled near 10,530 after movement resumed before the
ten-second hold. Boarding that cancelled run correctly could not authorize flight.
Existing `debug.network_test` exposes the actual host notices; no new diagnostics
or authoring interface is required. Exact accepted and rejected scopes/identities
are in the current master checkpoint. This fixture does not prove field combat,
loot collection, another mission playthrough or the actual Spark mission.
Preserve boarding/landing/settlement gates;
this does not accept the full authored Black Echo mission or private cinematics.

Read-only Spark `defc08c` supersedes the `4249bb5` composition gap. Existing
`src/haloScript.ts::exportHaloCeTransport` composes actual pilot seating,
insertion, optional empty hub return/recall and durable settlement callbacks with
the seven-objective mission. Reviewed deferred creation now covers the named
`be_technology` weapon and optional pilot. `crates/spark-core/src/native_transport.rs::pilot_bindings`
and the Windows native reader check effective actor/biped animation graphs for
the exact driver label; incompatible stock Grunt pilot bindings are refused.
Source ownership, original native indices and unique groups remain protected.
Its `docs/RUNTIME_INTEGRATION_20261107.md` records composed CE609 compile/readback:
Pelican `e122b840495e9ec8ad6288f3bbc1a500963d93d77a6612f144bab95224f42b9c`,
Spirit `985df7845e18d27194984ec52029bd80d1a757a6fef0eda3621c4de230287d8f`.
These are Spark's bounded compilation records, not Forerunner execution or full
Covenant/faction mission acceptance. Do not reimplement the completed authoring.
Read-only Spark inspection now reaches `0f61442`: native faction terminals/kits,
aircraft-relative camera points and recovered mission radio are composed with
the seven-objective mission and both transport controllers. Its source/CE609
compile/readback milestones include protected existing HUD and sound reuse.
These close the earlier camera/radio authoring gaps in scope; actual framing,
audible playback, faction objective/actor alignment and complete native gameplay
remain open. Its checkpoint records the compiled verification caches as disposed,
not a retained delivered mission package. Do not rebuild Spark or duplicate its
completed authoring to conceal that handoff gap. Spark source remains untouched.

Read-only Spark `8fdfe91` now supplies the retained Pelican mission review cache:
`releases/black-echo-review-20261117/Spark-871c0ad7-52b6-46d6-99df-982e1f12ddc4/be_native.map`,
110,033,808 bytes, SHA256 `31505afb15da14ff32af694afecc28362ff911bd6df6b79778195493c6c3ebab`.
Its internal scenario path is `be_native`, not the older fixture's `levels/forerunner/…`.
Forerunner's unchanged current Windows64 binary loads it for two verified Delta
accounts and admits its native hub. Player comparisons pass 90 seconds/180
observations; 94 item snapshots match. Full operation acceptance FAILS before
deployment: the observed normal approach to control 0 at (49.624,-87.469,0.714)
stops under the parked Pelican at (48.921,-87.505,1.319). Native action 8 offers a
passenger seat instead of control action 10; no deployed gear records are created.
The grounded, stationary Pelican also reports up 0.942 and landed 0, so the
authored landed gate cannot currently clear. Screenshots and raw native evidence
are in `build/native-spark-black-echo-aircraft/`; the cache was not edited/rebuilt.
The diagnostic's overlength console query was refused, so pilot readiness is
unverified. Two-account flight/combat/rescue/collection/settlement remain OPEN.

Spark's next revision must move the hub spawn and `extraction_deploy` control
out of the parked hull/boarding approach. The observed blocked body is
(48.767,-87.553,0.076); it is not enough to move only the control while leaving
the spawn under the aircraft. Keep a walkable collision-tested route from both
faction starts to the terminal and then to the intended native passenger entrance;
normal terminal use must offer action 10, with action 8 reserved for boarding.
Author aircraft-scale hub/LZ pads with clear hull, tail and passenger entrances.
`source/units/vehicles.c::vehicle_is_landed` requires grounded contact, up >=0.95
(the observed 0.942 fails), then native hover or at least five grounded ticks with
velocity squared <=0.000025 and angular velocity squared <=0.0001. A stable
upright touchdown must meet those existing values inside the unchanged native
return/LZ volumes; a script-written landed flag cannot substitute for collision.
Keep collision, boarding, landing-attitude and settlement gates;
do not bypass them or claim an arbitrary alternate approach was disproved.
Read-only Spark `456fb33` records a vehicle-only trial: Pelican (49,-80,0.35),
yaw 14.323945 degrees, scenario SHA256
`649a2118f085893d3d7395431710f205b6c261732a4c1119819d499d5129e143`,
compiled SHA256 `92b0b4ae9df5b1202575b2984a5acb9961f042b1167802e144b6f0a013a2f9d5`.
Its own checkpoint says Y=-80 lies outside the original return volume and that
the trial/source/compiled outputs were disposed. This is not a delivered fix or
flight acceptance. Spark next: coordinate hub/spawns, all five distinct controls
(deploy, activate, loadout, UNSC, Covenant), both craft/pilots, approach/departure
routes and matching return/LZ volumes; retain the resulting source-matched native
review package for Forerunner. The original `31505afb…3ebab` remains unchanged;
do not retest it or rebuild this incomplete trial as the final mission.
Supply the revised cache with matching
resource/source identities, native player/faction equipment, physically valid
hub/LZ/routes, and returning camera/audio cues. Exercise normal pilot entry,
flight/landing, collection/rescue, real passenger boarding, departure, settlement
and repeat trips in Forerunner. Native source admission does not prove hull
clearance or a playable faction mission. Reuse the existing matching groups and
callbacks; no JSON importer, launcher or new protocol is requested. Spark's
current empty-return controller serves one dispatched crew; additional concurrent
squads must use the already supported boarded/called signals without resetting a
field request. Earlier regression-fixture steering attempts failed:
the earlier `build/native-delta-squad-transport-replan` also reset its initial
approach when the nearest seat changed. The newer seat-point run above closes
both serial banks within its stated fixture scope; no engine interaction defect
or relaxed admission was needed.

`coop_enemies.c::coop_enemies_update` now retains queued extra dropship AI when
native `actor_place` fails, retrying at the existing four-tick cadence without
skipping its placement offset. Real-source vehicle/release checks and Windows64
compilation pass; actual native allocation-pressure recovery remains unverified.
Native encounter/squad/variant references and destroyed-craft behavior remain.
Previously accepted actual Black Echo combat/rescue/technology/Flood/defense and
on-foot banking/restart remain accepted; aircraft evacuation in that mission,
independent squads, other platforms and human/headset acceptance remain open.

A runtime reporting `extraction.faction_landing_zones.v1` accepts a matched
`extraction_pelican_activate` control and `extraction_pelican_zone` volume for
the named Pelican. Use `extraction_spirit_activate` and `extraction_spirit_zone`
for the named Spirit. Each control must be inside its own zone. Hub starts must
be outside every field zone. Omit the shared pair when every named transport
has a complete route. Keep it as the fallback for any transport with no override.
The host uses the matching zone for calls, countdowns and boarding receipts.
For named aircraft, optional unique native volumes `pelican_return` and
`spirit_return` supply the corresponding insertion and settlement pads.
Author each aircraft's script against the same pad and keep it outside the
field zones. The runtime checks the pad together with the existing native
landing gate for boarding, crew departure, settlement and completion callbacks.
Forerunner advertises `extraction.pelican_return_pad.v1` in desktop CE
Spark discovery. `extraction_return` remains the player deployment hub and the fallback for
aircraft without a dedicated pad. Dedicated pad fixtures cover both factions,
landing, cinematics and the unchanged foot deployment boundary. The Pelican
override passed the exact private Windows solo run above.

Two authenticated Windows clients loaded the compiled fixture and agreed on
both placements. The existing harness verifies independent calls, cancellation
and banking. A live dual-route flight remains open.

Optional dedicated groups `extraction_pelican_called` / `extraction_spirit_called`
separate requests made at shared or faction-specific controls. The host derives each
output from living, correctly owned, same-faction players. A countdown needs
players inside their landing zone. For Extraction maps with a matching
`*_boarded` group, a completed call stays active while its valid caller
approaches on foot or aboard another vehicle. After physical boarding, the
request lasts until the aircraft leaves its field pad. Other maps use the
landing-zone presence rule for calls. Loss, disconnect, revoked objectives and
settlement clear the request. Pending gear never requests flight. Use unique
groups initially zero, with matching ships and no control power/position aliases.
Source: `extraction.c::extraction_transport_called` and the existing readiness
update. The aircraft HSC consumes its Pelican request while native activation
continues. The separate boarded signal authorizes an occupied departure. If an
empty craft reaches the pickup pad after all active callers are gone, the
template takes the native route to the hub without an evacuation or bank.
Use the empty-return branch with a runtime that retains completed requests
outside the landing zone. Earlier call-group implementations require the
field script to wait for boarding.
Windows64 and native HSC/cache compilation, 44 focused transport workflows and
two defect controls pass. `build/native-pelican-faction-call-deployed` verifies
one authenticated player's confirmed deployment, physical boarding, insertion,
disembarkation and real request consumed by the Pelican script. The corrected
probe requires the actual deployed gear record; the earlier stale prompt-based
driver boarded without deployment and correctly could not depart. The successful
probe stops at recall initiation, with gear still deployed and no bank/exception.
Spirit requests and independent factions have automated coverage only; completed
recall/evacuation, multi-client signal acceptance and other platforms remain open.
Source: `extraction.c::{extraction_transport_crew_ready,extraction_transport_readiness}`
and native `devices.c::device_group_find_named`. Existing device replication is
reused; no protocol, custom HaloScript opcode or map format is introduced.
The owned aircraft HSC now waits for this signal and recognizes all ten native
Pelican passenger labels. Two real Delta accounts in
`build/native-delta-crew-boarding` verify the first passenger waits 90 ticks with
output zero, then both board normally, insert, and disembark. Unchanged comparisons
pass for 54 player seconds and 58 item snapshots, with no native exception or item
mismatch. Windows64/native HSC/cache compilation, nine new connected cases and
three defect controls pass. Spirit and evacuation-flight readiness, six remote
crew members and other platforms remain unverified. Maps omitting these groups
retain their prior authored coordination; Spark can adopt the native bindings.
The native Pelican fixture now verifies normal passenger boarding, pilot-driven
insertion, LZ arrival, disembarkation and extraction activation. Its recall route
does not reach the LZ. Extraction boarding/departure/banking and Spirit flight
remain unverified; do not replace them with a timer or foot return.

Transport checkpoint, 16 November: recovery also rejects all three native
scheduled-death flags in `extraction.c::extraction_player_dropship`, shared by
return and crew-readiness checks (commit `51883fce31`). This is
compiled and automated-verified: 49 connected transport workflows and an
original-defect control cover dying ships, salted replacements, fresh physical
boarding, cinematic-gated settlement and redeployment. Native crash/rescue and
full aircraft banking are not accepted by those checks.

The latest owned `build/native-pelican-pilot-arrival/result.json` passes actual
deployment, passenger boarding, pilot-driven insertion and disembarkation, but
FAILS empty-craft hub arrival; pickup never begins and no gear is banked.
Both native go-to commands were accepted, but command completion did not imply
the vehicle entered the authored return volume. Spark must supply physically
flyable approach/landing/departure routes and volumes that the actual vehicle
reaches; do not weaken the runtime bank gate to accommodate a missed landing.
The opt-in existing AI readback in `network_actors.c::network_actors_log_units`
exposes driver type, throttle and facing. Existing command-list diagnostics in
`source/ai/action_obey.c::action_obey_command_begin` distinguish a rejected path.
These change neither network packets nor native aircraft control. Windows64
compilation, 12 readback cases and two ownership/authority defect controls pass.
Owned runtime and map staging are removed. This is not completed aircraft
Extraction, Spirit flight, human acceptance or cross-platform verification.

The crew-readiness implementation is committed
at `0c32af94de`, repeat-trip/missing-craft guards at `5442b04906`, and native
faction/seat admission at `265a333e20`. These are existing runtime code, not pending
Spark editor work. The two-account insertion and physical Pelican/Spirit boarding
results below are separate from automated settlement-gate coverage. Spark's next
flight handoff must supply native approach/landing/departure content, usable seats,
the dedicated boarding groups above and repeatable completion/camera handlers.
Keep the craft alive at the return pad until settlement releases it. No additional
discovery operation, protocol or launcher is required. The outstanding owned
fixture failure is its pilot's recall approach missing the LZ; the engine must not
bank that failed flight. This handoff has not yet passed end-to-end aircraft
evacuation, cinematic departure, banking and redeployment.

Optional faction controls (16 November): author unique native touched controls
(`triggers_when == 0`) named `extraction_unsc` and/or `extraction_covenant`, each
with a unique native starting profile of the same name. Keep their names distinct
from deployment, activation and loadout controls. Profiles are equipment-only:
zero health/shield modifiers, loaded native weapon references with valid ammo,
and the two native grenade types. Expanded MCC grenade profiles are refused.
Maps without these controls retain their existing behavior. Source:
`extraction.c::{extraction_bind,extraction_control_touched,extraction_loadout}` and
`game_modes.c::game_modes_inventory_starting_profile` in `port/linux/game/`.
An authenticated player chooses on foot in the hub with an idle stash. Selection
changes that player's native human/Covenant allegiance through existing replication;
it grants no gear and does not toggle shared device position or attach a new AI.
Deployment preserves selected recovered weapons first, then fills vacant kit slots.
Saved ammo is not replenished; grenades top up to the authored minimum without
stacking each run. The existing reservation/grant/confirmation/refund and successful
escape/bank paths own all equipment; Spark must not award a second copy.

Windows64 compilation, 100 connected workflows and a grenade-stacking defect control
pass. `build/native-delta-faction-workflow` verifies two distinct bound Delta accounts
choosing opposing factions through native controls, receiving plasma rifle/assault
rifle kits, escaping, banking, restarting and redeploying the same two unique items.
Player comparisons match for 97 operation and 14 restart seconds; item comparisons
have no mismatches and native logs have no exception. This component fixture uses
hub return, not transport evacuation. Models, faction objectives, independent squads,
legacy-peer/platform parity and completed aircraft extraction remain unverified.
Spark's next authored handoff should include these controls/profiles, compatible
native bipeds/equipment, faction objectives, and actual Pelican/Spirit flight, seats
and cameras. No new capability version, save format, launcher or multiplayer
packet is introduced.

Optional native character bindings (base `5442b04906`, 16 November): author unique
not-automatic biped placements named `extraction_unsc_body` and/or
`extraction_covenant_body`, with loaded native biped palette references and native
permutations. Each requires its matching faction control/profile above. The host
uses existing player attachment/replication to change the actual character on foot
at the idle hub, preserving native vitality, grenades, powerups and compatible
original weapon objects; incompatible carried weapons remain beside the terminal.
Selected stored gear is filtered through native weapon/animation admission before
both preview and reservation. Incompatible saved items stay in the same stash,
available again after a compatible character choice; record version/IDs do not
change. Native respawn uses the selected faction's body and starting profile.
On solo maps with a template for just one faction, selecting the other faction
restores the scenario's native player body. Its ordinary native respawn still
uses that body.
Sources: `extraction.c::{extraction_bind,extraction_control_touched,extraction_open_gear,
extraction_player_spawn_profile}`, `game_modes.c::{game_modes_player_change_biped,
game_modes_inventory_weapon_for_unit}`, `gear.c::gear_selected`, and
`source/game/players.c::player_spawn`. No new character controller or inventory system.

Windows64 compilation, 134 connected workflows, 18 gear transactions and two
original-defect controls pass. `build/native-delta-faction-body-banking` verifies
two bound Delta accounts choosing cyborg_mp/Grunt with AR/plasma-pistol kits,
banking, process restart and redeployment of the same two saved item identities.
Both native views read back the actual bodies/allegiances/equipment; player
comparisons pass for 143 operation/55 restart seconds and item comparisons for
147/59 snapshots, with no mismatch or native exception. Original identity files
are unchanged; runtime/map copies and BMP scratch are removed, two lossless
frames retained. Earlier driver probes failed to finish: Spartan-height aiming,
then a stuck input phase; neither required an engine patch or candidate rebuild.
Stash filtering/rollback and respawn selection have automated coverage; bounded
native death/respawn acceptance is recorded below. Other bipeds, faction objectives,
completed aircraft flights, other platforms and VR remain unverified.
First-person hands/HUD stay map-native.
Spark must supply compatible character animations, native seat labels, faction
objectives and actual approach/landing/departure content for transport acceptance.

Use a native Elite as the default Covenant player body in new operations.
Bind it through the existing extraction_covenant_body placement and pair it
with a compatible extraction_covenant starting profile. Explicit author
choices can still bind other species. The current Black Echo cache binds
`gs_assets_04f1039aa23e4ef98e06328f629bf34a\characters\elite\elite` through
the native Covenant body placement. Enable the native **uses player physics**
flag (bit 1 in the biped flags) on the playable copy of that tag. Preserve
the NPC tag. The Solo Blood Gulch control cache
d113e9dbec1bae9554e7d4df3843ecc2bb6d40b4ee2c7cdf5f81831fc7b29b09 resolves
the Elite flags to 0x200 and the default Spartan flags to 0x202. On Win64
91e49d30931ff9672d44169f688c352f9b1b132bd9ea0b05fb565ee41a713d88,
death and native respawn kept the Elite and the original flags produced
zero lateral travel over the W+A move. The isolated comparison cache
6181d9e7cbc47b9f69a949afbdeb0b7f792bbc2578a288d7afc17b6db6a096ca
changed only that bit and the CRC header. After death and Elite respawn,
W+A moved +1.576 X/+1.401 Y and S+D moved -1.401 X/-1.405 Y in the same
hub. The unexpected Grunt respawn remains open. Source: the player-motion
branch of source/units/bipeds.c.

Spark's separate authored CE609 cache
78ddeb4836784622425060401e877bd53a0ccfd1243acc8ceca4a8b7d75035d5
uses a dedicated player Elite and leaves the AI tag alone. The consolidated
Win64 playtest candidate loaded it from Extraction → Play Solo. After a
native grenade death the Elite respawned with its plasma pistol, moved in
both diagonals and jumped 0.479 units above the hub floor. The same exact
cache later passed one normal Solo Spirit insertion on the same executable.
The Elite used E to deploy and board passenger seat 5, flew to field
touchdown (95.216,-130.839,2.435), then used E to disembark at
(91.910,-130.808,0.859) with full health and shields. The empty Spirit took
off, reaching Z 11.011 by tick 12750. Evacuation, redeployment and human
multiplayer acceptance on this cache remain open.

The original cache retains the technology weapon's
`pp` label, which the imported Elite animation graph has for stand and
crouch. Spark's seat readback found all eight exact Spirit passenger labels
in the graph. Verify physical pickup and Spirit boarding in a live match.
The released cache lacks the matching cooked `_fp` model. Spark `8fc1914` exposes
**Include authored first-person arms** in the native faction review and
validates the carrier palette and model dependency. The inspected CE SDK
archive supplied no compatible Elite first-person model. Prepare that asset
using the exact namespaced biped path and the scenery palette binding
described below. Confirm hands, HUD, collision, animation, shields and sound
on the delivered character.

Forerunner validated the CMT Elite arms locally. The archive credits CMT,
Teh lag, and MMAMONSTERRR-D92209. All 37 model nodes match the exact
starter plasma-pistol graph in `04d9ccd1`. A disposable CE609 derivative
`fbf24551` cooked the exact namespaced `elite_fp` model and scenery carrier,
accepted native Covenant and deploy interaction, and rendered the arms
holding the plasma pistol. Use Spark's existing authoring path to prepare
its own cache for the paired run. The CMT asset and derived map were kept
out of source and distribution. [CMT Elite FP Arms](https://www.halomaps.org/hce/detail.cfm?fid=5764).
Evidence: `build/cmt-elite-arms-native-build/result.json` and
`build/native-black-echo-cmt-arms-render/result.json`.

The existing Player Setup color picker stores the selected profile color.
Faction replacement and respawn apply it to native armor channel A after tag
permutations initialize the body, using the existing replicated appearance.
The stock Elite's torso, arms, legs and head shaders already read channel A.
Custom armor should keep that binding and preserve function-driven effects.
The focused check exercises two distinct profile colors and
preservation of a secondary channel. Exact Be Native bce7a0a3 / fc76140a
passed native OpenCE LAN with both players using the Covenant terminal.
Yellow on the host and Red on the guest rendered on the other peer's Elite,
with matching body identities and sampled movement, jump and landing states.
The test uses native session-only gear for the guest. In the default Delta
room the same terminal preserved the bound-profile requirement.
Lobby color readback, reconnect, and appearance through campaign transitions
remain open. [Native evidence](TEST_EVIDENCE.md#be-native-covenant-appearance-in-lan).

### First-person arms for authored characters

Forerunner desktop CE builds advertising `character.biped_hands.v1` can
select arms by the player's actual biped definition. Name the authored
hands model after that exact cooked biped path followed by `_fp`. For
`characters\elite_mp\elite_mp_special.biped`, the matching CE source tag is
`characters\elite_mp\elite_mp_special_fp.gbxmodel`. Include the model through
an ordinary scenery tag in the scenario's scenery palette. A world placement
is unnecessary. Check the exported cache for the exact path, including any
namespace introduced by asset import.

The existing weapon graph supplies the animation and bone matrices.
Each arms model node must match that graph by name. Keep the default hands
in Globals for other characters, unsupported runtimes and weapons whose
graphs cannot remap the authored arms. Spark can expose this as an optional
First-person arms selection in its existing native faction-body workflow
and check the chosen starter weapon graphs and cooked model at build time.
This binding has no network packet or save-format extension.

The native Windows test used Invader to retain a renamed existing Spartan
hands model through an unused scenery palette entry. Forerunner rendered
its arms and weapon without the global hands reference. The capture is
`build/native-first-person-authored-model/viewmodel.png`. The CMT test
above also verifies Elite arms with the starter plasma pistol. Mixed-faction
first-person multiplayer and VR remain unverified.

The selected approach extends the existing mapper in
`source/interface/first_person_weapons.c`. Reviewed OpenCE
`a1a4dfd0a1abc751f179eb6dc99b88bc401b5a41` (GPL-3.0), Fractum/Chupathingy
`cd7fd91f376a18da21674872c8da9d693d9dea02` (AGPL-3.0). The inspected
draw/remap code in OpenH1 `96aa534b860d`, SlipstreamCE `75dd78a44c53`,
Faber `e4ffe0fe9874` and Halo Content Evolved `aff7a5d1b8ef` also uses a
map-wide hands reference (AGPL-3.0). The native build used Invader
`0.55.0.r4134.33518109` (GPL-3.0-only). DarkZealot's 2008
[Elite MP Tags 2.0](https://www.halomaps.org/hce/detail.cfm?fid=3739)
documents the map-wide player biped assignment. The listing does not specify
redistribution terms. No assets from the release were added.

Physical boarding continuation (base `770f0c65b2`, 16 November): existing native
`unit_can_enter_seat` now enforces assigned Pelican/Spirit factions for actual
player bodies through `extraction.c::extraction_transport_can_board`. NPC crews,
ordinary vehicles and authoritative client replay retain their native paths.
For player-controlled campaign bodies with a missing entry clip but a valid exit
clip/seat marker, `units.c::unit_get_seat_entrance_point` uses the exit endpoint
as the approach. Native proximity, Use, actual attachment, seating and exit still
own the interaction; entry without a clip uses Halo's existing immediate attachment.
Authored entry clips and NPC behavior are preserved. Spark should retain native
seat labels/markers and compatible animation graphs; no new tag format or protocol.

Windows64 compilation, focused regression cases and two original-defect controls
pass. `build/native-delta-faction-boarding-sync` verifies two authenticated clients
choosing Grunt/Spartan, deploying their kits, normally boarding separate Spirit/
Pelican seats and disembarking. Both views agree on exact full parent handles and
seat indices; player comparisons pass for 92 seconds, item comparisons for 96
snapshots, with no mismatch/exception. Gear bytes remain deployed/unchanged, with
no banking. A single-owner Spirit smoke also passes. Earlier stale probe input
and the native exit-only entry defect are recorded separately. Original identity
files are unchanged; runtime/map copies and 393,220,320B of BMP scratch are removed,
two lossless frames retained. This accepts bounded Windows native boarding only;
approach/landing flight, cinematics, return banking, Spirit insertion, human play,
other bodies/platforms and VR acceptance remain open.

Native faction casualties/re-entry (base `265a333e20`, 16 November): faction
equipment profiles retain zero vitality modifiers. `players.c::player_spawn`
preserves the fresh biped's native health/shield around the existing equipment
reset; ordinary campaign profiles and the existing hub respawn override retain
their semantics. `build/native-delta-faction-respawn` verifies two bound owners'
normal grenade deaths, correct-faction healthy hub respawn, durable loss and
redeployment using real previously banked test records with shared native-cache
admission. The other player and unselected stash are preserved; issued gear is lost.
`build/native-delta-faction-loss-restart` verifies persistence/redeployment with
the same binary and retained records. Detailed comparisons/cleanup and the corrected
restart probe are in the current checkpoint and those run results. This is bounded
Windows native acceptance; full aircraft, other bodies/platforms and human/VR remain open.
Native follow continuation: admitted Extraction maps opt into nearest living,
allied, non-incapacitated player selection in `source/ai/encounters.c::encounter_update_follow`.
The Extraction search uses the full active roster without allocating a larger
target array. Classic ordering and the eight-target legacy player/AI cap remain.
Windows64 and the focused 20-case follow suite pass, including ninth-slot and
downed-ally coverage. Larger live sessions remain unverified.
`ai_follow_target_players` / `ai_follow_target_unit` bind the whole encounter
(`ai_script.c`), so separate escort groups need separate native encounters, not
an assumed per-squad follow API. Windows64/12 connected cases/two defect controls
pass. `build/native-delta-encounter-follow-ground` verifies two authenticated
clients, group choices and the same Marine physically walking toward the hub;
unchanged player/item/AI comparisons pass for 24 player seconds. CE609 ground
encounters need compiler-derived BSP-surface firing points, appropriate native
guard/search groups and guard state. The earlier owned fixture retained an
aircraft encounter's 3D firing-point flag; clearing it fixed movement with the
same engine binary. Do not invent surface indices or weaken the ground selector's
surface requirement (`actor_firing_position.c::actor_select_firing_position`).
Independent Spartan squad membership/objectives and complete rescue missions
remain open. No new compiler opcode, discovery capability or protocol.
The owned native CE fixture additionally demonstrates local saved-profile
deployment, combat/rescue/collection, countdown/return, durable bank, the native
completion callback and process-restart redeployment of exactly the banked gear.
This is not acceptance of Spark's Black Echo package or verified remote banking.
The owned `tools/fixtures/black_echo_native.hsc` technology objective now scans
the full native player list one entry per tick, rather than hardcoding two
entries. Spark should likewise use actual owned equipment and the intended
player/squad scope for collection objectives. A six-player/two-instance native
encounter reaches the authored extraction-available stage with a later player
collecting the technology. The subsequent reserve/death-loot repair now passes
unchanged native player/AI/item checks with three local players on each of two
peers. `network_objects.c::distributed_client_apply_inventory` accepts host reserve
pickups independently of predicted loaded rounds; `units.c::unit_drop_grenades`
and `mcc_grenades.c::mcc_grenades_drop_extra` create death loot only on the host.
Spark needs no replacement inventory writer or loot-spawning script. This adds
no discovery capability or independent squad quest interface. Split-screen HUD
and independent squads remain unaccepted. Two real Delta accounts now bank/restart
in the disposable native mission. The later one-host/five-independent-client
encounter also passes unchanged player/AI/item comparison after host-authoritative
NPC drops were completed. This is bounded encounter verification, not six
authenticated banks or independent squad outcomes.
`ce_models.c::ce_models_tags_unloaded` now handles a map with no temporary bitmap
copies during native disconnect/menu return. Precise native evidence and earlier
failures are in `TEST_EVIDENCE.md`.
`game_modes.c::game_modes_inventory_capture` now honors native stowed-item/player
ownership; Spark must not invent a separate writer or attach holstered models
just to satisfy persistence. `menu_functions.c::pc_menu_start_map_update` permits
passive `debug.network_test=log`; active host/join/server ownership is still refused.
For an authored outbreak, use native `ai_force_active` / `ai_allow_dormant` where
activation PVS would otherwise sleep the encounter, then release those overrides.
Keep spawn geometry inside valid collision/navigation. Observe initial spawn
counts every tick if fast combat could kill the entire wave between polls.
Two-player combat/AI/item evidence now reaches extraction availability with the
strict checks passing. `network_objects.c` distinguishes native feigned corpses
without changing object-state packet size/version; a controlled owned native
encounter also proves matching positive corpse vitality and later reanimation.
Spark needs no replacement AI director or new interface for this repair. Remote
banking, readable results UX and the complete multiplayer operation remain unaccepted.
Spark's next handoff must identify the compiled native map/resources/content
identity, rescue/escort actors, technology objects, trigger/terminal bindings,
spawn/region identifiers and mission/audio source; supply reviewed objective IDs,
ordering/branches, completion/failure rules and reward conditions through this
existing contract before Forerunner consumes extension data. Exact event identity,
reconnect/epoch semantics and squad/player/world cue scope need review together.
Spark owns authoring/readback; Forerunner owns bounded per-squad execution and
membership/alliance/loot authority. The shared native bank is implemented, but
quest execution, six-member squad operations and scoped mission audio remain
unfinished and are not advertised by discovery from this checkpoint.

Forerunner now implements optional native living incapacitation and held-Action
biofoam in `port/linux/game/extraction.c` (`extraction_medical_lethal`,
`extraction_medical_control`, `extraction_medical_update`). Native damage in
`source/objects/damage.c` retains explicit/catastrophic kills; the native player
control/pickup paths and `network_distributed.c` clamp incapacitated actions and
predictions. Actual death is never cleared, and only actual death triggers gear
loss. The host's map-start `game.revive` is off by default; treatment defaults to
five seconds and bleedout to thirty. Combat, release, walls, range, vehicle/state
changes and death interrupt treatment. Native friendly factions determine aid
until the separate squad/alliance rules are implemented. A body gets at most one
incapacitation; no medical equipment economy or new animation is claimed.
The desktop authoring catalog exposes campaign_coop profile and host
settings separately from sidecar overrides. On a matching in-session
co-op checkpoint, the host restores each player's spent rescue by full
player and unit identity. Critical bodies still die on recovery. Core
loads, changed rosters and quarantined Extraction operations do not gain
a new rescue or permission to bank. The native save and wire formats
are unchanged.

Runtime ally guidance now reuses `source/interface/hud_nav_points.c` and
`extraction_medical_ally_incapacitated`: up to four nearest friendly casualties,
with native `target_blue`/`default` HUD arrows when present. It consumes no authored
nav-point slot, new scenario marker, editor format or wire capability. Custom
HUDs without either arrow omit the marker; private medical instructions remain.

Crowded treatment now keeps an existing valid healer/target binding stable and
selects the nearest available allied casualty for a new hold. Another healer's
active treatment remains reserved; damage, walls, range and true-death checks
remain authoritative. Existing authored `network.coop_script_adaptations=false`
also keeps `unit_set_current_vitality` repairs specific to the named unit through
`network_coop.c::network_coop_set_players_vitality`. Default legacy current-health
sharing is preserved. Maximum-vitality scaling remains campaign-wide; this does
not add per-player maximum-health replication or a new packet/capability.
Focused checks and Windows64 compilation pass. Three local native players in
`build/native-medical-target-selection-fixed/result.json` verify two timed
rescues in order with original bodies and the healer's health unchanged. The
probe's screenshot wait failed because its output directory was omitted; native
health/treatment logs are accepted, images and independent-client acceptance of
this change are not. No competing revival controller is requested from Spark.

Desktop network use requires room-wide negotiated Delta `coop` and `object_sync`;
`network_objects.c` sends versioned epoch/tick metadata in existing reserved
UNIT_VITALS bytes, while native player streams retain health authority. Older
peers keep ordinary co-op; no new downs are admitted without both capabilities.
Native agreement 45 has an explicit 44/45 layout-compatible join bridge, not a
general claim of upstream compatibility. `docs/delta.md` specifies the bytes.
This is not a new Spark discovery capability or a mission-data handoff. Spark
should keep native encounters/scripts and export the reviewed Black Echo package
and mission bindings described above, rather than authoring a competing revive
or wave director. Compilation, focused checks and bounded native evidence are
recorded in `TEST_EVIDENCE.md`; complete operations gameplay remains unaccepted.

Optional controller-facing source now uses `source/game/player_control.c`'s
`handle_one_player_input` and `port/linux/game/vr_render.c`'s
`vr_render_player_aim`; `port/windows/src/win32_openxr.c::vr_openxr_tracking_read`
reuses the already located poses rather than owning another XR frame loop.
`vr.aim = "controller"` is opt-in; `"gamepad"` remains the default. Body-heading
separation and native-eye convergence adapt OpenH1 `baed77571d53abe32b27434b4ba869f11db00fe9`
(`halo_vr_aim`, `vr_aim_converge`, `aim_distance`, AGPL-3.0-or-later).
Native facing/throttle carry the action; no network fields or version changed.
Map lifecycle and `source/saved games/game_state.c::before_load_procs` release
outside-image tracking state. No new Spark export or content schema is required.
A user-operated Win64 `--vr` run verified the SteamVR runtime with an HTC
Vive and both Valve Index controller profiles. It submitted menu and
stereo layers and reached native Derelict movement, aiming and firing.
Keep normal authored geometry, collision, weapon models and animation
graphs for this path. Mixed-peer VR, grip and support-hand handling,
physical reload and holstering remain separate acceptance gates.
[Hardware evidence](TEST_EVIDENCE.md#steamvr-vive-and-index-native-play).

Set Height (set_height) is an optional local controller binding in Virtual Reality >
Buttons. With standing STAGE tracking, press it while upright in first person
on foot to replace a low startup eye reference. Only the binding persists.
The tracked floor, heading, seat camera and network player state stay unchanged.

Optional `vr.physical_crouch` works through the existing biped crouch input.
Recenter at a normal play height, then lower the headset 35 cm. The
controller crouch button is still available. Missions and multiplayer
retain native biped crouch collision and animation. Biped tags supply
the standing and crouching camera heights. Existing Spark content needs
no new field. Physical clearance, controller comfort and mixed-peer
posture playback still need hardware verification.

Windows64 OpenXR local profile settings under [vr] (Virtual Reality →
Hands → Controller Fit). Keep these player preferences out of authored
map data and replication. left_gun_pitch, left_gun_yaw, left_gun_roll and
right_gun_pitch, right_gun_yaw, right_gun_roll use degrees from -45 to 45
(default and invalid fallback 0) in each physical aim space. Positive values
raise the muzzle, turn right and tilt right respectively. smooth_turn_speed
scales native smooth turns in tracked weapon aim, 0.25 to 2.0, default 1.0.
For controller_3dof, direction_smoothing selects 0 to 100 ms for unzoomed
aim (-1 inherits hip_smoothing) and direction_scope_size selects 0.75 to 1.5
(0 inherits scope_size). Invalid overrides inherit. No new map requirement,
network message or LiveLink write permission.

Optional controller snap turning now reuses the same pin's `vr.c` latch and
0.7/0.3 thresholds in `vr_render.c::controller_turn_delta`. `vr.turn` defaults
to native `"smooth"`; `"snap"` uses `vr.snap_turn_angle` (30 degrees, 1..180).
Only eligible local first-person controller aim consumes its selected physical
turn stick. Neutral rearming covers ownership, menu, focus/tracking and world changes;
vehicle/gamepad controls remain native. Existing facing carries the turn, without
new network fields, an XR frame loop or Spark data. Source only, unverified;
actual Quest 2/Index input, direction, comfort and mixed controls remain open.
Controller weapon posing now adapts the same OpenH1 pin's
`vr_render_weapon_camera` and `vr.weapon_offset` defaults.
`vr_render.c::prepare_weapon_camera` prepares one dominant-hand animation camera
for both eyes. `source/render/render.c::render_window` uses it only around
native first-person node building and restores the head camera before world
rendering. `view_fov.c::viewmodel_projection_begin` preserves headset eye
projection instead of applying flat-screen viewmodel FOV. Native weapon models,
animation graphs and visibility remain authoritative; no new Spark resource
format or hand/weapon renderer was introduced. The current Windows64 build
compiles; headset output remains unverified. `vr_render.c::vr_render_reticle_begin` reuses
`weapons.c::weapon_get_projectile_ray` and native projectile collision for one
finite pre-spread target per frame, projected separately through each eye's
native frustum. `hud_weapon.c::crosshairs_draw` scopes the existing aiming
sprites; `hud_draw.c::hud_draw_bitmap_with_meter` applies the per-eye placement
without moving warnings, meters or scope images. No second HUD renderer,
simulation update, firing action or network field is introduced. The gamepad
weapon camera now keeps native body aim before headset turning/leaning, also
following OpenH1. Grip/reticle alignment, vergence comfort, physical scopes,
standalone/two-hand interactions, vehicle aiming and headset acceptance remain
unverified or unfinished; Spark must not advertise full VR support from these
source interfaces. Existing native weapon HUD/model tags remain sufficient;
there is no new map-side VR schema or projectile-flight prediction.

Windows OpenXR `vr.dual_wield` defaults on for local play. The next owned
hip sidearm must have a model and an immediate primary projectile trigger
without charge or overload. Hold the free grip away from the foregrip and
press Switch with the trigger released to draw. Repeat to stow. The free
trigger fires the sidearm. In Virtual Reality → Buttons, a single Reload
binding requests both magazines. Bind Reload on both controllers for
independent presses, including when the other button is held. Ownership
follows the physical hand. Stow the sidearm for free-hand insertion. Native
competitive multiplayer retains single-weapon control.

Windows OpenXR → Hands exposes Grip to Equip (`vr.weapon_grab`) and
Grip Mode (`vr.grip_toggle`). Both default off, which keeps ordinary
equipping and hold-to-brace. Grip to Equip uses the weapon hand to draw
or to pick up the currently offered item within 24 cm of its capsule.
Hold releases to the holster. Toggle releases on the next squeeze.
Grip Mode also governs bracing, magazine handling and charging. The
weapon hand must already be gripping with a released trigger before
pointing down over 45 degrees and pressing Switch to drop. Support
grip + Switch still pairs. Tap Reload for native reload and hold it
for manual ejection. Voice grip, vehicle controls and device use are
independent of the latch.

Compatible Windows builds advertise VRP1 in the optional Delta hello
trailer and host rules bit 0x10. Message 111 carries head and both
hand transforms relative to the biped, with no room origin. Clients
submit over the ordered stream. Host snapshots follow existing regional
visibility and skip the sender. A missing or expired sample returns to
native animation. World collisions, damage volumes and primary aim
remain native. A drop names the currently owned item and must pass
host inventory, seat, forced-item, Infection and checkpoint checks.

In co-op only, the host can enable Host Co-op Dual
(`vr.host_dual_wield`, default false, rules bit 0x20). Each VR player
also enables Dual Wield. The host rechecks the actual sidearm and
uses native weapon simulation. Local and host-simulated paired shots
start at the tracked grip if the eye-to-grip path passes native projectile
collision and stays within the grenade reach limit (1.25 m). Otherwise
the native camera remains the origin. Weapon spread still applies.
No new pose fields or map markers are required.

After a successful guest sidearm shot,
the host may send the owner message 111 with pose flag 0x80 and the
existing handedness bit. For this host-to-owner confirmation only,
the unused sample field can carry magazine zero's loaded count plus
one. Zero means haptics only, including older hosts. Clients may lower
the paired weapon's loaded count on receipt. Only native host inventory
can restore rounds or change reserves. The confirmation never
updates a pose or fires a weapon. Clients ignore duplicate or expired
notifications and check the current drawn hand, unit and inventory.
During native sidearm reloads the host can send the same owner message
with flags 0x88 plus handedness. The sample now carries the remaining
display time in host ticks, capped at eight and refreshed every four.
This drives only the paired visor label. It never plays shot haptics,
starts a reload or grants ammunition. Older shot-only clients ignore
the combined flags. There is no new tag or script requirement.

With a Reload binding on both controllers, each button addresses the
weapon in that hand. One binding requests both reloads. Input assignments
are local player settings. The host runs the native magazine timers
independently. [Two-peer co-op check](TEST_EVIDENCE.md#independent-vr-reloads-through-the-co-op-input-queue).

Optional `vr.holsters` uses the existing native weapon animation label and
weapon type to select shoulder or hip. A successful reach submits native
weapon rotation and uses the existing ready animation and replication.
Spark-authored weapons use the same native classification as third-person
stowed weapons. An OpenXR runtime advertising vr.holster_socket.v1 uses the
body model’s animated weapon_hip or weapon_back socket for tracked reach.
Either dominant hand reaches the same authored body position. Missing,
ambiguous or invalid sockets retain the existing stock reach. Players can
enable Holster Draw in Forerunner’s VR settings. The setting is off by default.
In tracked first person the next eligible stowed model uses the calibrated
reach location for both eyes. A unique body socket supports a weapon_holster
contact marker. Paired guns suppress this extra model. Physical retrieval
animation and tracked two-player acceptance remain open.

Forerunner dcc4c61ec8 passed 123 OpenXR input cases and Windows64 discovery
on b7628331946cf662040823319ab7ee89e5652eaed3413f3cfc3a9ab0fc2680c5.
Spark launched that exact runtime with the existing Be Native bce7a0a3
fixture. The handoff confirms staging and process launch. The tracked draw
cases use the existing native-input harness, with physical fit still open.

Optional `vr.manual_reload` (`HALO_VR_MANUAL_RELOAD=true`) uses a support-hand
pouch gesture and the posed first-person animation node whose name contains
`magazine`, `tubes` or `clip`. On a gun with a magazine model node,
tap Reload for native animation or hold for seven ticks to eject. Turn
stick down also ejects. Grip and release the spent magazine, then grip
at the support-side hip and bring the fresh magazine to the well.
With `vr.rack_slide` enabled, release and grip the slide or charging
handle (`ophandle` on stock rifles) and pull back 6.5 cm. In local play,
a tracked magazine commits through native reserve accounting once,
without another reload animation. Network play keeps native timing
and authority. In co-op, host rule 0x80 with VRP1 permits a guest to
flag a tracked primary magazine with pose bit 0x40. Only a fresh sample
for the selected weapon can defer its automatic empty refill. The normal
reload action still starts the host timer. No ammo count is sent by the
gesture. Older hosts retain automatic refill. These settings are per player.
Shell-fed guns and guns with neither a usable posed node nor an authored
reload marker retain the standard reload input. A grip assigned to
push-to-talk retains priority.

When the turn controller changes or its axis becomes invalid, a held
input cannot inherit the other controller's eject action. The same rule
applies when a tracked magazine node becomes unavailable. No new
bindings, markers or network fields are required.

Stock first-person arms and magazine nodes work without a Spark export.
The free support hand uses the local tracked pose and existing two-hand
latch. Optional OpenXR finger joints supply individual curl. Controller
actions provide fallback. Cinematics use the existing flat XR quad and
weapon and health readouts use a binocular HUD layout. These changes use
the existing OpenXR capability and native wire format. Stock A30 mixed
SteamVR and desktop LAN passed on one PC. Physical fit, physical magazine
handling and independent tracked peers remain open.
[Exact evidence](TEST_EVIDENCE.md#stock-silent-cartographer-vr-interactions-and-mixed-lan).

#### Weapon reload point v1

The existing discovery command advertises `vr.weapon_reload_marker.v1` on
OpenXR-capable builds. The content is one optional `vr_reload` marker in the
weapon's native first-person model. Spark edits and validates its node and
local position using the regular model tag. Forerunner uses the remapped,
animated position, including dominant-hand reflection, as the insertion
point for its existing manual reload gesture. The gesture uses position.
Native magazine rules, animation, input and replication still execute the
reload. Missing or ambiguous points retain the stock magazine-node lookup
and ordinary reload remains available. Desktop maps need no extra content.
No sidecar, tag schema or network revision is required.

Spark 9f48ce63 authored the M6D point on the original first-person model
weapons/pistol/fp/fp. Node 1 is frame magazine. Offset is (0, 0, 0.04) in
native units and the marker preserves the default orientation. Preview,
Restore, Save, reopen, CE compilation and independent Invader readback passed.
The CE609 cache is
13cd34f395ca1fb272f1afe482a715f73dce76ff690049f4dbe4a037af0ab64d.
The preserved stock cache is 81764a451b60d93cb3f2471c4efb6e7bc313e1c2f7105e0184f297e2a0ab475c.
The exact Windows64 runtime
70d3b39b047826254db8f751ebfe28748e5e6c418ea5504520d61cdef42343ec
advertised the feature and rendered both caches in separate private
desktop SWAT sessions. In the existing tracked-input harness, the relocated
point consumes a reload gesture at its new location and misses at the old one.
Physical hand fit and mixed VR/desktop peers remain unverified. Receipt
%TEMP%/Spark-VrAuthoring-Acceptance-55d2903c/acceptance.json identifies the retained map.
The two desktop receipts are kept under build/vr-full-integration.

Spark fe4b1f4e adds an opt-in Test physical reload control for its isolated
Forerunner playtest. It uses the existing HALO_VR_MANUAL_RELOAD setting and
the reviewed vr.weapon_reload_marker.v1 capability. Accepted working tags
use the existing native compiler before the verified cache is staged.
Windows app 12c088e303c270f40d0597d0565130a688598d66763ca9d7854cc25c7add68ef
started the exact Be Native solo cache bce7a0a3 through Forerunner
e2fb909bd430705e09759b2f5ff4bde55f05ee74075f5deb5106920bf49e94cd.
The longer QA run submitted OpenXR stereo and menu layers and identified
both Valve Index controller profiles. Forerunner waited for first-time
native player profile creation. The receipt has no map-entry tick, tracked
reload or physical headset acceptance. The Spark probe is kept at
%TEMP%/Spark-Vr-Playtest-f0469b14-map-entry/acceptance.json.

#### Optional controller melee

Enable `vr.melee_gesture` or `HALO_VR_MELEE_GESTURE=true` in a private
Windows64 OpenXR playtest with controller aim. A fresh, tracked movement
while squeezing the weapon-hand grip can invoke the native melee action
on foot. A release or settled pose rearms the gesture. Native button
melee and grip push-to-talk retain priority. Tracked brace, physical
reload, seat or camera ownership, recenter and invalid samples gate the
gesture. It is off by default. Stock and custom maps use the same native
eligibility, timing, animation and multiplayer action. Spark authors can
use existing weapon and animation tags with no new markers or cache
fields. Physical comfort and mixed headset/desktop acceptance are open.

#### Support-hand and world grips

OpenXR discovery advertises vr.support_grip.v1 when the runtime can consume
the optional vr_support marker in a native first-person weapon model. With
Two Hands enabled, the existing brace accepts a support squeeze within
18 cm of the posed marker, including the dominant-hand reflection. The
stock reach remains available for missing or invalid markers. A stale
authored pose cannot reattach the brace. Native weapon classification,
reload priority, aim blending and multiplayer outputs still apply.
A successful new grip on either the stock reach or the marker gives
the support controller one short pulse through the focused OpenXR
session. No new action, cache field or network message is required.
Missing the grip and holding a squeeze produce no extra feedback.
Spark reports ordinary desktop Rally and Exit on vr_approach.map
`6a61d147e07cbfa63cb9bcab534f6970a189aae9936d0f538de311fc15889149`.
Use this exact solo fixture for tracked movement and scene checks.
Keep the authored-marker mixed-peer receipt separate.

No marker or version change is needed for the OpenXR heading and grip
correction. Coincident grips (4 cm or closer) release a brace and require
a fresh squeeze. With only the support aim space missing, a valid grip
can still pose the free hand. This visual fallback grants no new interaction.
[Focused checks and desktop LAN](TEST_EVIDENCE.md#openxr-heading-and-independent-grip).

The independent World Grip setting is off by default and advertised as
vr.world_grip.v1. On foot, a weapon-hand squeeze can use the existing
native offer for an empty vehicle seat with a reviewed marker, or a reachable
device. The action remains eligible only within 28 cm of its seat marker or
device center. Host-side boarding and device validation, the Action button,
voice priority and native seated controls continue to apply.

Forerunner a834071c passed 142 OpenXR input cases. Spark c097fcb2 passed
native Invader support-point readback on the owned CE assault-rifle model.
The earlier Windows runtime 782fcd3f passed a private mixed OpenXR/desktop
SWAT run on the exact authored M6D cache 13cd34f3. The OpenXR host submitted
stereo frames with both Index profiles. The comparison reported no
mismatched seconds over 24 measured seconds. This used deterministic
input. Physical reload, support grip and seat/device interactions remain
separate gates. The mixed-peer receipt is kept at
%TEMP%/Spark-AuthoredReload-MixedPeer-782fcd3f.json.

The updated Windows64 runtime is
c00603448877afe5ce693ce9bd395095db1a1b9a0618e70eb89558b0983979ec.
The exact authored cache 13cd34f3 passed the same mixed peer match with
manual reload, Two Hands and World Grip enabled on the OpenXR host.
It submitted stereo frames and resolved both Index profiles. The native
desktop peer comparison had no divergence over 24 measured seconds.
This deterministic run did not perform a physical reload or grip gesture.
Receipt: %TEMP%/Spark-AuthoredReload-MixedPeer-c0060344.json.

OpenXR gameplay HUD fit accepts `vr.hud_size` in the runtime profile or
`HALO_VR_HUD_SIZE` at launch. Set 20–120 degrees for a requested width or
0 for the existing automatic fit. Explicit size still fits the central
field shared by both eyes and preserves the native readout aspect.
Spark can pass the profile setting for stock and authored maps without
export changes. Use the existing `vr_support` and `vr_reload` marker
contracts for weapon authoring. This setting only changes local gameplay
readout projection. Per-eye fit has automated coverage. Physical
readability, eye-aligned scope projection and hardware acceptance remain open.

Optional `vr.dominant_hand="left"` / `HALO_VR_DOMINANT_HAND=left` now follows
OpenH1 `vr.c::{hands_assign_input,hand_controller}` at that same retained pin.
`vr.swap_sticks` accepts auto/yes/no (auto follows the weapon hand). Shared
`xinput_sdl.c::{vr_openxr_weapon_hand,vr_openxr_turn_hand}` drive fire/grips,
movement/clicks, native convergence, weapon camera, snap turning and rumble.
Face-button labels, menus/Guide and named PTT bindings remain physical; gamepad
aim retains native halves. Live role changes wait for neutral controllers;
pause remains available. `vr_render_weapon_nodes` adapts `vr_hands_mirror` after
native interpolation, with scoped winding in both existing OpenGL/bgfx paths.
No renderer, animation asset, input/voice system, packet or Spark export added.
Fourteen connected native-C cases and three broken-integration controls pass.
Hardware calibration, mirrored model rendering, haptics and headset gameplay
remain unverified. Hidden OpenGL A30 multiplayer agreement fails in both the
handedness build and preceding `4bde81ed08` control; the native position-state
sampling/replication cause is unresolved. Keep this acceptance gate open rather
than treating headset absence or successful compilation as gameplay proof.

16 November operation-radio update: native TEAM follows existing named squad membership, with
native UNSC/Covenant faction fallback for unsquadded players. No new marker,
membership authority or packet is required. `extraction.c::extraction_voice_group`
supplies read-only host labels; `voice_game.c::{player_place,host_world}` feeds
them into the inherited `delta_peer.c::delta_peer_voice_route`. Admission-pending,
missing/restored membership and mixed-group split-screen machines are isolated
instead of broadcasting across operations. Ordinary co-op and party/proximity
retain their existing rules. Privacy requires this updated host; older hosts keep
whole-co-op TEAM behavior. This is player VOIP, distinct from Spark-authored
mission dialogue/radio, vehicle cameras and cinematic work.

Windows64 compiles and 35 focused existing/extended checks pass. Two real Delta
accounts exchange synthetic Opus/Delta tone in native sessions: same-squad TEAM,
separate-squad isolation, regrouping and distance-independent TEAM pass; nearby
proximity passes and out-of-range proximity is refused. The two longer drivers
fail after their completed radio phases at a missing log expectation and exact
movement target; the final range-only run passes. Exact evidence/scopes remain
in the current master checkpoint. No physical microphone was opened. Human
audibility, headset, cross-region, browser and other-platform parity remain open;
restored/mixed-local privacy is automated-only. Spark needs no authoring change
for these routing labels; its next mission handoff requirements remain unchanged.

Native proximity voice now has optional `audio.voice_obstruction` source
and optional Windows64 `vr.push_to_talk` input source. The latter defaults off,
requires native PTT mode, and assigns one existing Touch/Index grip or stick
click through `xinput_sdl.c::openxr_gamepad_read` / `XInputGetState` to
`HALO_KEYBOARD_PUSH_TO_TALK`. `voice_game.c::controls` remains the action consumer;
native Delta/Opus capture, routing, channels and host permissions remain owners.
The selected XR gameplay button is reserved during tracking gaps; release
rearming covers focus, tracking, setting/reference and menu/Guide/chat/capture
ownership. Both-stick pause and native menu controls retain priority. D-pad vote
actions are never synthesized. No Spark schema, new VOIP/packet, input polling
loop or microphone SDK was added. Source only, UNVERIFIED for Quest 2 PCVR and
Vive/Index Knuckles; this is not a bridge to stock OpenCE voice or cross-region
audio acceptance. Native Linux/non-OpenXR paths retain their existing controls.

The existing `audio.voice_obstruction` option defaults to false.
`source/sound/sound_manager.c::sound_world_obstruction` calls
the inherited `game_sound.c::compute_sound_obstruction` and native millibel
conversion. `voice_game.c::local_update`, `voice.c::voice_environment` and
`dsound_sdl.c::dsound_voice_place` feed that result into the existing I3DL2 mixer;
no VOIP transport, microphone policy or network packet changed. The reused
query cache now keys BSP identity and clears on native map/restore paths.
Spark supplies ordinary native BSP sound/cluster/visibility and collision data;
no new acoustic sidecar is required. Team/party radio ignores obstruction.
Optional XR obstruction now adapts the pinned OpenH1
`game_sound.c::sound_vr_ears_get` / `sound_manager.c::sound_vr_listener_head`
policy. `vr_render.c::vr_render_listener` caches native eye-to-head clearance
and chooses a native-position fallback across solid geometry while retaining
head orientation. `sound_manager.c::refresh_listener` publishes its applied
origin/cluster; `game_sound.c::compute_sound_obstruction` consumes that snapshot
for both game sounds and optional proximity voice, without another XR query or
observer/player mutation. `sound_clear_obstruction_cache` clears native datum
results/head publication on map/restore paths; both cache levels distinguish
BSP and native/head modes. Native per-sound tick cadence remains in force.
This is UNVERIFIED source for the currently loaded BSP. Audible head/door/tunnel
transitions, multiple local VR listeners and connected-region acoustics remain
unverified or unfinished; neither source presence nor a GPU draft proves them.

All changes after the admitted executable remain source-only/UNVERIFIED. No
capability/discovery field was upgraded by this checkpoint. Spark's next useful
handoff is its exact compiled native encounter/cache and ordinary matching data,
with the finite director OFF, followed by the authored Extraction bindings and
two-region player/Warthog route. Neither project may claim gameplay or copy
personal stash data from this source review. Preserve copyright/license notices
if a later reviewed source adaptation is made; do not publish or push it.

## Native formats and extended data

Read-only Spark source refresh at `e472e79` found its existing Extraction authoring
path now checks **every** authored hub start (including other-mode/hidden starts),
fixing the earlier `f8213a5b` any-one-start gap.
`src/nativeLogic.ts::extractionLayout` also checks named controls/volumes, startup
power and relative placement;
`native_logic.rs::scenario_commands` writes ordinary rotational trigger volumes,
and `compile` reads back named Extraction controls' touched-by-player tag mode.
`verify_compiled` checks required scripts, not complete playable Extraction.
Forerunner `extraction.c::extraction_bind` now refuses duplicate names, oversized
short-index blocks, aliased terminals and incompatible native control modes
before taking map outcome ownership. Spark's next work is optional loadout-control
authoring/readback and the compiled solo cache handoff with matching native
dependencies, controls/volumes/loadout and a bidirectional route. Its
`crates/spark-core/src/runtime.rs` still pins Forerunner `firefight-build-002` /
`21a809b0`; current-project cache deployment/Live Rebuild are not completed there.
Adopt a reviewed current runtime identity through that existing path, not a new
launcher. Native terminal use, cross-client transfers, death/hub respawn, escape,
reopen and redeployment still need the authored-map integration acceptance.
Neither repository's source is a build dependency of the other; Spark was not
modified and no editor metadata, source file or personal gear was imported.

Preserve supported native scenario/tag formats. Extended runtime data belongs in
explicit versioned sidecars, with target runtime, schema version, map/content
identity and required capabilities. A runtime must reject an unknown required
feature before modifying a session. No proprietary Halo tag extension or legacy
conversion is introduced by this checkpoint.

Community compatibility lead (14 November): Mota supplied
[`SutlabSol/OpenCE-Forge`, main](https://github.com/SutlabSol/OpenCE-Forge),
initially inspected at `2467e708b67bdab994b4f3725516a72e31f629b3` and refreshed
after his update to `91099ce375632167e425edd7fd40dadf83ab93d2` (2.10.11). Its existing
`port/linux/game/forge_runtime_tags.c` contains the exact format entry points:
`forge_write_sidecar_state_file`, `parse_forge_state_text_buffer` and
`forge_load_saved_map_state_if_present`. Saves use `custom_maps/<name>.txt`,
`[OpenCE Forge Map]`, `Base Map:` and `[ForgeState]` with typed placement/edit
records. Reuse this upstream format rather than defining a competing writer.
Desktop Forge Tools accept base-map OBJECT rows with zero source and baked-cache
flags. See source/game/cheats.c::forge_sidecar_parse and cheat_forge_sidecar.
Use the matching installed map and an empty Forge layout. The per-map slot is
the virtual save path z:\custom_maps\forge-<map>.txt (CE uses <map>@ce in the
filename and custom_maps\<map> for Base Map). Save preserves files authored by
other tools. The Forerunner-only OBJECT_SCALE row retains supported scaled
copies. Windows LAN verification covers Pelican restoration after restart and
rollback when a batch exceeds the host object quota. Streamed tags and other
record kinds remain outside this placement subset.
The shared HMV reader now comes from
[Chupathingy b00dc0c98](https://github.com/ChupathingyCE/chupathingyce/tree/b00dc0c98ec167219c2e38176b784c98991b8bfa/port/linux/game)
and validates the native 1–7 and 11–16 formats. The existing runtime checks
still accept only supported placements on the exact base cache. A validated
but unsupported record, AI route or dependency causes whole-layout refusal
before any edit. Keep the existing discovery tokens scoped to the current
placement, device and physics support. Full HMV 16, general authoritative
LiveLink transactions and streamed assets require their own runtime proof.

The fork's source selects stock protocol for ordinary games and Forge-specific
`0x4630` / game kind `0x46` for Forge at the refreshed pin (the README's older
`0x462A` description is stale); its messages and tag-streaming paths are
not automatically compatible with Forerunner. The
[Halo Content Evolved audit](UPSTREAM_FEATURE_MATRIX.md#halo-content-evolved-at-61fd80aa)
pins `61fd80aa` and records the existing paths Spark should use for asset
selection, scenario and game-mode authoring, Forge and Build & Playtest as
Forerunner adopts compatible operations.
A placement file does not supply missing client gameplay tags: every peer must
resolve compatible content and dependencies before spawning, including late
joiners. Existing visual-only loose-tag mods do not meet that requirement.
Keep proprietary base MCC data local; no asset-sharing capability is implied.

### Chupathingy HMV layout handoff

Desktop builds advertising `forge.hmv_base_placements.v1` expose **Save Layout
(.HMV)** and **Load Layout (.HMV)** in the existing host Forge Tools. The
directory is `<save root>/forge/<scenario short name>/`. Save writes
`forerunner.hmv`. Load prefers a supplied `import.hmv`, then the saved layout
when the import file is absent. **Load Saved (.HMV)** opens
`forerunner.hmv` directly, so the original `import.hmv` can stay in place.
Both actions validate the complete layout before applying a batch to an
empty Forge layout and show the title and creator on the host HUD.
Forerunner saves carry forward the HMV title, author, description and date.
To revise an existing credited save, open that save in the current Forge
session before editing. Forerunner never writes to `import.hmv`.

Use the matching compiled cache, including the native map checksum. This
placement interface accepts up to 128 unscaled base-map vehicle, weapon,
equipment or locally supported scenery records. Each is an ordinary single
object placed at start with its native tag path, team and pose. Respawn timers,
variants, AI, game markers, packs and special physics require support beyond
this interface. A file requiring such features is refused intact. Host limits
and gameplay-object restrictions still apply. Scenery is currently excluded
from sessions that accept remote connections, as it is for the text sidecar.

Desktop discovery feature `forge.hmv_local_devices.v1` adds **Forge → Local
Forge**. Use the matching multiplayer cache and the same `import.hmv`
slot. This local host accepts stock scenery and plain `mach` and `ctrl`
HMV records placed at start, with normal physics and the existing record
limits. The added objects use native creation and keep their tag defaults.
Set up linked switches, power groups and scripts in the native scenario.
Stock Silent Cartographer control 3 and machine 50 share position group
1 and power group 2. Control 3 has the scenario's
`not_usable_from_any_side` flag, and the native runtime reported it unusable.
This pair can check bindings. For physical actuation, export a CE609
scenario with a touched-by-player control and position-driven machine
sharing a repeatable position group. Give them powered device groups or
the default powered private groups. Use an animated platform, or a
door with the authored nonautomatic setting when door behavior is wanted.
Set positive powered position transition and acceleration times, place
the control within reach of a safe start and leave the machine room to move.
In the tested native implementation the stock Wizard alert light is a
gear and advances the shared position group on its own. Its converted
platform copy stayed still at zero acceleration. Keep the original gear
for continuously driven motion or author a separate powered on/off path.

On Windows x64 an independently rebuilt Danger Canyon CE609 fixture used
the stock control with a disposable Wizard machine set to platform and
0.125 seconds of powered position acceleration. Two keyboard E (Use)
presses moved the group and machine phase from 0.25 to 1 and then to 0. A separate
Slayer loopback host and connected client reached the same three states.
The input was on the host and the guest was still awaiting spawn.
Receipts are in `build/native-ce-position-switch-ramped/result.json` and
`build/native-ce-remote-switch/result.json`. Both were rebuilt fixtures.
Spark's original `b7f3b855` cache was disposed of after its compile check.
Stock inputs were preserved. Spark revision `ad73c05` records editable
switch settings, Save and Undo/Redo, independent CE609 readback, and the
same E-key host and connected-client phase sequence.

A two-start CE609 variant verified direct guest keyboard E on Windows x64.
The guest received the native Use offer. Both peers recorded the group's
0.25 to 1.0 to 0.0 sequence and intermediate machine animation phases.
In a second variant with an owned collidable A10 sliding door, the closed
panels stopped the guest at x 1.125. Guest E opened the door. Both peers
recorded matching open panel transforms, and the guest crossed the same
lane to x 2.843 with the host observing x 2.743. The corresponding
receipts are `build/native-ce-guest-switch/result.json` and
`build/native-ce-guest-door-collision/result.json`. The source caches
were preserved and disposable tags, maps and runtime folders were removed.

For a recovered control, clear Initially Off or assign a powered group as
well as enabling interaction. Map readback should verify the control and
machine share the intended position group. Provide separately usable starts
for network players. Slayer rejects a start within two world units of a
live opponent, so use separation beyond that floor and provide enough
valid starts for the variant. The full reopened Spark desktop
project-to-game workflow and human play remain open.
The HMV writer saves these devices with the original classes. Device
records stay outside the text sidecar and remote-hosted HMV path. Spark
can expose the local device export when the runtime advertises this
feature. Keep the base-placement export for older runtimes and remote
sessions. The [Chupathingy Forge placement
path](https://github.com/ChupathingyCE/chupathingyce/blob/0ec9360d7dcf96d4a99636fde6d2c5c1388ff56d/port/linux/game/forge.c#L2126-L2178)
uses the same native object creation. Windows x64 native placement and
save evidence: `build/native-forge-local-devices-play/result.json`
(Danger Canyon control) and `build/native-forge-local-machine/result.json`
(Wizard machine). Both runs bound UDP to loopback.

Desktop discovery feature `forge.hmv_local_physics.v1` extends the same
**Local Forge** session and HMV slot to version 7 placements with one Fixed
or Phased flag. The reviewed runtime must advertise both local Forge
features before Spark enables this export. Fixed copies return to the saved
position and orientation when loose. Existing Forge transform edits,
undo and redo set the updated pose. Phased copies use native non-collision
and can still be selected with the Forge aim tool. Phased pieces do not
block the occupied-space check for moving, rotating or restoring a nearby
solid copy. The same check still rejects solid blockers.
An existing Phased copy can overlap objects during ground placement,
rotation, host Undo/Redo and Forge LiveLink movement. Ground placement
still needs visible support. New duplicates start solid and need clear
space. Both flags survive
HMV save and reload. In Local Forge, select an unused copy and choose
**Change Physics** in Forge Tools to cycle Normal, Fixed and Phased. Clearing
Phased requires room for solid collision. Forge uses its own phase flag, so a
HaloScript collision setting survives the edit. Save the layout as HMV to
retain the mode. The existing plain HMV and text sidecar paths keep their
previous limits.

The implementation adapts BirchWood's
[ChupathingyCE Forge physics](https://github.com/ChupathingyCE/chupathingyce/blob/1b732f52d73f214d4f0068178d45753cca56dcf3/port/linux/game/forge_physics.inc)
under GPL-3.0, through `forge_hmv_placements` and `cheats_forge_update` in
`source/game/cheats.c`. Native scenario switch wiring uses the
position-driven machine settings above.

Desktop discovery feature `forge.hmv_host_physics.v1` enables the same
version 7 layout for a remote Forge host when every connected machine
negotiates Delta Forge placement physics. Use only the supported base-map
vehicle, weapon and equipment records. The host validates the whole HMV
before creating anything. An incompatible machine already in an ordinary
Forge match keeps playing and the special layout does not load. Once the
host activates these properties, later guests must negotiate support
before they spawn. Ordinary Forge layouts still accept legacy peers.
The feature uses spare fields in the existing object creation and state
messages. No HMV or message size changed.

A Windows x64 loopback host loaded a Spark-generated layout with suspended
Fixed and grounded Phased Warthogs. The existing guest and a late joiner
received matching object identities, fixed positions and phase flags.
Spark read both properties back from the host save. A legacy-protocol
arrival was declined before gameplay in the active layout. The match
and the compatible players continued. See `build/native-remote-forge-physics/result.json`.
A second
native run kept an existing legacy guest connected through a refused
version 7 import. See `build/native-remote-forge-legacy-gate/result.json`.

Desktop discovery feature `forge.guest_rotate.v1` describes the native
**Forge Tools → Rotate Aimed Copy** action. In a private Forge session,
the host opts in with `network.forge_guest_edits = true` or
`HALO_NET_FORGE_GUEST_EDITS=true`. A single-player client negotiates
Delta `forge_guest_edits` with that host. The live player aims at an unused
Forge copy within 20 world units and requests a quarter turn. The host checks
player ownership, current aim, the observed pose and native placement clearance.
The edit uses ordinary object replication and host Undo, Redo and Save HMV.
Spark can read the resulting HMV using the existing format. The action is
in-game. Host authorization and handling are in `source/game/cheats.c` and
`port/linux/game/network_distributed.c`.

Windows x64 loopback verified a guest turning a Spark-authored Fixed Warthog
from 0 to 90 degrees, host Undo and Redo, three matching object identities
and poses after a late join, and Spark readback of the saved Fixed flag and
yaw. See `build/native-guest-forge-rotate/result.json`.

Desktop feature `forge.guest_placements.v1` adds **Select Aimed Object**,
**Place Copy**, **Move Selected Copy**, and **Remove Aimed Copy** to the
same in-game menu. It uses the same host opt-in and negotiates Delta
`forge_guest_placements` alongside `forge_guest_edits`. The host keeps
each guest's selection for its current player and checks the source pose
before placement or movement. It uses the guest's live aim and native
ground clearance to determine the destination. Removal requires an
unused, aimed Forge copy. The host retains Undo, Redo, and HMV saving.
Spark can discover the actions and read the host's existing HMV output.

Windows x64 loopback verified rejection before selection, placement,
movement, and removal across host and guest, plus a late joiner receiving
the surviving copy. Spark read back the surviving Fixed placement and
creator metadata. A follow-up verified host Undo and Redo across both
players, rejection of a stale guest selection after Undo, and reloading
the saved layout after restarting Forerunner. See
`build/native-guest-forge-placements/result.json` and
`build/native-guest-forge-recovery/result.json`.
Authenticated human play remains open.

Desktop feature `forge.live_physics.v1` exposes **Change Physics** in the
existing hosted Forge menu for eligible vehicle, weapon and equipment copies.
The host cycles the selected copy. With the same private guest opt-in, a guest
with Delta `forge_guest_physics` can cycle the aimed copy. The host checks the
observed mode and pose before applying the edit. All joined players must support
Forge physics. Restoring Normal checks solid clearance, and can be retried
after moving the copy. Save HMV retains the existing format and physics flags.

Windows x64 loopback verified host and guest live edits, late-join Fixed and
Phased state, and a return to Normal on all three instances. The host blocked
restoring solidity beside an overlapping boulder. Moving the copy to clear
ground allowed it. Spark read the Fixed and Phased flags in the host save.
See `build/native-remote-forge-live-physics/result.json`. A separate
OpenCE-protocol guest stayed in the ordinary match while the host's
attempted change left the selected copy Normal on both machines. See
`build/native-forge-live-legacy-gate/result.json`.

The host's **Undo Edit** and **Redo Edit** restore the mode and pose of
the latest move, rotation, or physics edit, including an approved guest
edit. A blocked restoration of solid physics leaves the edit available
to retry when the space is clear. Windows x64 loopback verified a guest
edit, host Undo and Redo, a late client's matching state, and Spark HMV
readback after each save. A separate local test refused Undo into an
overlapping boulder, then restored Fixed after removing the blocker.
See `build/native-forge-physics-history/result.json` and
`build/native-forge-physics-history-clearance/result.json`.

Windows x64 tested a version 7 HMV generated by Spark's exporter at
`d4050d1`. Stock Blood Gulch held the fixed Warthog at z 6 across 53
observations spanning import and restart. The normal and phased Warthogs
fell. Save and restart kept all modes and the creator metadata. A focused
collision check covered ordinary point and ray pass-through, Forge
selection, attached objects, and existing HaloScript non-collision behavior.
Human collision playtesting remains open. Local receipts are in
`build/native-local-forge-hmv-physics/`.

Spark `630f91ab15bb3592047724caadd0be8a6ea852d2`'s Local Forge export
also passed direct playback. A fresh Level Editor export with SHA-256
`7eddb139014709a62868457a5a6a23e58581bae6e05b725bd3c6739aaffa3e62`
placed the native holo command control at (3.774, 16.842, 1.434) on the
matching Danger Canyon CE609 cache. Forerunner saved a byte-identical
layout, removed the copy through **Undo Copy**, and restored it through
**Load Saved (.HMV)** with the original import still present. The control
had its tag defaults and no native switch binding. UDP listeners stayed
on loopback and the original cache and import matched their input hashes.
Evidence: `build/native-spark-local-forge-7eddb139/result.json`.

Chupathingy nightly `7e2024d2` uses a stock Xbox multiplayer map list for
its local Forge launcher, which excludes Danger Canyon. The verified
shared case for that nightly remains the Blood Gulch SparkLink HMV below.
[Chupathingy Forge map list](https://github.com/ChupathingyCE/chupathingyce/blob/7e2024d2/port/linux/game/forge.c#L363-L378)

Reuse source: ChupathingyCE `1b732f52d73f214d4f0068178d45753cca56dcf3`
`port/linux/game/forge_files.c` and `forge_files.h`, retained verbatim under
[GPL-3.0](LICENSE.GPL-3.0). The original Forge integration is credited to
[ChupathingyCE contributors](https://github.com/ChupathingyCE/chupathingyce/commit/81d5526eb7716eaed82c13737b91ce3553f36231).
This adapter uses existing Forerunner host object creation, replication and
text sidecar rollback. It does not negotiate a new network protocol.

Spark `7c31919` exports the Forerunner placement subset as `import.hmv`
through its existing Forge layouts editor. Its history tracks pose edits
and preserves unsupported records for Chupathingy export. A Forerunner
playtest must match the runtime cache and require
`forge.hmv_base_placements.v1`. On Windows x64, Forerunner loaded the
production Spark export through Forge Tools and spawned a Warthog at the
edited Blood Gulch position (103.19, -160.85, 0.48). The import hash and
source maps were preserved. Evidence: `build/native-spark-hmv-forerunner/result.json`.
The HMV codec stays in Forerunner under its upstream license. A contribution
for upstream review can isolate this runtime placement adapter from Spark's
authoring code.

Windows x64 native Forge Tools saved a 180-byte version-1 layout with one
Pelican, then loaded it after process restart. The same host refused an
import with a 30-second respawn property before placement and retained its
bytes. Spark discovery returned the capability without writing files.
Evidence: `build/native-forge-hmv-verified/result.json`.

An official Chupathingy Windows nightly at `7e2024d2` saved a one-Warthog HMV
on Blood Gulch. Forerunner loaded it through Forge Tools, observed an added
native Warthog at (102.32, -160.85, 0.47), and exported it with the same
map checksum (56503715) and tag. The same nightly loaded that Forerunner
file and applied one placement with zero skipped. The harness's final
ordinary item sample timed out in Chupathingy's monitor mode. Its native
layout-application log records the outcome. Source maps and the imported file
were preserved. Evidence: `build/native-hmv-chupa-forerunner-roundtrip`.
Spark `cfe0a2cc517d1067451d6a7de027268885afd717`'s production SparkLink
exporter reproduced the recorded acknowledged revision 35 exactly. Its HMV
SHA-256 is `1dab054291db7851a29fce60ca2bdb06f6d584d7a57fff7d7a4a66bd22edeb59`.
Both Windows Forge runtimes loaded these bytes against Blood Gulch SHA-256
`50fe52406f075d975e24100a65b26ff696458023dd3509878953052ab0ef858f`.
Forerunner showed “SparkLink revision 35” and “Created by Équipe Forge” on
the HUD, spawned the edited vehicle at (104.25, -160.85, 0.45), and saved
team 0 with intact metadata. Chupathingy nightly `7e2024d2` reported one
placement and zero skips. Its native object inspection showed the Warthog
at the same XY with elevation 1.01 at that sample, facing (0.732, 0.682, 0),
team 0 and normal physics. The two samples do not establish identical
settling or simulation. Both imports and original map hashes matched after
the runs. Evidence: `build/native-sparklink-1dab-forerunner`
and `build/native-sparklink-1dab-chupa`. See the [pinned Chupathingy Forge
command reference](https://github.com/ChupathingyCE/chupathingyce/blob/7e2024d2/docs/forge.md).

In a native private Windows x64 OpenCE-protocol session, **Load Layout
(.HMV)** placed an armed Warthog on Blood Gulch for an already-connected
guest and an independent late joiner. Both clients received the Warthog
and its attached gun. **Undo Copy** removed both objects on all three
instances. Forge now distinguishes the vehicle's own attached factory
weapon from riders and independently owned attachments. This uses the
stock object lifecycle and existing multiplayer channel. This trial
covered ordinary object physics. Guest editing and live SparkLink
control remain open. Evidence is in `build/native-remote-forge-hmv/result.json`.

A separate private Windows x64 OpenCE-protocol run on the same cache
verified **Move Selected Copy**, **Undo Move or Rotate**, and **Redo Move
or Rotate** for one armed Warthog through the native Forge menu. Positions
on the host and connected guest matched within 0.02 world units at the
sampled edits. Spark read the moved position and original title and
author from the saved HMV. A late joiner received the edited position.
This establishes translation of a normal base-map vehicle. Evidence is
in `build/native-remote-forge-transform/result.json`.

A second native session verified **Rotate Selected Copy**, undo, redo
and late join on an armed Warthog. Read-only runtime samples taken from
the same native object identity showed the final heading on all three
instances to within 0.003 degrees. Spark read 88.08 degrees of yaw and
the original creator metadata from the saved HMV. This used Windows x64,
the OpenCE protocol and loopback. Evidence is in
`build/native-remote-forge-rotate/result.json`.

On Windows x64, two consecutive offline native host sessions showed the
decoded title and accented author, saved all four metadata fields,
reopened the Warthog through **Load Saved (.HMV)** after restarting, and
saved again. Original map hashes and import bytes matched afterward.
Evidence: `build/native-forge-hmv-creator-credits-final/result.json`
and `reload.jpg` in the same directory.

The refreshed branch includes compatible OpenCE transfer fixes now cherry-picked
here with original authorship (`ebfa05b7`, `796df195`). Existing map sharing asks
eight pieces of the host, two of peers, at most 32 overall; upload allowance and
rate calculation use 64-bit intermediates. Serving catalog files stay open only
through the serving frame, and the existing upload selector accepts up to
256000 KB/s without changing its default. Forerunner's private-join status also
uses the shared rate helper. No map bytes, packet layouts, hash validation,
Spark authoring schema or discovery capability changed. All local behavior and
throughput remain UNVERIFIED: upstream commit test claims are not our evidence.
No tests, builds, launches or pushes ran. Forge tag streaming remains separate
source-adoption work, not implied support.

UNVERIFIED campaign/co-op reuse from that pin: original commits `ac152e44`,
`8c70e633`, `511da10e`, `8903981f` and `958cd833` were cherry-picked with author
and provenance intact. `source/camera/director.c::director_unattended_scripted_camera`
and the native observer update let a host with no local player film scripted
cutscenes through existing co-op presentation messages. `network_coop.c` retains
the matching old-server fallback and existing new-game/recovery reset owners.
No camera/network payload was added. The fallback is presentation, not exact
reconstruction of a camera an older server never sent.

`source/hs/hs.c::main_set_map_name_evaluate` now distinguishes owning console,
script and global-initializer threads. Campaign scripts may request a native
next mission through `main.c::main_script_map_name`: MCC resolution remains in
`mcc_main.c` and requires the current package; CE uses this fork's existing
`halo_map_families.h` APIs and native solo-cache checks, resolving `<name>@ce`.
Known pack UI and Stubbs retain their existing native selection. Local/host
authority, Extraction and built-in Firefight outcome ownership are preserved;
unrelated scripts keep running. Pending destinations clear on loss, restart,
menu/map replacement and every native restore. Scripted CE transitions do not
award a stock mission selected earlier in the solo menu. Reduced MCC/CE builds
keep their feature gates. These ordinary campaign transitions do not implement
continuous MegaWorld traversal. Spark can use standard native `map_name` source
within these limits. Spark's earlier private Black Echo CE609 dc822e94
played the opening camera and loaded named sequel caaecf33 in Forerunner
eb0f19f8. The later authored retry in Spark c11ec2f1 waits on the native
safe-save gate and requests a checkpoint restore on rescue failure. Compile
and readback are recorded upstream. Resume runtime acceptance with the
reviewed playable retry cache, its matching banks, the exact objective and
failure trigger, and its named successor cache if testing progression.
The CE609 retry cache `85ece60a` supersedes the earlier placeholder
camera exports `23ea7826` and `aaa68ea2`. Supply its exact owned CE
resource banks from the build receipt. Select the existing authored
Extraction launch, Extra Enemies None and the built-in Firefight
director off. The Delta launch still requires a bound, sharing profile.
A direct private OpenCE LAN guest can Deploy with session gear. On
Win64 `4c843826` the guest used the hub, boarded Pelican seat 4, landed
and exited. Both peers received the initial objective, natural rescue
cameras and Advance sound, escort update and facility objective after
the Marine and guest reached the rally. The connected host stayed in
the hub. This does not verify authenticated persistence.

Keep using native `hud_set_objective_text`. Forerunner replays the
current value to a newly loaded peer through the existing co-op event.
Extraction owns recovery. Controlled loss of the Marine before the
rally on `85ece60a` restored the escort on both peers. Walking the
escort again advanced both to the facility. After a saved-world restore,
banking stays suspended. The host can now confirm Restart Level and
the guest can Deploy again in the fresh round. Manual Load Last
Checkpoint remains hidden. Never promise settlement on the restored
branch. Tell players to restart fresh before pursuing `gs_settled_7`.
Supply the named successor and transition for this retry revision.
Natural loss, guest animation and clean mission completion remain open.

Both peers showed the cinematic bars and followed `tf_insertion` and
`tf_departure` in the corrected cache when the cue was isolated with
the local host console. Both started the authored Marine advance sound.
The host's animation time advanced through the native `stand rifle
signal-move` clip. The camera evidence does not show that clip on the
guest. Keep foreground actor framing, checkpoint restoration and
complete objective replay as the gameplay gate. A complete
named transition also needs its matching successor cache. See the
[exact runtime evidence](TEST_EVIDENCE.md#black-echo-native-cinematic-and-retry-handoff).

The stock Silent Cartographer cinematic now has native two-peer acceptance
for letterbox fade-in, camera playback, the five opening dialogue cues and
return to control. Guest presentation applies changes through the existing
cinematic functions. For an authored dialogue or animation check, provide
the compiled cache and banks, the native trigger, and the expected camera,
dialogue and character-animation cue order. The stock replay provides a
runtime reference for the same native calls.
[Playback evidence](TEST_EVIDENCE.md#silent-cartographer-co-op-cinematic).

#### Black Echo private authoring handoff

Both files use the solo `be_native@ce` slot. Stage one at a time in a private
profile with the matching CE banks. The original and Latest remain unchanged.

| Variant | SHA-256 | Local file under `%TEMP%` |
| --- | --- | --- |
| Checkpoint retry | `b96bcf29a402ad0ed640761baae6221fd25fcbe20aa7da560e3ae440268f581e` | `GuiltySpark-BlackEcho-c10078f8-0ad/handoff/be_native.map` |
| Retry with authored cinematic | `85ece60ae63b324fbc88ec9df23dc1c55f4452fac99eeb5127a89bbdd8136ca8` | `GuiltySpark-BlackEcho-Cinematic-daed6a87-198/handoff/be_native.map` |

| Matching CE bank | SHA-256 |
| --- | --- |
| `bitmaps.map` | `317658e0ebd4aa189bac68e994fe0b515928f44d17b62ba676d8850aa329dd3d` |
| `sounds.map` | `81658a8d9b127b2771558a35e664ec3f1a2b370f271fe957426d945001ceb5d2` |
| `loc.map` | `1321e17b5a86be84b1930b6eb2e7fdfe9285275d5d54cbe3d4a3635e2bf04041` |

`gs_mission` waits for Pelican insertion and a live `be_marines` unit before
the cue. `gs_rescue_cinematic` cuts to `tf_insertion`, starts the Marine's
`stand rifle signal-move` clip from `characters/marine/marine.model_animations`
and plays the existing Advance line at gain 0.4. It waits 39 simulation ticks,
then checks animation and audio completion with separate 180-tick limits. It
cuts to `tf_departure` for 27 ticks and returns the view and input to the player.
The mission requests a native safe save before issuing `be_rescue_route`.
If the Marine dies, the rescue failure waits 60 ticks and calls `game_revert`.
The package has no added successor. Invader source and scenario readback,
including the exact sound path and camera coordinates, accompany each file.

Forerunner `999178dd5ece3ddbe4f3caf43a98dd389a38da2afdc727466aef54fdffe092f3`
loaded both exact caches. In the cinematic variant, a private diagnostic set the
insertion prerequisites and then induced rescue failure. Native playback reported
34, 29, 25, 21, 17, 13, 8, 4 and 0 remaining animation ticks. The final mixer
recorded dialogue at frame 90,240 at 48 kHz. The camera returned to first person.
The native restore returned one living Marine. The console transcript, audio,
rendered frames and exact run receipt are in `%TEMP%/GuiltySpark-BlackEcho-HandoffPlay-4a2a5803-b55`.
The later two-peer retry above covers insertion and restored objective
replay. Named progression still needs a linked successor. Extended occupied-seat boarding still requires a reviewed
extension-compatible toolchain, a rig with reuse rights and matching keys, and
runtime admission for the relevant cache extension.

An authored map can set the existing HaloScript `rider_ejection` value for
its own session. On a Forerunner client, that map rule expires on departure
or the next map's initialization. Downloaded map settings still use
HaloScript's saved-local restoration. This uses the existing native
global and requires no new seat schema or multiplayer field.

Legacy target conversion remains Spark's responsibility. The
[compatibility matrix](COMPATIBILITY_MATRIX.md) records the evidence limits for
Xbox, PC, CE, MCC and the community runtimes; unsupported gameplay is not a valid
export target merely because a file can be written.

Live-edit transactions remain a later gate. The immediate shared target is the
authored native Firefight loop above, without a generic RPC framework.

### Private Spark Live Link

The desktop capability `forge.hmv_live_fixed_scenery.v1` enables position
requests for one fixed, unused scenery copy in Local Forge. A Spark-owned
process token scopes HMV request and readback files to the private save
profile. Each move references the observed game revision and uses Forge's
existing environment clearance and object history. The game exposes its
actual accepted position through the same native HMV writer. A host edit
followed by Undo invalidates earlier Forge readback even if the pose matches.
Refresh the revision before resubmitting. Submitting the current position
acknowledges it without adding an edit or clearing Redo. Stock objects,
hosted games and changes to tags, orientation or physics are outside this
operation.

This path reuses the ChupathingyCE HMV reader at `1b732f52d73f214d4f0068178d45753cca56dcf3`
(GPL-3.0) already retained above, plus Forerunner's existing native Forge
move and history code. Windows compiler syntax checks passed. Linked game
and Spark acceptance are pending.

The additive desktop capability `forge.hmv_live_fixed_network_objects.v1`
uses the same exchange for one fixed, unused stock vehicle, weapon or equipment
copy in a private LAN Forge session. Every joined peer must negotiate existing
Forge physics support. The host validates the map checksum, tag, team, fixed
physics and unchanged orientation, then checks movement clearance. Existing
Forge history and object replication carry the accepted position, Undo and
Redo. The editor reads the host's resulting HMV revision and can reopen the
separate HMV saved through Forge Layouts. Local Forge scenery retains its
existing capability and workflow. The pinned upstream ChupathingyCE
`7d6cf0d4c4835bf64b8e3b5ca202c2452087608b` remains local-only. No upstream code
or dependencies were added.

**Native Forge equipment lifetime.** Existing plain HMV placements need
no conversion or timed respawn fields. While hosting Forge, editable copies
remain until normal gameplay consumption, removal or reset. Battle Creek
c65ac17d on Win64 18164cee passed two stock equipment records, guest
rotation and move, removal, empty-layout restore and ordinary pickup on a
private same-machine LAN. [Evidence](TEST_EVIDENCE.md#private-lan-forge-equipment-lifetime-and-guest-edits).
The fixed-object Spark live exchange above keeps its one-object limit.

## Alpine CE to MCC private conversion handoff

Use Alpine 1.0.0 converted to MCC13 at
`%TEMP%/GuiltySpark-Alpine-97ef5327-8e0/handoff/alpine.map`.
The 128,955,354-byte cache has SHA-256
`db41f21616082fa789b5e37c60babddb5c66f56387ef4998d7c0e24009ab6e50`.
Stage it in a private Forerunner data root as
`mcc_maps/alpine/alpine.map`. Forerunner
`999178dd5ece3ddbe4f3caf43a98dd389a38da2afdc727466aef54fdffe092f3`
accepted `local:mcc_maps\alpine\alpine:slayer` with OpenCE protocol.
The local player spawned, moved and used weapons and grenades. The runtime
converted 60 audio permutations and recorded 220 mixer events. Logs and
render captures are in `%TEMP%/GuiltySpark-Alpine-Forerunner-90cb3e5e-248`.

Invader found zero stubs or external bitmap or sound references and the same
1,658 recursive scenario tag identities on the source and output. The build
substitutes the MCC multiplayer UI root and records nine sound tags whose
distance defaults changed. The attributed private Spark ZIP has SHA-256
`23ddfb7ac38eef5ad412d200192e920989ad3201adc62edbd6a45552d5d955e6` and
reopened at the exact cache hash. Retail MCC installation and gameplay
await the matching Excession template. LAN and full match acceptance remain
open. Attribution and private use terms ship with the ZIP.

## Owner Review Arena native trigger and door

Preview.8's `owner_review_arena.map` cache `08bf37bf` passed private
Win64 LAN using the exact export on both peers. Ordinary movement
into `gs_tv_7a22b2665ca8` opened `gs_obj_0726dee7232b` on Vulkan and
D3D11. Both players crossed its native collision and saw the door
close from the far side. The stock door's timed close still applies
when automatic activation is disabled. The generated trigger waits
for all players to leave before it can open the door again. Verify
the intended approach timing when reusing the door tag.
[LAN evidence](TEST_EVIDENCE.md#owner-review-arena-authored-door-over-lan).

## Creator ZIP to live private Forerunner invitation

Spark created and compiled the shared arena `distribution_creator` as
MCC13. The map SHA-256 is
`63afc96b72e57e86c2077b3b96a2f1fb2327a5690f518da739e1667d206d1fb3`.
Its private attributed Spark ZIP SHA-256 is
`4bfcb512ceb4503b91e926425207cff701d32cba9e0eea3af688ce3f14489b8b`.
The fresh recipient installed `mcc_maps/distribution_creator.map`.
Invader reported zero stubs and external bitmap and sound references.

The private WSL2 Linux host `72900c796354` emitted a real game invitation.
Spark desktop `7249e07b6ab5` handed it to the reviewed Windows
Forerunner `999178dd5ece` profile after explicit confirmation. The
Windows runtime joined the Linux host through existing signaling over
an isolated local broker. Both runtimes verified the exact cache and
entered Slayer. Two named players moved and supplied 26 matched samples
across ticks 30–780. The largest observed positional separation was
0.074 world units. These two native environments shared one physical PC.

The exact private package and compiler receipt are in Windows temp
`Spark-Distribution-Create-2062784b-0c`. Native logs, the Windows
gameplay render and independent `match-readback.json` are in
`Spark-Distribution-Invite-3c943108-8`. Keep live public-provider
validation, physical two-computer acceptance and human gameplay separate.

### Halo 1 traced detail gloss discovery

Read world_tracing.layer_gloss_binding_compiled in the native authoring
catalog. Missing means unknown on older builds. True reports SDK support
in the client only. Consult layer_gloss for native senv cutout behavior.
Keep detail alpha separate from base coverage. Rebuild and reopen after
tag edits. No LiveLink bitmap write. At play time, "layer gloss unavailable"
means the provider retained detail colors without the gloss extension.

### Halo 2 Steam support files
On Win64 query --spark-capabilities 1 and find mode halo2 in compatibility_components.
Optional steam_mcc_support_files_present checks one Steam halo2/h2_maps_win64_dx11 folder.
False supplies steam_mcc_support_problem with installation or the first missing or
unrecognized shared.map, mainmenu.map, single_player_shared.map or textures.dat.
Map checks inspect header identity, footer and chunk table bounds. Updated discovery also checks expanded size, chunk count and individual stored or compressed ranges against the file and table. Payloads are not decompressed. Textures must be nonempty. Absent means unknown.
Refresh after installation. No writes, live edits, network authority or map build.
Local and Xbox sets remain independent. This inventory alone cannot establish
campaign readiness, component selection or support for a specific level.

### Native MCC title selection

For v1, require both --mode in process_entrypoints and the corresponding
game_runtimes[].native_mode on the reviewed executable. Accept only halo2
= halo2_mcc, halo3 = halo3_mcc and halo3odst = halo3odst. Use --mode=<value>
and the same HALO_PACK_MENUS in the isolated child. The legacy inspection_only
label still describes check_map. The selector identifies engine support only.
Verify the selected map and its dependencies before play and the loaded map
after launch. Never infer an installed map, network parity or a compiler from
the selector. Without it retain the existing compatibility checks.
