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
& $cli networkobjects add location 'Room 237' | Out-Null
& $cli networkobjects add computer 'A-student' 'student-pc' '' 'Room 237' | Out-Null
& $cli networkobjects add computer $env:COMPUTERNAME $env:COMPUTERNAME '' 'Room 237' | Out-Null
& $cli service restart | Out-Null
Start-Sleep 6

$m = Start-Process "$dir\veyon-master.exe" -PassThru
Start-Sleep 12
$m.Refresh(); $h = $m.MainWindowHandle
[W]::ShowWindow($h, 3) | Out-Null; Front; Start-Sleep 2
$script:onlyMaster = $true
Check 'tab Send/Receive' (ClickOn 'Send/Receive'); Start-Sleep 1; Shot 'send-receive'
Check 'Hand in on this tab' (ClickOn 'Hand in'); Start-Sleep 3
Check 'start hand in' (ClickOn 'Start hand in'); Start-Sleep 4
$script:onlyMaster = $false
Shot 'notice'
Check 'message for students' ([bool](Find 'You can hand in your work now'))
CloseWindow 'Hand in'
$requests = powercfg /requests | Out-String
Check 'computer stays awake' ($requests -match 'veyon-server') (($requests -split "`n" | Where-Object { $_ -match 'veyon' }) -join ' ')
Front; $script:onlyMaster = $true; ClickOn 'Administer' | Out-Null; Start-Sleep 1
Check 'button Windows Update' ([bool](Find 'Windows Update')); Shot 'administer'
$script:onlyMaster = $false
Stop-Service wuauserv -ErrorAction SilentlyContinue
& $cli feature start student-pc CheckWindowsUpdates | Out-Host
Check 'Windows Update service starts' (WaitFor 30 { (Get-Service wuauserv).Status -eq 'Running' })
Publish '1 Veyon Master'

$c = Start-Process "$dir\veyon-configurator.exe" -PassThru
Start-Sleep 8; Shot 'configurator'
Check 'start page of the Configurator' ([bool](Find 'Change name') -and [bool](Find 'Show all settings'))
$c | Stop-Process -Force
Publish '2 Configurator'

. $PSScriptRoot/websites.ps1

& $cli feature start student-pc StartExam '{"url":"https://example.com","browser":1}' | Out-Host
Start-Sleep 10
$profiles = @(Get-CimInstance Win32_Process -Filter "Name='msedge.exe'" | ForEach-Object { if ($_.CommandLine -match '--user-data-dir="?([^"]+?)"?(\s--|\s*$)') { $Matches[1] } } | Where-Object { $_ -match 'veyon' } | Select-Object -Unique)
Check 'exam opens in Edge' ($profiles.Count -gt 0) ($profiles -join ', ')
& $cli feature start student-pc EndExam | Out-Host
Start-Sleep 8
Check 'history and logins of the exam deleted' ($profiles.Count -gt 0 -and @($profiles | Where-Object { Test-Path $_ }).Count -eq 0)
Publish '4 Exam'

$m.CloseMainWindow() | Out-Null
Get-WinEvent -FilterHashtable @{LogName = 'Application'; StartTime = $start; Id = 1000, 1002; ProviderName = 'Application Error', 'Application Hang' } -ErrorAction SilentlyContinue | ForEach-Object { Say ("CRASH: " + (($_.Message -split "`n" | Select-Object -First 9) -join ' ; ')) }
. $PSScriptRoot/students.ps1
