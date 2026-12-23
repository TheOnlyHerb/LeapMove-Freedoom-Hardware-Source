$ErrorActionPreference = "Stop"

$Root = $PSScriptRoot
$Toolchain = "C:\Program Files\Arm\GNU Toolchain mingw-w64-x86_64-arm-none-eabi\bin"

$Gcc = Join-Path $Toolchain "arm-none-eabi-gcc.exe"
$Size = Join-Path $Toolchain "arm-none-eabi-size.exe"
$ReadElf = Join-Path $Toolchain "arm-none-eabi-readelf.exe"
$Nm = Join-Path $Toolchain "arm-none-eabi-nm.exe"
$Objcopy = Join-Path $Toolchain "arm-none-eabi-objcopy.exe"

$Doom = Join-Path $Root "third_party\doomgeneric\doomgeneric"
$Source = Join-Path $Root "src"
$Build = Join-Path $Root "build\leapmove"
$Release = Join-Path $Root "release\Freedoom-LeapMove-Build"
$LinkerScript = Join-Path $Root "src\leapmove.ld"
$Makefile = Join-Path $Doom "Makefile"

foreach ($File in @($Gcc, $Size, $ReadElf, $Nm, $Objcopy, $LinkerScript, $Makefile)) {
    if (!(Test-Path $File)) { throw "Required file not found: $File" }
}

Write-Host "`n=== FREEDOOM LEAPMOVE 320x240 BUILD ===" -ForegroundColor Cyan
& $Gcc --version | Select-Object -First 1
New-Item -ItemType Directory -Force $Build | Out-Null

$Flags = @(
    "-mcpu=cortex-a7", "-marm", "-mfloat-abi=soft",
    "-Os", "-g", "-Wall",
    "-ffunction-sections", "-fdata-sections", "-fno-common",
    "-DNORMALUNIX", "-DFEATURE_SOUND",
    "-DDOOMGENERIC_RESX=320", "-DDOOMGENERIC_RESY=240",
    "-D_DEFAULT_SOURCE", "-I$Doom", "-I$Source"
)

$MakeText = Get-Content $Makefile -Raw
$Match = [regex]::Match($MakeText, '(?m)^SRC_DOOM\s*=\s*(.+)$')
if (!$Match.Success) { throw "Could not find SRC_DOOM in Makefile." }

$ObjectNames = $Match.Groups[1].Value.Trim() -split '\s+'
$Excluded = @(
    "doomgeneric_xlib.o", "doomgeneric_sdl.o", "doomgeneric_sdl2.o",
    "doomgeneric_win.o", "doomgeneric_linux.o"
)
$ObjectNames = $ObjectNames | Where-Object { $_ -like "*.o" -and $_ -notin $Excluded }

$Objects = @()

foreach ($ObjectName in $ObjectNames) {
    $Name = [IO.Path]::GetFileNameWithoutExtension($ObjectName)
    $CFile = Join-Path $Doom "$Name.c"
    $Object = Join-Path $Build "$Name.o"
    if (!(Test-Path $CFile)) { throw "Missing source file: $CFile" }

    Write-Host "[COMPILE] $Name.c"
    & $Gcc @Flags -c $CFile -o $Object
    if ($LASTEXITCODE -ne 0) { throw "Compilation failed: $Name.c" }
    $Objects += $Object
}

$CustomSources = @(
    "dg_leapmove.c", "w_file_leapmove.c", "lm_storage.c",
    "test.c", "runtime_stubs.c", "lm_sound.c"
)

foreach ($File in $CustomSources) {
    $CFile = if ($File -eq "dg_leapmove.c") {
        Join-Path $Root "src\leapmove\dg_leapmove.c"
    } else {
        Join-Path $Source $File
    }

    $Name = [IO.Path]::GetFileNameWithoutExtension($File)
    $Object = Join-Path $Build "$Name.o"
    if (!(Test-Path $CFile)) { throw "Missing custom source: $CFile" }

    Write-Host "[COMPILE] $File"
    & $Gcc @Flags -c $CFile -o $Object
    if ($LASTEXITCODE -ne 0) { throw "Compilation failed: $File" }
    $Objects += $Object
}

