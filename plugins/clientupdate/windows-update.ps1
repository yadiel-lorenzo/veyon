# Looks for updates of Windows with the Windows Update Agent and installs them if $install is true.
# Every line of the output is a letter for the state followed by its details.
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
function Report($text) { [Console]::Out.WriteLine($text); [Console]::Out.Flush() }
try {
  [Console]::OutputEncoding = New-Object System.Text.UTF8Encoding $false
  # they cannot be started if they have been disabled
  foreach ($name in 'wuauserv', 'BITS', 'CryptSvc', 'DoSvc', 'UsoSvc') {
    $service = Get-WmiObject Win32_Service -Filter "Name='$name'"
    if ($service -and $service.StartMode -eq 'Disabled') { $service.ChangeStartMode('Manual') | Out-Null }
  }
  Start-Service wuauserv
  Report 'S'
  $session = New-Object -ComObject Microsoft.Update.Session
  $session.ClientApplicationID = 'Veyon'
  $updates = @($session.CreateUpdateSearcher().Search('IsInstalled=0 and IsHidden=0 and BrowseOnly=0').Updates | Where-Object { !$_.InstallationBehavior.CanRequestUserInput })
  $count = $updates.Count
  $restart = (New-Object -ComObject Microsoft.Update.SystemInfo).RebootRequired
  if (!$install -or !$count) {
    if ($count) { Report "F$count" } elseif ($restart) { Report 'R' } else { Report 'U' }
    exit
  }
  $failed = 0; $code = 0
  for ($i = 0; $i -lt $count; $i++) {
    $update = $updates[$i]
    try {
      if (!$update.EulaAccepted) { $update.AcceptEula() }
      $collection = New-Object -ComObject Microsoft.Update.UpdateColl
      $collection.Add($update) | Out-Null
      if (!$update.IsDownloaded) {
        Report "D$($i + 1)/$count"
        $downloader = $session.CreateUpdateDownloader()
        $downloader.Updates = $collection
        $downloader.Download() | Out-Null
      }
      Report "I$($i + 1)/$count"
      $installer = $session.CreateUpdateInstaller()
      $installer.Updates = $collection
      $result = $installer.Install()
      if ($result.RebootRequired) { $restart = $true }
      # 2: succeeded, 3: succeeded with errors
      if ($result.ResultCode -ne 2 -and $result.ResultCode -ne 3) { $failed++; $code = $result.GetUpdateResult(0).HResult }
    } catch {
      $failed++; $code = $_.Exception.GetBaseException().HResult
    }
  }
  if ($failed) { Report ('E{0} of {1} could not be installed (0x{2:X8})' -f $failed, $count, $code) } elseif ($restart) { Report 'R' } else { Report 'U' }
} catch {
  $exception = $_.Exception.GetBaseException()
  Report ('E{0} (0x{1:X8})' -f ($exception.Message -replace '\s+', ' ').Trim(), $exception.HResult)
}
