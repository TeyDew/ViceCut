# Compile ViceCut et, avec -Installer, la copie dans le dossier mods de tequila.
# Utilisable pendant que le jeu tourne : le menu F12 propose alors « Recharger le mod ».
#   -InterfaceSeule : ne copie que la page web (elle se met à jour toute seule dans le jeu)
#   -Essais         : compile aussi le faux jeu
#   -Vers           : le dossier mods de tequila (sinon la variable VICECUT_MODS, ou une ligne dans mods-folder.txt)
param([switch]$Installer, [switch]$InterfaceSeule, [switch]$Essais, [string]$Vers)
$ErrorActionPreference = 'Stop'
$ici = $PSScriptRoot
$build = "$ici\build"
if (-not $Vers) { $Vers = $env:VICECUT_MODS }
if (-not $Vers -and (Test-Path "$ici\mods-folder.txt")) { $Vers = (Get-Content "$ici\mods-folder.txt" -Encoding UTF8 | Select-Object -First 1).Trim() }
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath

function Copier-SiDifferent($de, $a) {
    if ((Test-Path $a) -and (Get-FileHash $de).Hash -eq (Get-FileHash $a).Hash) { return }
    Copy-Item $de $a -Force
    Write-Output "  copié : $(Split-Path $a -Leaf)"
}

