# Water attackers and inland building targets

2026-12-23. Hex RVAs, Ubisoft then Steam. Rechecked both whole EXEs and all five XML hashes in the [combat receipt](../reference/nativefixes-combat-audit-20261214.json). The extracted XML is a local reference independent of the two executables. Capstone comparisons below ignore direct transfer destinations and RIP displacements. Key calls and data were checked separately.

## Why an impossible destination can pass

Gunboat 100437 (assets.xml line 603194) has Walking Water, AttackRange 40 and LineOfSightRange 100. Cannon Tower 1010523 (line 514493) has AttackableType HarbourBuilding and no Walking. These are configuration examples. The reported inland placement of a modded target was not reproduced in game.

D296D0/D2D070 (121 matching instructions) asks for property 16F on each object with R8B zero. An absent source leaves BL zero. An absent target explicitly zeroes EAX at D2976A/D2D10A. A second required query happens only for a present component. Failure of that second query contributes 8. DDA410/DDDDB0 maps Water (index 2) to zero through 5496B10/549AB58. Therefore a water ship and an immobile building without Walking compare equal at D2976C/D2D10C. The equality branch returns true without reading either position, range, terrain or even AttackableType. Changing the latter can admit an object elsewhere without supplying any navigation data.

The two identified direct E8 sites in executable sections are as follows.

- [Attack order](flak-fire-20261223.md) 8C2333/8C5C83 tests each resolved source against the target. True jumps to 8C237E/8C5CCE, past the rejection path and before further source checks.
- [Retention](projectile-target-selection-20261215.md) D29D86/D2D726 follows a separate conditional distance gate in D29C30/D2D5D0 (109 matching instructions). ActiveAttack skips that distance limit. Success produces 0000, failure produces 0101 with extra lost-target handling. This is one retention decision. Other gates can still remove a target.

Neither site is the general [automatic candidate filter](combat-enum-target-search-20261215.md). Squad assignment, recent-attacker selection, ranking, movement and actual launch have distinct paths. A rejection during retention can end an order or allow immediate reacquisition. See [order lifetime and firing](los-command-and-fire-20261223.md).

## Limits of the unequal-class path

The source class selects a navigation layer. 1BDDFA0/1BE1960 (76 matching instructions) queries both positions via slot +10 and compares (value >> 2) & 0FFFFFFF, rejecting the all-ones field. Matching valid fields allow immediate success. This compares the two supplied positions, without checking firing sight.

Otherwise 8CCB50/8D04A0 (47 instructions) receives the target XZ by reference, source class, effective attack range from CF7230/CFABD0 and flag 1. The callback slot is empty. Follow 1BDDDA0/1BE1760 to 1BE3E10/1BE77D0 (107 instructions) and 1BFF100/1C02AC0 (284 instructions). The wrapper can replace the input point using returned grid coordinates. On success D29879/D2D219 compares squared distance from that point to the target against squared effective range. This fallback receives no source XZ and the caller does not repeat the two-position comparison for the adjusted point. An in-range point alone does not establish a route from the ship or a clear shot. The exact grid enumeration, completeness and all map-specific virtual implementations remain open.

Separately D314BC/D34E5C invokes D28A60/D2C400 (775 matching instructions), including a position sight test at D293D1/D2CD71. Current and prospective sight also occur at D31577/D34F17 and D3159B/D34F3B. Failure at a sampled point cannot establish failure at all possible firing positions. CF5BE0/CF9580 uses effective attack range for horizontal distance. Sight radius alone is insufficient.

## Isolated original instruction controls

Local Reach.cpp SHA-256 59643503aa7e559532b220023f95f3523fe04ab86baa59fdfd5ad261a14b9b5f, MSVC x64. Load each pinned image with the host OfflineImage helper. Supply synthetic property and asset services only in the isolated copy (asset service data slot 62D5060/62DA330), a single inline 16F asset entry and WORD 2 at config +30. Run the original D296D0/D2D070 with source Water and targets lacking Walking or also using Water. Vary target X over 0, 50, 500, 5000 with source X and both Z zero. Each case returned true. Counts were three property calls and one asset lookup for the stationary case, four and two for Water. Eight checks per profile passed with no unexpected calls. No path manager, real island, live command, game startup, save or peer test. These are admission controls only.

## Effective weapon range and ring search controls

CF7230/CFABD0 obtains the asset Attacker and the runtime 34E upgrade list. Its tail transfer at CF7296/CFAC36 reaches 20677C0/206B170. For ordinary positive base range (+20), the loop over 32F properties sums signed WORD +10 amounts into the base or into a separate percentage according to BYTE +12. The final addition uses the adjusted base times the summed percentage divided by 100. The base sign controls clamping. This is current ordinary range only. It also explains why using either a base maximum or the current boosted value without the other equipment context is unsafe.

