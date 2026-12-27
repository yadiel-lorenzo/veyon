# restricted websites must not close the browser of the student
function Edge { @(Get-Process msedge -ErrorAction SilentlyContinue | Where-Object MainWindowTitle) | Select-Object -First 1 }
function Title { "$((Edge).MainWindowTitle)" }
function OpenPage($url) { Start-Process "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe" -ArgumentList '--no-first-run', $url }
function Websites($feature, $sites) { & $cli feature start student-pc $feature (ConvertTo-Json -Compress @{ websites = @($sites) }) | Out-Host }
function CloseEdge { Get-Process msedge -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep 3 }

CloseEdge
OpenPage 'https://example.com'
Check 'website opens' (WaitFor 30 { (Title) -match 'Example Domain' }) (Title)
$id = (Edge).Id
$sw = [System.Diagnostics.Stopwatch]::StartNew()
Websites 'ApprovedWebsitesOnly' 'wikipedia.org'
Check 'list of approved websites' (WaitFor 60 { (Title) -match '^Approved websites' }) "after $([int]$sw.Elapsed.TotalSeconds) s: $(Title)"
Check 'browser has not been closed' ((Edge).Id -eq $id)
OpenPage 'https://www.wikipedia.org'
Check 'approved website opens' (WaitFor 20 { (Title) -match '^Wikipedia' }) (Title)

Websites 'BlockRestrictedWebsites' 'wikipedia.org'
Start-Sleep 45
OpenPage 'https://www.wikipedia.org'
Check 'listed website is blocked' (WaitFor 20 { (Title) -match '^(www\.)?wikipedia\.org' }) (Title)
Shot 'listed-blocked'
OpenPage 'https://example.com'
Check 'website which is not listed opens' (WaitFor 20 { (Title) -match 'Example Domain' }) (Title)
Websites 'AllWebsites' @()
Start-Sleep 45
OpenPage 'https://www.wikipedia.org'
Check 'all websites work again' (WaitFor 20 { (Title) -match '^Wikipedia' }) (Title)
Check 'browser has not been closed at all' ((Edge).Id -eq $id)
CloseEdge
# everything is blocked
& $cli feature start student-pc BlockInternet | Out-Host
Start-Sleep 5
Start-Process "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe" -ArgumentList '--no-first-run'
Check 'page with the lock' (WaitFor 25 { (Title) -match 'Internet' }) (Title)
OpenPage 'https://www.iana.org'; Start-Sleep 3
Check 'page with the lock instead of a website' (WaitFor 25 { (Title) -match 'Internet' }) (Title); Shot 'internet-blocked'
& $cli feature start student-pc AllowInternet | Out-Host
CloseEdge
Publish '2 Websites'
