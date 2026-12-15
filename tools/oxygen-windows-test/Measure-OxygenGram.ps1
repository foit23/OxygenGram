# Read-only sampling of the process from this extracted test package.
param([ValidateRange(5,600)][int]$Seconds=60,
      [ValidateSet('Default','Windows10','Windows7','LiquidGlass')][string]$Theme='Default',
      [string]$OutputPath=(Join-Path $PSScriptRoot 'oxygen-performance.csv'))
$ErrorActionPreference='Stop'
$exe=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot 'bin\OxygenGram.exe')).Path
$matches=@(Get-Process -Name OxygenGram -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $exe })
if ($matches.Count -ne 1) { throw 'Start exactly one OxygenGram process from this package first.' }
$proc=$matches[0]
$id=$proc.Id
$previousCpu=$proc.TotalProcessorTime.TotalSeconds
$clock=[Diagnostics.Stopwatch]::StartNew()
$previousTime=$clock.Elapsed.TotalSeconds
$rows=@(for ($i=0; $i -lt $Seconds; $i++) {
    Start-Sleep -Seconds 1
    $proc=Get-Process -Id $id
    if ($proc.Path -ne $exe) { throw 'Process changed during sampling.' }
    $now=$clock.Elapsed.TotalSeconds
    $cpu=$proc.TotalProcessorTime.TotalSeconds
    [pscustomobject]@{
        Theme=$Theme; ElapsedSeconds=[math]::Round($now,3)
        CPUPercentOfOneCore=[math]::Round(100*($cpu-$previousCpu)/($now-$previousTime),2)
        WorkingSetMiB=[math]::Round($proc.WorkingSet64/1MB,2)
        PrivateMiB=[math]::Round($proc.PrivateMemorySize64/1MB,2)
    }
    $previousCpu=$cpu; $previousTime=$now
})
$rows | Export-Csv -LiteralPath $OutputPath -NoTypeInformation -Encoding UTF8
$rows | Measure-Object CPUPercentOfOneCore,WorkingSetMiB,PrivateMiB -Average -Maximum | Format-Table Property,Average,Maximum
Write-Host "Saved $OutputPath"