In the extracted XML, 111126–111128 combine a negative percentage AttackRangeUpgrade with UseProjectile 111134. Items 192164–192166 specify ActionDistance 50, 60 and 70 respectively. [Independent execution](combat-both-items-20261215.md) distinguishes a SpecialAction projectile from the live normal-fire override. ActionDistance is a configuration field. It alone does not establish effective reach, position targeting, splash extent or usability against a particular building. No upper bound on modded equipment follows.

At 1BFF100/1C02AC0, the search expands square rings, probing cells via virtual slot +18, with an optional filter in the supplied callback. The selected empty-callback path compares Manhattan offsets inside the ring. At 1BFF1F2/1C02BB2 the success flag stops further rings. Results need not minimize Euclidean distance. In an interior synthetic grid with only offsets (4,4) and (5,0) available, it returns (4,4). With only (5,0) available it returns (5,0). At an illustrative range of 5.25 cell widths, only the latter is inside the disk. A squared-distance rejection of the first point cannot prove impossibility. These are grid coordinates with a centered origin, not a reconstruction of world-to-grid rounding.

Local Grid.cpp SHA-256 be948f4b9135417b7069c355cbb9181f16738942fa80be0740d87a85c91492e8. MSVC x64 /O2 and OfflineImage, same pinned profiles. A synthetic inline 32F list produced 40 with no list or an empty list, then 50, 60 and 35 after sequential +10 flat, +20 percent and -50 percent. All five checks and both grid cases passed per image. Invoke the grid leaf with dimensions 513 squared, center (256,256), empty callback, bounded radius in low DWORD with presence byte 1, scale 1. Count calls with all cells rejected. For these interior cases the count is (2r+1) squared plus one, including a duplicate center. Local mean microseconds per lookup over max(32, floor(2000000/(4r²))) invocations follow.

| Radius in cells | Calls | Ubisoft µs | Steam µs |
| --- | --- | --- | --- |
| 8 | 290 | 0.73 | 0.69 |
| 16 | 1090 | 2.49 | 2.46 |
| 32 | 4226 | 10.42 | 10.15 |
| 64 | 16642 | 37.46 | 37.73 |
| 128 | 66050 | 155.78 | 155.55 |

The stub counts and rejects cells. It does not model actual terrain cost, occupancy, scheduling or game performance. No evidence that this virtual query exclusively represents permanently forbidden terrain. No validated grid lifetime or change notification for reuse.

## World coordinates and ordinary fire

