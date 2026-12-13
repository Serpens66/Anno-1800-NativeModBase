# Attack-notification audit follow-up

The [original pinned audit](attack-notification-audit.md) retains its historical exact bytes. This later correction was originally appended to that file and is retained verbatim below. See [the shared-host contracts](native-fixes.md#notification-matcher-correction-and-earlier-audit-corrections) for the current matcher boundary.

## Shared-host matcher audit correction (2026-12-13)

The [NativeFixes continuation](native-fixes.md#notification-matcher-correction-and-earlier-audit-corrections) traces the actual attack runtime matcher CQC at B9FEC0, its embedded jump-target comparator and the readable base-matcher body. Earlier B9EF60 is a generic CST matcher, not this attack instance. The warning outer assets use Template Notification and contain an embedded SideNotification asset through NotificationType; the embedded template/defaults own the effective duration. The payload WORD at C is recipient identity, not an island. Same-object changed-position mismatch is now reproduced in the original comparator offline in both exact builds. The correction uses a comparison-local view and native duration/matching, with no global timer. Live warning/audio/queue and MP results remain pending; earlier audit/test receipts retain their original scope.
