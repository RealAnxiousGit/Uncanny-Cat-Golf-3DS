param(
    [switch]$CheckOnly
)

$ErrorActionPreference = 'Stop'

Push-Location $PSScriptRoot
try {
    foreach ($cmd in @('git', 'gh', 'python')) {
        if (-not (Get-Command $cmd -ErrorAction SilentlyContinue)) {
            throw "Required command not found on PATH: $cmd"
        }
    }

    $branch = (git rev-parse --abbrev-ref HEAD).Trim()
    if ($LASTEXITCODE -ne 0 -or $branch -ne 'main') {
        throw "Expected git branch 'main', got '$branch'."
    }

    $origin = (git remote get-url origin).Trim()
    if ($LASTEXITCODE -ne 0 -or -not $origin) {
        throw "Git remote 'origin' is not configured."
    }

    $head = (git log -1 --oneline).Trim()
    Write-Host "Repo:   $PSScriptRoot"
    Write-Host "Branch: $branch ($head)"
    Write-Host "Origin: $origin"

    python tools\check_no_assets.py
    if ($LASTEXITCODE -ne 0) {
        throw "Asset check failed (tools\check_no_assets.py)."
    }

    $assets = @(
        'dist\release-1.0.2\UncannyCatGolf.3dsx',
        'dist\release-1.0.2\UncannyCatGolf.cia'
    )
    foreach ($rel in $assets) {
        $full = Join-Path $PSScriptRoot $rel
        if (-not (Test-Path -LiteralPath $full)) {
            throw "Missing release artifact: $full"
        }
        $item = Get-Item -LiteralPath $full
        if ($item.Length -le 0) {
            throw "Empty release artifact: $full"
        }
        Write-Host ("Artifact: {0} ({1:N0} bytes)" -f $rel, $item.Length)
    }

    $prevEap = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    gh auth status 2>&1 | Out-Null
    $ghOk = ($LASTEXITCODE -eq 0)
    $ErrorActionPreference = $prevEap
    if (-not $ghOk) {
        Write-Warning "GitHub CLI (gh) is not authenticated. Run 'gh auth login' before publishing."
    } else {
        Write-Host "GitHub CLI: authenticated"
    }

    if ($CheckOnly) {
        Write-Host "Preflight OK (CheckOnly): ready to push main and create GitHub Release v1.0.2."
        return
    }

    Write-Host "`nPushing main to origin..."
    git push origin main
    if ($LASTEXITCODE -ne 0) {
        throw "git push origin main failed with exit code $LASTEXITCODE."
    }

    Write-Host "`nCreating GitHub Release v1.0.2..."
    $notes = "Hotfix v1.0.2: 1-18 Rest Stop Peak & W4-W6 object caps + ascending coin combo popups, dedicated Horse jumpscare, 3-18 Chuckle Coaster kart containment, 3-10 Ash Baby jumpscare restored, 2-10 chute/tile seam physics fix, Endless tile polygon merging, Burst/Missiles SFX & Sound Test minigame tracks, and expanded SFX preloading."
    gh release create v1.0.2 `
        "dist\release-1.0.2\UncannyCatGolf.3dsx" `
        "dist\release-1.0.2\UncannyCatGolf.cia" `
        --title "Uncanny Cat Golf 3DS v1.0.2" `
        --notes $notes
    if ($LASTEXITCODE -ne 0) {
        throw "gh release create v1.0.2 failed with exit code $LASTEXITCODE."
    }

    Write-Host "`nDone! Released v1.0.2."
}
finally {
    Pop-Location
}
