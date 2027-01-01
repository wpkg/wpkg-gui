[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$Exe,
    [Parameter(Mandatory = $true)][string]$Screenshot
)

$ErrorActionPreference = 'Stop'
if (-not [Environment]::UserInteractive) { throw 'An interactive Windows desktop is required.' }
if (-not [IO.Path]::IsPathRooted($Exe)) { throw 'Exe must be an absolute path.' }
$exePath = (Resolve-Path -LiteralPath $Exe).ProviderPath
if (-not (Test-Path -LiteralPath $exePath -PathType Leaf)) { throw 'Exe is not a file.' }
$outputPath = [IO.Path]::GetFullPath($Screenshot)
if ([IO.Path]::GetExtension($outputPath) -ine '.png') { throw 'Screenshot must have a .png extension.' }
if (Test-Path -LiteralPath $outputPath) { throw 'Screenshot already exists; refusing to overwrite it.' }
if (-not (Test-Path -LiteralPath ([IO.Path]::GetDirectoryName($outputPath)) -PathType Container)) { throw 'Screenshot directory does not exist.' }

# ToolsPage reads machines.txt from this machine-wide setting even when its tab is hidden.
foreach ($view in @([Microsoft.Win32.RegistryView]::Registry64, [Microsoft.Win32.RegistryView]::Registry32)) {
    $base = [Microsoft.Win32.RegistryKey]::OpenBaseKey([Microsoft.Win32.RegistryHive]::LocalMachine, $view)
    try {
        $key = $base.OpenSubKey('SOFTWARE\WPKG.ORG\Settings')
        if ($null -ne $key) {
            $key.Dispose()
            throw 'Existing WPKG machine settings found; use a clean, disposable CI VM.'
        }
    } finally { $base.Dispose() }
}

Add-Type -AssemblyName System.Drawing
Add-Type -TypeDefinition @'
using System;
using System.Drawing;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;
using System.Text;

public static class WpkgSmokeWindow {
    public delegate bool EnumProc(IntPtr h, IntPtr p);
    [DllImport("user32.dll")] static extern bool EnumWindows(EnumProc cb, IntPtr p);
    [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr h, EnumProc cb, IntPtr p);
    [DllImport("user32.dll")] static extern int GetDlgCtrlID(IntPtr h);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetWindowText(IntPtr h, StringBuilder text, int max);
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr h, StringBuilder text, int max);
    [DllImport("user32.dll")] static extern IntPtr GetDlgItem(IntPtr h, int id);
    [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out Rect r);
    [DllImport("user32.dll")] static extern bool PrintWindow(IntPtr h, IntPtr dc, uint flags);
    [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint msg, IntPtr w, IntPtr l);
    [StructLayout(LayoutKind.Sequential)] struct Rect { public int Left, Top, Right, Bottom; }
    static string Text(IntPtr h) { var s = new StringBuilder(256); GetWindowText(h, s, s.Capacity); return s.ToString(); }
    static string Class(IntPtr h) { var s = new StringBuilder(256); GetClassName(h, s, s.Capacity); return s.ToString(); }
    public static IntPtr FindMain(int processId) {
        IntPtr found = IntPtr.Zero; int visible = 0;
        EnumWindows(delegate(IntPtr h, IntPtr p) {
            uint id; GetWindowThreadProcessId(h, out id);
            if (id != (uint)processId || !IsWindowVisible(h)) return true;
            visible++;
            IntPtr tab = GetDlgItem(h, 1028), save = GetDlgItem(h, 1061), test = GetDlgItem(h, 1043);
            bool pageReady = false;
            EnumChildWindows(h, delegate(IntPtr child, IntPtr ignored) {
                if (GetDlgCtrlID(child) == 1004 && Class(child) == "Edit" && IsWindowVisible(child)) pageReady = true;
                return true;
            }, IntPtr.Zero);
            if (Text(h) == "WPKG Client" && Class(h) == "#32770" &&
                tab != IntPtr.Zero && Class(tab) == "SysTabControl32" &&
                save != IntPtr.Zero && Class(save) == "Button" &&
                test != IntPtr.Zero && Class(test) == "Button" && pageReady) found = h;
            return true;
        }, IntPtr.Zero);
        return visible == 1 ? found : IntPtr.Zero;
    }
    public static void Capture(IntPtr h, string path) {
        Rect r;
        if (!GetWindowRect(h, out r)) throw new InvalidOperationException("GetWindowRect failed.");
        int width = r.Right - r.Left, height = r.Bottom - r.Top;
        if (width < 200 || height < 150 || width > 4096 || height > 4096) throw new InvalidOperationException("Unexpected window size.");
        using (var image = new Bitmap(width, height)) {
            using (var graphics = Graphics.FromImage(image)) {
                IntPtr dc = graphics.GetHdc();
                try { if (!PrintWindow(h, dc, 0)) throw new InvalidOperationException("PrintWindow failed."); }
                finally { graphics.ReleaseHdc(dc); }
            }
            int first = image.GetPixel(0, 0).ToArgb(); bool different = false;
            for (int y = 0; y < height && !different; y += 4)
                for (int x = 0; x < width; x += 4)
                    if (image.GetPixel(x, y).ToArgb() != first) { different = true; break; }
            if (!different) throw new InvalidOperationException("PrintWindow returned a blank image.");
            image.Save(path, ImageFormat.Png);
        }
    }
}
'@ -ReferencedAssemblies System.Drawing

