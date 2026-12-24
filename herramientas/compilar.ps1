# SPDX-License-Identifier: GPL-3.0-only
# LINCE 7300: prepara todo lo necesario la primera vez y compila mod.dat y las apps.
# Uso, desde la carpeta del proyecto:
#   powershell -ExecutionPolicy Bypass -File herramientas\compilar.ps1
# Antes: instala Git y Python 3.14 (64 bits), y deja el firmware oficial de Icom en firmware\7300_143.dat
param([string]$Zip = "", [switch]$SoloPreparar)
$ErrorActionPreference = "Stop"
$ProgressPreference = "SilentlyContinue"
$raiz = Split-Path -Parent $PSScriptRoot
Set-Location $raiz
function Parar($t) { Write-Host "`nERROR: $t" -ForegroundColor Red; exit 1 }
function Paso($t) { Write-Host "`n== $t" -ForegroundColor Cyan }
function Comprobar($t) { if ($LASTEXITCODE -ne 0) { Parar $t } }

if (-not (Get-Command git -ErrorAction SilentlyContinue)) { Parar "falta Git: https://git-scm.com/download/win" }
$py = if (Get-Command py -ErrorAction SilentlyContinue) { "py" } else { "python" }
if (-not (Get-Command $py -ErrorAction SilentlyContinue)) { Parar "falta Python 3.14: https://www.python.org/downloads/" }
$fw = Join-Path $raiz "firmware\7300_143.dat"
if (-not $SoloPreparar -and -not (Test-Path $fw)) {
    New-Item -ItemType Directory -Force (Join-Path $raiz "firmware") | Out-Null
    Parar "falta firmware\7300_143.dat. Descarga la version 1.43 de la IC-7300 desde`n  https://www.icomjapan.com/support/firmware_driver/4800/`ny copia ahi el archivo .dat con ese nombre."
}
New-Item -ItemType Directory -Force "base", "work" | Out-Null

# Cargador y herramientas de JJ1BBY, en la version exacta con la que se ha probado LINCE
$repos = @{ "ic_cfw_apps" = "cbc56cc0be66fbb9752c3a632b6a543b769c348a"; "ic705-emulator" = "ff152946f9012c73abf326c239dca554fd484dd1" }
foreach ($r in $repos.Keys) {
    if (Test-Path "base\$r\.git") { continue }
    Paso "Descargando $r (JJ1BBY)"
    git clone --quiet -c core.autocrlf=false "https://github.com/JJ1BBY/$r" "base\$r"; Comprobar "no se pudo descargar $r"
    git -C "base\$r" checkout --quiet $repos[$r]; Comprobar "no encuentro la version probada de $r"
}
if (-not (Select-String -Quiet -Path "base\ic_cfw_apps\core\profiles\7300-1.43.toml" -Pattern "max_ms_at")) {
    Paso "Ampliando la transmision a 300 segundos"
    git -C "base\ic_cfw_apps" apply "$raiz\parches\sdk-voz-larga.patch"; Comprobar "no se pudo aplicar el parche"
}
if (-not (Test-Path "base\arm\bin\arm-none-eabi-gcc.exe")) {
    $sha = "864C0C8815857D68A1BBBA2E5E2782255BB922845C71C97636004A3D74F60986"
    if (-not $Zip) {
        $Zip = Join-Path $raiz "work\arm.zip"
        if (-not (Test-Path $Zip) -or (Get-FileHash $Zip).Hash -ne $sha) {
            Paso "Descargando el compilador de Arm (277 MB)"
            Invoke-WebRequest -UseBasicParsing -OutFile $Zip "https://developer.arm.com/-/media/Files/downloads/gnu/14.3.rel1/binrel/arm-gnu-toolchain-14.3.rel1-mingw-w64-x86_64-arm-none-eabi.zip"
        }
    }
    if ((Get-FileHash $Zip).Hash -ne $sha) { Parar "el compilador descargado no es el esperado; borra $Zip y repite" }
    Paso "Descomprimiendo el compilador"
    if (Test-Path "base\arm") { Remove-Item -Recurse -Force "base\arm" }      # restos de un intento a medias
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    [IO.Compression.ZipFile]::ExtractToDirectory($Zip, "$raiz\base\arm")
}
if (-not (Test-Path "base\venv\Scripts\python.exe")) {
    Paso "Preparando Python"
    & $py -m venv "base\venv"; Comprobar "no se pudo crear el entorno de Python"
    & "base\venv\Scripts\python.exe" -m pip install --quiet --disable-pip-version-check -r "base\ic705-emulator\requirements.txt" pyserial==3.5
    Comprobar "no se pudieron instalar los paquetes de Python"
}
if ($SoloPreparar) { Write-Host "`nTodo preparado."; exit 0 }

Paso "Compilando (unos minutos)"
$env:PATH = "$raiz\base\arm\bin;$env:PATH"
$env:IC_EMULATOR = "$raiz\base\ic705-emulator"
Set-Location "base\ic_cfw_apps"
& "..\venv\Scripts\python.exe" -m tools.ic705mod build --dat $fw --mod ..\..\mods\ft8 --mod ..\..\mods\navtex --mod ..\..\mods\imagen --mod ..\..\mods\texto --mod ..\..\mods\wspr --split --sd --out ..\..\work\out
$fallo = $LASTEXITCODE
Set-Location $raiz
if ($fallo -ne 0) { Parar "la compilacion ha fallado; el motivo esta en las lineas de arriba" }

Paso "Preparando la carpeta para la tarjeta SD"
$sd = "work\SD\IC-7300"
New-Item -ItemType Directory -Force "$sd\MODS" | Out-Null
Copy-Item "work\out\mod.dat" "$sd\mod.dat" -Force
Copy-Item "work\out\MODS\*" "$sd\MODS\" -Force
Write-Host "`nListo. Copia la carpeta IC-7300 de $raiz\work\SD a la tarjeta y sigue docs\INSTALACION.md" -ForegroundColor Green
