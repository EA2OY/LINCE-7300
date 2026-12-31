# SPDX-License-Identifier: GPL-2.0-only
# Prepara la tarjeta de LINCE 7300 con el firmware oficial 1.43 que cada persona descarga de Icom. No graba nada en la radio.
# El formato del archivo y la compresion siguen a tools/ic7300dat de JJ1BBY/ic705-emulator (GPL-2.0-only).
#   powershell -ExecutionPolicy Bypass -File instalar.ps1 [-Firmware RUTA] [-Destino CARPETA] [-Acepto]
param([string]$Firmware = "", [string]$Destino = "", [switch]$Acepto)
$ErrorActionPreference = "Stop"
$aqui = Split-Path -Parent $MyInvocation.MyCommand.Path      # en Windows 7 sin actualizar no hay $PSScriptRoot
$icom = "https://www.icomjapan.com/support/firmware_driver/4800/"
function Parar($t) { Write-Host "`nERROR: $t" -ForegroundColor Red; exit 1 }
# Windows 7 trae PowerShell 2: le faltan ordenes y leer ZIP. Se dice y se para, sin tocar nada.
if ($PSVersionTable.PSVersion.Major -lt 3) {
    Parar ("este Windows lleva PowerShell $($PSVersionTable.PSVersion) y hace falta la 3 o posterior.`n" +
        "  Usa un ordenador con Windows 10 u 11, o instala Windows Management Framework 5.1 (y antes .NET 4.5.2 o posterior), de Microsoft.`n" +
        "`nERROR: this Windows has PowerShell $($PSVersionTable.PSVersion); version 3 or later is needed.`n" +
        "  Use a computer with Windows 10 or 11, or install Windows Management Framework 5.1 (and .NET 4.5.2 or later first), from Microsoft.")
}
function Huella($bytes) { $s = [Security.Cryptography.SHA256]::Create(); [BitConverter]::ToString($s.ComputeHash($bytes)).Replace("-", "") }

