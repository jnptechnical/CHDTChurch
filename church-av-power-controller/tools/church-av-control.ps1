Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing

[System.Windows.Forms.Application]::EnableVisualStyles()

$daIp = "10.0.1.25"
$tvPorts = @(2003, 2005, 2006)
$projectorPort = 2007

$tvOn = [byte[]](0x01,0x30,0x41,0x30,0x41,0x30,0x43,0x02,0x43,0x32,0x30,0x33,0x44,0x36,0x30,0x30,0x30,0x31,0x03,0x73,0x0D)
$tvOff = [byte[]](0x01,0x30,0x41,0x30,0x41,0x30,0x43,0x02,0x43,0x32,0x30,0x33,0x44,0x36,0x30,0x30,0x30,0x34,0x03,0x76,0x0D)
$projectorOn = [byte[]](0x02,0x00,0x00,0x00,0x00,0x02)
$projectorOff = [byte[]](0x02,0x01,0x00,0x00,0x00,0x03)

$form = New-Object System.Windows.Forms.Form
$form.Text = "CHDT Church AV Control"
$form.Size = New-Object System.Drawing.Size(560, 590)
$form.StartPosition = "CenterScreen"
$form.BackColor = [System.Drawing.Color]::FromArgb(20, 29, 35)
$form.ForeColor = [System.Drawing.Color]::White

$title = New-Object System.Windows.Forms.Label
$title.Text = "CHDT Church AV Control"
$title.Font = New-Object System.Drawing.Font("Segoe UI", 18, [System.Drawing.FontStyle]::Bold)
$title.Location = New-Object System.Drawing.Point(24, 18)
$title.AutoSize = $true
$form.Controls.Add($title)

$connection = New-Object System.Windows.Forms.Label
$connection.Text = "DA8: $daIp    |    Live network control"
$connection.Location = New-Object System.Drawing.Point(27, 55)
$connection.AutoSize = $true
$connection.ForeColor = [System.Drawing.Color]::LightGray
$form.Controls.Add($connection)

$log = New-Object System.Windows.Forms.TextBox
$log.Multiline = $true
$log.ReadOnly = $true
$log.ScrollBars = "Vertical"
$log.Location = New-Object System.Drawing.Point(27, 390)
$log.Size = New-Object System.Drawing.Size(490, 105)
$log.BackColor = [System.Drawing.Color]::FromArgb(10, 15, 18)
$log.ForeColor = [System.Drawing.Color]::LightGreen
$form.Controls.Add($log)

$controlButtons = @()

$networkStatus = New-Object System.Windows.Forms.Label
$networkStatus.Text = "Checking network..."
$networkStatus.Location = New-Object System.Drawing.Point(27, 365)
$networkStatus.AutoSize = $true
$networkStatus.ForeColor = [System.Drawing.Color]::Gold
$form.Controls.Add($networkStatus)

function Add-Log([string]$message) {
    $log.AppendText("$(Get-Date -Format 'HH:mm:ss')  $message`r`n")
}

function Send-AvCommand([int]$port, [byte[]]$command, [string]$description) {
    $client = $null
    try {
        $client = [Net.Sockets.TcpClient]::new()
        $client.ReceiveTimeout = 2000
        $client.SendTimeout = 2000
        $client.Connect($daIp, $port)
        $stream = $client.GetStream()
        $stream.Write($command, 0, $command.Length)
        $stream.Flush()
        Start-Sleep -Milliseconds 250

        $response = New-Object System.Collections.Generic.List[byte]
        while ($stream.DataAvailable) { $response.Add($stream.ReadByte()) }

        if ($response.Count -gt 0) {
            $hex = ($response | ForEach-Object { '{0:X2}' -f $_ }) -join ' '
            Add-Log "$description via $port - response $hex"
        } else {
            Add-Log "$description via $port - command sent (no response)"
        }
    } catch {
        Add-Log "$description via $port - FAILED: $($_.Exception.Message)"
    } finally {
        if ($null -ne $client) { $client.Close() }
    }
}

function Add-ActionButton([string]$text, [int]$x, [int]$y, [System.Drawing.Color]$colour, [scriptblock]$action) {
    $button = New-Object System.Windows.Forms.Button
    $button.Text = $text
    $button.Location = New-Object System.Drawing.Point($x, $y)
    $button.Size = New-Object System.Drawing.Size(230, 52)
    $button.BackColor = $colour
    $button.ForeColor = [System.Drawing.Color]::Black
    $button.UseVisualStyleBackColor = $false
    $button.Tag = $colour
    $button.Font = New-Object System.Drawing.Font("Segoe UI", 10, [System.Drawing.FontStyle]::Bold)
    $button.Add_Click($action)
    $form.Controls.Add($button)
    $script:controlButtons += $button
}

