param([string]$Python='python',[string]$Work=(Join-Path $env:LOCALAPPDATA 'Temp\gd-adv-build'),[switch]$Compact)
$ErrorActionPreference='Stop'
$env:PYTHONUTF8='1'
$env:PLATFORMIO_SETTING_ENABLE_TELEMETRY='no'
$env:PLATFORMIO_SETTING_CHECK_PLATFORMIO_INTERVAL='0'
# Build in an ASCII path: the ESP build toolchain can fail on Cyrillic Windows paths.
New-Item -ItemType Directory -Force "$Work\main" | Out-Null
foreach($name in 'CMakeLists.txt','platformio.ini','sdkconfig.defaults','partitions.csv'){
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot $name) -Destination $Work -Force
}
Copy-Item "$PSScriptRoot\main\*" "$Work\main" -Force -Recurse
Push-Location $Work
try {
    $target=if ($Compact) {'compact'} else {'cardputer'}
    $output=if ($Compact) {'GD-SD.bin'} else {'GD-ADV.bin'}
    & $Python -m platformio run -e $target -j 6
    if($LASTEXITCODE){throw "PlatformIO failed: $LASTEXITCODE"}
    New-Item -ItemType Directory -Force "$PSScriptRoot\SD\Firmware" | Out-Null
    Copy-Item ".pio\build\$target\firmware.bin" "$PSScriptRoot\SD\Firmware\$output" -Force
} finally {
    Pop-Location
}
