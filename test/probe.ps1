# small pictures of the Android app, with both ways to copy the screen
$ast = [System.Management.Automation.Language.Parser]::ParseFile("$PSScriptRoot/windows-test.ps1", [ref]$null, [ref]$null)
foreach ($f in $ast.FindAll({ $args[0] -is [System.Management.Automation.Language.FunctionDefinitionAst] }, $false)) { . ([scriptblock]::Create($f.Extent.Text)) }
$setup = Get-ChildItem installer\*.exe | Select-Object -First 1
Say "installing $($setup.Name)"
Start-Process $setup.FullName -ArgumentList '/S' -Wait
$dir = "$env:ProgramFiles\Veyon"; $cli = "$dir\veyon-cli.exe"
& $cli authkeys create teacher | Out-Null
& $cli config set Authentication/Method 1 | Out-Null
& $cli service restart | Out-Null
Start-Sleep 8
$key = Get-ChildItem "$env:ProgramData\Veyon\keys\private\teacher" -Recurse -File | Select-Object -First 1
# the connection of the Android app is used to get the picture
git -c core.autocrlf=false clone -q --depth 1 -b android-app https://github.com/yadiel-lorenzo/veyon app
Expand-Archive app\android-app.zip appsrc
$patch = "$env:ProgramFiles\Git\usr\bin\patch.exe"
Get-ChildItem app\teacher-app\*.patch | Sort-Object Name | ForEach-Object { & $patch -s --binary -d appsrc -p1 -i $_.FullName | Out-Host }
$java = "$pwd\appsrc\src\io\github\yadiellorenzo\veyonteacher"
# write down what the PC sends
$client = [IO.File]::ReadAllText("$java\Client.java")
$line = 'int encoding = in.readInt();'
$client = $client.Replace($line, $line + ' if (rects++ < 60 || w * h > 200000) System.out.println("      " + (maximumWidth > 1000 ? "large" : "small") + " rect " + x + "," + y + " " + w + "x" + h + " encoding " + encoding);').Replace('final String address;', 'int rects; final String address;')
[IO.File]::WriteAllText("$java\Client.java", $client)
New-Item -ItemType Directory -Force classes | Out-Null
& javac -nowarn -encoding UTF-8 -d classes (@('Client', 'Features', 'Gate', 'Key', 'Login', 'Screen', 'Timers', 'Wire' | ForEach-Object { "$java\$_.java" }) + "$PSScriptRoot\Z.java") 2>&1 | Out-Host
$port = @(Get-NetTCPConnection -State Listen | Where-Object { $_.LocalPort -ge 11100 -and $_.LocalPort -lt 11200 -and (Get-Process -Id $_.OwningProcess).Name -eq 'veyon-server' } | Select-Object -ExpandProperty LocalPort -Unique | Sort-Object)[0]
New-Item -ItemType Directory -Force results | Out-Null
foreach ($engine in 1, 0) {
  & $cli config set UltraVNC/DeskDupEngine $engine | Out-Null
  & $cli service restart | Out-Null
  Start-Sleep 10
  $out = & java -cp classes io.github.yadiellorenzo.veyonteacher.Z $key.FullName $port "$pwd\results\small-$engine.png" 2>&1 | Out-String
  Write-Host $out
  Say "== DeskDupEngine $engine"
  $out -split "`r?`n" | Where-Object { $_ -match '^ {0,3}\d' } | ForEach-Object { Say $_ }
  $out -split "`r?`n" | Where-Object { $_ -match 'small rect' } | Select-Object -First 14 | ForEach-Object { Say $_ }
}
Publish 'Small pictures'