function Test-AvNetwork {
    $matchingAdapters = @()

    try {
        $adapters = Get-NetAdapter -Physical -ErrorAction Stop | Where-Object Status -eq 'Up'
        foreach ($adapter in $adapters) {
            $addresses = Get-NetIPAddress -InterfaceIndex $adapter.ifIndex -AddressFamily IPv4 -ErrorAction SilentlyContinue
            foreach ($address in $addresses) {
                if ($address.PrefixLength -eq 24 -and $address.IPAddress -match '^10\.0\.1\.') {
                    $matchingAdapters += "$($adapter.Name) ($($address.IPAddress)/$($address.PrefixLength))"
                }
            }
        }
    } catch {
        Add-Log "Unable to enumerate network adapters: $($_.Exception.Message)"
    }

    $daReachable = $false
    try {
        $daReachable = Test-NetConnection $daIp -Port 2006 -InformationLevel Quiet -WarningAction SilentlyContinue
    } catch { $daReachable = $false }

    $networkReady = ($matchingAdapters.Count -gt 0) -and $daReachable
    foreach ($button in $controlButtons) {
        $button.Enabled = $networkReady
        if ($networkReady) {
            $button.BackColor = $button.Tag
            $button.ForeColor = [System.Drawing.Color]::Black
        } else {
            $button.BackColor = [System.Drawing.Color]::FromArgb(75, 80, 82)
            $button.ForeColor = [System.Drawing.Color]::FromArgb(155, 160, 162)
        }
    }

    if ($networkReady) {
        $networkStatus.Text = "NETWORK READY - DA8 $daIp is online"
        $networkStatus.ForeColor = [System.Drawing.Color]::LightGreen
        $connection.Text = "DA8: $daIp    |    Ethernet network ready"
        Add-Log "Network check passed: $($matchingAdapters -join ', ')"
        Add-Log "DA8 reachable on Ethernet RS-232 port 2006"
    } else {
        $networkStatus.Text = "WARNING - controls disabled: connect Ethernet to the 10.0.1.x network"
        $networkStatus.ForeColor = [System.Drawing.Color]::Gold
        $connection.Text = "DA8: $daIp    |    Network not ready"
        if ($matchingAdapters.Count -eq 0) { Add-Log "No active Ethernet adapter found on 10.0.1.0/24" }
        if (-not $daReachable) { Add-Log "DA8 $daIp is not reachable" }
    }
}

$tvLabel = New-Object System.Windows.Forms.Label
$tvLabel.Text = "NEC screens"
$tvLabel.Location = New-Object System.Drawing.Point(27, 92)
$tvLabel.AutoSize = $true
$tvLabel.Font = New-Object System.Drawing.Font("Segoe UI", 12, [System.Drawing.FontStyle]::Bold)
$form.Controls.Add($tvLabel)

Add-ActionButton "TURN TVs ON" 27 125 ([System.Drawing.Color]::FromArgb(75, 190, 110)) {
    foreach ($port in $tvPorts) { Send-AvCommand $port $tvOn "TV ON" }
}
Add-ActionButton "TURN TVs OFF" 287 125 ([System.Drawing.Color]::FromArgb(235, 105, 105)) {
    foreach ($port in $tvPorts) { Send-AvCommand $port $tvOff "TV OFF" }
}

$projectorLabel = New-Object System.Windows.Forms.Label
$projectorLabel.Text = "NEC projector"
$projectorLabel.Location = New-Object System.Drawing.Point(27, 202)
$projectorLabel.AutoSize = $true
$projectorLabel.Font = New-Object System.Drawing.Font("Segoe UI", 12, [System.Drawing.FontStyle]::Bold)
$form.Controls.Add($projectorLabel)

Add-ActionButton "TURN PROJECTOR ON" 27 235 ([System.Drawing.Color]::FromArgb(75, 190, 110)) {
    Send-AvCommand $projectorPort $projectorOn "Projector ON"
}
Add-ActionButton "TURN PROJECTOR OFF" 287 235 ([System.Drawing.Color]::FromArgb(235, 105, 105)) {
    Send-AvCommand $projectorPort $projectorOff "Projector OFF"
}

$retryButton = New-Object System.Windows.Forms.Button
$retryButton.Text = "RETRY NETWORK CHECK"
$retryButton.Location = New-Object System.Drawing.Point(27, 510)
$retryButton.Size = New-Object System.Drawing.Size(230, 35)
$retryButton.Add_Click({ Test-AvNetwork })
$form.Controls.Add($retryButton)

$settingsButton = New-Object System.Windows.Forms.Button
$settingsButton.Text = "OPEN NETWORK SETTINGS"
$settingsButton.Location = New-Object System.Drawing.Point(287, 510)
$settingsButton.Size = New-Object System.Drawing.Size(230, 35)
$settingsButton.Add_Click({ Start-Process "ncpa.cpl" })
$form.Controls.Add($settingsButton)

Add-Log "Ready - control path is DA8 $daIp"
Add-Log "TV ports: $($tvPorts -join ', ') | Projector: $projectorPort"
Test-AvNetwork
[void]$form.ShowDialog()
