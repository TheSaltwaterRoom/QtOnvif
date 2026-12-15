param(
    [string] $GsoapRoot = (Join-Path $PSScriptRoot '../third_party/gsoap-2.8/gsoap'),
    [string] $MsysBin = 'C:/msys64/ucrt64/bin',
    [switch] $ProxyOnly,
    [switch] $Preview
)

$ErrorActionPreference = 'Stop'
$project = (Resolve-Path -LiteralPath "$PSScriptRoot/..").Path
$root = (Resolve-Path -LiteralPath $GsoapRoot).Path
$compiler = Join-Path $root 'bin/win64/soapcpp2.exe'
$imports = Join-Path $root 'import'
if (!(Test-Path -LiteralPath $compiler) -or !(Test-Path -LiteralPath "$imports/wsdd5.h")) {
    throw 'Expected a gSOAP source tree with bin/win64/soapcpp2.exe and import/wsdd5.h'
}

if (!$ProxyOnly) {
    $MsysBin = (Resolve-Path -LiteralPath $MsysBin).Path
}

# Generate outside the live source directory so a failed download leaves it intact.
$work = Join-Path $project ('build/onvif-' + [IO.Path]::GetRandomFileName())
$dest = Join-Path $project 'generated'
New-Item -ItemType Directory -Path $work | Out-Null
Push-Location $work
try {
    if ($ProxyOnly) {
        Copy-Item -LiteralPath "$dest/onvif.h" -Destination onvif.h
    } else {
        $wsdl2h = Join-Path $MsysBin 'wsdl2h.exe'
        if (!(Test-Path -LiteralPath $wsdl2h)) {
            throw "MSYS2 UCRT64 wsdl2h not found at $wsdl2h. Specify -MsysBin or use -ProxyOnly."
        }
        $wsdl = '../../third_party/specs-26.06/wsdl'
        $inputs = @(
            "$wsdl/ver10/device/wsdl/devicemgmt.wsdl"
            "$wsdl/ver10/media/wsdl/media.wsdl"
            "$wsdl/ver20/ptz/wsdl/ptz.wsdl"
        )
        $typemap = (Resolve-Path -LiteralPath "$root/WS/typemap.dat" -Relative).Replace('\', '/')
        # The UCRT64 build can follow the OASIS redirect to HTTPS.
        $oldPath = $env:PATH
        try {
            $env:PATH = "$MsysBin;$oldPath"
            & $wsdl2h -t $typemap -o onvif.h @inputs
            if ($LASTEXITCODE -ne 0) { throw "wsdl2h failed with exit code $LASTEXITCODE" }
        } finally {
            $env:PATH = $oldPath
        }

        # The three service WSDLs do not import WS-Discovery.
        $text = Get-Content -LiteralPath onvif.h -Raw -Encoding UTF8
        if ($text -notmatch '(?m)^#import "wsdd5\.h"') {
            if ($text -notmatch '(?m)^#import "wsa5\.h"') { throw 'Missing wsa5.h import' }
            $text = $text -replace '(?m)^(#import "wsa5\.h"[^\r\n]*)', ('$1' + [Environment]::NewLine + '#import "wsdd5.h"')
            [IO.File]::WriteAllText("$work/onvif.h", $text, [Text.UTF8Encoding]::new($false))
        }
    }

    & $compiler -j -C -L -x "-I$imports" onvif.h
    if ($LASTEXITCODE -ne 0) { throw "soapcpp2 failed with exit code $LASTEXITCODE" }
    foreach ($file in 'soapC.cpp','soapH.h','soapStub.h','soapDeviceBindingProxy.cpp',
                      'soapMediaBindingProxy.cpp','soapPTZBindingProxy.cpp','soapwsddProxy.cpp') {
        if (!(Test-Path -LiteralPath $file -PathType Leaf)) { throw "Missing output: $file" }
    }
    if ($Preview) {
        Write-Output "Preview: $work"
        return
    }
    New-Item -ItemType Directory -Force -Path $dest | Out-Null
    Get-ChildItem -File -Path 'soap*.cpp','soap*.h','*.nsmap' | Copy-Item -Destination $dest
    if (!$ProxyOnly) { Copy-Item -LiteralPath onvif.h -Destination $dest }
} finally {
    Pop-Location
    if (!$Preview -and (Split-Path $work -Parent) -eq (Join-Path $project 'build')) {
        Remove-Item -LiteralPath $work -Recurse -Force
    }
}
