# Gets the newest Eidolon code, builds it and opens it. Your own maps and Content folder are left alone.
# Run it from PowerShell on Windows with:
#   irm https://raw.githubusercontent.com/Vizboom/eidolon/main/unreal/update.ps1 | iex
function Update-Eidolon {
	$ErrorActionPreference = 'Stop'
	$ProgressPreference = 'SilentlyContinue'
	$say = { param($text, $colour) Write-Host ''; Write-Host $text -ForegroundColor $colour }

	if (Get-Process -Name 'UE4Editor*' -ErrorAction SilentlyContinue) {
		& $say 'Unreal is still open. Save your work, close Unreal, then run this again. Nothing was changed.' 'Yellow'
		return
	}

	# The engine: the usual places first, then wherever the Epic launcher says it is.
	$places = @("$HOME\Epic Games\UE_4.27", "$env:ProgramFiles\Epic Games\UE_4.27")
	$list = "$env:ProgramData\Epic\UnrealEngineLauncher\LauncherInstalled.dat"
	if (Test-Path $list) { $places += (Get-Content $list -Raw | ConvertFrom-Json).InstallationList | Where-Object { $_.AppName -eq 'UE_4.27' } | ForEach-Object { $_.InstallLocation } }
	$build = $places | ForEach-Object { "$_\Engine\Build\BatchFiles\Build.bat" } | Where-Object { Test-Path $_ } | Select-Object -First 1
	if (-not $build) { & $say 'Unreal Engine 4.27 was not found. Nothing was changed.' 'Red'; return }

	# The project: if there are several copies, the one played most recently.
	$copies = @(Get-ChildItem "$HOME\Documents" -Recurse -Filter 'Eidolon.uproject' -ErrorAction SilentlyContinue | Sort-Object -Descending {
		$log = Join-Path $_.DirectoryName 'Saved\Logs\Eidolon.log'
		if (Test-Path $log) { (Get-Item $log).LastWriteTime } else { [datetime]::MinValue }
	})
	if ($copies.Count -eq 0) { & $say 'Eidolon.uproject was not found in your Documents folder. Nothing was changed.' 'Red'; return }
	$project = $copies[0].FullName
	$folder = $copies[0].DirectoryName
	& $say "Updating $project" 'Cyan'
	if ($copies.Count -gt 1) { Write-Host 'Other copies, left alone:'; $copies | Select-Object -Skip 1 | ForEach-Object { Write-Host "  $($_.FullName)" } }

	$temp = Join-Path ([IO.Path]::GetTempPath()) 'eidolon-update'
	if (Test-Path $temp) { Remove-Item $temp -Recurse -Force }
	New-Item $temp -ItemType Directory | Out-Null
	[Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
	Invoke-WebRequest 'https://github.com/Vizboom/eidolon/archive/refs/heads/main.zip' -OutFile "$temp\eidolon.zip" -UseBasicParsing
	Expand-Archive "$temp\eidolon.zip" $temp
	Copy-Item "$temp\eidolon-main\unreal\*" $folder -Recurse -Force

	& $say 'Building. This can take a few minutes.' 'Cyan'
	$log = "$HOME\Documents\eidolon-build-log.txt"
	$ErrorActionPreference = 'Continue'
	& $build EidolonEditor Win64 Development "-Project=$project" -WaitMutex | Tee-Object $log
	if ($LASTEXITCODE -ne 0) {
		$lines = @(Select-String -Path $log -Pattern 'error' | Select-Object -First 30 | ForEach-Object { $_.Line }) + @(Get-Content $log -Tail 8)
		$lines | Set-Clipboard
		& $say 'THE BUILD FAILED. The errors have been copied: click in the chat with Claude and press Ctrl+V.' 'Red'
		return
	}
	& $say 'UPDATED. Opening Eidolon now; press Play when it is ready.' 'Green'
	Invoke-Item $project
}
Update-Eidolon
