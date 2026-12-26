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
$script:onlyMaster = $true
ClickOn 'Administer' | Out-Null; Start-Sleep 1
Check 'button Update Veyon' ([bool](Find 'Update Veyon'))
ClickOn 'Windows Update' | Out-Null
$sw = [System.Diagnostics.Stopwatch]::StartNew()
Start-Sleep 4; Shot 'windows-update'
Check 'window of Windows Update' ([bool](Find 'Looking for updates...'))
$found = WaitFor 240 { !(Find 'Looking for updates...') }
Shot 'windows-update-result'
Check 'result of Windows Update' $found "after $([int]$sw.Elapsed.TotalSeconds) s"
foreach ($e in $AE::RootElement.FindAll([System.Windows.Automation.TreeScope]::Descendants, (New-Object System.Windows.Automation.PropertyCondition ($AE::ControlTypeProperty), ([System.Windows.Automation.ControlType]::TreeItem)))) { if ($e.Current.ProcessId -eq $m.Id) { Say "     $($e.Current.Name)" } }
Get-ChildItem "$env:SystemRoot\SystemTemp", "$env:SystemRoot\Temp" -Filter VeyonServer.log -ErrorAction SilentlyContinue | ForEach-Object { Select-String -Path $_.FullName -Pattern 'Windows Update' | Select-Object -Last 3 | ForEach-Object { Say $_.Line } }
CloseWindow 'Windows Update'
$script:onlyMaster = $false
Publish '1 Veyon Master'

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
Restart-Service VeyonService -Force
Start-Sleep 20
Check 'exam stays closed after its end' ((ExamProfile).Count -eq 0)
& $cli feature start student-pc StartExam '{"url":"https://example.com","browser":0}' | Out-Host
Check 'Edge instead of the missing exam app' (WaitFor 75 { (ExamProfile).Count -gt 0 }); Start-Sleep 3; Shot 'exam-fallback'
& $cli feature start student-pc EndExam | Out-Host
Start-Sleep 5
Publish '4 Exam'

$m.CloseMainWindow() | Out-Null
Get-WinEvent -FilterHashtable @{LogName = 'Application'; StartTime = $start; Id = 1000, 1002; ProviderName = 'Application Error', 'Application Hang' } -ErrorAction SilentlyContinue | ForEach-Object { Say ("CRASH: " + (($_.Message -split "`n" | Select-Object -First 9) -join ' ; ')) }
. $PSScriptRoot/students.ps1
