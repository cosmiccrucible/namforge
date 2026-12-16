# Proves that mixing build configurations in one MSVC binary is a link error. Run from a VS developer prompt
# (cl on PATH). Expected: LNK2038 mismatch detected for 'namforge_engine_arch' (and, with -DNAM_A2_SIMD_X86_LEVEL=0
# on one side, 'namforge_engine_simd_level'). Usage: .\run_mismatch.ps1 -OutDir <folder>
param([Parameter(Mandatory = $true)][string]$OutDir)
New-Item -ItemType Directory -Force $OutDir | Out-Null
$here = $PSScriptRoot
$inc = (Resolve-Path "$here/../..").Path
Push-Location $OutDir
foreach ($case in @(@{ n = 'arch'; a = @(); b = @('/arch:AVX2') }, @{ n = 'level'; a = @(); b = @('/DNAM_A2_SIMD_X86_LEVEL=0') })) {
  cl /nologo /EHsc /O2 /std:c++20 /I $inc @($case.a) /c "$here/mismatch_a.cpp" /Fo"a_$($case.n).obj" | Out-Null
  cl /nologo /EHsc /O2 /std:c++20 /I $inc @($case.b) /c "$here/mismatch_b.cpp" /Fo"b_$($case.n).obj" | Out-Null
  "== case $($case.n): A default flags, B $($case.b -join ' ')"
  link /nologo "a_$($case.n).obj" "b_$($case.n).obj" /OUT:"mm_$($case.n).exe" 2>&1
}
Pop-Location
