param(
    [string]$PortName = "COM9",

    [ValidateSet("safe", "caution", "critical", "approach", "loss")]
    [string]$Scenario = "approach"
)

function Get-Crc8 {
    param(
        [byte[]]$Data,
        [int]$Length
    )

    [int]$crc = 0

    for ($i = 0; $i -lt $Length; $i++) {
        $crc = $crc -bxor $Data[$i]

        for ($bit = 0; $bit -lt 8; $bit++) {
            if (($crc -band 0x80) -ne 0) {
                $crc = (($crc -shl 1) -bxor 0x07) -band 0xFF
            } else {
                $crc = ($crc -shl 1) -band 0xFF
            }
        }
    }

    return [byte]$crc
}

function New-RadarFrame {
    param(
        [int]$DistanceMm,
        [int]$ClosingSpeed
    )

    [byte[]]$frame = [byte[]]::new(9)

    $frame[0] = 0xAA
    $frame[1] = 0x01

    # Encode distance as a 32-bit big-endian value in millimetres.
    $frame[2] = [byte](($DistanceMm -shr 24) -band 0xFF)
    $frame[3] = [byte](($DistanceMm -shr 16) -band 0xFF)
    $frame[4] = [byte](($DistanceMm -shr 8) -band 0xFF)
    $frame[5] = [byte]($DistanceMm -band 0xFF)

    # Encode closing speed as a 16-bit big-endian value in mm/s.
    $frame[6] = [byte](($ClosingSpeed -shr 8) -band 0xFF)
    $frame[7] = [byte]($ClosingSpeed -band 0xFF)

    $frame[8] = Get-Crc8 -Data $frame -Length 8

    # Prevent PowerShell from unrolling the returned byte array.
    return ,$frame
}

function Send-RadarTarget {
    param(
        [int]$DistanceMm,
        [int]$ClosingSpeed
    )

    [byte[]]$frame = New-RadarFrame `
        -DistanceMm $DistanceMm `
        -ClosingSpeed $ClosingSpeed

    $script:port.Write($frame, 0, $frame.Length)
}

$script:port = New-Object System.IO.Ports.SerialPort `
    $PortName,115200,None,8,One

$script:port.Open()

try {
    if ($Scenario -eq "safe") {
        Write-Host "SAFE: distance = 60 m, TTC = 6 s"

        for ($i = 0; $i -lt 100; $i++) {
            Send-RadarTarget -DistanceMm 60000 -ClosingSpeed 10000
            Start-Sleep -Milliseconds 50
        }
    }
    elseif ($Scenario -eq "caution") {
        Write-Host "CAUTION: distance = 30 m, TTC = 3 s"

        for ($i = 0; $i -lt 100; $i++) {
            Send-RadarTarget -DistanceMm 30000 -ClosingSpeed 10000
            Start-Sleep -Milliseconds 50
        }
    }
    elseif ($Scenario -eq "critical") {
        Write-Host "CRITICAL: distance = 10 m, TTC = 1 s"

        for ($i = 0; $i -lt 100; $i++) {
            Send-RadarTarget -DistanceMm 10000 -ClosingSpeed 10000
            Start-Sleep -Milliseconds 50
        }
    }
    elseif ($Scenario -eq "approach") {
        [int]$distanceMm = 60000
        [string]$lastZone = ""

        Write-Host "APPROACH: 60 m to 5 m at 10 m/s"

        while ($distanceMm -ge 5000) {
            if ($distanceMm -gt 40000) {
                $zone = "GREEN"
            } elseif ($distanceMm -gt 20000) {
                $zone = "YELLOW"
            } else {
                $zone = "RED"
            }

            if ($zone -ne $lastZone) {
                $distanceM = $distanceMm / 1000.0
                $ttc = $distanceM / 10.0

                Write-Host ("{0}: distance = {1:F1} m, TTC = {2:F1} s" `
                    -f $zone, $distanceM, $ttc)

                $lastZone = $zone
            }

            Send-RadarTarget `
                -DistanceMm $distanceMm `
                -ClosingSpeed 10000

            Start-Sleep -Milliseconds 50
            $distanceMm -= 500
        }
    }
    elseif ($Scenario -eq "loss") {
        Write-Host "RADAR ONLINE"

        for ($i = 0; $i -lt 40; $i++) {
            Send-RadarTarget -DistanceMm 30000 -ClosingSpeed 10000
            Start-Sleep -Milliseconds 50
        }

        Write-Host "RADAR STOPPED: fault flashing expected"
        Start-Sleep -Seconds 2

        Write-Host "RADAR RECOVERED"

        for ($i = 0; $i -lt 40; $i++) {
            Send-RadarTarget -DistanceMm 30000 -ClosingSpeed 10000
            Start-Sleep -Milliseconds 50
        }
    }

    Write-Host "Scenario finished. Radar timeout will follow."
}
finally {
    $script:port.Close()
}