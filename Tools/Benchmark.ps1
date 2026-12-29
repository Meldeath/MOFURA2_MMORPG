param(
    [ValidateSet("all", "capital", "east-watch", "belfry", "redmoon")]
    [string] $Scenario = "all",
    [ValidateRange(1,1000)][int] $Hz = 60,
    [switch] $LowResolution,
    [switch] $Preview
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$exe = Join-Path $root "Starfall.exe"
$folder = Join-Path $root "Saved\Validation\Profiling"
New-Item -ItemType Directory -Force -Path $folder | Out-Null
$routes = $(if ($Scenario -eq "all") { "capital", "east-watch", "belfry", "redmoon" } else { $Scenario.ToLowerInvariant() })

function Get-StarfallDelta([double] $value, $baseline) {
    if ($null -ne $baseline -and $baseline -gt 0) {
        return [Math]::Round(100 * ($value / $baseline - 1), 2)
    }
}

$results = foreach ($route in $routes) {
    Write-Host "Running $route  (60 warmup + 300 measured frames)"
    $flags = @("--benchmark", "--$route", "--profile-hz", "$Hz")
    if ($LowResolution) { $flags += "--profile-720p" }
    if ($Preview) { $flags += "--profiler" }

    $previous = @(Get-ChildItem -LiteralPath $folder -Filter "Starfall-$route-*.json" | Sort-Object LastWriteTimeUtc -Descending)
    $process = Start-Process -FilePath $exe -ArgumentList $flags -WorkingDirectory $root -WindowStyle Hidden -Wait -PassThru
    if ($process.ExitCode -ne 0) { throw "$route failed. See $root\Saved\error.log" }
    $file = Get-ChildItem -LiteralPath $folder -Filter "Starfall-$route-*-$($process.Id)-1.json" |
        Sort-Object LastWriteTimeUtc -Descending | Select-Object -First 1
    if (!$file -or ($file.FullName -in $previous.FullName)) { throw "No new benchmark report from $exe. Run Build.cmd first." }
    $data = Get-Content -LiteralPath $file.FullName -Raw -Encoding UTF8 | ConvertFrom-Json
    if (!$data.benchmark -or $data.frames -ne 300 -or $data.intervals -ne 300) { throw "Incomplete benchmark in $file" }
    if ($data.samples.gpu_ms -ne $data.frames) { Write-Warning "Some GPU timestamps are unavailable for $route." }

    $baseline = $null
    $reference = $null
    foreach ($candidate in $previous) {
        try { $prior = Get-Content -LiteralPath $candidate.FullName -Raw -Encoding UTF8 | ConvertFrom-Json }
        catch { continue }
        if ($prior.benchmark -and $prior.schema -eq $data.schema -and [string]$prior.overlay -eq [string]$data.overlay -and
            $prior.scenario -eq $data.scenario -and $prior.frames -eq $data.frames -and
            $prior.warmup_frames -eq $data.warmup_frames -and $prior.budget_ms -eq $data.budget_ms -and
            ($prior.resolution -join "x") -eq ($data.resolution -join "x")) {
            $baseline = $prior
            $reference = $candidate.Name
            break
        }
    }
    $heaviest = $data.mean.PSObject.Properties | Where-Object { $_.Name -like "gpu.*" } |
        Sort-Object Value -Descending | Select-Object -First 1
    [PSCustomObject]@{
        Scene = $route
        Size = $data.resolution -join "x"
        FPS = [Math]::Round($data.mean_fps, 2)
        Low1 = [Math]::Round($data.low_1pct_fps, 2)
        FrameMs = [Math]::Round($data.mean_frame_ms, 3)
        P95Ms = [Math]::Round($data.p95_ms, 3)
        GpuMs = $(if ($data.samples.gpu_ms) { [Math]::Round($data.mean.gpu_ms, 3) })
        FpsDeltaPct = (Get-StarfallDelta $data.mean_fps $baseline.mean_fps)
        P95DeltaPct = (Get-StarfallDelta $data.p95_ms $baseline.p95_ms)
        TargetHz = $Hz
        OverBudget = $data.over_budget
        GpuFrames = $data.samples.gpu_ms
        TopGpuPass = $(if ($heaviest) { $heaviest.Name -replace '^gpu\.|_ms$', '' })
        TopPassMs = $(if ($heaviest) { [Math]::Round($heaviest.Value, 3) })
        Current = $file.Name
        Baseline = $reference
    }
}
$summary = Join-Path $folder "Comparison-$(Get-Date -Format yyyyMMdd-HHmmss)-$PID.csv"
$results | Export-Csv -LiteralPath $summary -NoTypeInformation -Encoding UTF8
$results | Format-Table Scene,Size,FPS,Low1,FrameMs,P95Ms,GpuMs,FpsDeltaPct,P95DeltaPct -AutoSize
Write-Host "FPS delta: higher is better. P95 delta: lower is better. Blank delta: no matching baseline."
Write-Host $summary
