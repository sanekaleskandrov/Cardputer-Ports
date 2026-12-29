$ErrorActionPreference="Stop"
$root="$env:LOCALAPPDATA\Temp\opencode"
$work="$root\frl-wifi"
$pkg="$root\cru-pio\packages"
$env:IDF_PATH="$pkg\framework-espidf"
$env:IDF_TOOLS_PATH="$root\cru-pio"
$env:IDF_PYTHON_ENV_PATH="$root\cru-pio\penv\.espidf-5.5.4"
$env:Path="$env:IDF_PYTHON_ENV_PATH\Scripts;$pkg\tool-cmake\bin;$pkg\tool-ninja;$pkg\toolchain-xtensa-esp-elf\bin;$root\cru-git\cmd;$env:Path"
$env:PYTHONUTF8='1'
New-Item -ItemType Directory -Force $work | Out-Null
Copy-Item "$PSScriptRoot\*" $work -Recurse -Force
foreach($name in 'course.h','fleet.h','circuits.h','steering.h','font.h','trees.h','board.h','sd.h','fat.h','lcd.h'){
    Copy-Item "$root\frl-build\$name" "$work\main"
}
Copy-Item "$PSScriptRoot\..\*.h","$PSScriptRoot\..\game.c","$PSScriptRoot\..\..\BinDeck\online\bindeck_wifi.h" "$work\main"
(Get-Content "$work\main\sd.h").Replace('feed();','') | Set-Content "$work\main\sd.h" -Encoding ASCII
Push-Location $work
try{
    $ErrorActionPreference="Continue"
    cmake -B build -G Ninja -DIDF_TARGET=esp32s3 "-DSDKCONFIG=$work\build\sdkconfig" "-DPYTHON=$env:IDF_PYTHON_ENV_PATH\Scripts\python.exe" -DPYTHON_DEPS_CHECKED=1 *> configure.log
    if($LASTEXITCODE){Get-Content configure.log -Tail 30;exit 1}
    ninja -C build -j 6 frl_wifi.elf *> build.log
    if($LASTEXITCODE){
        Select-String -Path build.log -Pattern 'error:|failed:|undefined reference|overflowed|will not fit|FAILED:|cannot find' | Select-Object -First 18
        Get-Content build.log -Tail 10;exit 1
    }
    Get-Content build.log -Tail 7
    & "$root\cardputer-esptool-570\esptool-windows-amd64\esptool.exe" --chip esp32s3 elf2image --flash-mode dio --flash-size 8MB --flash-freq 80m --elf-sha256-offset 0xb0 -o build/frl_wifi.bin build/frl_wifi.elf
    if($LASTEXITCODE){exit 1}
    xtensa-esp32s3-elf-size -A build/frl_wifi.elf | Select-String 'iram0.text|dram0.bss|dram0.data|flash.text'
}finally{Pop-Location}
