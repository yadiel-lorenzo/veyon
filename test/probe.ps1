# restart of the service during and after an exam
$ast = [System.Management.Automation.Language.Parser]::ParseFile("$PSScriptRoot/windows-test.ps1", [ref]$null, [ref]$null)
foreach ($f in $ast.FindAll({ $args[0] -is [System.Management.Automation.Language.FunctionDefinitionAst] }, $false)) { . ([scriptblock]::Create($f.Extent.Text)) }
$setup = Get-ChildItem installer\*.exe | Select-Object -First 1
Start-Process $setup.FullName -ArgumentList '/S' -Wait
$dir = "$env:ProgramFiles\Veyon"; $cli = "$dir\veyon-cli.exe"
Add-Content "$env:SystemRoot\System32\drivers\etc\hosts" "`r`n127.0.0.1 student-pc"
& $cli authkeys create teacher | Out-Null
& $cli config set Authentication/Method 1 | Out-Null
& $cli config set Logging/LogLevel 5 | Out-Null
& $cli service restart | Out-Null
Start-Sleep 8
function State($t) {
  Say "== $t"
  Say "service: $((Get-Service VeyonService).Status)"
  Say "processes: $((Get-CimInstance Win32_Process | Where-Object Name -match '^(veyon|explorer|msedge)' | Group-Object Name | ForEach-Object { "$($_.Name) x$($_.Count) [$(($_.Group | Select-Object -First 5 | ForEach-Object { "$($_.ProcessId)<$($_.ParentProcessId)" }) -join ' ')]" }) -join '; ')"
  Say "ports: $((Get-NetTCPConnection -ErrorAction SilentlyContinue | Where-Object { $_.LocalPort -ge 11100 -and $_.LocalPort -le 11500 } | ForEach-Object { "$($_.LocalPort)/$($_.State)/$($_.OwningProcess)" } | Select-Object -First 14) -join ' ')"
  $sw = [System.Diagnostics.Stopwatch]::StartNew()
  $r = (& $cli feature start student-pc TextMessage '{"text":"hello"}' 2>&1 | Out-String).Trim() -replace "`r?`n", ' '
  Say "command: $r after $([math]::Round($sw.Elapsed.TotalSeconds, 1)) s"
}
function Logs { Get-ChildItem "$env:SystemRoot\SystemTemp", "$env:SystemRoot\Temp", $env:TEMP -Filter 'Veyon*.log' -ErrorAction SilentlyContinue | ForEach-Object { Say "-- $($_.FullName)"; Get-Content $_.FullName -Tail 14 | ForEach-Object { Say $_ } } }
State 'start'
Restart-Service VeyonService -Force; Start-Sleep 12
State 'after a restart'
& $cli feature start student-pc StartExam '{"url":"https://example.com","browser":1}' | Out-Host
Start-Sleep 15; State 'exam'
& $cli feature start student-pc EndExam | Out-Host
Start-Sleep 12; State 'exam ended'
Restart-Service VeyonService -Force; Start-Sleep 15
State 'restart after an exam'
Logs
Publish '1 After an exam'
Get-Process explorer -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep 5
Restart-Service VeyonService -Force; Start-Sleep 15
State 'explorer closed and restarted again'
& $cli feature start student-pc StartExam '{"url":"https://example.com","browser":1}' | Out-Host
Start-Sleep 15
Restart-Service VeyonService -Force; Start-Sleep 25
State 'restart during an exam'
Start-Sleep 30
State '30 seconds later'
Logs
Get-Process msedge -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep 20
State 'Edge closed'
Get-WinEvent -FilterHashtable @{LogName = 'Application'; StartTime = (Get-Date).AddMinutes(-20); Id = 1000, 1002 } -ErrorAction SilentlyContinue | ForEach-Object { Say ("CRASH: " + (($_.Message -split "`n" | Select-Object -First 9) -join ' ; ')) }
Publish '2 During an exam'
