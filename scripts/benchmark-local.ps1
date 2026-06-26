param(
    [int]$Iterations = 20,
    [string]$DirectUrl = "http://127.0.0.1:8000/",
    [string]$ProxyUrl = "http://127.0.0.1:9000/"
)

function Measure-CurlUrl {
    param([string]$Label, [string]$Url, [int]$Iterations)
    $results = @()
    for ($i = 1; $i -le $Iterations; $i++) {
        $line = curl.exe -o NUL -s -w "DNS:%{time_namelookup} Connect:%{time_connect} StartTransfer:%{time_starttransfer} Total:%{time_total}" $Url
        Write-Host "$Label #$i $line"
        $total = [regex]::Match($line, "Total:([0-9.]+)").Groups[1].Value
        if ($total) { $results += [double]$total }
    }
    $avg = ($results | Measure-Object -Average).Average
    return [PSCustomObject]@{
        Label = $Label
        Iterations = $Iterations
        AverageSeconds = [Math]::Round($avg, 6)
        AverageMilliseconds = [Math]::Round($avg * 1000, 3)
    }
}

Write-Host "Benchmark started"
Write-Host "Direct URL: $DirectUrl"
Write-Host "Proxy URL : $ProxyUrl"
Write-Host "Iterations: $Iterations"
Write-Host ""

$direct = Measure-CurlUrl -Label "DIRECT" -Url $DirectUrl -Iterations $Iterations
$proxy = Measure-CurlUrl -Label "PROXY " -Url $ProxyUrl -Iterations $Iterations
$addedMs = [Math]::Round($proxy.AverageMilliseconds - $direct.AverageMilliseconds, 3)

Write-Host ""
Write-Host "Summary"
Write-Host "-------"
$direct | Format-List
$proxy | Format-List
Write-Host "Added latency: $addedMs ms"
