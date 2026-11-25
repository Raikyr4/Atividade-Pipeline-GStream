# Abre o servidor, o cliente ou o teste automatico (compile antes com scripts/compilar.ps1).
# Exemplos:
#   ./scripts/executar.ps1 -Programa servidor
#   ./scripts/executar.ps1 -Programa cliente
#   ./scripts/executar.ps1 -Programa teste
param(
    [Parameter(Mandatory = $true)][ValidateSet('servidor', 'cliente', 'teste')][string]$Programa,
    [Parameter(ValueFromRemainingArguments = $true)][string[]]$Argumentos
)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot/ambiente.ps1"
$nome = if ($Programa -eq 'teste') { 'teste_pipeline' } else { $Programa }
$exe = Join-Path $raiz "build/$nome.exe"
if (-not (Test-Path $exe)) { throw 'Compile primeiro com scripts/compilar.ps1.' }
& $exe @Argumentos
if ($LASTEXITCODE -ne 0) { throw "$nome terminou com codigo $LASTEXITCODE." }
