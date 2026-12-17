param(
    [Parameter(Mandatory)]
    [string]$SourceDirectory
)

$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path -LiteralPath $SourceDirectory).Path
$requiredRevision = 'a1153367d186ab924efa5cbeb17d884a90af0b97'
$revision = git -C $repo rev-parse HEAD
if ($LASTEXITCODE -ne 0 -or $revision -ne $requiredRevision) {
    throw "Use a checkout of xiaozhi-esp32_vietnam at $requiredRevision."
}
$key = Join-Path $PSScriptRoot 'wifi/key.h'
if (!(Test-Path -LiteralPath $key)) {
    throw 'Create the local pairing key first with node wifi/create-key.cjs.'
}

$boardPath = 'main/boards/xiaozhi-ai-iot-vietnam-es3n28p-lcd-2.8'
$changes = [ordered]@{
    'offline/application.cc' = 'main/application.cc'
    'display-fix/lcd_display.cc' = 'main/display/lcd_display.cc'
    'offline/music.cc' = 'main/features/music/esp32_music.cc'
    'firmware/esp32_music.h' = 'main/features/music/esp32_music.h'
    'offline/mcp.cc' = 'main/features/mcp_server_features.cc'
    'firmware/16m.csv' = 'partitions/v2/16m.csv'
    'firmware/es3c28p.sdkconfig' = 'sdkconfig'
    'firmware/board.defaults' = 'board.defaults'
    'firmware/dependencies.lock' = 'dependencies.lock'
}
$boardFile = "$boardPath/xiaozhi_ai_iot_vietnam_es3n28p_lcd_2.8.cc"
$trackedChanges = git -C $repo status --porcelain --untracked-files=no
if ($LASTEXITCODE -ne 0 -or $trackedChanges) {
    throw 'Prepare a clean upstream checkout for the firmware overlay.'
}
foreach ($item in $changes.GetEnumerator()) {
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot $item.Key) -Destination (Join-Path $repo $item.Value)
}

$includeRoot = Join-Path $repo "$boardPath/miu-release"
foreach ($folder in 'offline', 'firmware', 'wifi') {
    New-Item -ItemType Directory -Path (Join-Path $includeRoot $folder) -Force | Out-Null
}
foreach ($file in 'miu.h', 'sync.h', 'store.h', 'size.h') {
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot "offline/$file") -Destination (Join-Path $includeRoot 'offline')
}
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'firmware/covers.inc') -Destination (Join-Path $includeRoot 'firmware')
Copy-Item -LiteralPath $key -Destination (Join-Path $includeRoot 'wifi/key.h')
Set-Content -LiteralPath (Join-Path $includeRoot '.gitignore') -Value '/wifi/key.h' -Encoding ascii
$boardSource = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'offline/board.cc') -Raw
$boardSource.Replace('#include "miu.h"', '#include "miu-release/offline/miu.h"') | Set-Content -LiteralPath (Join-Path $repo $boardFile) -Encoding utf8NoBOM
Write-Output "Prepared $repo with the Miu Music firmware sources."
