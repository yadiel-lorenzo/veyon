# Which way of refreshing policies is noticed by a browser which is already running?
Add-Type @'
using System; using System.Runtime.InteropServices;
public class P {
 [DllImport("userenv.dll", SetLastError=true)] public static extern bool RefreshPolicyEx(bool machine, uint opt);
 [DllImport("kernel32.dll", SetLastError=true, CharSet=CharSet.Unicode)] public static extern IntPtr OpenEvent(uint a, bool i, string n);
 [DllImport("kernel32.dll", SetLastError=true)] public static extern bool SetEvent(IntPtr h);
 [DllImport("kernel32.dll", SetLastError=true)] public static extern bool PulseEvent(IntPtr h);
}
'@
function Say($t) { Write-Host "[TEST] $t" }
New-Item -ItemType Directory -Force results | Out-Null; 'x' | Set-Content results\x.txt
$edge = "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe"
$k = 'HKLM:\SOFTWARE\Policies\Microsoft\Edge'
function Block { New-Item -Force "$k\URLBlocklist" | Out-Null; Set-ItemProperty "$k\URLBlocklist" 1 '*'; New-Item -Force "$k\URLAllowlist" | Out-Null; Set-ItemProperty "$k\URLAllowlist" 1 'microsoft.com' }
function Unblock { Remove-Item "$k\URLBlocklist", "$k\URLAllowlist" -Recurse -Force -ErrorAction SilentlyContinue }
function Start-Edge { $script:p = Start-Process $edge -PassThru -ArgumentList '--no-first-run', '--remote-debugging-port=9333', '--remote-allow-origins=*', "--user-data-dir=$env:TEMP\edge$(Get-Random)", 'https://example.com'; Start-Sleep 8 }
function Blocked {
  try {
    $t = Invoke-RestMethod -Method Put "http://127.0.0.1:9333/json/new?https://example.org/?$(Get-Random)"
    Start-Sleep 2
    $ws = New-Object System.Net.WebSockets.ClientWebSocket
    $ws.ConnectAsync($t.webSocketDebuggerUrl, [Threading.CancellationToken]::None).Wait()
    $b = [Text.Encoding]::UTF8.GetBytes('{"id":1,"method":"Runtime.evaluate","params":{"expression":"document.body.innerText"}}')
    $ws.SendAsync([ArraySegment[byte]]$b, 'Text', $true, [Threading.CancellationToken]::None).Wait()
    $r = New-Object byte[] 65536
    $x = $ws.ReceiveAsync([ArraySegment[byte]]$r, [Threading.CancellationToken]::None); $x.Wait()
    $s = [Text.Encoding]::UTF8.GetString($r, 0, $x.Result.Count)
    if ($s -match 'blocked|ERR_BLOCKED') { 'BLOCKED' } elseif ($s -match 'documentation examples') { 'open' } else { $s.Substring(0, [Math]::Min(200, $s.Length)) }
  } catch { "error $_" }
}
function WaitBlocked($seconds) { $sw = [Diagnostics.Stopwatch]::StartNew(); do { $r = Blocked; if ($r -ne 'open') { return "$r after $([int]$sw.Elapsed.TotalSeconds) s" }; Start-Sleep 2 } while ($sw.Elapsed.TotalSeconds -lt $seconds); "still $r after $seconds s" }
function Stop-Edge { Stop-Process -Name msedge -Force -ErrorAction SilentlyContinue; Unblock; Start-Sleep 3 }

Block; Start-Edge; Say "policy set before the start: $(WaitBlocked 5)"; Stop-Edge
Start-Edge; Say "no policy: $(Blocked)"; Block; Say "registry only: $(WaitBlocked 15)"; Stop-Edge
Start-Edge; Block; Say "RefreshPolicyEx force: $([P]::RefreshPolicyEx($true, 1)) $([Runtime.InteropServices.Marshal]::GetLastWin32Error()); $(WaitBlocked 40)"; Stop-Edge
Start-Edge; Block; Say "RefreshPolicyEx: $([P]::RefreshPolicyEx($true, 0)); $(WaitBlocked 40)"; Stop-Edge
Start-Edge; Block; $o = gpupdate /target:computer /force; Say "gpupdate: $(WaitBlocked 30)"; Stop-Edge
foreach ($n in 'Global\userenv: Machine Group Policy has been applied', 'userenv: Machine Group Policy has been applied') {
  $h = [P]::OpenEvent(2, $false, $n)
  Say "event '$n': $h $([Runtime.InteropServices.Marshal]::GetLastWin32Error())"
  if ($h -ne [IntPtr]::Zero) {
    Start-Edge; Block; Say "PulseEvent $([P]::PulseEvent($h)): $(WaitBlocked 15)"
    if ((Blocked) -eq 'open') { Say "SetEvent $([P]::SetEvent($h)): $(WaitBlocked 15)" }
    Unblock; [P]::PulseEvent($h) | Out-Null; Start-Sleep 3; Say "unblocked again: $(Blocked)"
    Stop-Edge
  }
}
Say 'done'
