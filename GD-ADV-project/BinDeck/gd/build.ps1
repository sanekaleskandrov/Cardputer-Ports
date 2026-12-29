param([switch]$Test)
$ErrorActionPreference="Stop"
$root="$env:LOCALAPPDATA\Temp\opencode"
$work="$root\bindeck-gd"
$pkg="$root\cru-pio\packages"
$env:IDF_PATH="$pkg\framework-espidf"
$env:IDF_TOOLS_PATH="$root\cru-pio"
$env:IDF_PYTHON_ENV_PATH="$root\cru-pio\penv\.espidf-5.5.4"
$env:Path="$env:IDF_PYTHON_ENV_PATH\Scripts;$pkg\tool-cmake\bin;$pkg\tool-ninja;$pkg\toolchain-xtensa-esp-elf\bin;$root\cru-git\cmd;$env:Path"
$env:PYTHONUTF8='1'
$python="$env:IDF_PYTHON_ENV_PATH\Scripts\python.exe"
$flavor=if($Test){"test"}else{"release"}
& $python "$PSScriptRoot\prepare.py" $work $flavor
if($LASTEXITCODE){throw "Preparation failed"}
Push-Location $work
try{
    $ErrorActionPreference="Continue"
    cmake -B build -G Ninja -DIDF_TARGET=esp32s3 "-DSDKCONFIG=$work\build\sdkconfig" "-DPYTHON=$python" -DPYTHON_DEPS_CHECKED=1 *> configure.log
    if($LASTEXITCODE){Get-Content configure.log -Tail 30;exit 1}
    ninja -C build -j 8 GD_RAM.elf *> build.log
    if($LASTEXITCODE){Select-String -Path build.log -Pattern 'error:|undefined reference|overflowed|will not fit|FAILED:|cannot find' | Select-Object -First 24;exit 1}
    & "$root\cardputer-esptool-570\esptool-windows-amd64\esptool.exe" --chip esp32s3 elf2image -o build/GD-RAM.bin build/GD_RAM.elf
    if($LASTEXITCODE){exit 1}
    & xtensa-esp32s3-elf-size -A build/GD_RAM.elf | Select-String 'iram0\.text |dram0\.(bss|data)|flash\.rodata'
    if(!$Test){
        New-Item -ItemType Directory -Force "$PSScriptRoot\..\SD\Firmware" | Out-Null
        Copy-Item build/GD-RAM.bin "$PSScriptRoot\..\SD\Firmware\GD-RAM.bin" -Force
    }
}finally{Pop-Location}
