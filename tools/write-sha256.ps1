# Writes FILE.sha256 beside FILE: "<sha256>  <name>" and a LF, ASCII, the format sha256sum -c reads.
param([Parameter(Mandatory)][string]$File)
$ErrorActionPreference = 'Stop'
$path = (Resolve-Path -LiteralPath $File).Path
$hash = (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLower()
$line = "$hash  $([IO.Path]::GetFileName($path))`n"
[IO.File]::WriteAllText("$path.sha256", $line, [Text.Encoding]::ASCII)
