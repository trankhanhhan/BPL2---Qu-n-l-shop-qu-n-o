param([string]$ProjectDir, [string]$CompilerBin)
$ErrorActionPreference = 'Stop'
# Qt for MSYS2 also imports ICU, HarfBuzz and other non-Qt DLLs.
$pending = [Collections.Generic.Queue[string]]::new()
$seen = @{}
$pending.Enqueue((Join-Path $ProjectDir 'PBL2.exe'))
Get-ChildItem (Join-Path $ProjectDir 'plugins') -Filter *.dll -Recurse | ForEach-Object { $pending.Enqueue($_.FullName) }
while ($pending.Count -gt 0) {
    $binary = $pending.Dequeue()
    if ($seen.ContainsKey($binary)) { continue }
    $seen[$binary] = $true
    $imports = & (Join-Path $CompilerBin 'objdump.exe') -p $binary
    if ($LASTEXITCODE -ne 0) { throw "Cannot read imports of $binary" }
    foreach ($line in $imports) {
        if ($line -notmatch '^\s*DLL Name:\s*(.+?)\s*$') { continue }
        $name = $Matches[1]
        $source = Join-Path $CompilerBin $name
        $local = Join-Path $ProjectDir $name
        if (Test-Path -LiteralPath $source) {
            if (!(Test-Path -LiteralPath $local) -or (Get-Item $source).LastWriteTimeUtc -ne (Get-Item $local).LastWriteTimeUtc) {
                Copy-Item -LiteralPath $source -Destination $local -Force
            }
            $pending.Enqueue($local)
        } elseif (Test-Path -LiteralPath $local) {
            $pending.Enqueue($local)
        } elseif ($name -notmatch '^(api|ext)-ms-' -and !(Test-Path -LiteralPath (Join-Path "$env:SystemRoot/System32" $name))) {
            throw "Missing DLL $name for $binary"
        }
    }
}
