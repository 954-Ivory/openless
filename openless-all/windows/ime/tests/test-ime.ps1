# Run once from each x64 and x86 MSVC developer shell in PowerShell 7.
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
$src = (Resolve-Path "$PSScriptRoot\..\src").Path
$build = Join-Path $env:TEMP "openless-ime-test-$PID-$env:VSCMD_ARG_TGT_ARCH"
New-Item $build -ItemType Directory -Force | Out-Null
$edit = [IO.File]::ReadAllText("$src\edit_session.cpp")
$fixture = $edit.Replace('|| GetFocus() != target', '|| TestGetFocus() != target')
if ($fixture -eq $edit) { throw 'Focus stub mismatch' }
[IO.File]::WriteAllText("$build\test-edit.cpp", $fixture)
Push-Location $build
try {
    cl.exe /nologo /std:c++17 /EHsc /utf-8 /DUNICODE /D_UNICODE "/I$src" "/I$build" "$PSScriptRoot\verify.cpp" "$src\display_attribute.cpp" user32.lib ole32.lib oleaut32.lib uuid.lib advapi32.lib /Fe:verify.exe
    & .\verify.exe
} finally {
    Pop-Location
}
