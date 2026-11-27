param([string]$Directory = "data", [string]$Executable = ".\setup_admin.exe")
$OutputEncoding = [System.Text.UTF8Encoding]::new($false)
function Read-Password([string]$Prompt) {
    $secret = Read-Host $Prompt -AsSecureString
    return [System.Net.NetworkCredential]::new("", $secret).Password
}

$state = & $Executable $Directory status
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
if ($state -eq "SETUP") {
    $name = Read-Host "Ho va ten Admin"
    $phone = Read-Host "So dien thoai"
    $username = Read-Host "Username"
    $password = Read-Password "Mat khau"
    $confirmation = Read-Password "Xac nhan mat khau"
    @($name, $phone, $username, $password, $confirmation) | & $Executable $Directory setup
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
$username = Read-Host "Dang nhap - username"
$password = Read-Password "Mat khau"
@($username, $password) | & $Executable $Directory login
exit $LASTEXITCODE