$StartObject = Join-Path $Build "start.o"
Write-Host "[COMPILE] start.S"
& $Gcc -mcpu=cortex-a7 -marm -mfloat-abi=soft -c (Join-Path $Root "src\start.S") -o $StartObject
if ($LASTEXITCODE -ne 0) { throw "Startup assembly compilation failed." }
$Objects = @($StartObject) + $Objects

$Elf = Join-Path $Build "freedoom-leapmove.elf"
$Map = Join-Path $Build "freedoom-leapmove.map"

Write-Host "`n=== LINKING ===" -ForegroundColor Cyan
& $Gcc -mcpu=cortex-a7 -marm -mfloat-abi=soft -nostartfiles `
    "--specs=nosys.specs" "-T$LinkerScript" `
    "-Wl,--gc-sections" "-Wl,-Map=$Map" `
    @Objects -lc -lm -lgcc -o $Elf
if ($LASTEXITCODE -ne 0) { throw "ELF linking failed." }

Write-Host "`n=== ELF INFORMATION ===" -ForegroundColor Cyan
& $ReadElf -h $Elf | Select-String "Class:|Data:|Machine:|Entry point"

Write-Host "`n=== SIZE ===" -ForegroundColor Cyan
& $Size $Elf

Write-Host "`n=== UNRESOLVED SYMBOLS ===" -ForegroundColor Cyan
$Undefined = & $Nm -u $Elf
if ($Undefined) { $Undefined } else { Write-Host "No unresolved symbols reported." }

$PossibleWads = @(
    (Join-Path $Root "release\Freedoom-LeapMove-FirstPort\freedoom2.wad"),
    (Join-Path $Root "assets\freedoom2.wad"),
    (Join-Path $Root "freedoom2.wad")
)
$Wad = $PossibleWads | Where-Object { Test-Path $_ } | Select-Object -First 1
if (!$Wad) { throw "freedoom2.wad not found." }

Remove-Item $Release -Recurse -Force -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force $Release | Out-Null
Copy-Item $Elf (Join-Path $Release "freedoom-leapmove.elf")
& $Objcopy -O binary $Elf (Join-Path $Release "Exp3.bin")
if ($LASTEXITCODE -ne 0) { throw "ELF-to-binary conversion failed." }
Copy-Item $Wad (Join-Path $Release "freedoom2.wad")

@"
Freedoom LeapMove experimental port

Target: ARM Cortex-A7, ARM state, soft-float.
Doom rendering resolution: 320x240.
Software framebuffer: RGB565.

IMPORTANT:
The framebuffer is currently held in application RAM only.
No PPU/display driver is connected yet.
No physical input driver is connected yet.
Timer is a temporary busy-wait approximation.
Audio and music drivers are disabled.
WAD loading and device loader compatibility remain experimental.

Do not treat this package as a playable device release.
"@ | Set-Content (Join-Path $Release "README.txt")

$Install = Join-Path $Root "Freedoom-Install-0067000A"
$InstallUS = Join-Path $Install "US"
New-Item -ItemType Directory -Force $InstallUS | Out-Null
Copy-Item (Join-Path $Release "Exp3.bin") (Join-Path $InstallUS "Exp3.bin") -Force
Copy-Item $Wad (Join-Path $InstallUS "freedoom2.wad") -Force
$Zip = "$Release.zip"
Remove-Item $Zip -Force -ErrorAction SilentlyContinue
Compress-Archive -Path "$Release\*" -DestinationPath $Zip

Write-Host "`n=== BUILD COMPLETE ===" -ForegroundColor Green
Write-Host "ELF: $Elf"
Write-Host "Package: $Zip"
Write-Host "Map: $Map"

