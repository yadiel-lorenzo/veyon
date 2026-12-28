# websites which are chosen in the student toolbar stay open, the page of an exam is below the toolbar
$ast = [System.Management.Automation.Language.Parser]::ParseFile("$PSScriptRoot/windows-test.ps1", [ref]$null, [ref]$null)
foreach ($f in $ast.FindAll({ $args[0] -is [System.Management.Automation.Language.FunctionDefinitionAst] }, $false)) { . ([scriptblock]::Create($f.Extent.Text)) }
Add-Type @"
using System; using System.Text; using System.Runtime.InteropServices;
public class B {
  [StructLayout(LayoutKind.Sequential)] public struct R { public int L, T, Rt, Bt; }
  delegate bool E(IntPtr h, IntPtr p);
  [DllImport("user32.dll")] static extern bool EnumWindows(E e, IntPtr p);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassNameW(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetWindowTextW(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out R r);
  [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr FindWindowW(string c, string n);
  public static string List() { string o = ""; EnumWindows((h, p) => { var s = new StringBuilder(200); GetClassNameW(h, s, 200); if (s.ToString() == "Chrome_WidgetWin_1" && IsWindowVisible(h)) { GetWindowTextW(h, s, 200); R r; GetWindowRect(h, out r); o += " {" + s + " " + r.L + "," + r.T + " - " + r.Rt + "," + r.Bt + "}"; } return true; }, IntPtr.Zero); return o; }
}
"@
$setup = Get-ChildItem installer\*.exe | Select-Object -First 1
Say "installing $($setup.Name)"
Start-Process $setup.FullName -ArgumentList '/S' -Wait
$cli = "$env:ProgramFiles\Veyon\veyon-cli.exe"
& $cli config set Authentication/Method 0 | Out-Null
$password = 'Pw!' + [Guid]::NewGuid().ToString('N').Substring(0, 8)
net user profe $password /add 2>&1 | Out-Host
# no welcome pages
New-Item -Force 'HKLM:\SOFTWARE\Policies\Microsoft\Edge' | Out-Null
Set-ItemProperty 'HKLM:\SOFTWARE\Policies\Microsoft\Edge' HideFirstRunExperience 1 -Type DWord
git -c core.autocrlf=false clone -q --depth 1 -b android-app https://github.com/yadiel-lorenzo/veyon app
Expand-Archive app\android-app.zip appsrc
$patch = "$env:ProgramFiles\Git\usr\bin\patch.exe"
Get-ChildItem app\teacher-app\*.patch | Sort-Object Name | ForEach-Object { & $patch -s --binary -d appsrc -p1 -i $_.FullName | Out-Host }
$java = "$pwd\appsrc\src\io\github\yadiellorenzo\veyonteacher"
New-Item -ItemType Directory -Force classes, results | Out-Null
& javac -nowarn -encoding UTF-8 -d classes (@('Client', 'Features', 'Gate', 'Key', 'Login', 'Screen', 'Timers', 'Wire' | ForEach-Object { "$java\$_.java" }) + "$PSScriptRoot\T.java") 2>&1 | Out-Host
& $cli service restart | Out-Null
Start-Sleep 12
$port = @(Get-NetTCPConnection -State Listen | Where-Object { $_.LocalPort -ge 11100 -and $_.LocalPort -lt 11200 -and (Get-Process -Id $_.OwningProcess).Name -eq 'veyon-server' } | Select-Object -ExpandProperty LocalPort -Unique | Sort-Object)[0]
Start-Process java -ArgumentList '-cp', 'classes', 'io.github.yadiellorenzo.veyonteacher.T', 'profe', $password, $port -NoNewWindow -RedirectStandardOutput app.log -RedirectStandardError app.err
Start-Sleep 14
$UIA = [System.Windows.Automation.AutomationElement]
function Press($root, $text) {
  foreach ($e in $root.FindAll([System.Windows.Automation.TreeScope]::Descendants, [System.Windows.Automation.Condition]::TrueCondition)) {
    if ($e.Current.Name -like "*$text*" -and $e.Current.BoundingRectangle.Width -gt 0 -and $e.Current.ControlType.ProgrammaticName -match 'Button|MenuItem') {
      $r = $e.Current.BoundingRectangle; [W]::Click([int]($r.X + $r.Width / 2), [int]($r.Y + $r.Height / 2)); return "clicked '$($e.Current.Name.Trim())' at $([int]$r.X),$([int]$r.Y)"
    }
  }
  "'$text' not found"
}
$bar = $UIA::FromHandle([B]::FindWindowW($null, 'Veyon Student Toolbar'))
Say (Press $bar 'Internet'); Start-Sleep 2
Say (Press $UIA::RootElement 'example.com')
1..32 | ForEach-Object { Start-Sleep 1; $s = [B]::List(); if ($s -ne $last) { Say "website ${_} s: $s"; $last = $s } }
Get-Process msedge, chrome -ErrorAction SilentlyContinue | Stop-Process -Force
New-Item free -ItemType File | Out-Null; Start-Sleep 4
New-Item exam -ItemType File | Out-Null; $last = ''
1..15 | ForEach-Object { Start-Sleep 1; $s = [B]::List(); if ($s -ne $last) { Say "exam ${_} s: $s"; $last = $s } }
New-Item end -ItemType File | Out-Null; Start-Sleep 8
New-Item quit -ItemType File | Out-Null
Get-Content app.log | ForEach-Object { Say $_ }
Publish 'Toolbar websites and exam'