if (-not $InterfaceSeule) {
    New-Item -ItemType Directory -Force "$build\bin", "$build\obj", "$build\sons" | Out-Null

    # Le mod installé garde ses noms de fichiers d'origine : une mise à jour remplace alors les anciens.
    $sons = @{ blast = 'souffle'; blaze = 'brasier'; fire = 'feu'; firework = 'artifice'; grinder = 'meule'; snap = 'claquement'; splash = 'gerbe'; steam = 'vapeur'; water = 'eau' }
    Get-ChildItem "$ici\sounds" -Filter *.wav | ForEach-Object { $n = $sons[$_.BaseName]; if (-not $n) { $n = $_.BaseName }; Copy-Item $_.FullName "$build\sons\$n.wav" -Force }

    # Compilateur et kit Windows les plus récents, sans passer par vcvars64.bat (plusieurs secondes de moins)
    $msvc = (Get-ChildItem "$vs\VC\Tools\MSVC" -Directory | Sort-Object { [version]$_.Name } | Select-Object -Last 1).FullName
    $kit = 'C:\Program Files (x86)\Windows Kits\10'
    $v = (Get-ChildItem "$kit\Include" -Directory | Where-Object { Test-Path "$($_.FullName)\um\windows.h" } | Sort-Object { [version]$_.Name } | Select-Object -Last 1).Name
    $env:INCLUDE = "$msvc\include;$kit\Include\$v\ucrt;$kit\Include\$v\um;$kit\Include\$v\shared;$kit\Include\$v\winrt"
    $env:LIB = "$msvc\lib\x64;$kit\Lib\$v\ucrt\x64;$kit\Lib\$v\um\x64"
    $cl = "$msvc\bin\Hostx64\x64\cl.exe"

    $web = "$vs\Common7\IDE\PrivateAssemblies"
    Copy-Item "$web\Microsoft.Web.WebView2.Core.dll" "$build\bin" -Force
    # Le loader natif doit être x64 comme l'hôte : celui des Build Tools seuls est x86, et l'interface mourrait au démarrage. Le x64 vient alors du SDK
    # de Microsoft sur NuGet, toujours la même version, contrôlée par son empreinte.
    $loader = "$web\WebView2Loader.dll"
    $b = [IO.File]::ReadAllBytes($loader)
    if ([BitConverter]::ToUInt16($b, [BitConverter]::ToInt32($b, 60) + 4) -ne 0x8664) {
        $sdk = '1.0.4443.33'; $empreinte = 'DD047A017443D2464760E48A135908E95A87D4B2A08E12E2B60CE54D94596044'
        $loader = "$build\obj\WebView2Loader-$sdk.dll"
        if (-not (Test-Path $loader) -or (Get-FileHash $loader).Hash -ne $empreinte) {
            [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
            Invoke-WebRequest "https://api.nuget.org/v3-flatcontainer/microsoft.web.webview2/$sdk/microsoft.web.webview2.$sdk.nupkg" -OutFile "$loader.nupkg" -UseBasicParsing
            Add-Type -AssemblyName System.IO.Compression.FileSystem
            $z = [IO.Compression.ZipFile]::OpenRead("$loader.nupkg")
            try { [IO.Compression.ZipFileExtensions]::ExtractToFile($z.GetEntry('runtimes/win-x64/native/WebView2Loader.dll'), $loader, $true) } finally { $z.Dispose() }
            Remove-Item "$loader.nupkg"
            if ((Get-FileHash $loader).Hash -ne $empreinte) { Remove-Item $loader; throw "WebView2Loader.dll du SDK $sdk : mauvaise empreinte." }
        }
    }
    Copy-Item $loader "$build\bin\WebView2Loader.dll" -Force
    $ref = 'C:\Program Files (x86)\Reference Assemblies\Microsoft\Framework\.NETFramework\v4.8'
    $refs = ('mscorlib', 'System', 'System.Core', 'System.Drawing', 'System.Windows.Forms', 'System.Web.Extensions' | ForEach-Object { "/r:`"$ref\$_.dll`"" }) -join ' '

    # Brepro et deterministic : mêmes sources, mêmes octets, donc pas de fausse « nouvelle version ».
    $o = '/nologo /std:c++20 /utf-8 /O2 /EHsc /MT /W4 /DUNICODE /D_UNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN /Brepro /bigobj'
    $taches = @(
        @{ nom = 'ViceCut.exe'; exe = "$vs\MSBuild\Current\Bin\Roslyn\csc.exe"
           args = "/nologo /noconfig /nostdlib /deterministic /target:winexe /win32icon:`"$ici\host\ViceCut.ico`" /platform:x64 /optimize /langversion:latest /codepage:65001 /utf8output /out:`"$build\bin\ViceCut.exe`" $refs /r:`"$build\bin\Microsoft.Web.WebView2.Core.dll`" `"$ici\host\ViceCut.cs`" `"$ici\host\RecordingIndicator.cs`"" }
        @{ nom = 'coeur.dll'; exe = $cl; args = "$o /LD /Fo:coeur.obj /Fe:..\coeur.dll `"$ici\core\core.cpp`" /link /Brepro user32.lib gdi32.lib" }
        @{ nom = 'ViceCutVideo.exe'; exe = $cl; args = "$o /Fo:video.obj /Fe:..\bin\ViceCutVideo.exe `"$ici\video\video.cpp`" /link /Brepro ole32.lib mf.lib mfplat.lib mfreadwrite.lib mfuuid.lib propsys.lib" }
        @{ nom = 'vicecut.dll'; exe = $cl; args = "$o /LD /Fo:vicecut.obj /Fe:..\vicecut.dll `"$ici\core\loader.cpp`" /link /Brepro user32.lib" }
    )
    if ($Essais) { $taches += @{ nom = 'ViceHook.dll (faux)'; exe = $cl; args = "$o /LD /Fo:fake_vicehook.obj /Fe:..\ViceHook.dll `"$ici\tests\fake_vicehook.cpp`" /link /Brepro" } }
    if ($Essais) { $taches += @{ nom = 'fake_game.exe'; exe = $cl; args = "$o /Fo:fake_game.obj /Fe:..\fake_game.exe `"$ici\tests\fake_game.cpp`" /link user32.lib gdi32.lib d3d11.lib dxgi.lib dwmapi.lib gdiplus.lib ole32.lib" } }
    foreach ($t in $taches) {
        $t.journal = "$build\obj\$($t.nom).txt"
        $t.p = Start-Process $t.exe $t.args -WorkingDirectory "$build\obj" -NoNewWindow -PassThru -RedirectStandardOutput $t.journal
        $null = $t.p.Handle  # sans ça, ExitCode reste vide
    }
    $rates = @()
    foreach ($t in $taches) {
        $t.p.WaitForExit()
        Get-Content $t.journal -Encoding UTF8 | Where-Object { $_ -match 'error|warning|erreur|avertissement' } | Write-Output
        if ($t.p.ExitCode) { $rates += $t.nom }
    }
    if ($rates) { throw "Ne compile pas : $($rates -join ', ')" }
    Write-Output 'Compilé.'
}
if (-not ($Installer -or $InterfaceSeule)) { return }

if (-not $Vers) { throw 'Dossier mods inconnu : ajoute -Vers <dossier>.' }
if (-not (Test-Path $Vers)) { throw "Dossier introuvable : $Vers" }
New-Item -ItemType Directory -Force "$Vers\vicecut\bin", "$Vers\vicecut\ui", "$Vers\vicecut\sons" | Out-Null
Get-ChildItem "$ici\ui" -File | ForEach-Object { Copier-SiDifferent $_.FullName "$Vers\vicecut\ui\$($_.Name)" }
New-Item -ItemType Directory -Force "$Vers\vicecut\ui\garage" | Out-Null
Get-ChildItem "$ici\ui\garage" -File | Where-Object { $v = Get-Item "$Vers\vicecut\ui\garage\$($_.Name)" -ErrorAction SilentlyContinue; !$v -or $v.Length -ne $_.Length } | Copy-Item -Destination "$Vers\vicecut\ui\garage"  # les photos : des milliers, comparées à leur taille
if ($InterfaceSeule) { return }
Get-ChildItem "$build\sons" -Filter *.wav | ForEach-Object { Copier-SiDifferent $_.FullName "$Vers\vicecut\sons\$($_.Name)" }
Get-ChildItem "$build\bin" -File | ForEach-Object { Copier-SiDifferent $_.FullName "$Vers\vicecut\bin\$($_.Name)" }
Copier-SiDifferent "$build\coeur.dll" "$Vers\vicecut\coeur.dll"
try { Copier-SiDifferent "$build\vicecut.dll" "$Vers\vicecut.dll" }
catch { Write-Warning 'vicecut.dll (le chargeur) est utilisé par le jeu : ferme le jeu et relance pour le mettre à jour.' }
