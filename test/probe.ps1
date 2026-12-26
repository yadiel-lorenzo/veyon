# a changed value in the local policies makes a running browser read its policies again
Add-Type @'
using System; using System.Runtime.InteropServices;
public class P {
 [DllImport("userenv.dll",SetLastError=true)] public static extern bool RefreshPolicyEx(bool m,uint o);
 [DllImport("userenv.dll",SetLastError=true)] public static extern bool RegisterGPNotification(IntPtr e,bool m);
}
'@
$key = 'HKLM:\SOFTWARE\Policies\Microsoft\Edge'
$edge = "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe"
$folder = "$env:SystemRoot\System32\GroupPolicy"
function Title { "$((Get-Process msedge -ErrorAction SilentlyContinue | Where-Object MainWindowTitle | Select-Object -First 1).MainWindowTitle)" }
function SetList($name, $values) { Remove-Item "$key\$name" -Recurse -ErrorAction SilentlyContinue; New-Item "$key\$name" -Force | Out-Null; $i = 0; foreach ($v in $values) { $i++; New-ItemProperty "$key\$name" -Name "$i" -Value $v | Out-Null } }
function See($url) { Start-Process $edge -ArgumentList '--no-first-run', $url; Start-Sleep 4; Title }
Say "existing: $((Get-ChildItem $folder -Recurse -Force -ErrorAction SilentlyContinue).FullName -join ', ')"
foreach ($f in 'gpapi.dll', 'gpsvc.dll') {
  $text = [System.Text.Encoding]::Unicode.GetString([System.IO.File]::ReadAllBytes("$env:SystemRoot\System32\$f"))
  Say "$f names: $(([regex]::Matches($text, '[\x20-\x7e]{8,}') | ForEach-Object Value | Where-Object { $_ -match 'Global\\|has been applied|policy.*event' } | Select-Object -Unique) -join ' | ')"
}
$counter = 0
function Notify {
  $script:counter++
  New-Item -ItemType Directory -Force "$folder\Machine" | Out-Null
  $u = [System.Text.Encoding]::Unicode
  $entry = $u.GetBytes('[') + $u.GetBytes("Software\Policies\Veyon`0;Refresh`0;") + [BitConverter]::GetBytes([uint32]4) + $u.GetBytes(';') + [BitConverter]::GetBytes([uint32]4) + $u.GetBytes(';') + [BitConverter]::GetBytes([uint32]$script:counter) + $u.GetBytes(']')
  [System.IO.File]::WriteAllBytes("$folder\Machine\Registry.pol", [byte[]]([System.Text.Encoding]::ASCII.GetBytes('PReg') + [BitConverter]::GetBytes([uint32]1) + $entry))
  "[General]`r`ngPCMachineExtensionNames=[{35378EAC-683F-11D2-A89A-00C04FBBCFA2}{D02B1F72-3407-48AE-BA88-E8213C6761F1}]`r`nVersion=$script:counter`r`n" | Set-Content "$folder\gpt.ini" -Encoding ascii -NoNewline
  [P]::RefreshPolicyEx($true, $(if ($script:counter % 2) { 0 } else { 1 }))
}
$event = New-Object System.Threading.EventWaitHandle $false, 'AutoReset'
[P]::RegisterGPNotification($event.SafeWaitHandle.DangerousGetHandle(), $true) | Out-Null
Say "start: $(See 'https://example.com')"
Start-Sleep 25
$block = $true
foreach ($n in 1..6) {
  if ($block) { SetList 'URLBlocklist' @('*'); SetList 'URLAllowlist' @('wikipedia.org', 'edge://newtab', 'file:///C:/ProgramData/VeyonPages/') } else { SetList 'URLBlocklist' @('wikipedia.org'); SetList 'URLAllowlist' @() }
  $event.Reset() | Out-Null
  $sw = [System.Diagnostics.Stopwatch]::StartNew()
  $result = Notify
  $signaled = $event.WaitOne(15000); $at = [math]::Round($sw.Elapsed.TotalSeconds, 1)
  $seen = 0; $isBlocked = !$block
  while ($sw.Elapsed.TotalSeconds -lt 35 -and $isBlocked -ne $block) { $t = See 'https://example.com'; $isBlocked = $t -match '^example\.com' }
  Check "change $n" ($isBlocked -eq $block) "result: $result, notification: $signaled after $at s, page after $([int]$sw.Elapsed.TotalSeconds) s, expected blocked: $block, title: $t, value: $((Get-ItemProperty HKLM:\SOFTWARE\Policies\Veyon -ErrorAction SilentlyContinue).Refresh)"
  $block = !$block
}
Publish 'Probe'