$codigo = @'
using System; using System.IO; using System.Security.Cryptography;
public static class Lince7300 {
    const int N = 4096, F = 18, T = 2, NIL = 4096, CAB = 0x2C, PROG = 0x10000, FIN = 0x210000, BASE = 0x20005000;
    static int U32(byte[] b, int p) { return BitConverter.ToInt32(b, p); }
    static byte[] Descomprime(byte[] s, int i, int fin, int n, out int usado) {
        byte[] ring = new byte[N], o = new byte[n]; int r = N - F, k = 0;
        while (k < n && i < fin) {
            int fl = s[i++];
            for (int b = 0; b < 8 && k < n && i < fin; b++) {
                if ((fl >> b & 1) != 0) { byte c = s[i++]; o[k++] = c; ring[r] = c; r = (r + 1) & (N - 1); }
                else {
                    int lo = s[i], hi = s[i + 1]; i += 2; int p = lo | (hi & 0xF0) << 4;
                    for (int j = 0; j <= (hi & 15) + T; j++) {
                        byte c = ring[(p + j) & (N - 1)];
                        if (k >= n) throw new Exception("programa mal comprimido");
                        o[k++] = c; ring[r] = c; r = (r + 1) & (N - 1);
                    }
                }
            }
        }
        if (k != n) throw new Exception("programa incompleto");
        usado = i; return o;
    }
    static byte[] tx; static int[] L, R, D; static int mp, ml;
    static void Mete(int r) {
        int cmp = 1, p = N + 1 + tx[r]; R[r] = L[r] = NIL; ml = 0;
        while (true) {
            if (cmp >= 0) { if (R[p] != NIL) p = R[p]; else { R[p] = r; D[r] = p; return; } }
            else { if (L[p] != NIL) p = L[p]; else { L[p] = r; D[r] = p; return; } }
            int i = 1; cmp = 0;
            while (i < F) { cmp = tx[r + i] - tx[p + i]; if (cmp != 0) break; i++; }
            if (i > ml) { mp = p; ml = i; if (i >= F) break; }
        }
        D[r] = D[p]; L[r] = L[p]; R[r] = R[p]; D[L[p]] = r; D[R[p]] = r;
        if (R[D[p]] == p) R[D[p]] = r; else L[D[p]] = r;
        D[p] = NIL;
    }
    static void Saca(int p) {
        if (D[p] == NIL) return;
        int q;
        if (R[p] == NIL) q = L[p]; else if (L[p] == NIL) q = R[p];
        else {
            q = L[p];
            if (R[q] != NIL) {
                while (R[q] != NIL) q = R[q];
                R[D[q]] = L[q]; D[L[q]] = D[q]; L[q] = L[p]; D[L[p]] = q;
            }
            R[q] = R[p]; D[R[p]] = q;
        }
        D[q] = D[p];
        if (R[D[p]] == p) R[D[p]] = q; else L[D[p]] = q;
        D[p] = NIL;
    }
    static byte[] Comprime(byte[] d) {
        tx = new byte[N + F - 1]; L = new int[N + 1]; R = new int[N + 257]; D = new int[N + 1]; mp = ml = 0;
        for (int i = 0; i <= N; i++) { L[i] = D[i] = NIL; }
        for (int i = 0; i < R.Length; i++) R[i] = NIL;
        MemoryStream o = new MemoryStream(); byte[] c = new byte[17]; int nc = 1, mask = 1, s = 0, r = N - F, pos = 0, len = 0;
        while (len < F && pos < d.Length) tx[r + len++] = d[pos++];
        for (int i = 1; i <= F; i++) Mete(r - i);
        Mete(r);
        while (true) {
            if (ml > len) ml = len;
            if (ml <= T) { ml = 1; c[0] |= (byte)mask; c[nc++] = tx[r]; }
            else { c[nc++] = (byte)mp; c[nc++] = (byte)((mp >> 4 & 0xF0) | (ml - T - 1)); }
            mask = mask << 1 & 0xFF;
            if (mask == 0) { o.Write(c, 0, nc); c[0] = 0; nc = 1; mask = 1; }
            int ult = ml, k = 0;
            while (k < ult && pos < d.Length) {
                byte x = d[pos++]; Saca(s); tx[s] = x; if (s < F - 1) tx[s + N] = x;
                s = (s + 1) & (N - 1); r = (r + 1) & (N - 1); Mete(r); k++;
            }
            while (k++ < ult) { Saca(s); s = (s + 1) & (N - 1); r = (r + 1) & (N - 1); if (--len != 0) Mete(r); }
            if (len <= 0) break;
        }
        if (nc > 1) o.Write(c, 0, nc);
        return o.ToArray();
    }
    // dat: el firmware oficial. cambios: "LNC1", cuantos, y cada uno: direccion, longitud, bytes
    public static byte[] Aplica(byte[] dat, byte[] cambios) {
        int nmain = U32(dat, 0x10), ini = CAB + PROG, fin = CAB + FIN, usado, igual;
        byte[] prog = Descomprime(dat, ini + 4, CAB + nmain, U32(dat, ini), out usado);
        for (int i = usado; i < fin; i++) if (dat[i] != 0xFF) throw new Exception("el hueco del programa no esta vacio");
        if (cambios.Length < 8 || cambios[0] != 'L' || cambios[1] != 'N' || cambios[2] != 'C' || cambios[3] != '1') throw new Exception("archivo de cambios danado");
        int p = 8;
        for (int k = U32(cambios, 4); k > 0; k--) {
            int a = U32(cambios, p) - BASE, n = U32(cambios, p + 4); p += 8;
            if (a < 0 || n <= 0 || a + n > prog.Length) throw new Exception("cambio fuera del programa");
            Array.Copy(cambios, p, prog, a, n); p += n;
        }
        if (p != cambios.Length) throw new Exception("archivo de cambios danado");
        byte[] z = Comprime(prog);
        if (ini + 4 + z.Length > fin) throw new Exception("el programa no cabe");
        byte[] vuelta = Descomprime(z, 0, z.Length, prog.Length, out igual);
        for (int i = 0; i < prog.Length; i++) if (vuelta[i] != prog[i]) throw new Exception("la compresion no se deshace bien");
        byte[] o = (byte[])dat.Clone();
        for (int i = ini + 4; i < fin; i++) o[i] = 0xFF;
        Array.Copy(z, 0, o, ini + 4, z.Length);
        using (MD5 m = MD5.Create()) Array.Copy(m.ComputeHash(o, CAB, nmain), 0, o, CAB + nmain, 16);
        return o;
    }
}
'@

