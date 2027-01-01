# SPDX-License-Identifier: GPL-3.0-only
# LINCE 7300: prepara todo lo necesario la primera vez y compila mod.dat y las apps.
# Uso, desde la carpeta del proyecto:
#   powershell -ExecutionPolicy Bypass -File herramientas\compilar.ps1
# Antes: instala Git y Python 3.14 (64 bits), y descarga el firmware oficial 1.43 de Icom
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

# Firmware oficial: vale el .dat, o el ZIP tal como lo da Icom, en firmware\ o en Descargas
$fw = Join-Path $raiz "firmware\7300_143.dat"
$shaFw = "4D84A2A6065E3EE93233C4B2381E6EE2C8079ED9CB6A4E6314DD8E73A5C81B3D"
if (-not $SoloPreparar) {
    New-Item -ItemType Directory -Force "$raiz\firmware" | Out-Null
    if (-not (Test-Path $fw)) {
        foreach ($d in "$raiz\firmware", "$env:USERPROFILE\Downloads") {
            if (Test-Path "$d\7300_143.dat") { Copy-Item "$d\7300_143.dat" $fw; break }
            if (Test-Path "$d\7300_143.zip") { Expand-Archive "$d\7300_143.zip" "$raiz\firmware" -Force; break }
        }
    }
    if (-not (Test-Path $fw)) {
        Parar "falta el firmware oficial 1.43 de la IC-7300. Descargalo de`n  https://www.icomjapan.com/support/firmware_driver/4800/`ny deja el archivo (7300_143.zip o 7300_143.dat) en la carpeta firmware."
    }
    if ((Get-FileHash $fw).Hash -ne $shaFw) {
        Parar "firmware\7300_143.dat no es el firmware 1.43 oficial, o se ha descargado mal. Borralo y descargalo otra vez de Icom."
    }
    Write-Host "Firmware oficial 1.43: correcto"
}
New-Item -ItemType Directory -Force "base", "work" | Out-Null

