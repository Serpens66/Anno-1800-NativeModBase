# FestivalType timing and stadium checks

Scope on 2026-12-30. This is an offline follow-up to the [paired festival audit](../Documentation/reverse-engineering/enum-profile-comparison.md#festival-start-and-end-scalars). No game or launcher was started. The regular module already has Ubisoft evidence for accelerated natural selection, quest requests, conditions, loading and a requested stop. Automatic expiration and a played stadium event remain open.

## What ends a normal festival?

The update checks **both the next tick and the happiness pool**. A clock value alone cannot predict when the festival ends. In the following table the addresses are image-relative, with Ubisoft 34203 first.

| Path | Ubisoft / Steam | What the original code checks |
| --- | --- | --- |
| Update | 792870 / 7961E0 | At +1DD, skip if manager +40 is later than the current simulation time. Equality allows the tick. The near-end warning occurs earlier and is separate. |
| Pool delta | 792F60 / 7968D0 | On the active path with available area data, subtract the configured drain from the input float. Cap this delta at zero. QueenParade (ordinal 9) and missing context take a zero-delta path. Mod1–Mod7 use ordinals 25–31. |
| Pool and end | 792A8E / 7963FE | Add the delta to manager +48 and clamp to the configured minimum and maximum. At or above threshold the game also tries selection. Shared start rejects an already active manager. After that, an active manager and a pool at or below zero call 795740 / 7990B0 then 7950A0 / 798A10 with EDX zero for the latter. |
| Schedule | 792AFF / 79646F | Write current simulation time plus the interval to +40. This is one update, without a loop replaying missed ticks. |

Asset 141893 overrides the pool bounds to −2500 and 6000, the threshold range to 4500–6000 and the drain to 200. It inherits TickInterval 60000 ms from properties-toolone.xml. The pool binder at 2277350 / 227AD00 reads drain and interval at +18 and +20 within the pool. The enclosing reader places that pool at +10. For example, with a starting pool of 4600, a constant input of zero and no interruption, 23 due ticks consume the pool. With constant input of 200 or more a positive pool does not decrease on this branch. These are arithmetic examples, not measured durations.

## Stadium interaction

Each championship supplies five reward tiers. In the checked game data every tier grants influence and one distinct FestivalBuff. All fifteen buff GUIDs occur exactly once among the 25 original festival effect lists. None of the three explicit regional lists in 141893 includes a stadium row.

| MonumentEvent | Reward assets in order | FestivalBuff | FestivalType | EventDuration | CooldownAfterEvent |
| --- | --- | --- | --- | ---: | ---: |
| 6495 Local | 6498–6502 | 6931–6935 | Stadium1–5 | 600000 ms | 1200000 ms |
| 6496 Regional | 6947–6951 | 6936–6940 | Stadium6–10 | 600000 ms | 1800000 ms |
| 6497 World | 6946, 6503–6506 | 6941–6945 | Stadium11–15 | 600000 ms | 2400000 ms |

The timed effect caller at 1092EF0 / 1096890 searches stock lists before the [supplemental lookup](../Documentation/reverse-engineering/enum-profile-comparison.md#explicit-festival-start-and-reverse-effect-lookup). A duplicate effect GUID in an extra row therefore cannot take precedence over a stadium row in this search. Use a distinct effect if your own timed request must identify the extra row. A direct quest start by type follows a separate path.

The lookup at 10934B4 / 1096E54 requests property 882. Factory case 882 constructs the object at 22CA440 / 22CDDF0. Its XML reader binds EventDuration at +18 and **CooldownAfterEvent at +F0** (22CB972 / 22CF322). With the prerequisite checks satisfied and a nonzero cooldown, 1093514 / 1096EB4 requests the matching festival. That explicit start can replace an active festival. Only if the resulting manager type matches does the caller write current simulation time plus the cooldown into +40 and zero the pool at +48. With the stock pool bounds and no intervening changes, the first eligible update at or after this deadline reaches the end branch. The ten-minute event duration is a different field.

## Evidence and remaining checks

The local workspace tool `Native/ModDrafts/EnumLab/tools/festival_check.py` requires Python, Capstone, pefile and the configured original images and XML. Run with `python -B` and assertions enabled. It verifies both complete image hashes, compares ten instruction windows (5705 bytes per profile) with relocations normalized, checks key call targets and field names, and follows all fifteen event rewards. This is a static comparison. It does not execute game code. The local receipt is `out/HardeningC1/paired.log` under EnumLab.

The retained Ubisoft verifier `out/accept-c1/verify.py` again reproduced all six earlier results, including the same four active festival start times across the accelerated reload. The saved test used 100 ms ticks and drain 0.1. The separate quest stop was requested explicitly. Earlier isolated original-code probes checked warning boundaries, reversing the stored bonus even on lookup withdrawal, switching from Mod7 to Stadium15 and stock-first lookup on a duplicate effect. These separate observations do not constitute an uninterrupted stadium playthrough.

For a later isolated game check, use a copy just before the due tick. Compare a strictly positive pool with a pool that reaches zero, then verify the active type clears, the stored bonus is reversed once and effects end. For the stadium case, compare the championship reward, type and next tick before and after reload, then verify cleanup at the cooldown boundary. Check an existing ModN festival replaced by the championship as well as an empty island. Rendering, normal-speed duration, actual reward dispatch and concurrent changes to the island remain unverified.
