# Optional integration test. Run outside the sandbox with the complete upstream clone.
$ErrorActionPreference = 'Stop'
$tool = Join-Path $PSScriptRoot '..\tools\asset_browser_report.ps1'
$reportFile = Join-Path $PSScriptRoot '..\out\asset-browser\changes.md'
function Get-ReportFingerprint {
    if (Test-Path -LiteralPath $reportFile) { return (Get-FileHash -LiteralPath $reportFile).Hash }
    return 'absent'
}

$original = Get-ReportFingerprint
$end = 'b7f674c37377c2cfb5b8e56da3c6ae63c39f169d'
$sample = . $tool -Before d6f2448d7da2caa9fbab606ba5ee971d59e5fe42 -After $end -Preview
$text = $sample -join ' '
if (!$text.Contains("/blob/$end/docs/anno1800/engine/resources/ANNO1800-STREAMING-MAP.md#L105") -or
    !$text.Contains('rust/files/src/inherited.rs') -or $text -match '/rendering/|/quietly/|_117\.rs') {
    throw 'Unexpected report scope or missing revision/line link.'
}
foreach ($candidate in 'rust/research/src/new.rs','docs/anno1800/gameplay/new.md','rust/binja/src/new.rs') {
    if (!(Get-AssetTopic $candidate)) { throw "Missed $candidate" }
}
foreach ($candidate in 'docs/anno117/engine/notes.md','docs/anno1800/engine/rendering/new.md','app/viewer.py') {
    if (Get-AssetTopic $candidate) { throw "Unrelated $candidate" }
}
$noop = & $tool -Before $end -After $end -Preview
$worklist = & $tool -Before d686c3f -After e123d26 -Preview
if ($noop -notmatch 'No new upstream commit' -or $worklist -notmatch 'No matching native paths') {
    throw 'Expected no change or an unrelated change.'
}
if ((Get-ReportFingerprint) -ne $original) { throw 'Preview changed the local report.' }
Write-Output 'Historical report, scope filters, preview and unchanged cases passed.'
