# an update which is sent by the teacher must not install Veyon Master
Get-Process veyon-master, veyon-server -ErrorAction SilentlyContinue | Stop-Process -Force
$folder = "$env:ProgramFiles\VeyonUpdate"
New-Item -ItemType Directory -Force $folder | Out-Null
Copy-Item $setup.FullName "$folder\update.exe"
$links = "$env:PUBLIC\Desktop\Veyon Master.lnk", "$env:ProgramData\Microsoft\Windows\Start Menu\Programs\Veyon\Veyon Master.lnk"
Say "before: master $(Test-Path "$dir\veyon-master.exe"), shortcuts $(@($links | Where-Object { Test-Path $_ }).Count)"
$p = Start-Process "$folder\update.exe" -ArgumentList '/S' -WorkingDirectory $folder -PassThru
Check 'update of a student' ($p.WaitForExit(180000))
Check 'students do not get Veyon Master' (!(Test-Path "$dir\veyon-master.exe"))
Check 'shortcuts of Veyon Master removed' (@($links | Where-Object { Test-Path $_ }).Count -eq 0)
Check 'service of the student runs' (WaitFor 40 { (Get-Service VeyonService -ErrorAction SilentlyContinue).Status -eq 'Running' })
Publish '9 Students'
