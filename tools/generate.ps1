param(
    [string] $GsoapRoot = (Join-Path $PSScriptRoot "../third_party/gsoap-2.8/gsoap")
)

$ErrorActionPreference = 'Stop'
$root = (Resolve-Path -LiteralPath $GsoapRoot).Path
$compiler = Join-Path $root 'bin/win64/soapcpp2.exe'
$imports = Join-Path $root 'import'
if (!(Test-Path -LiteralPath $compiler) -or !(Test-Path -LiteralPath "$imports/wsdd5.h")) {
    throw 'Expected a gSOAP source tree with bin/win64/soapcpp2.exe and import/wsdd5.h'
}

Push-Location (Join-Path $PSScriptRoot '../generated')
try {
    & $compiler -j -C -L -x "-I$imports" onvif.h
    if ($LASTEXITCODE -ne 0) {
        throw "soapcpp2 failed with exit code $LASTEXITCODE"
    }
} finally {
    Pop-Location
}
