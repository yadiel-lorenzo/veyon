# why the page of an exam jumps with every click: different ways to keep Edge below the student toolbar
if ($PSVersionTable.PSVersion.Major -gt 5) { powershell.exe -NoProfile -ExecutionPolicy Bypass -File $PSCommandPath; exit 0 }
$ast = [System.Management.Automation.Language.Parser]::ParseFile("$PSScriptRoot/windows-test.ps1", [ref]$null, [ref]$null)
foreach ($f in $ast.FindAll({ $args[0] -is [System.Management.Automation.Language.FunctionDefinitionAst] }, $false)) { . ([scriptblock]::Create($f.Extent.Text)) }
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type -ReferencedAssemblies System.Windows.Forms, System.Drawing @"
using System; using System.Text; using System.Collections.Generic; using System.Runtime.InteropServices; using System.Windows.Forms;
public class E {
  public struct R { public int l, t, r, b; public override string ToString() { return l + "," + t + "-" + r + "," + b; } } delegate bool W(IntPtr h, IntPtr p);
  [DllImport("user32.dll")] static extern bool EnumWindows(W w, IntPtr p); [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr h, W w, IntPtr p); [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out R r); [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassNameW(IntPtr h, StringBuilder s, int n); [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetWindowTextW(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow(); [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr h); [DllImport("user32.dll")] static extern void mouse_event(uint f, int x, int y, uint d, IntPtr e); [DllImport("user32.dll")] static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll")] static extern bool SetWindowPos(IntPtr h, IntPtr a, int x, int y, int w, int g, uint f); [DllImport("user32.dll")] static extern IntPtr SetParent(IntPtr c, IntPtr p); [DllImport("user32.dll")] static extern IntPtr GetParent(IntPtr c);
  [DllImport("user32.dll", EntryPoint = "SetWindowLongPtrW", SetLastError = true)] static extern IntPtr SetLong(IntPtr h, int i, IntPtr v); [DllImport("user32.dll", EntryPoint = "GetWindowLongPtrW")] static extern IntPtr GetLong(IntPtr h, int i);
  static string Text(IntPtr h, bool c) { var s = new StringBuilder(99); if (c) GetClassNameW(h, s, 99); else GetWindowTextW(h, s, 99); return s.ToString(); }
  const int Bar = 31; static int SW { get { return Screen.PrimaryScreen.Bounds.Width; } } static int SH { get { return Screen.PrimaryScreen.Bounds.Height; } }
  static List<IntPtr> Edges() { var l = new List<IntPtr>(); EnumWindows((h, p) => { R r; if (IsWindowVisible(h) && Text(h, true).StartsWith("Chrome_WidgetWin_1") && GetWindowRect(h, out r) && r.r - r.l > 300) l.Add(h); return true; }, IntPtr.Zero); return l; }
  static IntPtr Content(IntPtr e) { IntPtr c = IntPtr.Zero; EnumChildWindows(e, (h, p) => { if (c == IntPtr.Zero && IsWindowVisible(h) && Text(h, true) == "Chrome_RenderWidgetHostHWND") c = h; return true; }, IntPtr.Zero); return c; }
  static void Below(IntPtr e, uint extra) { SetWindowPos(e, IntPtr.Zero, 0, Bar, SW, SH - Bar, 0x4 | 0x10 | extra); }
  static void Pump(int ms) { var w = System.Diagnostics.Stopwatch.StartNew(); while (w.ElapsedMilliseconds < ms) { Application.DoEvents(); System.Threading.Thread.Sleep(2); } }
  public static string Try(string way) {
    var o = new StringBuilder(way); var list = Edges(); if (list.Count == 0) return way + ": no Edge"; var e = list[0]; var bar = new Form { FormBorderStyle = FormBorderStyle.None, StartPosition = FormStartPosition.Manual, Left = 0, Top = 0, Width = SW, Height = Bar, TopMost = true, ShowInTaskbar = false, BackColor = System.Drawing.Color.Navy }; bar.Show(); Form host = null;
    o.Append(" style " + GetLong(e, -16).ToInt64().ToString("X") + " ex " + GetLong(e, -20).ToInt64().ToString("X"));
    SetForegroundWindow(e); Pump(500);
    if (way == "changing") Below(e, 0); if (way == "plain" || way == "fast") Below(e, 0x400);
    if (way == "owner") { SetLong(e, -8, bar.Handle); Below(e, 0x400); }
    if (way == "popup") { SetLong(e, -16, new IntPtr(GetLong(e, -16).ToInt64() | 0x80000000L)); SetLong(e, -8, bar.Handle); Below(e, 0x400); }
    if (way == "child") { host = new Form { FormBorderStyle = FormBorderStyle.None, StartPosition = FormStartPosition.Manual, Left = 0, Top = Bar, Width = SW, Height = SH - Bar }; host.Show(); SetParent(e, host.Handle); SetWindowPos(e, IntPtr.Zero, 0, 0, SW, SH - Bar, 0x4 | 0x400); }
    if (way == "app") { SetWindowPos(e, IntPtr.Zero, 0, Bar, SW, SH - Bar, 0x4); Pump(700); R c, r; GetWindowRect(Content(e), out c); GetWindowRect(e, out r); o.Append("\n window " + r + " content " + c); SetWindowPos(e, IntPtr.Zero, r.l - c.l, r.t - (c.t - Bar), r.r - r.l + SW - (c.r - c.l), r.b - r.t + (SH - Bar) - (c.b - c.t), 0x4); }
    Pump(700); var w = System.Diagnostics.Stopwatch.StartNew(); string old = ""; int n = 0; int[] ys = { 500, 500, 520, 10, 500, 540 }; int moves = 0;
    while (w.ElapsedMilliseconds < 5600) { Application.DoEvents();
      if (n < 6 && w.ElapsedMilliseconds > 700 * (n + 1)) { SetCursorPos(n == 3 ? 300 : SW - 60, ys[n]); mouse_event(2, 0, 0, 0, IntPtr.Zero); mouse_event(4, 0, 0, 0, IntPtr.Zero); o.Append("\n" + w.ElapsedMilliseconds + " CLICK " + ys[n]); n++; }
      R q, k; GetWindowRect(e, out q); GetWindowRect(Content(e), out k); var now = q + " content " + k.t + "-" + k.b + (GetForegroundWindow() == e ? "" : " active " + Text(GetForegroundWindow(), true)); if (now != old && moves++ < 14) { o.Append("\n" + w.ElapsedMilliseconds + " " + now); } old = now;
      if (way == "fast" && q.t != Bar) Below(e, 0x400); System.Threading.Thread.Sleep(1); }
    if (way == "child") { SendKeys.SendWait("{END}"); Pump(500); }
    o.Append("\n windows " + Edges().Count); using (var b = new System.Drawing.Bitmap(SW, SH)) { using (var g = System.Drawing.Graphics.FromImage(b)) g.CopyFromScreen(0, 0, 0, 0, b.Size); b.Save("results\\" + way + ".png"); }
    bar.Close(); if (host != null) host.Close(); return o.ToString(); }
}
"@
New-Item -ItemType Directory -Force results | Out-Null
$edge = "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe"
Say (Get-Item $edge).VersionInfo.ProductVersion
foreach ($way in 'changing', 'plain', 'fast', 'owner', 'popup', 'child', 'app') {
  $data = "$env:TEMP\e-$way"; $mode = if ($way -eq 'app') { @('--app=https://en.wikipedia.org/wiki/Moon') } else { @('--kiosk', 'https://en.wikipedia.org/wiki/Moon', '--edge-kiosk-type=fullscreen') }
  Start-Process $edge -ArgumentList ($mode + @('--no-first-run', "--user-data-dir=$data")); Start-Sleep 7
  try { [E]::Try($way) -split "`n" | ForEach-Object { Say $_ } } catch { Say "$way $_" }
  cmd /c "taskkill /F /IM msedge.exe >nul 2>&1"; Start-Sleep 1; Publish $way
}
