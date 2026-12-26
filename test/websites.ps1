# restricted websites must not close the browser of the student
function Edge { @(Get-Process msedge -ErrorAction SilentlyContinue | Where-Object MainWindowTitle) | Select-Object -First 1 }
function Title { "$((Edge).MainWindowTitle)" }
function OpenPage($url) { Start-Process "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe" -ArgumentList '--no-first-run', $url }
function Websites($feature, $sites) { & $cli feature start student-pc $feature (ConvertTo-Json -Compress @{ websites = @($sites) }) | Out-Host }
function CloseEdge { Get-Process msedge -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep 3 }
# the button in the bar of the remote control window
function ChatButton {
  $type = New-Object System.Windows.Automation.PropertyCondition ($AE::NameProperty), 'Chat'
  foreach ($w in $AE::RootElement.FindAll([System.Windows.Automation.TreeScope]::Children, [System.Windows.Automation.Condition]::TrueCondition)) {
    if ($w.Current.ProcessId -ne $m.Id -or $w.Current.Name -eq 'Veyon Master') { continue }
    foreach ($e in $w.FindAll([System.Windows.Automation.TreeScope]::Descendants, $type)) {
      try { $e.GetCurrentPattern([System.Windows.Automation.InvokePattern]::Pattern).Invoke(); Say "     chat button of '$($w.Current.Name)'"; return } catch { Say "chat button: $_" }
    }
  }
  Say 'FAIL no chat button'
}
# profiles of exams, Veyon Server uses the folder of the system
function ExamProfiles { Get-ChildItem $env:TEMP, "$env:SystemRoot\Temp", "$env:SystemRoot\SystemTemp" -Directory -ErrorAction SilentlyContinue | Where-Object { Test-Path "$($_.FullName)\Default" } | ForEach-Object FullName }

CloseEdge
OpenPage 'https://example.com'
Check 'website opens' (WaitFor 30 { (Title) -match 'Example Domain' }) (Title)
$id = (Edge).Id
$sw = [System.Diagnostics.Stopwatch]::StartNew()
Websites 'ApprovedWebsitesOnly' 'wikipedia.org'
Check 'page which is not approved is blocked' (WaitFor 45 { (Title) -match '^(www\.)?example\.com|^Approved websites' }) "after $([int]$sw.Elapsed.TotalSeconds) s: $(Title)"
Check 'list of approved websites' (WaitFor 20 { (Title) -match '^Approved websites' }) (Title)
Start-Sleep 3; Shot 'approved-list'
Check 'browser has not been closed' ((Edge).Id -eq $id)
OpenPage 'https://www.wikipedia.org'
Check 'approved website opens' (WaitFor 20 { (Title) -match '^Wikipedia' }) (Title)
Start-Sleep 10
Check 'approved website stays' ((Title) -match '^Wikipedia') (Title)
OpenPage 'https://example.org'
Start-Sleep 2; Shot 'not-approved'
Check 'other website shows the list' (WaitFor 25 { (Title) -match '^Approved websites' }) (Title)
CloseEdge
Start-Sleep 8
Check 'browser is not opened by itself' (!(Edge)) (Title)
OpenPage 'about:blank'
Check 'list in a new browser' (WaitFor 25 { (Title) -match '^Approved websites' }) (Title)
OpenPage 'https://www.wikipedia.org'
Start-Sleep 5
[W]::SetForegroundWindow((Edge).MainWindowHandle) | Out-Null; Start-Sleep 1
$sw = [System.Diagnostics.Stopwatch]::StartNew()
Keys '^t'
Check 'list in a new tab' (WaitFor 12 { (Title) -match '^Approved websites' }) "after $([int]$sw.Elapsed.TotalSeconds) s: $(Title)"
Start-Sleep 1; Shot 'new-tab'

$id = (Edge).Id
Websites 'BlockRestrictedWebsites' 'wikipedia.org'
Start-Sleep 12
OpenPage 'https://www.wikipedia.org'
Check 'listed website is blocked' (WaitFor 20 { (Title) -match '^(www\.)?wikipedia\.org' }) (Title)
Shot 'listed-blocked'
OpenPage 'https://example.com'
Check 'website which is not listed opens' (WaitFor 20 { (Title) -match 'Example Domain' }) (Title)
Websites 'AllWebsites' @()
Start-Sleep 12
OpenPage 'https://www.wikipedia.org'
Check 'all websites work again' (WaitFor 20 { (Title) -match '^Wikipedia' }) (Title)
Check 'browser has not been closed at all' ((Edge).Id -eq $id)
CloseEdge
# tabs and private windows with approved websites
function Tabs { if (!(Edge)) { return 0 }; $w = $AE::FromHandle((Edge).MainWindowHandle); @($w.FindAll([System.Windows.Automation.TreeScope]::Descendants, (New-Object System.Windows.Automation.PropertyCondition ($AE::ControlTypeProperty), ([System.Windows.Automation.ControlType]::TabItem)))).Count }
function EdgeWindows { [W]::Order((Edge).Id) -join ' || ' }
Websites 'ApprovedWebsitesOnly' 'wikipedia.org'; Start-Sleep 12
Start-Process "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe" -ArgumentList '--no-first-run'
Check 'list instead of the start page' (WaitFor 25 { (Title) -match '^Approved websites' }) (Title)
Start-Sleep 5; Shot 'start-page'
Check 'only one tab' ((Tabs) -eq 1) "$(Tabs) tabs: $(EdgeWindows)"
CloseEdge
Start-Process "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe" -ArgumentList '--no-first-run', '--inprivate'
Check 'list in a private window' (WaitFor 25 { (Title) -match '^Approved websites' }) (Title)
Start-Sleep 5; Shot 'private'
Check 'no other window next to the private one' ((Title) -match 'InPrivate' -and (Tabs) -eq 1) "$(Tabs) tabs: $(EdgeWindows)"
Websites 'AllWebsites' @(); CloseEdge; Start-Sleep 8
# everything is blocked
& $cli feature start student-pc BlockInternet | Out-Host
Start-Sleep 5
Start-Process "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe" -ArgumentList '--no-first-run'
Check 'page with the lock' (WaitFor 25 { (Title) -match 'Internet' }) (Title)
[W]::SetForegroundWindow((Edge).MainWindowHandle) | Out-Null; Start-Sleep 1; Keys '^t'
Start-Sleep 1
Check 'page with the lock in a new tab' (WaitFor 12 { (Title) -match 'Internet' }) (Title)
OpenPage 'https://example.com'; Start-Sleep 3
Check 'page with the lock instead of a website' (WaitFor 25 { (Title) -match 'Internet' }) (Title); Shot 'internet-blocked'
& $cli feature start student-pc AllowInternet | Out-Host
CloseEdge
Publish '5e Websites'
