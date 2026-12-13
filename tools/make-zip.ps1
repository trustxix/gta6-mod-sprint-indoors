# Zips a folder with forward-slash entry names (Windows PowerShell's Compress-Archive writes backslashes,
# which some unzip tools mishandle).
param([Parameter(Mandatory)][string]$Source, [Parameter(Mandatory)][string]$Zip)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
$Source = (Resolve-Path -LiteralPath $Source).Path.TrimEnd('\')
if (Test-Path -LiteralPath $Zip) { Remove-Item -LiteralPath $Zip -Force }
$archive = [IO.Compression.ZipFile]::Open($Zip, 'Create')
try {
    Get-ChildItem -LiteralPath $Source -Recurse -File | Sort-Object FullName | ForEach-Object {
        $name = $_.FullName.Substring($Source.Length + 1).Replace('\', '/')
        [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, $_.FullName, $name, 'Optimal') | Out-Null
    }
} finally { $archive.Dispose() }
