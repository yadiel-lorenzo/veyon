# quick test of the newest functions only, uses the functions of the complete test
$ast = [System.Management.Automation.Language.Parser]::ParseFile("$PSScriptRoot/windows-test.ps1", [ref]$null, [ref]$null)
foreach ($f in $ast.FindAll({ $args[0] -is [System.Management.Automation.Language.FunctionDefinitionAst] }, $false)) { . ([scriptblock]::Create($f.Extent.Text)) }
$script:failed = @()
function Check($name, $ok, $details = '') { Say "$(if ($ok) { 'OK  ' } else { 'FAIL' }) $name $details"; if (!$ok) { $script:failed += $name } }
$AE = [System.Windows.Automation.AutomationElement]
Add-Type 'using System; using System.Runtime.InteropServices; public class X { [DllImport("user32.dll")] public static extern bool IsIconic(IntPtr w); [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow(); [DllImport("user32.dll")] public static extern int GetWindowThreadProcessId(IntPtr w, out int p); }'
try { Set-DisplayResolution -Width 1920 -Height 1080 -Force -ErrorAction Stop | Out-Null } catch { }
$setup = Get-ChildItem installer\*.exe | Select-Object -First 1
Say "installing $($setup.Name)"
Start-Process $setup.FullName -ArgumentList '/S' -Wait
$dir = "$env:ProgramFiles\Veyon"; $cli = "$dir\veyon-cli.exe"
Add-Content "$env:SystemRoot\System32\drivers\etc\hosts" "`r`n127.0.0.1 student-pc"
& $cli authkeys create teacher | Out-Null
& $cli config set Authentication/Method 1 | Out-Null
& $cli config set Logging/LogLevel 5 | Out-Null
& $cli networkobjects add location 'Room 237' | Out-Null
& $cli networkobjects add computer 'A-student' 'student-pc' '' 'Room 237' | Out-Null
& $cli service restart | Out-Null
Start-Sleep 6
$m = Start-Process "$dir\veyon-master.exe" -PassThru
Start-Sleep 12
$m.Refresh(); $h = $m.MainWindowHandle

# secure exam
function ExamProfile { @(Get-CimInstance Win32_Process -Filter "Name='msedge.exe'" | ForEach-Object { if ($_.CommandLine -match '--user-data-dir="?([^"]+?)"?(\s--|\s*$)') { $Matches[1] } } | Where-Object { $_ -match 'veyon' } | Select-Object -Unique) }
function Shell { @(Get-Process explorer -ErrorAction SilentlyContinue).Count -gt 0 }
function TaskManagerOff { (Get-ItemProperty 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Policies\System' -ErrorAction SilentlyContinue).DisableTaskMgr -eq 1 }
function Minimized($process) { $process.Refresh(); $process.MainWindowHandle -ne 0 -and [X]::IsIconic($process.MainWindowHandle) }
function Foreground { $id = 0; [X]::GetWindowThreadProcessId([X]::GetForegroundWindow(), [ref]$id) | Out-Null; (Get-Process -Id $id -ErrorAction SilentlyContinue).ProcessName }
Check 'taskbar before the exam' (Shell)
Start-Process notepad.exe; Start-Sleep 4
$note = Get-Process notepad | Select-Object -First 1
& $cli feature start student-pc StartExam '{"url":"https://example.com","browser":1}' | Out-Host
Check 'exam opens' (WaitFor 25 { (ExamProfile).Count -gt 0 })
Start-Sleep 8; Shot 'exam'
Check 'no taskbar during the exam' (!(Shell))
Check 'Task Manager is turned off' (TaskManagerOff)
Check 'open program is minimized' (Minimized $note)
Check 'exam is in front' ((Foreground) -eq 'msedge') (Foreground)
Start-Process cmd.exe -ArgumentList '/k', 'title Escape'
Start-Process notepad.exe; Start-Sleep 5
Shot 'exam-other-program'
Check 'exam is still in front' (WaitFor 5 { (Foreground) -eq 'msedge' }) (Foreground)
Check 'new programs are minimized' (@(Get-Process notepad | Where-Object { $_.MainWindowHandle -ne 0 -and ![X]::IsIconic($_.MainWindowHandle) }).Count -eq 0)
Start-Sleep 5
Check 'taskbar does not come back' (!(Shell))
Restart-Service VeyonService -Force
Start-Sleep 5; Check 'exam opens again' (WaitFor 60 { (ExamProfile).Count -gt 0 }); Start-Sleep 12; Shot 'exam-again'
Check 'computer can be reached after the restart' ((& $cli feature start student-pc AllowInternet 2>&1 | Out-String) -match 'OK')
& $cli feature start student-pc EndExam | Out-Host
Check 'taskbar at the end' (WaitFor 40 { Shell })
Start-Sleep 5
Check 'exam is closed' ((ExamProfile).Count -eq 0)
Check 'Task Manager at the end' (!(TaskManagerOff))
Get-Process notepad, msedge -ErrorAction SilentlyContinue | Stop-Process -Force
Get-Process cmd -ErrorAction SilentlyContinue | Where-Object MainWindowTitle -match 'Escape' | Stop-Process -Force
Publish '1 Secure exam'

. $PSScriptRoot/websites.ps1
Get-Process msedge -ErrorAction SilentlyContinue | Stop-Process -Force

. $PSScriptRoot/many.ps1
if ($script:failed.Count) { [Environment]::Exit(1) }
