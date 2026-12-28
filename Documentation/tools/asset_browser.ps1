# Bootstrap the configured interpreter even when Python is not on PATH.
$ErrorActionPreference = 'Stop'
$config = if ($env:ANNO_DOCUMENTATION_CONFIG) { $env:ANNO_DOCUMENTATION_CONFIG } else { Join-Path $PSScriptRoot '../local.json' }
$python = $null
if (Test-Path -LiteralPath $config) {
    $python = (Get-Content -LiteralPath $config -Raw -Encoding UTF8 | ConvertFrom-Json).tools.python
    if ($python -and ![IO.Path]::IsPathRooted($python)) {
        $python = Join-Path (Split-Path (Resolve-Path -LiteralPath $config)) $python
    }
}
if (!$python) { $python = 'python' }
& $python -B -X utf8 (Join-Path $PSScriptRoot 'asset_browser.py') @args
exit $LASTEXITCODE
