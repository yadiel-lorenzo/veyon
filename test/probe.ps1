# where the time goes when Ctrl+Alt+Del is pressed and closed again
$ast = [System.Management.Automation.Language.Parser]::ParseFile("$PSScriptRoot/windows-test.ps1", [ref]$null, [ref]$null)
foreach ($f in $ast.FindAll({ $args[0] -is [System.Management.Automation.Language.FunctionDefinitionAst] }, $false)) { . ([scriptblock]::Create($f.Extent.Text)) }
$setup = Get-ChildItem installer\*.exe | Select-Object -First 1
Say "installing $($setup.Name)"
Start-Process $setup.FullName -ArgumentList '/S' -Wait
$cli = "$env:ProgramFiles\Veyon\veyon-cli.exe"
& $cli config set Authentication/Method 0 | Out-Null
New-Item -ItemType Directory -Force C:\vlog | Out-Null
& $cli config set Logging/LogLevel 5 | Out-Null
& $cli config set Logging/LogFileDirectory C:\vlog | Out-Null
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
  [DllImport("user32.dll", SetLastError = true)] static extern IntPtr OpenInputDesktop(uint f, bool i, uint a); [DllImport("user32.dll")] static extern bool CloseDesktop(IntPtr d);
  public static string Watch(int ms) { var o = new StringBuilder(); int old = -1; var end = DateTime.UtcNow.AddMilliseconds(ms); while (DateTime.UtcNow < end) { var d = OpenInputDesktop(0, false, 0x100); int now = d == IntPtr.Zero ? 0 : 1; if (now == 1) CloseDesktop(d); if (now != old) { o.Append(now == 1 ? "desktop " : "secure ").Append(DateTimeOffset.UtcNow.ToUnixTimeMilliseconds()).Append(", "); old = now; } System.Threading.Thread.Sleep(5); } return o.ToString(); }
}
"@
function WaitStep($name) { for ($i = 0; $i -lt 400 -and -not (Select-String -Path results\app.log -Pattern "STEP \d+ $name" -Quiet -ErrorAction SilentlyContinue); $i++) { Start-Sleep -Milliseconds 50 } }
$p = Start-Process java -ArgumentList '-cp', 'classes', 'io.github.yadiellorenzo.veyonteacher.P', 'profe', $password, $port -PassThru -NoNewWindow -RedirectStandardOutput results\app.log -RedirectStandardError results\err.log
$form = Start-Process powershell -PassThru -ArgumentList '-NoProfile', '-Command', 'Add-Type -AssemblyName System.Windows.Forms, System.Drawing; $f = New-Object Windows.Forms.Form; $f.TopMost = $true; $t = New-Object Windows.Forms.Timer; $t.Interval = 40; $script:n = 0; $t.Add_Tick({ $script:n++; $f.BackColor = [Drawing.Color]::FromArgb(($script:n * 37) % 255, ($script:n * 71) % 255, 90) }); $t.Start(); $f.ShowDialog()'
WaitStep 'CAD'; $w = [E]::Watch(15000); Say "input desktop: $w"
$p.WaitForExit(60000) | Out-Null
Get-Content results\app.log | Where-Object { $_ -match 'RESULT|CLOSED' } | ForEach-Object { Say $_ }
Publish 'Picture'
$cad = [DateTimeOffset]::FromUnixTimeMilliseconds([long](Select-String -Path results\app.log -Pattern 'STEP (\d+) CAD').Matches[0].Groups[1].Value).LocalDateTime
Say "logs $((Get-ChildItem C:\vlog).Name -join ' ')"
$n = 0; $old = ''
Get-ChildItem C:\vlog\VeyonServer*.log | ForEach-Object { [IO.File]::ReadAllLines((Copy-Item $_.FullName -Destination "results\$($_.Name)" -PassThru).FullName) } | ForEach-Object {
  if ($_ -match '^(\d{4}-\d\d-\d\dT\d\d:\d\d:\d\d\.\d{3}): \[\w+\] (.*)$') { $t = ([DateTime]$Matches[1] - $cad).TotalMilliseconds; $m = $Matches[2]
    if ((($t -gt -100 -and $t -lt 3000) -or ($t -gt 6900 -and $t -lt 10000)) -and $m -ne $old -and $m -notmatch 'FeatureMessage|SetPixelFormat|palette') { $old = $m; if ($n++ -lt 110) { Say "$([int]$t) $($m.Substring(0, [Math]::Min(70, $m.Length)))" } } } }
Publish 'Log'
Get-Content results\err.log | Select-Object -First 5 | ForEach-Object { Say $_ }; Publish 'Errors'
