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
Publish '5e Websites'
