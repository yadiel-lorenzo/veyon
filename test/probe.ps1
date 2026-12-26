# website rules only
$ast = [System.Management.Automation.Language.Parser]::ParseFile("$PSScriptRoot/windows-test.ps1", [ref]$null, [ref]$null)
foreach ($f in $ast.FindAll({ $args[0] -is [System.Management.Automation.Language.FunctionDefinitionAst] }, $false)) { . ([scriptblock]::Create($f.Extent.Text)) }
$AE = [System.Windows.Automation.AutomationElement]
$setup = Get-ChildItem installer\*.exe | Select-Object -First 1
Start-Process $setup.FullName -ArgumentList '/S' -Wait
$dir = "$env:ProgramFiles\Veyon"; $cli = "$dir\veyon-cli.exe"
Add-Content "$env:SystemRoot\System32\drivers\etc\hosts" "`r`n127.0.0.1 student-pc"
& $cli authkeys create teacher | Out-Null
& $cli config set Authentication/Method 1 | Out-Null
& $cli config set Logging/LogLevel 5 | Out-Null
& $cli service restart | Out-Null
Start-Sleep 6
function Edge { @(Get-Process msedge -ErrorAction SilentlyContinue | Where-Object MainWindowTitle) | Select-Object -First 1 }
function Title { "$((Edge).MainWindowTitle)" }
function OpenPage($url) { Start-Process "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe" -ArgumentList '--no-first-run', $url }
function Websites($feature, $sites) { & $cli feature start student-pc $feature (ConvertTo-Json -Compress @{ websites = @($sites) }) | Out-Host }
function State($name) {
  Say "--- $name"
  Say ((reg query 'HKLM\SOFTWARE\Policies\Microsoft\Edge' /s 2>&1 | Where-Object { "$_".Trim() }) -join ' | ')
  Say ((reg query 'HKLM\SOFTWARE\Veyon Solutions\VeyonWebControl' 2>&1 | Where-Object { "$_".Trim() }) -join ' | ')
  Say ((Get-Content "$env:SystemRoot\System32\GroupPolicy\gpt.ini" -ErrorAction SilentlyContinue) -join ' | ')
  Say ((reg query 'HKLM\SOFTWARE\Policies\Veyon' 2>&1 | Where-Object { "$_".Trim() }) -join ' | ')
  Say "title: $(Title)"
}
OpenPage 'https://example.com'; Start-Sleep 10
Websites 'ApprovedWebsitesOnly' 'wikipedia.org'; Start-Sleep 2; State 'approved 2 s'; Start-Sleep 18; State 'approved 20 s'
Websites 'BlockRestrictedWebsites' 'wikipedia.org'; Start-Sleep 2; State 'listed 2 s'; Start-Sleep 28; State 'listed 30 s'
OpenPage 'https://example.com'; Start-Sleep 6; State 'example.com'
OpenPage 'https://www.wikipedia.org'; Start-Sleep 6; State 'wikipedia.org'
OpenPage 'edge://policy'; Start-Sleep 5; Shot 'policy'
Get-ChildItem "$env:SystemRoot\Temp", "$env:SystemRoot\SystemTemp", $env:TEMP -Filter 'Veyon*.log' -ErrorAction SilentlyContinue | ForEach-Object { Say "== $($_.FullName)"; Get-Content $_.FullName | Where-Object { $_ -match 'polic|website|WebControl|browser|WARN|CRIT' } | Select-Object -Last 25 | ForEach-Object { Say $_ } }
Get-WinEvent -FilterHashtable @{LogName = 'Microsoft-Windows-GroupPolicy/Operational'; StartTime = (Get-Date).AddMinutes(-3) } -ErrorAction SilentlyContinue | Where-Object { $_.Id -in 4001, 4004, 4006, 5016, 5312, 5313, 7001, 7016, 8001, 8004, 8006 } | Sort-Object TimeCreated | ForEach-Object { Say "$($_.TimeCreated.ToString('HH:mm:ss')) $($_.Id) $(($_.Message -split "`n")[0..1] -join ' ')" }
