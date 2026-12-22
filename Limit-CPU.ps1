# VODKA uses at most 85% of the CPU threads. Closes together with the server.
$n=[Environment]::ProcessorCount; $use=[math]::Max(1,[math]::Floor($n*0.85)); $mask=[int64]([math]::Pow(2,$use)-1)
$done=@{}; Write-Host "CPU limit for VODKA: $use of $n threads. Keep this window open."
Start-Sleep 3
while(Get-Process 'ViceLAN-PS5-Traffic-Server' -ErrorAction SilentlyContinue){
  foreach($p in @(Get-Process vodka -ErrorAction SilentlyContinue)){ if(-not $done[$p.Id]){ try{ $p.ProcessorAffinity=[IntPtr]$mask; $done[$p.Id]=1; Write-Host "$(Get-Date -f HH:mm:ss) limit applied" }catch{ Write-Host 'Could not apply the limit; trying again.' } } }
  Start-Sleep 5
}
