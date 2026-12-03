# Smoke test for the portable build:
# - plays generated test videos (25 fps and 29.97 fps),
# - takes screenshots (timecode overlay should be visible in the top-right corner),
# - clicks the video area and checks that a timecode was copied to the clipboard,
# - pauses, enters a timecode into the time field in the status bar and checks that
#   the player seeked to exactly that frame,
# - toggles the seek bar visibility.

param(
    [Parameter(Mandatory = $true)][string]$AppDir,
    [Parameter(Mandatory = $true)][string]$Ffmpeg,
    [Parameter(Mandatory = $true)][string]$OutDir
)

$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Force $OutDir | Out-Null

Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName UIAutomationClient
Add-Type -AssemblyName UIAutomationTypes
Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class Native {
    [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }
    [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hWnd, out RECT rect);
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
    [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr hWnd, int cmd);
    [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
    [DllImport("user32.dll")] public static extern void mouse_event(uint flags, uint dx, uint dy, uint data, UIntPtr extra);
}
'@

function Save-Screenshot([string]$path) {
    $bounds = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
    $bmp = New-Object System.Drawing.Bitmap $bounds.Width, $bounds.Height
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.CopyFromScreen($bounds.Location, [System.Drawing.Point]::Empty, $bounds.Size)
    $bmp.Save($path, [System.Drawing.Imaging.ImageFormat]::Png)
    $g.Dispose(); $bmp.Dispose()
}

function Click-At([int]$x, [int]$y) {
    [Native]::SetCursorPos($x, $y) | Out-Null
    Start-Sleep -Milliseconds 200
    [Native]::mouse_event(0x0002, 0, 0, 0, [UIntPtr]::Zero) # left down
    Start-Sleep -Milliseconds 50
    [Native]::mouse_event(0x0004, 0, 0, 0, [UIntPtr]::Zero) # left up
}

function Copy-TimecodeByClick($hwnd) {
    Set-Clipboard -Value 'EMPTY'
    $rect = New-Object Native+RECT
    [Native]::GetWindowRect($hwnd, [ref]$rect) | Out-Null
    # Click inside the video area (left/top part of the window, the playlist is on the right)
    Click-At ([int]($rect.Left + ($rect.Right - $rect.Left) * 0.35)) ([int]($rect.Top + ($rect.Bottom - $rect.Top) * 0.45))
    Start-Sleep -Milliseconds 700
    $clip = (Get-Clipboard -Raw)
    if ($clip) { $clip = $clip.Trim() }
    return $clip
}

function Find-TimeEdit($hwnd) {
    $root = [System.Windows.Automation.AutomationElement]::FromHandle($hwnd)
    $cond = New-Object System.Windows.Automation.PropertyCondition([System.Windows.Automation.AutomationElement]::NameProperty, 'TimeEdit')
    return $root.FindFirst([System.Windows.Automation.TreeScope]::Descendants, $cond)
}

$exe = Join-Path $AppDir 'TimeCodedMoviePlayer.exe'
if (-not (Test-Path $exe)) { throw "Executable not found: $exe" }

$failures = 0
$tests = @(
    @{ Name = '25fps';    Rate = '25';         Pattern = '^\d{2}:\d{2}:\d{2}:\d{2}$'; SeekTo = '00:00:12:07' },
    @{ Name = '29.97fps'; Rate = '30000/1001'; Pattern = '^\d{2}:\d{2}:\d{2};\d{2}$'; SeekTo = '00:00:12;07' }
)

foreach ($t in $tests) {
    $video = Join-Path $OutDir "test-$($t.Name).mp4"
    & $Ffmpeg -hide_banner -loglevel error -y -f lavfi -i "testsrc2=size=1280x720:rate=$($t.Rate)" -t 30 -pix_fmt yuv420p $video
    if ($LASTEXITCODE -ne 0) { throw "ffmpeg failed" }

    $proc = Start-Process -FilePath $exe -ArgumentList "`"$video`"" -WorkingDirectory $AppDir -PassThru
    try {
        $deadline = (Get-Date).AddSeconds(30)
        while ($proc.MainWindowHandle -eq 0 -and (Get-Date) -lt $deadline) {
            Start-Sleep -Milliseconds 500
            $proc.Refresh()
        }
        if ($proc.MainWindowHandle -eq 0) { throw "Main window did not appear" }

        $hwnd = $proc.MainWindowHandle
        [Native]::ShowWindow($hwnd, 3) | Out-Null # maximize
        [Native]::SetForegroundWindow($hwnd) | Out-Null
        Start-Sleep -Seconds 6

        Save-Screenshot (Join-Path $OutDir "screenshot-$($t.Name)-1.png")

        # 1) Click on video -> timecode copied
        $clip = Copy-TimecodeByClick $hwnd
        Save-Screenshot (Join-Path $OutDir "screenshot-$($t.Name)-2-after-click.png")
        if ($clip -match $t.Pattern) {
            Write-Host "[$($t.Name)] OK: clipboard contains timecode '$clip'"
        } else {
            Write-Host "[$($t.Name)] FAIL: clipboard contains '$clip' (expected pattern $($t.Pattern))"
            $failures++
        }

        # 2) Pause (Space) and check that the timecode doesn't change
        [Native]::SetForegroundWindow($hwnd) | Out-Null
        [System.Windows.Forms.SendKeys]::SendWait(' ')
        Start-Sleep -Seconds 1
        $p1 = Copy-TimecodeByClick $hwnd
        Start-Sleep -Seconds 1
        $p2 = Copy-TimecodeByClick $hwnd
        if ($p1 -eq $p2) {
            Write-Host "[$($t.Name)] OK: paused at '$p1'"
        } else {
            Write-Host "[$($t.Name)] FAIL: not paused ('$p1' -> '$p2')"
            $failures++
        }

        # 3) Enter a timecode into the time field and press Enter -> exact frame
        $timeEdit = Find-TimeEdit $hwnd
        if (-not $timeEdit) {
            Write-Host "[$($t.Name)] FAIL: time field not found via UI Automation"
            $failures++
        } else {
            $r = $timeEdit.Current.BoundingRectangle
            Click-At ([int]($r.X + $r.Width / 2)) ([int]($r.Y + $r.Height / 2))
            Start-Sleep -Milliseconds 500
            Save-Screenshot (Join-Path $OutDir "screenshot-$($t.Name)-3-editing.png")
            [System.Windows.Forms.SendKeys]::SendWait($t.SeekTo)
            [System.Windows.Forms.SendKeys]::SendWait('{ENTER}')
            Start-Sleep -Seconds 3
            $sought = Copy-TimecodeByClick $hwnd
            Save-Screenshot (Join-Path $OutDir "screenshot-$($t.Name)-4-after-seek.png")
            if ($sought -eq $t.SeekTo) {
                Write-Host "[$($t.Name)] OK: seeked to '$sought'"
            } else {
                Write-Host "[$($t.Name)] FAIL: after entering '$($t.SeekTo)' the timecode is '$sought'"
                $failures++
            }
        }

        # 4) Toggle seek bar (Alt+B) - visual check only
        [Native]::SetForegroundWindow($hwnd) | Out-Null
        [System.Windows.Forms.SendKeys]::SendWait('%b')
        Start-Sleep -Seconds 1
        Save-Screenshot (Join-Path $OutDir "screenshot-$($t.Name)-5-seekbar-hidden.png")
        [System.Windows.Forms.SendKeys]::SendWait('%b')
        Start-Sleep -Milliseconds 500
    }
    finally {
        if (-not $proc.HasExited) { Stop-Process -Id $proc.Id -Force }
        Start-Sleep -Seconds 2
    }
}

# Do not ship settings created by the test
Remove-Item -Recurse -Force (Join-Path $AppDir 'settings') -ErrorAction SilentlyContinue

if ($failures -gt 0) { throw "$failures smoke test(s) failed" }
Write-Host 'Smoke test passed'