Rechecked both executable hashes and five XML inputs against the combat receipts. Hex RVAs Ubisoft/Steam. The ordinary primary fire path at CF6382/CF9D22 subtracts target XZ from owner XZ (+40, +48), squares and adds in single precision, then calls CF7230/CFABD0. CF63B3/CF9D53 compares its squared result against squared distance. Equal distance passes. This is a current center test. It does not bound [separate actions](water-and-item-limits-20261223.md#item-action-distance-and-building-damage).

The unequal-class helper 8CCB50/8D04A0 reads path manager +220. 1BDDDA0/1BE1760 resolves the class through planner +A8 into the pointer range +B0..+B8. It passes layer +8 at 1BDDE32/1BE17F2. Layer construction 1BE0898/1BE4258 writes scale, reciprocal and half reciprocal at +8, +C, +10. For each nonnegative coordinate 1BE3E10/1BE77D0 divides by cell width and applies 4C07668/4C0AF48 before conversion to integer. The resulting cell is the floor for the tested finite domain. The grid comes from layer +18. Unchanged cell indices preserve the original coordinates. Changed indices give cell centers by multiplying both indices by width and adding half width at 1BE3F68/1BE7928.

Offline control with both pinned images and original wrapper, planner lookup, coordinate conversion, ring search and dense blocked predicate 1BE06A0/1BE4060. Synthetic class-zero mapping, empty callback, 128 by 128 dense grid and bounded range. Per profile 78 checks passed including positive coordinates near edges at synthetic scales 1, 2 and 4. At unit scale with target (64.5,64.5), range 5.25 and open cells (69,64) and (68,68), the wrapper returns (68.5,68.5), outside range. Closing only the latter returns (69.5,64.5), inside range. This extends the ring counterexample through world conversion. A successful search followed by a failed distance check is insufficient grounds for rejection.

For 15,000 one-cell openings per profile across six radii and four fractional positions the conservative enclosing window included every original success and every cell intersecting the disk under a closest-point check. Inputs were synthetic. No runtime grid acquisition, ship traversal, live orders, sparse-page fallback, save or peer synchronization was exercised. In particular this experiment supplies no evidence that a ship must always occupy a currently navigable cell.

## Synchronous water layer reads during initial selection

Static paired evidence (hex Ubisoft/Steam). Rechecked pinned images and XML as above. D2A13D/D2DADD derives the optional distance gate from stance +29 equal to zero. At D2A165/D2DB05 the candidate batch is still local. The gated ranker skips distant entries at CF6C77/CFA617. Without that gate CF6D59/CFA6F9 can prefer an Attacker over a nearer candidate. A command, a stored target and direct retaliation are distinct from this initial selection. See [command lifetime](los-command-and-fire-20261223.md).

- World getter 22E860/231C50 and path getter 8C7EE0/8CB830 resolve the calling thread's current simulation context at TLS +1580, check eligibility, then return +4C8 and +338 respectively or null. Their results are borrowed. [Initialization and pending work](water-updates-and-current-range-20261223.md#navigation-update-timing) distinguish manager +238, planner pointer +220, update vector +C8 and mask +D0. These predicates do not provide locks or a generation number.
- [World mask sources](water-and-item-limits-20261223.md#worldmanager-water-and-coastline-grids) supply +70, +78 and +A0. At 293AD0/296DC0 the coarse dimensions come from fine dimensions shifted right three. Class mapping and layer creation at 1BDF46B/1BE2E2B and 1BDF517/1BE2ED7 use planner +A8 and +B0..+B8. Construction at 1BE0894/1BE4254 records scaled dimensions at +28/+2C, class byte at +39 and the final grid at +18. Unit Water uses scale one. Verify the actual scale, class and dimensions at use. The Building asset getter 2007CE0/200B690 selects 114. See the [building contract](module-parent-build-contract.md).
- Grid dimensions +20/+24 are in cells. [Dense and paged layouts](water-and-item-limits-20261223.md#runtime-cell-encoding) use the low pair 01 for blocked. The third layout table 51DFAE0/51E31E0 delegates to 1BFFEF0/1C038B0. On square grids of at least 64 cells, initialization 1BFFDD0/1C03790 sets depth +80 and shift +88 to six and root stride +8C to ceil(width/64). The root pointer is +38. Each 16-byte record with low pair 11 uses a child pointer at +8 with index twice the X bit plus the Z bit, starting at bit five. Uniform records terminate traversal. Missing storage and synthetic default values cannot establish exclusion.

Local WaterCells.cpp SHA-256 bc35b62f03b6b4a8e72099ee7635ba87efdf914f60b1356ead813f6ebbd81538c. On each original offline image 10,000 synthetic 128-square windows per layout matched the respective virtual +18 predicate, including split nodes down to individual cells. A separate original ungated ranker control preferred the remote Attacker over a nearer non-Attacker. These observations cover neither concurrent mutation nor real level initialization, actual vessel positions, target assignment, save restoration or multiplayer agreement.

## Ungated ranking with an empty primary and queue target

Rechecked the 2F9-byte bodies CF6B80/CFA520 on both pinned images. With gate zero, empty stored IDs, distinct valid nonzero candidate identities and finite distances below FLT_MAX, neither identity shortcut wins. CF6D59/CFA6F9 requests property 13C with the required flag. Once an armed candidate leads, the unarmed case at CF6D6B/CFA70B advances. When the current leader lacks Attacker, a candidate with Attacker gains priority. The comparison at CF6E00/CFA7A0 skips equal or greater squared distance within the same class. Native input order therefore breaks ties. If a candidate outside ordinary range wins under these conditions despite in-range alternatives, none of those closer alternatives can have Attacker. The implication does not apply to a retained ID, a different gate or another selector.

Offline original-ranker comparisons per image used 5,000 shuffled synthetic lists of 9 to 1,024 entries with distant armed candidates and nearer unarmed alternatives. Selecting the nearest visible in-range object in original tie order, or retaining the original winner if none were visible, matched ranking the visible subset through the original in every case. Visibility was supplied as a fixture flag. This is a restricted equivalence check. It does not certify target eligibility, actual acquisition population, cache side effects or live scheduling.

## Initial selection return and priority controls

Confirmed the return boundary D2A165/D2DB05 on both pinned executables. RAX goes to R13, the caller checks null and the source identity flag, then reads the returned object's packed identity at D2A18A/D2DB2A. During this synchronous call the ranker borrows the candidate pointer range and does not free it. Gated distance comparisons precede both identity shortcuts. With no stored IDs, restricting candidates to current range retains the [same Attacker and distance priority](#ungated-ranking-with-an-empty-primary-and-queue-target). The original winner already in range consumes a position in this ordering. A remote winner with an in-range alternative implies the closer alternative lacks Attacker on the ungated empty-ID path.

Local WinnerFleet.cpp SHA-256 124c5b41a83455c74cd6e429fc02e5cafcb46282581de57e40a964f12feac5bf exercised both original rankers. An independent reference repeatedly ranked the in-range subset and removed the best remaining entry until the synthetic sight predicate accepted or 16 probes elapsed. Each image matched 5,000 shuffled cases (9–1,024 entries) with empty IDs, a mix of distant winners and in-range armed winners, integer distance ties, and substituted services. Repeated ranking is confined to the test oracle. No live visibility cost, peer agreement or automatic assignment is inferred.
