# Rebuilds the Hill Climb Adventure LinkedIn kit:
#   1. renders benchmark_chart.html into extras/benchmark_sort_runtime.png
#   2. renders slides.html into seven 1200x1200 PNGs in ready_to_post/
#   3. exports the same seven slides as a square PDF carousel
# Originals in ../originals/ and benchmark data in ../extras/ are inputs.
# Usage:  powershell -ExecutionPolicy Bypass -File render.ps1
$ErrorActionPreference = "Continue"

$chrome = "C:\Program Files\Google\Chrome\Application\chrome.exe"
if (-not (Test-Path $chrome)) { $chrome = "C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe" }

$root   = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$outDir = Join-Path $root "ready_to_post"
$exDir  = Join-Path $root "extras"
New-Item -ItemType Directory -Force -Path $outDir, $exDir | Out-Null

function Invoke-Chrome([string[]]$ChromeArgs, [string]$ProfileDir) {
  & $chrome @ChromeArgs "--user-data-dir=$ProfileDir" 2>$null | Out-Null
}

# ---------------------------------------------------------------- 1: benchmark chart -> PNG
$chartUrl = ([System.Uri](Join-Path $PSScriptRoot "benchmark_chart.html")).AbsoluteUri
$chartOut = Join-Path $exDir "benchmark_sort_runtime.png"
$profile = Join-Path $env:TEMP ("hillclimb_li_chart_" + [guid]::NewGuid().ToString("N"))
$cargs = @(
  "--headless=new", "--disable-gpu", "--hide-scrollbars", "--no-first-run", "--allow-file-access-from-files",
  "--force-device-scale-factor=1", "--window-size=1400,640", "--virtual-time-budget=3000",
  "--screenshot=$chartOut", $chartUrl
)
Invoke-Chrome $cargs $profile
Start-Sleep -Milliseconds 300
Remove-Item -Recurse -Force $profile -ErrorAction SilentlyContinue
if (Test-Path $chartOut) { Write-Host "rendered benchmark_sort_runtime.png" } else { throw "Chart render failed" }

# ---------------------------------------------------------------- 2: slides -> PNG
$url = ([System.Uri](Join-Path $PSScriptRoot "slides.html")).AbsoluteUri
$slides = @(
  @{ n = 1; f = "01_cover.png" },
  @{ n = 2; f = "02_the_game.png" },
  @{ n = 3; f = "03_data_structures.png" },
  @{ n = 4; f = "04_architecture.png" },
  @{ n = 5; f = "05_benchmarks.png" },
  @{ n = 6; f = "06_tested_not_just_demoed.png" },
  @{ n = 7; f = "07_takeaways.png" }
)
foreach ($s in $slides) {
  $out = Join-Path $outDir $s.f
  $profile = Join-Path $env:TEMP ("hillclimb_li_slide_" + [guid]::NewGuid().ToString("N"))
  $cargs = @(
    "--headless=new", "--disable-gpu", "--hide-scrollbars", "--no-first-run", "--allow-file-access-from-files",
    "--force-device-scale-factor=1", "--window-size=1200,1200", "--virtual-time-budget=6000",
    "--screenshot=$out", "$url#slide$($s.n)"
  )
  Invoke-Chrome $cargs $profile
  Start-Sleep -Milliseconds 300
  Remove-Item -Recurse -Force $profile -ErrorAction SilentlyContinue
  if (-not (Test-Path $out)) { throw "Render failed for $($s.f)" }
  Write-Host "rendered $($s.f)"
}

# ---------------------------------------------------------------- 3: slides -> PDF carousel
$pdf = Join-Path $root "HillClimbAdventure_LinkedIn_Carousel.pdf"
if (Test-Path $pdf) { Remove-Item -Force $pdf }
$profilePdf = Join-Path $env:TEMP ("hillclimb_li_pdf_" + [guid]::NewGuid().ToString("N"))
$cargs = @(
  "--headless=new", "--disable-gpu", "--no-first-run", "--allow-file-access-from-files", "--no-pdf-header-footer",
  "--virtual-time-budget=8000", "--print-to-pdf=$pdf", "${url}?print=1"
)
Invoke-Chrome $cargs $profilePdf
Start-Sleep -Milliseconds 600
Remove-Item -Recurse -Force $profilePdf -ErrorAction SilentlyContinue
if (Test-Path $pdf) { Write-Host "rendered HillClimbAdventure_LinkedIn_Carousel.pdf" } else { Write-Warning "PDF render failed" }
