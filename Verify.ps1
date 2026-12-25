param([string]$Engine = "$env:ProgramFiles\Epic Games\UE_5.8\Engine", [switch]$Play)
$ErrorActionPreference = 'Stop'
$Project = Join-Path $PSScriptRoot 'ShadowMatter.uproject'
& "$Engine\Build\BatchFiles\Build.bat" ShadowMatterEditor Win64 Development "-Project=$Project" -WaitMutex -NoXGE -NoUBA -NoPCH -NoSharedPCH -ForceUnity -NoDebugInfo -MaxParallelActions=1
if ($LASTEXITCODE) { throw "UnrealBuildTool failed ($LASTEXITCODE)" }
$Log = Join-Path $PSScriptRoot 'Saved\Logs\Verification.log'
& "$Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $Project -game -unattended -nosplash -nullrhi -nosound -NoShaderCompile -NoLiveCoding "-abslog=$Log" '-ExecCmds=Automation RunTests ShadowMatter' '-TestExit=Automation Test Queue Empty' -stdout -FullStdOutLogOutput
if ($LASTEXITCODE -or @(Select-String -Path $Log -Pattern 'Result=\{Success\}.*ShadowMatter').Count -lt 5 -or (Select-String -Path $Log -Pattern 'Result=\{Fail')) { throw "Check $Log" }
if ($Play) {
    & "$Engine\Binaries\Win64\UnrealEditor.exe" $Project -game -windowed -ResX=1280 -ResY=720
}
