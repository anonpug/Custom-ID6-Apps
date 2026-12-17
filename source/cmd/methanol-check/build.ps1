# Build from the vendored Windows dependencies. Embed only the public firmware catalog.
$ErrorActionPreference = 'Stop'
Push-Location (Join-Path $PSScriptRoot '../..')
$previousProxy = $env:GOPROXY
$previousToolchain = $env:GOTOOLCHAIN
try {
    $env:GOPROXY = 'off'
    $env:GOTOOLCHAIN = 'local'
    $catalog = [Convert]::ToBase64String([IO.File]::ReadAllBytes((Resolve-Path 'installer-profiles.json').Path))
    New-Item -ItemType Directory -Force -Path dist | Out-Null
    go build -mod=vendor -trimpath -buildvcs=false -ldflags "-s -w -H=windowsgui -X main.profileData=$catalog" -o dist/MEthanol-Check.exe ./cmd/methanol-check
    if ($LASTEXITCODE) { throw 'MEthanol Check build failed' }
} finally {
    $env:GOPROXY = $previousProxy
    $env:GOTOOLCHAIN = $previousToolchain
    Pop-Location
}
