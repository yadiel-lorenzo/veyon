# website rules in a browser which has just been opened
$ast = [System.Management.Automation.Language.Parser]::ParseFile("$PSScriptRoot/windows-test.ps1", [ref]$null, [ref]$null)
foreach ($f in $ast.FindAll({ $args[0] -is [System.Management.Automation.Language.FunctionDefinitionAst] }, $false)) { . ([scriptblock]::Create($f.Extent.Text)) }
$AE = [System.Windows.Automation.AutomationElement]
$setup = Get-ChildItem installer\*.exe | Select-Object -First 1
Start-Process $setup.FullName -ArgumentList '/S' -Wait
$dir = "$env:ProgramFiles\Veyon"; $cli = "$dir\veyon-cli.exe"
Add-Content "$env:SystemRoot\System32\drivers\etc\hosts" "`r`n127.0.0.1 student-pc"
& $cli authkeys create teacher | Out-Null
& $cli config set Authentication/Method 1 | Out-Null
& $cli service restart | Out-Null
Start-Sleep 6
function Edge { @(Get-Process msedge -ErrorAction SilentlyContinue | Where-Object MainWindowTitle) | Select-Object -First 1 }
function Title { "$((Edge).MainWindowTitle)" }
function OpenPage($url) { Start-Process "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe" -ArgumentList '--no-first-run', $url }
function Websites($feature, $sites) { & $cli feature start student-pc $feature (ConvertTo-Json -Compress @{ websites = @($sites) }) | Out-Host }
$script:n = 0
function Look($name) { $script:n++; OpenPage "https://example.com/?$script:n"; Start-Sleep 3; Say "$([int]$sw.Elapsed.TotalSeconds) s $name : $(Title)" }
function NewEdge { Get-Process msedge -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep 3; OpenPage 'about:blank'; WaitFor 20 { [bool](Edge) } | Out-Null; $script:sw = [System.Diagnostics.Stopwatch]::StartNew() }
OpenPage 'https://example.com'; Start-Sleep 10
Websites 'ApprovedWebsitesOnly' 'wikipedia.org'; Start-Sleep 12
foreach ($wait in 1, 5, 15, 30) {
  Websites 'ApprovedWebsitesOnly' 'wikipedia.org'; Start-Sleep 10
  NewEdge
  Say "=== rules change $wait s after the start"
  Start-Sleep $wait
  Websites 'BlockRestrictedWebsites' 'wikipedia.org'
  Start-Sleep 6; Look 'after the first signal'
  Start-Sleep 7; Look 'after the second signal'
  Websites 'BlockRestrictedWebsites' 'wikipedia.org'
  Start-Sleep 7; Look 'sent again'
  Start-Sleep 10; Look 'and again'
  Websites 'BlockRestrictedWebsites' 'wikipedia.org'
  Start-Sleep 7; Look 'third time'
}
Shot 'end'
