# the student toolbar reserves its space, programs and the exam stay below it
$ast = [System.Management.Automation.Language.Parser]::ParseFile("$PSScriptRoot/windows-test.ps1", [ref]$null, [ref]$null)
foreach ($f in $ast.FindAll({ $args[0] -is [System.Management.Automation.Language.FunctionDefinitionAst] }, $false)) { . ([scriptblock]::Create($f.Extent.Text)) }
$setup = Get-ChildItem installer\*.exe | Select-Object -First 1
Say "installing $($setup.Name)"
Start-Process $setup.FullName -ArgumentList '/S' -Wait
$dir = "$env:ProgramFiles\Veyon"; $cli = "$dir\veyon-cli.exe"
& $cli config set Authentication/Method 0 | Out-Null
$password = 'Pw!' + [Guid]::NewGuid().ToString('N').Substring(0, 8)
net user profe $password /add 2>&1 | Out-Host
Say "account: $((Get-LocalUser profe -ErrorAction SilentlyContinue).Enabled)"
& $cli service restart | Out-Null
Start-Sleep 8
# the connection of the Android app is used
git -c core.autocrlf=false clone -q --depth 1 -b android-app https://github.com/yadiel-lorenzo/veyon app
Expand-Archive app\android-app.zip appsrc
$patch = "$env:ProgramFiles\Git\usr\bin\patch.exe"
Get-ChildItem app\teacher-app\*.patch | Sort-Object Name | ForEach-Object { & $patch -s --binary -d appsrc -p1 -i $_.FullName | Out-Host }
$java = "$pwd\appsrc\src\io\github\yadiellorenzo\veyonteacher"
New-Item -ItemType Directory -Force classes, results | Out-Null
& javac -nowarn -encoding UTF-8 -d classes (@('Client', 'Features', 'Gate', 'Key', 'Login', 'Screen', 'Timers', 'Wire' | ForEach-Object { "$java\$_.java" }) + "$PSScriptRoot\T.java") 2>&1 | Out-Host
$port = @(Get-NetTCPConnection -State Listen | Where-Object { $_.LocalPort -ge 11100 -and $_.LocalPort -lt 11200 -and (Get-Process -Id $_.OwningProcess).Name -eq 'veyon-server' } | Select-Object -ExpandProperty LocalPort -Unique | Sort-Object)[0]
& $cli service restart | Out-Null
Start-Sleep 12
Add-Type @"
using System; using System.Runtime.InteropServices;
public class B {
  [StructLayout(LayoutKind.Sequential)] public struct R { public int L, T, Rt, Bt; }
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr FindWindowW(string c, string n);
  [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out R r);
  [DllImport("user32.dll")] static extern bool SystemParametersInfoW(int a, int b, ref R r, int c);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
  static string S(R r) { return r.L + "," + r.T + " - " + r.Rt + "," + r.Bt; }
  public static string Area() { R r = new R(); SystemParametersInfoW(0x30, 0, ref r, 0); return S(r); }
  public static string Rect(IntPtr h) { R r; return GetWindowRect(h, out r) ? S(r) : "none"; }
  public static string Bar() { IntPtr h = FindWindowW(null, "Veyon Student Toolbar"); return h == IntPtr.Zero ? "none" : Rect(h) + (IsWindowVisible(h) ? " visible" : " hidden"); }
}
"@
function Windows($name) { (Get-Process $name -ErrorAction SilentlyContinue | Where-Object { $_.MainWindowHandle -ne 0 } | ForEach-Object { "$($_.MainWindowTitle): $([B]::Rect($_.MainWindowHandle))" }) -join '; ' }
Remove-Item exam, end, quit -ErrorAction SilentlyContinue
Say "before: work area $([B]::Area()), bar $([B]::Bar())"
$app = Start-Process java -ArgumentList '-cp', 'classes', 'io.github.yadiellorenzo.veyonteacher.T', 'profe', $password, $port -PassThru -NoNewWindow -RedirectStandardOutput app.log -RedirectStandardError app.err
Start-Sleep 12
Say "with bar: work area $([B]::Area()), bar $([B]::Bar())"
Start-Process notepad -WindowStyle Maximized; Start-Sleep 4
Say "maximized program: $(Windows notepad)"
Stop-Process -Name notepad -Force -ErrorAction SilentlyContinue
New-Item exam -ItemType File | Out-Null; Start-Sleep 25
Say "exam: bar $([B]::Bar()), browser: $(Windows msedge)"
New-Item end -ItemType File | Out-Null; Start-Sleep 14
Say "after exam: work area $([B]::Area()), bar $([B]::Bar()), browser: $(Windows msedge), explorer $(@(Get-Process explorer -ErrorAction SilentlyContinue).Count)"
New-Item quit -ItemType File | Out-Null; Start-Sleep 35
Say "teacher gone: work area $([B]::Area()), bar $([B]::Bar())"
Get-Content app.log | ForEach-Object { Say $_ }
$sw = [System.Diagnostics.Stopwatch]::StartNew(); & $cli service stop | Out-Null; Say "service stopped in $($sw.ElapsedMilliseconds) ms"
Publish 'Student toolbar'
