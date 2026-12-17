$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$url='http://127.0.0.1:18473'
function Test-MiuServer {
 try {return $null -ne (Invoke-RestMethod "$url/api/library" -TimeoutSec 2).songs} catch {return $false}
}
if (!(Test-MiuServer)) {
 $node=(Get-Command node.exe).Source
 $job=Start-Process -FilePath $node -ArgumentList 'wifi/server.cjs' -WorkingDirectory $PSScriptRoot -WindowStyle Hidden -RedirectStandardOutput "$PSScriptRoot/wifi/server.log" -RedirectStandardError "$PSScriptRoot/wifi/error.log" -PassThru
 for($i=0;$i -lt 15;$i++){Start-Sleep -Milliseconds 300;if(Test-MiuServer){break}}
 if(!(Test-MiuServer)){throw "Miu Music cannot start. Check wifi/error.log"}
}
if($args -notcontains '-NoBrowser'){Start-Process $url -WindowStyle Hidden}
