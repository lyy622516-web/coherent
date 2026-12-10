param([string[]]$CliArgs,[string]$Name)
$ErrorActionPreference='Stop'
$raw=& 'C:\Program Files\lceda-pro\lceda-pro.exe' @CliArgs | Out-String
$j=$raw|ConvertFrom-Json
$raw|Set-Content -LiteralPath (Join-Path $PSScriptRoot ($Name+'.json')) -Encoding UTF8
if($j.ok -ne $true){throw $raw}
$j|ConvertTo-Json -Depth 80 -Compress
