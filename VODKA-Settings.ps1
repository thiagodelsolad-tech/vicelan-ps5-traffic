# Changes three VODKA settings, or puts the previous ones back. Only while the game is closed.
param([string]$Mode='apply',[string]$Folder="$env:APPDATA\app.skuza.vodka\data")
if(Get-Process vodka -ErrorAction SilentlyContinue){ if(-not $PSBoundParameters.ContainsKey('Folder')){ Write-Host 'Close the game and VODKA first.'; exit 1 } }
$wanted=[ordered]@{ traffic_density='0%'; crowd_density='0%'; frame_rate='90' }
$files=@(Get-ChildItem "$Folder\*\settings.ini" -ErrorAction SilentlyContinue)
if(-not $files.Count){ Write-Host 'VODKA settings.ini not found. Settings unchanged.'; exit 1 }
$utf=New-Object Text.UTF8Encoding $false
foreach($f in $files){
  $backup="$($f.FullName).before-ViceLAN"; $t=[IO.File]::ReadAllText($f.FullName)
  if($Mode -eq 'apply'){ if(-not (Test-Path $backup)){ Copy-Item $f.FullName $backup }; $values=$wanted }
  else {
    if(-not (Test-Path $backup)){ continue }
    $old=[IO.File]::ReadAllText($backup); $values=[ordered]@{}
    foreach($k in $wanted.Keys){ $m=[regex]::Match($old,"(?m)^$k[ \t]*=[ \t]*([^\r\n]*)"); if($m.Success){ $values[$k]=$m.Groups[1].Value } }
  }
  foreach($k in $values.Keys){ $t=[regex]::Replace($t,"(?m)^($k[ \t]*=[ \t]*)[^\r\n]*",('${1}'+$values[$k])) }
  [IO.File]::WriteAllText($f.FullName,$t,$utf)
  if($Mode -ne 'apply'){ Remove-Item -LiteralPath $backup }
  foreach($k in $values.Keys){ Write-Host "  $k = $($values[$k])" }
}
exit 0
