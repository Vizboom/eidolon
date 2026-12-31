# Gets the newest Eidolon code, builds it and opens it. Your own maps and Content folder are left alone.
# Run it from PowerShell on Windows with:
#   irm https://raw.githubusercontent.com/Vizboom/eidolon/main/update.ps1 | iex
# Moves a project that sits in a folder inside $Top up into $Top itself. Nothing is deleted except Unreal's own build cache:
# whatever is in the way goes into "Before tidy-up".
function Move-EidolonUp($From, $Top) {
	$From = (Get-Item $From).FullName
	if (-not (Test-Path $Top)) { return $From }
	$Top = (Get-Item $Top).FullName
	$slash = [IO.Path]::DirectorySeparatorChar
	if (-not $From.StartsWith($Top + $slash, [StringComparison]::OrdinalIgnoreCase)) { return $From }
	$aside = Join-Path $Top 'Before tidy-up'
	$outer = $From.Substring($Top.Length + 1).Split($slash)[0]
	if ($outer -eq 'Before tidy-up') { return $From }

	# This window may have been opened inside the folder, which would hold on to it.
	Set-Location $HOME
	[Environment]::CurrentDirectory = $HOME

	function Set-Aside($Path) {
		New-Item $aside -ItemType Directory -Force | Out-Null
		$name = Split-Path $Path -Leaf; $to = Join-Path $aside $name; $n = 2
		while (Test-Path $to) { $to = Join-Path $aside "$name ($n)"; $n++ }
		Move-Item $Path $to
	}
	Write-Host "Moving the project from $From to $Top"
	$cache = Join-Path $From 'Intermediate'
	if (Test-Path $cache) { Remove-Item $cache -Recurse -Force } # holds the old location; the build makes it again

	# The old download put the browser game loose in the top folder.
	foreach ($old in 'css', 'index.html', 'package.json', 'serve.mjs', 'src', 'test', 'vendor') { if (($old -ne $outer) -and (Test-Path "$Top\$old")) { Set-Aside "$Top\$old" } }

	# The play history and the project file go last, so that a move that is cut short can be found and finished.
	$last = 'Saved', 'Eidolon.uproject'
	$items = @(Get-ChildItem $From -Force | Where-Object { $last -notcontains $_.Name }) + @($last | ForEach-Object { Join-Path $From $_ } | Where-Object { Test-Path $_ } | ForEach-Object { Get-Item $_ -Force })
	foreach ($item in $items) {
		$to = Join-Path $Top $item.Name
		if ($item.Name -eq $outer) { continue } # shares its name with the folder being emptied
		if (Test-Path $to) { Set-Aside $to }
		Move-Item $item.FullName $to
	}
	# Put away what is left of the old folder, or remove it if nothing is.
	$rest = Join-Path $Top $outer
	try {
		if (Get-ChildItem $rest -Recurse -Force | Where-Object { -not $_.PSIsContainer } | Select-Object -First 1) { Set-Aside $rest } else { Remove-Item $rest -Recurse -Force }
	} catch { Write-Host "The empty folder $rest is still in use; you can delete it later." }
	return $Top
}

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
	$copies = @(Get-ChildItem "$HOME\Documents" -Recurse -Filter 'Eidolon.uproject' -ErrorAction SilentlyContinue | Where-Object { $_.FullName -notlike '*Before tidy-up*' } | Sort-Object -Descending {
		$log = Join-Path $_.DirectoryName 'Saved\Logs\Eidolon.log'
		if (Test-Path $log) { (Get-Item $log).LastWriteTime } else { [datetime]::MinValue }
	})
	if ($copies.Count -eq 0) { & $say 'Eidolon.uproject was not found in your Documents folder. Nothing was changed.' 'Red'; return }
	$folder = $copies[0].DirectoryName
	# The outermost folder called Eidolon is where the project belongs.
	$top = $folder
	for ($up = Get-Item $folder; $up -and $up.FullName -ne (Get-Item "$HOME\Documents").FullName; $up = $up.Parent) { if ($up.Name -eq 'Eidolon') { $top = $up.FullName } }
	try { $folder = Move-EidolonUp $folder $top }
	catch {
		& $say "Could not finish moving the project: $($_.Exception.Message)" 'Red'
		Write-Host 'Close Visual Studio, File Explorer and anything else using the Eidolon folder, then run this again. It will carry on from here.'
		return
	}
	$project = Join-Path $folder 'Eidolon.uproject'
	$copies = @($copies | Select-Object -Skip 1 | Where-Object { Test-Path $_.FullName })
	& $say "Updating $project" 'Cyan'
	if ($copies.Count -gt 0) { Write-Host 'Other copies, left alone:'; $copies | ForEach-Object { Write-Host "  $($_.FullName)" } }

	$temp = Join-Path ([IO.Path]::GetTempPath()) 'eidolon-update'
	if (Test-Path $temp) { Remove-Item $temp -Recurse -Force }
	New-Item $temp -ItemType Directory | Out-Null
	[Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
	Invoke-WebRequest 'https://github.com/Vizboom/eidolon/archive/refs/heads/main.zip' -OutFile "$temp\eidolon.zip" -UseBasicParsing
	Expand-Archive "$temp\eidolon.zip" $temp
	if (-not (Test-Path "$temp\eidolon-main\Source\Eidolon.Target.cs")) { & $say 'The download did not contain the game. The old code was not changed; try again in a few minutes.' 'Red'; return }
	Get-ChildItem "$temp\eidolon-main" -Force | Where-Object { $_.Name -ne 'browser' } | Copy-Item -Destination $folder -Recurse -Force
	# Downloaded files carry the time of another time zone, so new code can look older than the last build, and Unreal would skip it.
	$now = Get-Date
	Get-ChildItem "$folder\Source" -Recurse -File | ForEach-Object { $_.LastWriteTime = $now }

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
	# Bring in the models if they are new. Unreal does this without opening a window.
	$art = Get-ChildItem "$folder\Art\*\*" -File | Where-Object { $_.Extension -ne '.py' } | Sort-Object FullName | Get-FileHash -Algorithm MD5 | ForEach-Object { $_.Hash.Substring(0, 6) }
	$env:EIDOLON_ART = ($art -join '') + (Get-FileHash "$folder\Content\Python\eidolon_import.py" -Algorithm MD5).Hash.Substring(0, 6)
	$result = "$folder\Saved\EidolonImport.txt"
	$made = 'Warrior', 'Paladin' | ForEach-Object { "$folder\Content\Eidolon\$_\$_" }
	$lacking = @($made | Where-Object { -not (Test-Path "$_.uasset") -or -not (Test-Path "${_}_Skeleton.uasset") }).Count
	$have = if (Test-Path $result) { (Get-Content $result -Raw) } else { '' }
	if (($have -ne "ok $env:EIDOLON_ART") -or $lacking) {
		& $say 'Bringing in the new models. The first time can take several minutes.' 'Cyan'
		if (Test-Path $result) { Remove-Item $result }
		# A mesh without its skeleton came from an import that went wrong, and cannot be repaired by importing over it.
		foreach ($one in $made) { if ((Test-Path "$one.uasset") -and -not (Test-Path "${one}_Skeleton.uasset")) { Remove-Item "$one.uasset" } }
		$editor = $build -replace 'Build\\BatchFiles\\Build\.bat$', 'Binaries\Win64\UE4Editor-Cmd.exe'
		$importLog = "$HOME\Documents\eidolon-import-log.txt"
		& $editor $project "-run=pythonscript" "-script=eidolon_import.py" -unattended -nosplash -nopause *> $importLog
		$have = if (Test-Path $result) { (Get-Content $result -Raw) } else { 'Unreal wrote no result.' }
		if ($have -ne "ok $env:EIDOLON_ART") {
			(@($have) + @(Select-String -Path $importLog -Pattern 'error' | Select-Object -First 30 | ForEach-Object { $_.Line }) + @(Get-Content $importLog -Tail 8)) | Set-Clipboard
			& $say 'The game was updated, but THE MODELS DID NOT COME IN, so you will see plain shapes. The reason has been copied: click in the chat with Claude and press Ctrl+V.' 'Red'
			Invoke-Item $project
			return
		}
	}
	& $say 'UPDATED. Opening Eidolon now; press Play when it is ready.' 'Green'
	Invoke-Item $project
}
Update-Eidolon
