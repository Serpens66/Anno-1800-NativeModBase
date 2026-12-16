# Danger grid ownership: construction, row stability and retirement

Read with the [consolidated lifecycle contract](combat-danger-lifecycle-20261216.md), [machine receipt](../reference/combat-danger-lifecycle-20261216.json) and [validation](../reference/validation/combat-danger-lifecycle-20261216.json).

Static original Ubisoft Anno1800.exe21.35902.2.34203, SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, preferred image base `0x140000000`, examined2026-12-16. Addresses, offsets and sizes are hexadecimal; explicit counts and arithmetic constants are decimal. Read-only Binary Ninja Free6.0.10905 view39/item20 and independently decoded original instructions support these selected contracts. No original-body/game/save/MP execution or host/mod implementation.

## The actual owners, not an assumed bare session base

CFB3D0 gets its manager through8C7EE0, which selects the existing TLS1580 context, preserves its virtual-role/D22B0({true,13}) gates, and returns context+338 or null. Ctor8C7A40 identifies that returned manager by the literal PathManager, vtable50E6498 and total deleting size258. Its stored name lengthB (11 decimal) is a string length, not an enum/holder index. This selected getter must not be relabelled as a generic raw GameSession pointer.

The positive ownership chain is:

| Storage | Exact source | Role |
| --- | --- | --- |
| CPathManager+220 |8C7A40 allocates218 bytes and calls1BDCA90 | Owned path context with vtable51DFCD8. |
| Nested path context+78 |1BDCA90 allocates38 bytes, stores vtable51DFCE8, constructs a40-byte tree sentinel and zero vector18/20/28 | Grid-row manager and its separate disk-offset cache. The RTTI label is obfuscated; no recovered public class name is invented. |
| Grid manager+18/+20/+28 |CFBA30/1BEE9A0 lookup and1BEE760 insertion | Sorted begin/end/capacity vector of28-byte keyed rows. |
| Row+0/+2 | Key BYTE tag, participant WORD | Existing Ground/Air contributions use tags2/3. Other rows/tags retain their independent meanings. |
| Row+8 | Embedded20-byte grid | Vtable at+0, cell-data pointer+8, widthDWORD10, heightDWORD14, cell-sizeDWORD18. Consequently row+10 is the grid's cell-data pointer. |

E9320 is a **different getter**: same context-role gate but returns context+208, the world/session owner used by the loader.8C96E0 reads QWORD at that returned object's+220 as two packed dimensionDWORDs. CPathManager+220 is a pointer; world+220 here is dimensions. Equal displacements on these different bases are not aliases.

## New rows start empty; existing rows are not cleared

1BEE760(gridManager,key4Bytes*,dimensions2DWORDs*) first finds the sorted key via1C2B920 and checks tag/participant. A match branches to the epilogue at1BEE8AA, without reallocating, clearing cells or updating geometry. It is not a map-reset or rebuild API.

Only a missing key constructs the grid: cell size8 decimal; width/height are each signed division of the corresponding dimension by8 with truncation toward zero. Original1BEE7FE..1BEE813 uses CDQ, AND7, ADD and SAR3. For nonnegative dimensions this is floor division, **not ceiling**. The resulting signedDWORD product is sign-extended for allocation; preserve original multiplication/conversion and overflow boundaries rather than claiming arbitrary supported dimensions.

1BEE854 allocates two bytes per cell,1BEE86A zeroes that buffer, and1BEE89A passes the new28-byte key/grid row to1C28D00. The latter computes the insertion position by tag/participant, returns an existing row without replacement, or inserts via1C30BC0 when capacity/position demands it. Its complete original body positively admits a shifting/reallocation path. A row or embedded-grid address is therefore not a stable lifetime key: adding another participant's row can move it while the logical grid and its separately allocated cell buffer survive. A future host-owned carrier should retain a grid-owner incarnation plus key and re-resolve live row storage, rather than preserve a raw vector-element pointer across insertion.

8C96E0, CPathManager virtual+8, prepares native path-layer configuration then calls1BDF2C0 with nested context, packed world dimensions, the manager's+228 provider and its configuration vector.1BDF2C0 initializes three **tag1** keys with selectors0..2 through1BEE760. These are not the two threat tags and this loop is not a169-participant danger rebuild. The separate participant consumer106B8D0 creates actual tag2/tag3 rows; see the participant supplement. Their creation order relative to object replay must be traced at the actual load dispatcher, not inferred from the three-row initialization loop.

The complete selected CPathManager virtual+A8 body8C8520 takes an archive/scope route for numeric scope7/11 and accesses nested context+98's GroupHandler/NextGroupID through1C2D3E0/1C2DD20. It does not serialize the+78 grid row/cell/mask state in this body. This is a bounded selected archive observation, not proof that every outer archive or external cache has been excluded. The object-property rebuild supplement establishes the separate reconstruction passes.

## Whole owner retirement differs from removing one live ship

CPathManager virtual+18=8C9B20 loads nested+220, invokes its deleting virtual0 with argument1 and then writes manager+220=0. The virtual target is1BDD1F0; it calls1BDD330, then conditionally sized-frees218 bytes. Ordinary CPathManager deleting destructor8C7E00 also releases that nested owner and later conditionally sized-frees258.

At the start of1BDD330, the current TLS1568 path-context pointer is cleared. Later the body visits nested+78: for each28-byte row it frees the cell buffer at row+10 and zeros that pointer, destroys the row vector and cached-offset tree, frees the38-byte grid manager and clears nested+78. This is bulk owner destruction. It does not subtract every Attacker contribution one at a time; all those cells cease to exist. Standalone grid-manager deleting destructor1BDD260 has the corresponding cell/vector/tree cleanup and optional sized free38.

Derived Both extension contract: when removing one source from a **still-live** grid generation, retire each old (layer,participant) footprint once before releasing its registration state. When the **entire grid owner has been retired**, invalidate that generation's side state without dereferencing or subtracting into its freed rows. Reusing the same sourceOID or allocator address after load is not proof of the same grid generation. A fresh grid needs fresh empty membership and replay; a retained live grid needs reconciliation, not merely zeroing its registration bits and adding again.

1BEE590 obtains its disk-offset cache through the current TLS1568 context and its+78 grid manager. This is not a freely interchangeable process-global cache pointer. The earlier conditional no-write/membership-bit caveat remains: when the native context/cache is unavailable, an attempted update is not a proven applied cell delta. Root scope does not certify thread migration or constructing a cache manually; preserve normal owning context and readiness.

## Evidence boundary

These are positive selected constructor, lookup/insertion, archive and destructor paths with original widths and owner bases. They establish the lifetime distinction needed by a Both carrier. They do not alone prove that every same-save load uses a new CPathManager, nor the ordering of every outer loader/error branch, every indirect row mutation or peer synchronization. The load supplement supplies the positively closed dispatcher chain and names its remaining outer boundaries separately.
