param([switch]$Test)
$ErrorActionPreference="Stop"
$root="$env:LOCALAPPDATA\Temp\opencode"
$work="$root\wheelie-idf"
$pkg="$root\cru-pio\packages"
$env:IDF_PATH="$pkg\framework-espidf"
$env:IDF_TOOLS_PATH="$root\cru-pio"
$env:IDF_PYTHON_ENV_PATH="$root\cru-pio\penv\.espidf-5.5.4"
$env:Path="$env:IDF_PYTHON_ENV_PATH\Scripts;$pkg\tool-cmake\bin;$pkg\tool-ninja;$pkg\toolchain-xtensa-esp-elf\bin;$root\cru-git\cmd;$env:Path"
$env:PYTHONUTF8='1'
$python="$env:IDF_PYTHON_ENV_PATH\Scripts\python.exe"
$flag=if($Test){"ON"}else{"OFF"}
New-Item -ItemType Directory -Force $work | Out-Null
Copy-Item "$PSScriptRoot\main","$PSScriptRoot\sdkconfig.defaults","$PSScriptRoot\CMakeLists.txt" $work -Recurse -Force
Push-Location $work
try{
    $ErrorActionPreference="Continue"
    cmake -B build -G Ninja -DIDF_TARGET=esp32s3 "-DWC_TEST=$flag" "-DSDKCONFIG=$work\build\sdkconfig" "-DPYTHON=$python" -DPYTHON_DEPS_CHECKED=1 *> configure.log
    if($LASTEXITCODE){Get-Content configure.log -Tail 30;exit 1}
    ninja -C build -j 8 WHEELIE.elf *> build.log
    if($LASTEXITCODE){Get-Content build.log -Tail 26;exit 1}
    & "$root\cardputer-esptool-570\esptool-windows-amd64\esptool.exe" --chip esp32s3 elf2image -o build/WC-RAM.bin build/WHEELIE.elf
    if($LASTEXITCODE){exit 1}
    & xtensa-esp32s3-elf-size -A build/WHEELIE.elf | Select-String 'iram0\.text |dram0\.(bss|data)|flash\.rodata'
    if(!$Test){Copy-Item build/WC-RAM.bin "$PSScriptRoot\Firmware\WC-RAM.bin" -Force -ErrorAction Stop}
}finally{Pop-Location}
