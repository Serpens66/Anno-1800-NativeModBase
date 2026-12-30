# Veröffentlichung und Test mit mod.io

**Installation, Update und Deaktivieren am 25.12.2026 bestanden** (mod.io-ID 6623241). Die Testpakete sind gelöscht, der Testmod lässt sich aus `Native/examples/native_mod` neu bauen. Offen sind nur Abbestellen und Löschen des Testmods sowie die Veröffentlichung. Nach dem Abonnieren muss der Mod in „Meine Sammlung“ erst aktiviert werden.

## Veröffentlichen

Reihenfolge einhalten, weil der Mod ohne passenden Host nichts bewirkt:

1. Änderungen im Repo `Native` pushen (erledigt, `f6054a8`).
2. [NativeModBase-0.15.0.zip](out/NativeModBase-0.15.0.zip) als GitHub-Release bereitstellen, nicht auf mod.io.
3. [NativeFixes-mod-0.90.zip](out/NativeFixes-mod-0.90.zip) auf mod.io hochladen.
