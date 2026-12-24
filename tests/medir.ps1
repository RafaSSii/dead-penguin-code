# Compara memória e tempo de abertura com o VS Code, abrindo o mesmo arquivo.
# Usa perfis temporários e encerra só os processos que iniciou.
param([int]$Rodadas = 2)
$raiz = Split-Path $PSScriptRoot
$tmp = Join-Path $env:TEMP "dpc-medir-$PID"
New-Item -ItemType Directory $tmp | Out-Null
Copy-Item "$raiz\build\dpcode.exe" $tmp
Set-Content "$tmp\settings.ini" 'tema=escuro' -Encoding ascii
$arquivo = "$raiz\tests\exemplos\1-pinguim.cpp"
$vscode = "$env:LOCALAPPDATA\Programs\Microsoft VS Code\Code.exe"

function Measure-App($nome, $exe, $argumentos, $filtro) {
	foreach ($i in 1..$Rodadas) {
		$t = [Diagnostics.Stopwatch]::StartNew()
		$p = Start-Process $exe $argumentos -PassThru
		do { Start-Sleep -Milliseconds 5; $p.Refresh() } while (-not $p.HasExited -and $p.MainWindowHandle -eq 0 -and $t.Elapsed.TotalSeconds -lt 20)
		$ms = $t.ElapsedMilliseconds
		Start-Sleep -Seconds $(if ($filtro) { 8 } else { 2 })
		$ids = if ($filtro) { (Get-CimInstance Win32_Process -Filter "Name='Code.exe'" | Where-Object { $_.CommandLine -like "*$filtro*" -or $_.ProcessId -eq $p.Id }).ProcessId } else { $p.Id }
		$procs = Get-Process -Id $ids -ErrorAction SilentlyContinue
		$ram = (Get-CimInstance Win32_PerfFormattedData_PerfProc_Process | Where-Object { $_.IDProcess -in $ids } | Measure-Object WorkingSetPrivate -Sum).Sum
		[pscustomobject]@{ Programa = $nome; JanelaMs = $ms; Processos = @($procs).Count; RamMB = [math]::Round($ram / 1MB, 1); CommitMB = [math]::Round(($procs | Measure-Object PrivateMemorySize64 -Sum).Sum / 1MB, 1) }
		$procs | Stop-Process -Force -ErrorAction SilentlyContinue
		Start-Sleep -Milliseconds 700
	}
}
Measure-App 'Dead Penguin Code' "$tmp\dpcode.exe" "--nova-janela `"$arquivo`"" $null
if (Test-Path $vscode) {
	Measure-App 'VS Code' $vscode "--user-data-dir `"$tmp\vsc`" --extensions-dir `"$tmp\ext`" --disable-workspace-trust --skip-welcome `"$arquivo`"" "dpc-medir-$PID"
	'VS Code instalado: {0:N0} MB' -f ((Get-ChildItem (Split-Path $vscode) -Recurse -File | Measure-Object Length -Sum).Sum / 1MB)
}
'Dead Penguin Code: {0:N1} MB' -f ((Get-Item "$tmp\dpcode.exe").Length / 1MB)
Remove-Item $tmp -Recurse -Force -ErrorAction SilentlyContinue
