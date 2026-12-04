$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
if (-not $env:OPENRAC_SDK) {
    python tools/fetch_sdk.py
    if ($LASTEXITCODE) { exit $LASTEXITCODE }
}
cmake -S . -B build -A x64 -DBUILD_TESTING=ON
if ($LASTEXITCODE) { exit $LASTEXITCODE }
cmake --build build --config Release
if ($LASTEXITCODE) { exit $LASTEXITCODE }
ctest --test-dir build -C Release --output-on-failure
if ($LASTEXITCODE) { exit $LASTEXITCODE }
$sdk = $env:OPENRAC_SDK
if (-not $sdk) { $sdk = '.sdk/openrac-mod-sdk-1.42.0' }
python "$sdk/tools/package_mod.py" build/package/rac2_enhanced_camera -o dist
exit $LASTEXITCODE
