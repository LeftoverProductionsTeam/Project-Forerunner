# Project Contamination — runtime evidence

The shared v1 contract lives in Project Guilty Spark at
`docs/CONTAMINATION.md`. Spark owns conversion and compilation. Forerunner
uses the resulting native cache and the selected engine's simulation.
This ledger tracks experiments separately from the master totals.

## C-001 — Halo 2 scenery in CE

Spark v1 identified MCC Halo 2 Zanzibar scenery `no_swimming`, palette
21, placement 25 (zero-based), cache SHA256
563bef8cc5f8f8cf28112eff44f4e1377e1f012b69f65e3e2e9a04484c497ca7.
Spark's shared register now records five verified image chains with seven
levels each, CE bitmap readback and editor placement preview with a collision
overlay. The original shader template remains external. Spark e4b4c63b compiled after native
linked collision checks passed. The desktop GPU guard stopped the mixed
metal/ice check before acceptance. No CE
cache has been handed to Forerunner. In-game rendering, physical contact,
peer agreement and reopened gameplay remain unverified.

Use the existing private CE map check and isolated gameplay capture on a
disposable export. Keep exact source, conversion report, cache and runtime
hashes with the matched camera evidence. Compare the original CE scene
and edited scene. Check material textures and placement, then walk into
and around the object. Check the same placement after reopening in Spark.

In a native test session set HALO_NETWORK_TEST_ITEMS=1 and
HALO_NETWORK_TEST_SCENERY to the exact compiled tag path without extension.
Compare counts and world positions at common ticks, not process-local
datum handles. A target ray means the local player's camera-to-bounds-center
line first struck this object. Clear, occluded and untested rays are
inconclusive. No ray proves player collision or correct rendering.
Record local peers separately from independent machines.

For private builds with the extended probe, join scenery-pose and scenery-hit
to the original scenery line by tick and object ID within each process.
Compare forward, up and scale against the converted CE placement. The point,
normal, collision material type and surface are logged only for a target hit.
Compare the hit to the assigned CE collision group, not the render shader.

For mixed surfaces aim at each authored group separately. The optional
scenery-aim record uses the local unit's aiming vector from its camera
and requires a first hit on the exact object. Pair by local tick and ID.
Check the point and surface against the compiled collision triangles,
then check each material type. Missing records, a center hit alone or
two hits on the same group do not verify both groups. Win64 probe
compiled only. Spark's owned_ce_long_shader_and_linked_collision fixture confirmed
saved DXT1 input, full render shader, 11 UV pairs, five collision surfaces
and metal_thin plus ice in compiled tags. Live mixed-surface acceptance
awaits Spark's CE cache export.
The Win64 object compiled and native simulated rays passed target, occluded,
clear, full collision stack and mismatched path cases. Peak job commit
59.3 MiB. No runtime installation or converted-map acceptance claimed.

### Native control only

Private Windows build from b68808b44d plus the scenery diagnostic,
SHA256 e5ddfe3f8a0fc189203b7e8a560866ecb03b83be106eceafe3b9313a80d35422.
Stock Blood Gulch 50fe52406f075d975e24100a65b26ff696458023dd3509878953052ab0ef858f.
Two headless local SWAT peers, seeds 13 and 21, item interval 1 second,
exact tag `scenery\rocks\boulder\boulder`. At tick 30 both found one
instance at (37.93390, -88.69210, 0.08757). Host ray hit the boulder,
guest ray was occluded. Both still counted one at tick 60. No graphics
or physical traversal acceptance. Temporary copies disposed. This
checks the probe, not the transfer.
