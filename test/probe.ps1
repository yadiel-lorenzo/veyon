# the taskbar after an exam, and the picture when Windows shows its secure screen
$ast = [System.Management.Automation.Language.Parser]::ParseFile("$PSScriptRoot/windows-test.ps1", [ref]$null, [ref]$null)
foreach ($f in $ast.FindAll({ $args[0] -is [System.Management.Automation.Language.FunctionDefinitionAst] }, $false)) { . ([scriptblock]::Create($f.Extent.Text)) }
$setup = Get-ChildItem installer\*.exe | Select-Object -First 1
Say "installing $($setup.Name)"
Start-Process $setup.FullName -ArgumentList '/S' -Wait
$cli = "$env:ProgramFiles\Veyon\veyon-cli.exe"
& $cli config set Authentication/Method 0 | Out-Null
$password = 'Pw!' + [Guid]::NewGuid().ToString('N').Substring(0, 8)
net user profe $password /add 2>&1 | Out-Host
git -c core.autocrlf=false clone -q --depth 1 -b android-app https://github.com/yadiel-lorenzo/veyon app
Expand-Archive app\android-app.zip appsrc
$patch = "$env:ProgramFiles\Git\usr\bin\patch.exe"
Get-ChildItem app\teacher-app\*.patch | Sort-Object Name | ForEach-Object { & $patch -s --binary -d appsrc -p1 -i $_.FullName | Out-Host }
$java = "$pwd\appsrc\src\io\github\yadiellorenzo\veyonteacher"
New-Item -ItemType Directory -Force classes, results | Out-Null
& javac -nowarn -encoding UTF-8 -d classes (@('Client', 'Features', 'Gate', 'Key', 'Login', 'Screen', 'Timers', 'Wire' | ForEach-Object { "$java\$_.java" }) + "$PSScriptRoot\P.java") 2>&1 | Out-Host
& $cli service restart | Out-Null
Start-Sleep 12
$port = @(Get-NetTCPConnection -State Listen | Where-Object { $_.LocalPort -ge 11100 -and $_.LocalPort -lt 11200 -and (Get-Process -Id $_.OwningProcess).Name -eq 'veyon-server' } | Select-Object -ExpandProperty LocalPort -Unique | Sort-Object)[0]
Add-Type @"
using System; using System.Text; using System.Runtime.InteropServices;
public class E {
  [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h); [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern IntPtr FindWindowW(string c, string t);
  [DllImport("user32.dll")] public static extern bool LockWorkStation(); [DllImport("user32.dll", SetLastError = true)] static extern IntPtr OpenInputDesktop(uint f, bool i, uint a); [DllImport("user32.dll")] static extern bool CloseDesktop(IntPtr d);
  static string State(string c, string t) { var h = FindWindowW(c, t); return h == IntPtr.Zero ? "MISSING" : IsWindowVisible(h) ? "there" : "hidden"; }
  public static string Taskbar() { return State("Shell_TrayWnd", null); }
  public static string Bar() { return State(null, "Veyon Student Toolbar"); }
  public static long Lock() { if (!LockWorkStation()) return -1; for (int i = 0; i < 1500; i++) { var d = OpenInputDesktop(0, false, 0x100); if (d == IntPtr.Zero) return DateTimeOffset.UtcNow.ToUnixTimeMilliseconds(); CloseDesktop(d); System.Threading.Thread.Sleep(10); } return -2; }
}
"@
function WaitStep($name) { for ($i = 0; $i -lt 400 -and -not (Select-String -Path results\app.log -Pattern "STEP \d+ $name" -Quiet -ErrorAction SilentlyContinue); $i++) { Start-Sleep -Milliseconds 200 } }
function Watch($name) { $r = foreach ($t in 1, 3, 4, 6, 8) { Start-Sleep $t; "$([E]::Taskbar())/$([E]::Bar())" }; Say "$name taskbar/student bar after 1, 4, 8, 14 and 22 s: $($r -join ', ')" }
$p = Start-Process java -ArgumentList '-cp', 'classes', 'io.github.yadiellorenzo.veyonteacher.P', 'profe', $password, $port -PassThru -NoNewWindow -RedirectStandardOutput results\app.log -RedirectStandardError results\err.log
WaitStep 'FOLDER'; Say "in the exam: taskbar $([E]::Taskbar()), explorer $(@(Get-Process explorer -ErrorAction SilentlyContinue).Count)"
Start-Process explorer.exe -ArgumentList '/separate,C:\Windows'; Start-Sleep 4; Say "with a folder: taskbar $([E]::Taskbar()), explorer $(@(Get-Process explorer -ErrorAction SilentlyContinue).Count)"
New-Item results\folder | Out-Null; WaitStep 'END1'; Watch 'folder open'
WaitStep 'END2'; Watch 'short exam'
WaitStep 'KILL'; Get-Process explorer -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep 1; New-Item results\killed | Out-Null; WaitStep 'END3'; Watch 'no explorer'
Say "explorer processes $(@(Get-Process explorer -ErrorAction SilentlyContinue).Count)"
$form = Start-Process powershell -PassThru -ArgumentList '-NoProfile', '-Command', 'Add-Type -AssemblyName System.Windows.Forms, System.Drawing; $f = New-Object Windows.Forms.Form; $f.TopMost = $true; $t = New-Object Windows.Forms.Timer; $t.Interval = 40; $script:n = 0; $t.Add_Tick({ $script:n++; $f.BackColor = [Drawing.Color]::FromArgb(($script:n * 37) % 255, ($script:n * 71) % 255, 90) }); $t.Start(); $f.ShowDialog()'
WaitStep 'LOCK'; Start-Sleep 5; $time = [E]::Lock(); [string]$time | Set-Content results\locked; Say "secure screen at $time"
$p.WaitForExit(60000) | Out-Null
Get-Content results\app.log | Where-Object { $_ -match 'RESULT|CLOSED' } | ForEach-Object { Say $_ }
Publish 'Taskbar and picture'
Get-Content results\err.log | Select-Object -First 5 | ForEach-Object { Say $_ }; Publish 'Log'