# Cargador y herramientas de JJ1BBY, en la version exacta con la que se ha probado LINCE
$repos = @{ "ic_cfw_apps" = "21cd2a48fc7744d0306079cdf5e55746391ab6a8"; "ic705-emulator" = "889d2ffda49edab5cf22501b840ef3d41a4db9ad" }
foreach ($r in $repos.Keys) {
    if (Test-Path "base\$r\.git") {
        if ((git -C "base\$r" rev-parse HEAD) -eq $repos[$r]) { continue }
        Paso "Actualizando $r (JJ1BBY)"                       # de una version anterior de LINCE; ahi solo esta cambiado nuestro parche
        git -C "base\$r" fetch --quiet origin; Comprobar "no se pudo descargar $r"
        git -C "base\$r" checkout --quiet --force $repos[$r]; Comprobar "no encuentro la version probada de $r"
        continue
    }
    Paso "Descargando $r (JJ1BBY)"
    git clone --quiet -c core.autocrlf=false "https://github.com/JJ1BBY/$r" "base\$r"; Comprobar "no se pudo descargar $r"
    git -C "base\$r" checkout --quiet $repos[$r]; Comprobar "no encuentro la version probada de $r"
}
if (-not (Select-String -Quiet -Path "base\ic_cfw_apps\core\profiles\7300-1.43.toml" -Pattern "max_ms_at")) {
    Paso "Ampliando la transmision a 300 segundos"
    git -C "base\ic_cfw_apps" apply "$raiz\parches\sdk-voz-larga.patch"; Comprobar "no se pudo aplicar el parche"
}
if (-not (Select-String -Quiet -Path "base\ic_cfw_apps\core\profiles\7300-1.43.toml" -Pattern "^\[sound\]")) {
    Paso "Sonido por el altavoz para JUEGOS y MORSE"
    git -C "base\ic_cfw_apps" apply "$raiz\parches\sdk-sonido.patch"; Comprobar "no se pudo aplicar el parche del sonido"
    git -C "base\ic_cfw_apps" apply "$raiz\parches\sdk-marco.patch"; Comprobar "no se pudo aplicar el parche del marco"
}
if (-not (Select-String -Quiet -Path "base\ic_cfw_apps\sdk\abi\exports.txt" -Pattern "ic_civ")) {
    Paso "Mandos y espectro para PANELES"
    git -C "base\ic_cfw_apps" apply "$raiz\parches\sdk-mando.patch"; Comprobar "no se pudo aplicar el parche de los mandos"
}
if (-not (Select-String -Quiet -Path "base\ic_cfw_apps\sdk\abi\exports.txt" -Pattern "ic_meter")) {
    Paso "Medidores para ANTENA"
    git -C "base\ic_cfw_apps" apply "$raiz\parches\sdk-medidor.patch"; Comprobar "no se pudo aplicar el parche de los medidores"
}
if (-not (Select-String -Quiet -Path "base\ic_cfw_apps\sdk\abi\exports.txt" -Pattern "ic_dir_open")) {
    Paso "Carpetas de la SD y teclas"
    git -C "base\ic_cfw_apps" apply "$raiz\parches\sdk-carpetas.patch"; Comprobar "no se pudo aplicar el parche de las carpetas"
}
if (-not (Select-String -Quiet "by words: games" "base\ic_cfw_apps\sdk\src\gfx.c")) {
    git -C "base\ic_cfw_apps" apply "$raiz\parches\sdk-rapida.patch"; Comprobar "no se pudo aplicar el parche de la copia rapida"
}
if (-not (Select-String -Quiet "MAX_MODS 48u" "base\ic_cfw_apps\sdk\src\loader.c")) {
    git -C "base\ic_cfw_apps" apply "$raiz\parches\sdk-lista.patch"; Comprobar "no se pudo aplicar el parche de la lista"
}
if (-not (Test-Path "base\ic_cfw_apps\sdk\src\bus.c")) {
    git -C "base\ic_cfw_apps" apply "$raiz\parches\sdk-bus.patch"; Comprobar "no se pudo aplicar el parche del bus"
}
if (-not (Select-String -Quiet -Path "base\ic_cfw_apps\sdk\abi\exports.txt" -Pattern "ic_red_ask")) {
    git -C "base\ic_cfw_apps" apply "$raiz\parches\sdk-red.patch"; Comprobar "no se pudo aplicar el parche de la red"
}
if (-not (Select-String -Quiet "0x94u" "base\ic_cfw_apps\sdk\src\tx.c")) {
    git -C "base\ic_cfw_apps" apply "$raiz\parches\sdk-reloj.patch"; Comprobar "no se pudo aplicar el parche del reloj"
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
& "..\venv\Scripts\python.exe" -m tools.ic705mod build --dat $fw --mod ..\..\mods\ft8 --mod ..\..\mods\lq --mod ..\..\mods\texto --mod ..\..\mods\js8 --mod ..\..\mods\imagen --mod ..\..\mods\wspr --mod ..\..\mods\jtty --mod ..\..\mods\navtex --mod ..\..\mods\morse --mod ..\..\mods\logbook --mod ..\..\mods\dxmap --mod ..\..\mods\fonia --mod ..\..\mods\audiolab --mod ..\..\mods\escaner --mod ..\..\mods\aprs --mod ..\..\mods\selcal --mod ..\..\mods\reloj --mod ..\..\mods\hell --mod ..\..\mods\juegos --mod ..\..\mods\panel_y --mod ..\..\mods\panel_k --mod ..\..\mods\panel_x --mod ..\..\mods\panel_i --mod ..\..\mods\antena --mod ..\..\mods\wxfax --mod ..\..\mods\archivos --mod ..\..\mods\emula --mod ..\..\mods\neogeo --mod ..\..\mods\coches --mod ..\..\mods\doom --mod ..\..\mods\cluster --mod ..\..\mods\navegador --mod ..\..\mods\linceweb --mod ..\..\mods\voacap --split --sd --out ..\..\work\out
$fallo = $LASTEXITCODE
Set-Location $raiz
if ($fallo -ne 0) { Parar "la compilacion ha fallado; el motivo esta en las lineas de arriba" }

Paso "Preparando la carpeta para la tarjeta SD"
$sd = "work\SD\IC-7300"
New-Item -ItemType Directory -Force "$sd\MODS" | Out-Null
Copy-Item "work\out\mod.dat" "$sd\mod.dat" -Force
Copy-Item "work\out\MODS\*" "$sd\MODS\" -Force
Copy-Item "mods\js8\JS8.BIN" "$sd\JS8.BIN" -Force
Copy-Item "mods\coches\COCHES.BIN" "$sd\COCHES.BIN" -Force
Copy-Item "mods\doom\DOOM.BIN" "$sd\DOOM.BIN" -Force
New-Item -ItemType Directory -Force "$sd\FT8" | Out-Null
Copy-Item "mods\ft8\CTY.BIN" "$sd\FT8\CTY.BIN" -Force
Write-Host "`nListo. Copia la carpeta IC-7300 de $raiz\work\SD a la tarjeta y sigue docs\INSTALACION.md" -ForegroundColor Green
