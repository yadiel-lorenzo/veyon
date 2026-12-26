# 32 connected computers: every server listens on its own port and works like a separate computer
Get-Process veyon-master -ErrorAction SilentlyContinue | Stop-Process -Force
& $cli config set Service/MultiSession true | Out-Null
& $cli config set Master/ConfirmUnsafeActions true | Out-Null
& $cli networkobjects clear | Out-Null
& $cli networkobjects add location 'Room 237' | Out-Null
& $cli service restart | Out-Null
Start-Sleep 6
$numbers = 21..52
function StartServer($n) { $env:VEYON_SESSION_ID = "$n"; $p = Start-Process "$dir\veyon-server.exe" -PassThru; Remove-Item Env:VEYON_SESSION_ID; $p }
$list = @{}
foreach ($n in $numbers) { $list[$n] = StartServer $n; Start-Sleep -Milliseconds 700; & $cli networkobjects add computer ('237-{0:d2}' -f ($n - 20)) "student-pc:$(11100 + $n)" '' 'Room 237' | Out-Null }
$ports = @($numbers | ForEach-Object { 11100 + $_ })
function Connected { @(Get-NetTCPConnection -State Established -ErrorAction SilentlyContinue | Where-Object { $_.OwningProcess -eq $m.Id -and $ports -contains $_.RemotePort } | Select-Object -ExpandProperty RemotePort -Unique).Count }
function Load { $m.Refresh(); $c = (Get-CimInstance Win32_OperatingSystem); "memory $([int]($m.PrivateMemorySize64 / 1MB)) MB, handles $($m.HandleCount), threads $($m.Threads.Count), CPU $([int]$m.TotalProcessorTime.TotalSeconds) s, free $([int]($c.FreePhysicalMemory / 1024)) MB" }
$m = Start-Process "$dir\veyon-master.exe" -PassThru
Check '32 computers connected' (WaitFor 90 { (Connected) -eq 32 }) "$(Connected) after $([int]((Get-Date) - $m.StartTime).TotalSeconds) s"
$m.Refresh(); $h = $m.MainWindowHandle
[W]::ShowWindow($h, 3) | Out-Null; Front; Start-Sleep 5; Shot 'many'
Say "start: $(Load)"
Say "responds: $(Frozen 20)"
$script:onlyMaster = $true
if (ClickOn "$env:USERNAME - 237-02") { Start-Sleep 1; Check 'top right shows the selected computer' ([bool](Find 'Only 237-02')); Shot 'many-selected'
  ClickOn 'Administer' | Out-Null; Start-Sleep 1; ClickOn 'Reboot' | Out-Null; Start-Sleep 2; Shot 'many-question'; Keys '{ESC}'; Start-Sleep 1
  New-Item -ItemType Directory -Force 'C:\Teacher' | Out-Null; $bytes = New-Object byte[] 20000000; (New-Object Random 5).NextBytes($bytes); [IO.File]::WriteAllBytes('C:\Teacher\lesson.bin', $bytes)
  $target = Join-Path ([Environment]::GetFolderPath('Desktop')) 'lesson.bin'
  function SendLesson { Front; ClickOn 'Send/Receive' | Out-Null; Start-Sleep 1; ClickOn 'Send files' | Out-Null; Start-Sleep 2; ClickOn 'Add files...' | Out-Null; Start-Sleep 2; Keys 'C:\Teacher\lesson.bin{ENTER}'; Start-Sleep 2; ClickOn 'Send' | Out-Null }
  SendLesson; Check 'file sent' (WaitFor 40 { (Test-Path $target) -and (Get-FileHash $target).Hash -eq (Get-FileHash 'C:\Teacher\lesson.bin').Hash }); Shot 'many-sent'; Start-Sleep 4
  $time = (Get-Item $target -ErrorAction SilentlyContinue).LastWriteTimeUtc
  SendLesson; Start-Sleep 8; Shot 'many-same'; Check 'same file is skipped' ($time -eq (Get-Item $target -ErrorAction SilentlyContinue).LastWriteTimeUtc); Start-Sleep 3
  [IO.File]::WriteAllText($target, 'old version')
  SendLesson; Check 'different file is replaced' (WaitFor 30 { (Get-Item $target).Length -eq 20000000 }) ((Get-ChildItem (Split-Path $target) -Filter 'lesson*').Name -join ', '); Start-Sleep 4
}
Front; Keys '{ESC}'; Start-Sleep 1
Check 'Esc clears the selection' ([bool](Find 'Everyone'))
Ribbon 'Send/Receive' 'Chat' 3; Shot 'many-chat'; CloseWindow 'Class chat'
Ribbon 'Class' 'Open register' 8; Shot 'many-register'; Ribbon 'Class' 'Close register' 6
Say "after commands: $(Load)"
$script:onlyMaster = $true; Front; ClickOn 'Manage' | Out-Null; Start-Sleep 1; ClickOn 'Lock' | Out-Null
$sw = [System.Diagnostics.Stopwatch]::StartNew(); Start-Sleep 12; Shot 'many-locked'
$workers = @(Get-Process veyon-worker -ErrorAction SilentlyContinue).Count
foreach ($p in $ports) { & $cli feature stop "student-pc:$p" ScreenLock | Out-Null }
Start-Sleep 5; Shot 'many-unlocked'; Say "programs of the 32 computers while locked: $workers, now $(@(Get-Process veyon-worker -ErrorAction SilentlyContinue).Count)"
# a third of the computers disappears and comes back
foreach ($n in 21..30) { Stop-Process -Id $list[$n].Id -Force -ErrorAction SilentlyContinue }
Start-Sleep 8; Check '22 computers left' ((Connected) -eq 22) (Connected); Shot 'many-lost'; Say "responds: $(Frozen 15)"
foreach ($n in 21..30) { $list[$n] = StartServer $n; Start-Sleep -Milliseconds 500 }
Check 'all computers are back' (WaitFor 60 { (Connected) -eq 32 }) (Connected)
$before = Load; Start-Sleep 5
Say "before waiting: $before"
$low = 32; foreach ($i in 1..30) { Start-Sleep 5; $low = [Math]::Min($low, (Connected)); if ($m.HasExited) { break } }
Say "after 150 s: $(Load)"
Check 'connections are stable' ($low -eq 32) "lowest: $low"
Check 'Veyon Master still works' (!$m.HasExited -and [W]::Alive($h)); Say "responds: $(Frozen 10)"
Check 'all servers still run' (@($list.Values | Where-Object { $_.HasExited }).Count -eq 0) "$(@($list.Values | Where-Object { $_.HasExited }).Count) ended"
Shot 'many-end'
Get-WinEvent -FilterHashtable @{LogName = 'Application'; StartTime = $start; Id = 1000, 1002; ProviderName = 'Application Error', 'Application Hang' } -ErrorAction SilentlyContinue | ForEach-Object { Say ("CRASH: " + (($_.Message -split "`n" | Select-Object -First 9) -join ' ; ')) }
$script:onlyMaster = $false
Say "FAILED: $($script:failed -join ', ')"
Publish '3 32 computers'
