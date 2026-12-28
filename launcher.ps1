param(
    [ValidateSet('preview','polar','abyss','abyss_baseline','ice','coast','control')]
    [string]$Profile = 'ice',
    [int]$Start = 0,
    [int]$Count = 0,
    [int]$Samples = 0,
    [string]$Out = ''
)
$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot
$args = @('render.py', $Profile, '--start', $Start)
if($Samples -gt 0){$args += @('--samples', $Samples)}
if($Count -gt 0){$args += @('--count', $Count)}
if($Out){$args += @('--out', $Out)}
python @args
if($LASTEXITCODE){exit $LASTEXITCODE}