try {
    foreach ($f in "datos.json", "lince.bin", "MODS") {
        if (-not (Test-Path -LiteralPath "$aqui\$f")) { Parar "falta $f. Descomprime el ZIP entero en una carpeta y abre Instalar.cmd desde alli.`n$f is missing. Unpack the whole ZIP into a folder and open Instalar.cmd there." }
    }
    $datos = Get-Content -LiteralPath "$aqui\datos.json" -Raw | ConvertFrom-Json
    Write-Host "LINCE 7300 $($datos.version) - preparar la tarjeta SD" -ForegroundColor Cyan
    Write-Host "Solo para la Icom IC-7300 original (no MK2) con el firmware oficial 1.43."
    Write-Host "Firmware NO oficial y SIN garantia: puede averiar la radio. La 0.8 funciona en una IC-7300 real, la de EA2OY. La 0.9 solo se ha probado en la radio emulada." -ForegroundColor Yellow
    Write-Host "Este programa solo prepara archivos en el ordenador. Lee AVISOS.md y el manual antes de grabar."
    if (-not $Acepto) {
        if ((Read-Host "`nLo usas por tu cuenta y riesgo. Escribe ACEPTO para seguir") -ne "ACEPTO") { Write-Host "No se ha hecho nada."; exit 2 }
    }
    foreach ($a in $datos.archivos) {
        $r = Join-Path $aqui $a.nombre
        $otra = "Descarga LINCE otra vez y descomprime el ZIP entero.`n"
        if (-not (Test-Path -LiteralPath $r)) { Parar "falta $($a.nombre). Puede haberlo quitado el antivirus. $otra$($a.nombre) is missing. An antivirus may have removed it. Download LINCE again and unpack the whole ZIP." }
        try { $leido = [IO.File]::ReadAllBytes($r) } catch { Parar "no se puede leer $($a.nombre): $($_.Exception.Message)`nCannot read $($a.nombre)." }
        if ((Huella $leido) -ne $a.sha256) { Parar "$($a.nombre) no es el de esta version (tiene $($leido.Length) bytes). $otra$($a.nombre) is not the one of this version. Download LINCE again and unpack the whole ZIP." }
    }

    $sitios = if ($Firmware) { , $Firmware } else {
        $bajadas = $null                                # Descargas puede estar en otro disco
        try { $bajadas = (New-Object -ComObject Shell.Application).Namespace("shell:Downloads").Self.Path } catch { }
        foreach ($d in $aqui, (Split-Path -Parent $aqui), "$env:USERPROFILE\Downloads", $bajadas) {
            if ($d -and (Test-Path -LiteralPath $d)) {   # tambien "7300_143 (1).zip"
                Get-ChildItem -LiteralPath $d | Where-Object { -not $_.PSIsContainer -and $_.Name -match '^7300_143.*\.(dat|zip)$' } | ForEach-Object { $_.FullName }
            }
        }
    }
    $dat = $null; $malo = $null
    foreach ($s in $sitios) {
        if (-not (Test-Path -LiteralPath $s -PathType Leaf)) { continue }
        $b = $null
        if ($s -like "*.zip") {
            try { Add-Type -AssemblyName System.IO.Compression.FileSystem }
            catch { Parar "este Windows no sabe abrir el ZIP de Icom (falta .NET 4.5). Saca 7300_143.dat del ZIP y dejalo junto a este programa.`nThis Windows cannot open Icom's ZIP (.NET 4.5 is missing). Take 7300_143.dat out of the ZIP and leave it next to this program." }
            try {
                $z = [IO.Compression.ZipFile]::OpenRead((Resolve-Path -LiteralPath $s).ProviderPath)
                try {
                    $e = $z.Entries | Where-Object { $_.Name -eq "7300_143.dat" } | Select-Object -First 1
                    if ($e) { $m = New-Object IO.MemoryStream; $h = $e.Open(); $h.CopyTo($m); $h.Dispose(); $b = $m.ToArray() }
                } finally { $z.Dispose() }
            } catch { $b = $null }
        } else { $b = [IO.File]::ReadAllBytes((Resolve-Path -LiteralPath $s).ProviderPath) }
        if ($b -and (Huella $b) -eq $datos.firmware) { $dat = $b; Write-Host "`nFirmware oficial 1.43 correcto: $s"; break }
        $malo = $s
    }
    if (-not $dat) {
        if ($malo) { Parar "$malo no es el firmware oficial 1.43 de la IC-7300, o se ha descargado mal. Descargalo otra vez de`n  $icom`nIt is not the official IC-7300 firmware 1.43, or the download is bad. Download it again." }
        Parar "no encuentro el firmware oficial. Descarga la version 1.43 de`n  $icom`ny deja 7300_143.zip en Descargas o junto a este programa.`nOfficial firmware 1.43 not found. Download it and leave 7300_143.zip in Downloads or next to this program."
    }

    Write-Host "Anadiendo LINCE (unos segundos)..."
    Add-Type -TypeDefinition $codigo
    $mod = [Lince7300]::Aplica($dat, [IO.File]::ReadAllBytes("$aqui\lince.bin"))
    if ((Huella $mod) -ne $datos.resultado) { Parar "el resultado no es el esperado. No se ha guardado nada; avisa en https://github.com/EA2OY/LINCE-7300/issues" }

    if (-not $Destino) { $Destino = Join-Path $aqui "TARJETA-SD" }
    $ic = Join-Path $Destino "IC-7300"
    New-Item -ItemType Directory -Force "$ic\MODS", "$ic\FT8" | Out-Null
    [IO.File]::WriteAllBytes((Join-Path (Resolve-Path -LiteralPath $ic).ProviderPath "mod.dat"), $mod)
    foreach ($a in $datos.archivos | Where-Object { $_.nombre -ne "lince.bin" }) { Copy-Item -LiteralPath (Join-Path $aqui $a.nombre) -Destination (Join-Path $ic $a.nombre) -Force }
    if ((Huella ([IO.File]::ReadAllBytes((Join-Path (Resolve-Path -LiteralPath $ic).ProviderPath "mod.dat")))) -ne $datos.resultado) { Parar "no se ha guardado bien. Mira si queda sitio en el disco." }
    Write-Host "`nListo. Copia a la tarjeta SD la carpeta:" -ForegroundColor Green
    Write-Host "  $ic"
    Write-Host "y sigue el manual desde 'Preparar la radio'. mod.dat lleva firmware de Icom: no lo compartas."
    if (-not $Acepto) { Start-Process explorer.exe "`"$Destino`"" }
} catch { Parar $_.Exception.Message }
