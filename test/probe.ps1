# quick test of the newest functions only, uses the functions of the complete test
$ast = [System.Management.Automation.Language.Parser]::ParseFile("$PSScriptRoot/windows-test.ps1", [ref]$null, [ref]$null)
foreach ($f in $ast.FindAll({ $args[0] -is [System.Management.Automation.Language.FunctionDefinitionAst] }, $false)) { . ([scriptblock]::Create($f.Extent.Text)) }
$AE = [System.Windows.Automation.AutomationElement]
try { Set-DisplayResolution -Width 1920 -Height 1080 -Force -ErrorAction Stop | Out-Null } catch { }
$setup = Get-ChildItem installer\*.exe | Select-Object -First 1
Say "installing $($setup.Name)"
$sw = [System.Diagnostics.Stopwatch]::StartNew()
Start-Process $setup.FullName -ArgumentList '/S' -Wait
Say "installed in $([int]$sw.Elapsed.TotalSeconds) s"
$dir = "$env:ProgramFiles\Veyon"; $cli = "$dir\veyon-cli.exe"
Add-Content "$env:SystemRoot\System32\drivers\etc\hosts" "`r`n127.0.0.1 student-pc"
& $cli authkeys create teacher | Out-Null
& $cli config set Authentication/Method 1 | Out-Null
& $cli config set Logging/LogLevel 5 | Out-Null
& $cli config set Master/AutoSelectCurrentLocation true | Out-Null
& $cli config set Master/AutoOpenComputerSelectPanel true | Out-Null
& $cli networkobjects add location 'Room 237' | Out-Null
& $cli networkobjects add computer 'A-student' 'student-pc' '' 'Room 237' | Out-Null
& $cli networkobjects add computer $env:COMPUTERNAME $env:COMPUTERNAME '' 'Room 237' | Out-Null
& $cli service restart | Out-Null
Start-Sleep 6

$m = Start-Process "$dir\veyon-master.exe" -PassThru
Start-Sleep 12
$m.Refresh(); $h = $m.MainWindowHandle
[W]::ShowWindow($h, 3) | Out-Null; Front; Start-Sleep 2
Shot 'start'

# helpers which are ready before a command is sent, and the time until the computer is locked
$standby = '5e0b1c9a|b83d2f64'
function Workers($pattern) { @(Get-CimInstance Win32_Process -Filter "Name='veyon-worker.exe'" | Where-Object CommandLine -match $pattern).Count }
Check 'two helpers are ready' (WaitFor 30 { (Workers $standby) -ge 2 }) "$(Workers $standby)"
Start-Sleep 3
function Corner { $b = New-Object System.Drawing.Bitmap 1, 1; $g = [System.Drawing.Graphics]::FromImage($b); $g.CopyFromScreen(1900, 540, 0, 0, $b.Size); $b.GetPixel(0, 0).ToArgb() }
$before = Corner
$sw = [System.Diagnostics.Stopwatch]::StartNew()
Start-Process $cli -ArgumentList 'feature', 'start', 'student-pc', 'ScreenLock' -WindowStyle Hidden
while ((Corner) -eq $before -and $sw.Elapsed.TotalSeconds -lt 20) { Start-Sleep -Milliseconds 50 }
Check 'screen is locked' ((Corner) -ne $before) "after $([math]::Round($sw.Elapsed.TotalSeconds, 1)) s including the start of the command"
Start-Sleep 4; Shot 'locked'
$sw.Restart()
Start-Process $cli -ArgumentList 'feature', 'stop', 'student-pc', 'ScreenLock' -WindowStyle Hidden
while ((Corner) -ne $before -and $sw.Elapsed.TotalSeconds -lt 20) { Start-Sleep -Milliseconds 50 }
Check 'screen is unlocked' ((Corner) -eq $before) "after $([math]::Round($sw.Elapsed.TotalSeconds, 1)) s"
Check 'helpers are ready again' (WaitFor 30 { (Workers $standby) -ge 2 })
Get-ChildItem "$env:SystemRoot\SystemTemp", "$env:SystemRoot\Temp" -Filter VeyonServer.log -ErrorAction SilentlyContinue | ForEach-Object { Select-String -Path $_.FullName -Pattern 'has taken|did not authenticate' | Select-Object -Last 4 | ForEach-Object { Say $_.Line } }

$second = Start-Process "$dir\veyon-master.exe" -PassThru
Start-Sleep 7
Check 'second Veyon Master is refused' ([bool](Find 'Another instance of Veyon Master is already running.'))
if (!$second.HasExited) { $second.Kill() }
Publish '1 Lock and helpers'

. $PSScriptRoot/websites.ps1

function ExamProfile { @(Get-CimInstance Win32_Process -Filter "Name='msedge.exe'" | ForEach-Object { if ($_.CommandLine -match '--user-data-dir="?([^"]+?)"?(\s--|\s*$)') { $Matches[1] } } | Where-Object { $_ -match 'veyon' } | Select-Object -Unique) }
& $cli feature start student-pc StartExam '{"url":"https://example.com","browser":1}' | Out-Host
Start-Sleep 10
$profiles = ExamProfile
Check 'exam opens in Edge' ($profiles.Count -gt 0) ($profiles -join ', ')
# the server is restarted when a student signs in
Stop-Service VeyonService -Force; Start-Sleep 2
Get-Process msedge, veyon-worker -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep 2
Check 'exam is closed' ((ExamProfile).Count -eq 0)
Start-Service VeyonService
Check 'exam opens again after signing in' (WaitFor 60 { (ExamProfile).Count -gt 0 }); Start-Sleep 3; Shot 'exam-again'
$profiles = ExamProfile
& $cli feature start student-pc EndExam | Out-Host
Start-Sleep 8
Check 'history and logins of the exam deleted' ($profiles.Count -gt 0 -and @($profiles | Where-Object { Test-Path $_ }).Count -eq 0)
$policy = 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Policies\System'
Set-ItemProperty $policy LegalNoticeCaption 'Notice'; Set-ItemProperty $policy LegalNoticeText 'Accept the rules'
$sw = [System.Diagnostics.Stopwatch]::StartNew()
& $cli feature start student-pc StartExam '{"url":"https://example.com","browser":0}' | Out-Host
Check 'Edge at once on a computer with a notice before signing in' (WaitFor 12 { (ExamProfile).Count -gt 0 }) "after $([math]::Round($sw.Elapsed.TotalSeconds, 1)) s"
& $cli feature start student-pc EndExam | Out-Host
Set-ItemProperty $policy LegalNoticeCaption ''; Set-ItemProperty $policy LegalNoticeText ''
Start-Sleep 5
Publish '4 Exam'

$m.CloseMainWindow() | Out-Null
Get-WinEvent -FilterHashtable @{LogName = 'Application'; StartTime = $start; Id = 1000, 1002; ProviderName = 'Application Error', 'Application Hang' } -ErrorAction SilentlyContinue | ForEach-Object { Say ("CRASH: " + (($_.Message -split "`n" | Select-Object -First 9) -join ' ; ')) }
Publish '5 End'
