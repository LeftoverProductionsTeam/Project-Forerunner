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
overlay. The original shader template remains external.
### Verified local transfer

Spark docs/CONTAMINATION.md at 15dcf0471b64d64ecc4bdf7360f7ed49cdaea758
records the exact source, cache and frame hashes. Installed Forerunner
SHA-256 400da259a371fc6d0b083fcf930d63f89b12a3435cc2680d3e96c50664f90c9c
was rechecked against that evidence. Spark 1f1069bb loaded both edited
Blood Gulch copies. Private Spark 0cfc4d37 captured D3D11 frame 300
on ee1ecffa and 0657d906. At 640x480 the changed artwork affected
1,557 center pixels and zero control pixels by more than 32 in at least one color channel.

Private Spark 7b3afec1 recorded full forward input at X 66.699 from ticks
330-420 on 3835f72a and 26de6388. At tick 480 both players in separate
solo runs had cleared the sign on opposite sides. This accepts local
blocking and clearance. It does not establish precise texture orientation,
projectile response or synchronized contact. The temporary caches were
disposed. Reuse the existing sign fixture for the remaining checks.

### Paired collision

Spark docs/CONTAMINATION.md e759872a, candidate aa69be1d and installed
Forerunner 400da259 used CE cache SHA-256
84b92196cf93150350dad51205d12e728ea6786fc19d3abde9d05d1b7c677328.
Two local CTF clients agreed that guest slot 1 stopped at X 66.699
under forward input from tick 211 through 301. The host cleared the
parallel lane (X 68.024 host, 68.073 guest). This covers the first
artwork revision and same-PC contact only. Use SPARK_QA_SIGN_PAIR=1
with SPARK_QA_ZANZIBAR_SIGN=1 and the nearer team flag starts.
Projectile acceptance needs a private build including 7724ba781f.

### Contact evidence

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
and metal_thin plus ice in compiled tags. Live mixed-surface acceptance remains open.

With the same item interval and exact scenery path, scenery-impact is an
event from projectile collision, independent of the periodic aim sample.
Match the scenery ID within the same process and object lifetime. Compare
point and surface against the exported triangles. material is the collision
material type, resolved is the material after impact damage, response is the selected
projectile behavior and effect is the selected local effect tag ID. Do not
compare local IDs across peers or infer visible effects from selection.
Require real impacts on each material group.

Pair each scenery-impact with the following scenery-partition in event order
within one process. Check tick, scenery ID, projectile ID and surface together.
Use node, bsp and zero-based surface to look up the compiled collision face.
material_index selects a model material, whereas material and resolved are
material types. Preserve NONE values as unavailable. The native fixture
distinguished equal surface numbers on different partitions. Real impacts
remain pending.

Run `python tools/item_sync_check.py impacts LOG TAG PARTITIONS` separately
for each process. Pass the exact native scenery tag and the matching Spark
report's `physics.compiledSurfaceMaterials` JSON array. For C-001 the compiled
groups are 6 and 31. The check requires both and compares the original
material before damage resolution. Verify the cache identity separately.
Use one continuous log. The native logger fixture rejects mismatched
pairs, tick rewinds even on filtered placements, and hits spanning a
zero-instance count for the selected tag.
This does not establish live response or rendered effect fidelity.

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

## C-002 — Guardian materials on CE scenery

Source and full cache identities are in Spark's docs/CONTAMINATION.md,
C-002. Reuse the matched D3D11 evidence on Forerunner 400da259.
Spark b0639680 changed 5,075 central pixels with Guardian bark on Blood
Gulch (ffaf3484 to 5f5638ca). Spark 5da444b2 used a DXT5 shield base
and separate BGRA8 detail at 6×, nine levels each (e0efeb22 to 4b4137ef).
That view changed 2,564 central pixels. Both comparisons had zero control
changes, preserved the collision stop and allowed passage on either side.
This establishes CE image replacement and compiled layer bindings.
Isolated detail response, Halo 3 shader parity and live projectile material
coverage require separate evidence.
