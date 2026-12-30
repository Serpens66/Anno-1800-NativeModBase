# Local paths for the test scripts, see ModDrafts/README.md. Dot-source it while standing in a draft's out folder.
# Sets $cfg (paths), $o (results, the current folder), $draft (folder of the draft) and $drafts. -bash prints the paths for go.sh
param([switch]$bash)
$drafts=Split-Path -Parent $PSScriptRoot
$cfg=& {
  $file=if($env:ANNO_DRAFTS_LOCAL){$env:ANNO_DRAFTS_LOCAL}else{"$drafts\local.json"}   # the variable is for tests with dummy folders
  if(!(Test-Path -LiteralPath $file)){throw 'Copy ModDrafts/local.example.json to local.json and fill it in'}
  $c=Get-Content -LiteralPath $file -Raw -Encoding utf8 | ConvertFrom-Json
  $doc="$drafts\..\Documentation\local.json"; $n=if(Test-Path $doc){Get-Content $doc -Raw -Encoding utf8 | ConvertFrom-Json}
  $game=if($c.game){$c.game}else{$n.gamePath}; if(!$game){throw 'game is missing in local.json'}
  $game=[IO.Path]::GetFullPath($game)
  $docs=if($c.documents){$c.documents}else{Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'Anno 1800'}
  [pscustomobject]@{
    game=$game; bin="$game\Bin\Win64"; launcher=if($c.launcher){$c.launcher}else{[IO.Path]::GetFullPath("$game\..\..")}
    documents=$docs; account="$docs\accounts\$($c.account)"; python=if($c.python){$c.python}else{$n.tools.python}
    clientDocuments=$c.client.documents; clientBin=if($c.client.game){"$($c.client.game)\Bin\Win64"}
    clientAccount=if($c.client.account){"$($c.client.documents)\accounts\$($c.client.account)"}; clientChannel=$c.client.channel
    loader="$drafts\..\Documentation\out\ASILoader\version.dll" }
}
$o=(Get-Location).ProviderPath; $draft=$null
# Pictures, backups and logs land in the current folder. Only out/ is ignored by Git.
if($o -match '^(.*\\ModDrafts\\[^\\]+)\\out(\\|$)'){$draft=$Matches[1]}else{throw 'Start this from the out folder of a draft'}
if($bash){ $v=[ordered]@{PY=$cfg.python;BIN=$cfg.bin;DOCS=$cfg.documents;ACC=$cfg.account;CBIN=$cfg.clientBin;CDOCS=$cfg.clientDocuments;CACC=$cfg.clientAccount}
  foreach($k in $v.Keys){"$k='$("$($v[$k])".Replace('\','/').Replace("'","'\''"))'"} }
