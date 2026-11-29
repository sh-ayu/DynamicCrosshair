$ErrorActionPreference = "Stop"

$root = Split-Path -Parent $PSScriptRoot
$modName = "DynamicCrosshair"
$manifest = Get-Content -LiteralPath (Join-Path $root "manifest.json") -Raw | ConvertFrom-Json
$lip = Get-Content -LiteralPath (Join-Path $root "lip.toml") -Raw
if ($lip -notmatch '(?m)^version\s*=\s*"([^"]+)"' -or $Matches[1] -ne $manifest.version) {
    throw "The versions in manifest.json and lip.toml must match."
}

$files = [ordered]@{
    "$modName.dll" = Join-Path $root "bin/$modName/$modName.dll"
    "manifest.json" = Join-Path $root "manifest.json"
    "modmenu.json" = Join-Path $root "modmenu.json"
    "LICENSE" = Join-Path $root "LICENSE"
    "README.md" = Join-Path $root "README.md"
    "README.ja.md" = Join-Path $root "README.ja.md"
    "CHANGELOG.md" = Join-Path $root "CHANGELOG.md"
}
foreach ($file in $files.Values) {
    if (!(Test-Path -LiteralPath $file -PathType Leaf)) {
        throw "Missing release file: $file"
    }
}

Add-Type -AssemblyName System.IO.Compression.FileSystem
$release = Join-Path $root "release"
New-Item -ItemType Directory -Path $release -Force | Out-Null
$zip = Join-Path $release "$modName-client-windows-x64.zip"
$stagingZip = Join-Path $release ([System.IO.Path]::GetRandomFileName())
try {
    $archive = [System.IO.Compression.ZipFile]::Open($stagingZip, "Create")
    try {
        foreach ($file in $files.GetEnumerator()) {
            [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile(
                $archive, $file.Value, "$modName/$($file.Key)", "Optimal"
            ) | Out-Null
        }
    } finally {
        $archive.Dispose()
    }
    Move-Item -LiteralPath $stagingZip -Destination $zip -Force
} finally {
    if (Test-Path -LiteralPath $stagingZip) {
        Remove-Item -LiteralPath $stagingZip
    }
}
Get-FileHash -LiteralPath $zip -Algorithm SHA256