$tempDir = Join-Path ([IO.Path]::GetTempPath()) ('wpkg-smoke-' + [Guid]::NewGuid().ToString('N'))
$process = $null
$mainWindow = [IntPtr]::Zero
$success = $false
try {
    [void][IO.Directory]::CreateDirectory($tempDir)
    # Relative name avoids the application's command-line parser retaining path quotes.
    [IO.File]::WriteAllText((Join-Path $tempDir 'smoke.xml'), '<configuration><silent>NO</silent><file>wpkg.js</file></configuration>', [Text.Encoding]::ASCII)
    $process = Start-Process -FilePath $exePath -ArgumentList '--settingsfile=smoke.xml' -WorkingDirectory $tempDir -PassThru
    $timer = [Diagnostics.Stopwatch]::StartNew()
    while ($timer.Elapsed.TotalSeconds -lt 30) {
        $process.Refresh()
        if ($process.HasExited) { throw "GUI process exited before its main window appeared (exit code $($process.ExitCode))." }
        $mainWindow = [WpkgSmokeWindow]::FindMain($process.Id)
        if ($mainWindow -ne [IntPtr]::Zero) { break }
        Start-Sleep -Milliseconds 250
    }
    if ($mainWindow -eq [IntPtr]::Zero) { throw 'Timed out waiting for the main WPKG Client window; an interactive desktop and administrator token may be required.' }
    Start-Sleep -Seconds 2
    $process.Refresh()
    if ($process.HasExited -or [WpkgSmokeWindow]::FindMain($process.Id) -ne $mainWindow) { throw 'Main window did not remain open.' }
    [WpkgSmokeWindow]::Capture($mainWindow, $outputPath)
    $success = $true
} finally {
    $cleanupError = $null
    if ($null -ne $process) {
        try {
            $process.Refresh()
            if ($process.HasExited -and $success) { $cleanupError = 'GUI exited unexpectedly after capture.' }
            if (-not $process.HasExited) {
                if ($mainWindow -ne [IntPtr]::Zero) { [void][WpkgSmokeWindow]::PostMessage($mainWindow, 0x0010, [IntPtr]::Zero, [IntPtr]::Zero) }
                if (-not $process.WaitForExit(5000)) {
                    $process.Kill()
                    if (-not $process.WaitForExit(5000)) { throw 'Could not terminate GUI process.' }
                    $cleanupError = 'GUI did not close normally and was terminated.'
                }
                if ($success -and $process.ExitCode -ne 0) { $cleanupError = "GUI exited with code $($process.ExitCode)." }
            }
        } catch { $cleanupError = "GUI cleanup failed: $($_.Exception.Message)" }
        $process.Dispose()
    }
    if (Test-Path -LiteralPath $tempDir) { Remove-Item -LiteralPath $tempDir -Recurse -Force }
    if (-not $success -or $cleanupError) {
        if (Test-Path -LiteralPath $outputPath) { Remove-Item -LiteralPath $outputPath -Force }
    }
    if ($cleanupError) { throw $cleanupError }
}
Write-Host "GUI smoke test passed; window screenshot saved to $outputPath"
