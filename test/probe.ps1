# logins with a Windows account must not delay the commands of others
$ast = [System.Management.Automation.Language.Parser]::ParseFile("$PSScriptRoot/windows-test.ps1", [ref]$null, [ref]$null)
foreach ($f in $ast.FindAll({ $args[0] -is [System.Management.Automation.Language.FunctionDefinitionAst] }, $false)) { . ([scriptblock]::Create($f.Extent.Text)) }
$setup = Get-ChildItem installer\*.exe | Select-Object -First 1
Say "installing $($setup.Name)"
Start-Process $setup.FullName -ArgumentList '/S' -Wait
$dir = "$env:ProgramFiles\Veyon"; $cli = "$dir\veyon-cli.exe"
& $cli config set Authentication/Method 0 | Out-Null
$password = 'Pw!' + [Guid]::NewGuid().ToString('N').Substring(0, 8)
net user profe $password /add 2>&1 | Out-Host
Say "account: $((Get-LocalUser profe -ErrorAction SilentlyContinue).Enabled)"
& $cli service restart | Out-Null
Start-Sleep 8
# the connection of the Android app is used
git -c core.autocrlf=false clone -q --depth 1 -b android-app https://github.com/yadiel-lorenzo/veyon app
Expand-Archive app\android-app.zip appsrc
$patch = "$env:ProgramFiles\Git\usr\bin\patch.exe"
Get-ChildItem app\teacher-app\*.patch | Sort-Object Name | ForEach-Object { & $patch -s --binary -d appsrc -p1 -i $_.FullName | Out-Host }
$java = "$pwd\appsrc\src\io\github\yadiellorenzo\veyonteacher"
New-Item -ItemType Directory -Force classes, results | Out-Null
& javac -nowarn -encoding UTF-8 -d classes (@('Client', 'Features', 'Gate', 'Key', 'Login', 'Screen', 'Timers', 'Wire' | ForEach-Object { "$java\$_.java" }) + "$PSScriptRoot\W.java") 2>&1 | Out-Host
$port = @(Get-NetTCPConnection -State Listen | Where-Object { $_.LocalPort -ge 11100 -and $_.LocalPort -lt 11200 -and (Get-Process -Id $_.OwningProcess).Name -eq 'veyon-server' } | Select-Object -ExpandProperty LocalPort -Unique | Sort-Object)[0]
& $cli service restart | Out-Null
Start-Sleep 12
$out = & java -cp classes io.github.yadiellorenzo.veyonteacher.W profe $password $port 2>&1 | Out-String
Write-Host $out
$out -split "`r?`n" | Where-Object { $_ -match 'LOGIN|OTHERS|other|Exception' } | ForEach-Object { Say $_ }
$sw = [System.Diagnostics.Stopwatch]::StartNew(); & $cli service stop | Out-Null; Say "service stopped in $($sw.ElapsedMilliseconds) ms"
Publish 'Logins'
