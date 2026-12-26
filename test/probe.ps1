# which ways make a running browser read its policies again
Add-Type @'
using System; using System.Runtime.InteropServices;
public class P {
 [DllImport("userenv.dll",SetLastError=true)] public static extern bool RefreshPolicyEx(bool m,uint o);
 [DllImport("userenv.dll",SetLastError=true)] public static extern bool RegisterGPNotification(IntPtr e,bool m);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)] public static extern IntPtr SendMessageTimeout(IntPtr h,uint m,IntPtr w,string l,uint f,uint t,out IntPtr r);
}
'@
$key = 'HKLM:\SOFTWARE\Policies\Microsoft\Edge'
$edge = "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe"
function Title { "$((Get-Process msedge -ErrorAction SilentlyContinue | Where-Object MainWindowTitle | Select-Object -First 1).MainWindowTitle)" }
function SetList($name, $values) { Remove-Item "$key\$name" -Recurse -ErrorAction SilentlyContinue; New-Item "$key\$name" -Force | Out-Null; $i = 0; foreach ($v in $values) { $i++; New-ItemProperty "$key\$name" -Name "$i" -Value $v | Out-Null } }
function See($url) { Start-Process $edge -ArgumentList '--no-first-run', $url; Start-Sleep 4; Title }
$event = New-Object System.Threading.EventWaitHandle $false, 'AutoReset'
Say "register: $([P]::RegisterGPNotification($event.SafeWaitHandle.DangerousGetHandle(), $true))"
New-Item -ItemType Directory -Force C:\ProgramData\VeyonPages | Out-Null
'<title>Local list</title>list' | Set-Content C:\ProgramData\VeyonPages\a.html
Say "start: $(See 'https://example.com')"
$methods = [ordered]@{
  'RefreshPolicyEx 1' = { [P]::RefreshPolicyEx($true, 1) }
  'RefreshPolicyEx 2' = { [P]::RefreshPolicyEx($true, 1) }
  'RefreshPolicyEx 3' = { [P]::RefreshPolicyEx($true, 1) }
  'RefreshPolicyEx normal' = { [P]::RefreshPolicyEx($true, 0) }
  'gpupdate force' = { gpupdate /target:computer /force | Out-String }
  'gpupdate' = { gpupdate /target:computer | Out-String }
  'setting change' = { $r = [IntPtr]::Zero; [P]::SendMessageTimeout([IntPtr]0xffff, 0x1A, [IntPtr]1, 'Policy', 2, 3000, [ref]$r) }
  'named event' = { $e = [System.Threading.EventWaitHandle]::OpenExisting('Global\userenv: Machine Group Policy has been applied'); $e.Set(); Start-Sleep -Milliseconds 300; $e.Reset() }
  'RefreshPolicyEx 4' = { [P]::RefreshPolicyEx($true, 1) }
}
$block = $true
foreach ($name in $methods.Keys) {
  if ($block) { SetList 'URLBlocklist' @('*'); SetList 'URLAllowlist' @('wikipedia.org', 'edge://newtab', 'file:///C:/ProgramData/VeyonPages/') } else { SetList 'URLBlocklist' @('wikipedia.org'); SetList 'URLAllowlist' @() }
  $event.Reset() | Out-Null
  $sw = [System.Diagnostics.Stopwatch]::StartNew()
  try { $result = "$(& $methods[$name])" -replace '\s+', ' ' } catch { $result = "$_" }
  $signaled = $event.WaitOne(20000); $at = [math]::Round($sw.Elapsed.TotalSeconds, 1)
  Start-Sleep 3
  $t = See 'https://example.com'
  $isBlocked = $t -match '^example\.com'
  Check $name ($isBlocked -eq $block) "result: $result, notification: $signaled after $at s, expected blocked: $block, title: $t"
  if ($isBlocked -and $block) { Say "     local page: $(See 'file:///C:/ProgramData/VeyonPages/a.html')" }
  $block = !$block
}
Get-WinEvent -FilterHashtable @{LogName = 'Microsoft-Windows-GroupPolicy/Operational'; StartTime = $start} -ErrorAction SilentlyContinue | Sort-Object TimeCreated | ForEach-Object { Write-Host "[GP] $($_.TimeCreated.ToString('HH:mm:ss')) $($_.Id) $(($_.Message -split "`n")[0])" }
Publish 'Probe'
