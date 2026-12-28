# Run outside the Windows sandbox, like the update batch. Reads committed objects only.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidatePattern('^[0-9a-f]{7,40}$')][string]$Before,
    [ValidatePattern('^(HEAD|[0-9a-f]{7,40})$')][string]$After = 'HEAD',
    [switch]$Preview
)
$ErrorActionPreference = 'Stop'
$repository = (Resolve-Path -LiteralPath "$PSScriptRoot\..\..\Others\anno-asset-browser").Path
$output = Join-Path $PSScriptRoot '..\out\asset-browser\changes.md'
$upstream = 'https://github.com/Gosolceser1/anno-asset-browser'

function Get-AssetCommit([string]$Ref) {
    $id = git -C $repository rev-parse --verify "$Ref^{commit}"
    if ($LASTEXITCODE -ne 0 -or $id -notmatch '^[0-9a-f]{40}$') { throw "Unknown commit $Ref" }
    return $id
}

function Get-AssetTopic([string]$Path) {
    # Favor research and readers. Leave rendering, other games and unrelated CLI programs out.
    if ($Path -match '(_117|/anno117/|/rendering/|/bin/(quietly|keep_working)/|-(texture|model|graphics-settings|04-rdm|05-textures))') { return }
    switch -Regex ($Path) {
        '^docs/anno1800/.*\.(md|tsv|json)$' { return 'Anno 1800' }
        '^docs/(README\.md|shared/engine/(ANNO1800-|DECODED-|engine-|game-data|hand-written))' { return 'Shared references' }
        '^rust/(research|binja|binja-host)/.*\.(rs|toml|md)$' { return 'Analysis tools' }
        '^tools/dev/(?!film/|verify_static_render).*?\.(md|py|rs|ps1)$' { return 'Analysis tools' }
        '^rust/(Cargo\.(lock|toml)|files/src/((extract|facts|followed|probes)/|(archive|assets|filedb|game|inherited|names|xml)\.rs$))' { return 'Build and data readers' }
        '^app/(anno_rda|exe_|asset_facts|engine_|filedb|game_data)' { return 'Build and data readers' }
    }
}

$from = Get-AssetCommit $Before
$to = Get-AssetCommit $After
if ($from -eq $to) {
    Write-Output 'No new upstream commit. Previous report retained.'
    return
}

# Treat moves as deletion + addition so both entry into and exit from scope are visible.
$changes = git -C $repository -c core.quotepath=false diff --no-renames --name-status $from $to --
if ($LASTEXITCODE -ne 0) { throw 'Cannot compare upstream trees.' }
$items = @(foreach ($change in $changes) {
    $status, $path = $change -split "\t", 2
    $topic = Get-AssetTopic $path
    if ($topic) { [pscustomobject]@{ Topic=$topic; Status=$status; Path=$path } }
})
if (!$items.Count) {
    Write-Output "No matching native paths. Previous report retained. $upstream/compare/$from...$to"
    return
}

$labels = @{ A='Added'; M='Changed'; D='Removed'; T='Type changed' }
$report = @(
    '# Anno Asset Browser update'
    ''
    "[$($from.Substring(0, 10)) to $($to.Substring(0, 10))]($upstream/compare/$from...$to) | $($items.Count) matching paths out of $($changes.Count)."
    ''
    'External research leads only. Check both game profiles independently. The links point to the first changed hunk or to the previous version of removed files.'
    ''
)
foreach ($group in ($items | Group-Object Topic | Sort-Object Name)) {
    $report += "## $($group.Name) ($($group.Count))"
    $report += ''
    foreach ($item in ($group.Group | Sort-Object Status, Path | Select-Object -First 8)) {
        $path = $item.Path
        $link = ($path.Split('/') | ForEach-Object { [Uri]::EscapeDataString($_) }) -join '/'
        $revision = $to
        $anchor = ''
        $summary = @{}
        if ($item.Status -eq 'D') { $revision = $from }
        elseif ($item.Status -eq 'M' -or $item.Status -eq 'A') {
            # No external diff drivers. Avoid loading large name tables into the report.
            git -C $repository --literal-pathspecs diff --no-color --no-ext-diff --no-textconv -U0 $from $to -- $path |
                ForEach-Object {
                    if (!$summary.line -and $_ -match '^@@ [^+]+\+(\d+)') { $summary.line = $Matches[1] }
                    if (!$summary.title -and $_ -match '^\+(?:#{1,4} +|//! +|"""| +anno_research (?:1800|both) )(.{3,90})') {
                        $summary.title = $Matches[1] -replace '[^a-zA-Z0-9 .,/()_-]', ' '
                    }
                }
            if ($LASTEXITCODE -ne 0) { throw "Cannot inspect $path" }
            if ($summary.line) { $anchor = '#L' + [Math]::Max(1, [int]$summary.line) }
        }
        $title = $path -replace '[\[\]<>*]', '_'
        $detail = if ($summary.title) { " - $($summary.title.Trim())" } else { '' }
        $report += "- $($labels[$item.Status]) [$title]($upstream/blob/$revision/$link$anchor)$detail"
    }
    if ($group.Count -gt 8) { $report += "- $($group.Count - 8) more in the full comparison above." }
    $report += ''
}
if ($Preview) { $report; return }
[IO.Directory]::CreateDirectory((Split-Path $output)) | Out-Null
[IO.File]::WriteAllLines($output, [string[]]$report, [Text.UTF8Encoding]::new($false))
Write-Output "$($items.Count) matching paths. Report: $([IO.Path]::GetFullPath($output))"
