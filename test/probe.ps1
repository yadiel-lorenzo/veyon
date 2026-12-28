# only one student toolbar with two teachers, websites which are chosen in it stay open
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
  [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint p);
  [DllImport("user32.dll")] static extern bool SystemParametersInfoW(int a, int b, ref R r, int c);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr FindWindowW(string c, string n);
  static string S(R r) { return r.L + "," + r.T + " - " + r.Rt + "," + r.Bt; }
  static string All(Func<string, string, bool> f) { string o = ""; EnumWindows((h, p) => { var c = new StringBuilder(200); var t = new StringBuilder(200); GetClassNameW(h, c, 200); GetWindowTextW(h, t, 200); if (IsWindowVisible(h) && f(c.ToString(), t.ToString())) { R r; GetWindowRect(h, out r); uint id; GetWindowThreadProcessId(h, out id); o += " {" + t + " " + S(r) + " process " + id + "}"; } return true; }, IntPtr.Zero); return o; }
  public static string Browsers() { return All((c, t) => c == "Chrome_WidgetWin_1" && t != ""); }
  public static string Bars() { R r = new R(); SystemParametersInfoW(0x30, 0, ref r, 0); return All((c, t) => t == "Veyon Student Toolbar") + " work area " + S(r); }
}
"@
$setup = Get-ChildItem installer\*.exe | Select-Object -First 1
Say "installing $($setup.Name)"
Start-Process $setup.FullName -ArgumentList '/S' -Wait
$cli = "$env:ProgramFiles\Veyon\veyon-cli.exe"
& $cli config set Authentication/Method 0 | Out-Null
$password = 'Pw!' + [Guid]::NewGuid().ToString('N').Substring(0, 8)
net user profe $password /add 2>&1 | Out-Host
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
Start-Sleep 12
Say "one teacher: $([B]::Bars())"
New-Item second -ItemType File | Out-Null
1..12 | ForEach-Object { Start-Sleep 1; $s = [B]::Bars(); if ($s -ne $last) { Say "two teachers ${_} s: $s"; $last = $s } }
$UIA = [System.Windows.Automation.AutomationElement]
$bar = $UIA::FromHandle([B]::FindWindowW($null, 'Veyon Student Toolbar'))
$parts = @($bar.FindAll([System.Windows.Automation.TreeScope]::Descendants, [System.Windows.Automation.Condition]::TrueCondition) | ForEach-Object { $_.Current })
Say "parts: $(($parts | ForEach-Object { "$($_.ControlType.ProgrammaticName -replace 'ControlType.') '$($_.Name)' $([int]$_.BoundingRectangle.X)+$([int]$_.BoundingRectangle.Width)" }) -join '; ')"
$button = $parts | Where-Object { $_.Name -match 'Internet|Approved' } | Select-Object -First 1
if ($button) { $r = $button.BoundingRectangle; [W]::Click([int]($r.X + $r.Width / 2), [int]($r.Y + $r.Height / 2)); Start-Sleep 2
  $item = $UIA::RootElement.FindAll([System.Windows.Automation.TreeScope]::Descendants, (New-Object System.Windows.Automation.PropertyCondition ($UIA::NameProperty), 'example.com')) | Select-Object -First 1
  if ($item) { $r = $item.Current.BoundingRectangle; Say "website at $([int]$r.X),$([int]$r.Y)"; [W]::Click([int]($r.X + 30), [int]($r.Y + $r.Height / 2)) } else { Say 'menu item not found, using the keyboard'; Keys '{DOWN}{DOWN}{ENTER}' }
  $last = ''; 1..30 | ForEach-Object { Start-Sleep 1; $s = [B]::Browsers(); if ($s -ne $last) { Say "website ${_} s: $s"; $last = $s } }
}
New-Item leave -ItemType File | Out-Null; Start-Sleep 4; Say "second teacher gone: $([B]::Bars())"
New-Item quit -ItemType File | Out-Null; Start-Sleep 26; Say "all gone: $([B]::Bars())"
Get-Content app.log | ForEach-Object { Say $_ }
Publish 'Toolbar with two teachers'
