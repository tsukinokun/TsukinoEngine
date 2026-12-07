# 実行ファイルを起動して待ち、窓の中身を PNG に撮って、起動したプロセスだけを止める。
#
#   powershell -File Tools/Diagnostics/capture-window.ps1 -Exe bin\Debug\Tsukino.Sandbox.exe -Cwd . -Out shot.png
#   powershell -File Tools/Diagnostics/capture-window.ps1 -Exe <exe> -Cwd <作業フォルダ> -Out <png> -Arg versus -Wait 30
#
# 画面のキャプチャではなく PrintWindow（PW_RENDERFULLCONTENT）で撮るので、窓が他の窓の後ろにあっても撮れる。
# 止めるのはプロセス ID で（名前で止めると、同じ exe の別の実行まで止めてしまう）。
param(
    [Parameter(Mandatory = $true)][string]$Exe,
    [Parameter(Mandatory = $true)][string]$Cwd,
    [Parameter(Mandatory = $true)][string]$Out,
    [int]$Wait = 30,
    [string]$Arg = ""
)

$Cwd = (Resolve-Path $Cwd).Path
if (-not [System.IO.Path]::IsPathRooted($Out)) { $Out = Join-Path (Get-Location).Path $Out }
if ($Arg) {
    $p = Start-Process -FilePath $Exe -ArgumentList $Arg -WorkingDirectory $Cwd -PassThru
} else {
    $p = Start-Process -FilePath $Exe -WorkingDirectory $Cwd -PassThru
}
"pid=$($p.Id)"
Start-Sleep -Seconds $Wait

$q = Get-Process -Id $p.Id -ErrorAction SilentlyContinue
if (-not $q) { "process exited before the capture (exit code: $($p.ExitCode))"; exit 1 }

try {
    Add-Type -AssemblyName System.Drawing
    if (-not ("TsukinoWindowCapture" -as [type])) {
        Add-Type @'
using System; using System.Runtime.InteropServices;
public class TsukinoWindowCapture {
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr dc, uint flags);
}
'@
    }
    # これを呼ばないと、拡大率が 100% でない画面で大きさが縮んで返り、右と下が切れる
    [TsukinoWindowCapture]::SetProcessDPIAware() | Out-Null
    $h = $q.MainWindowHandle
    if ($h -eq [IntPtr]::Zero) { "the process has no main window"; exit 1 }
    $r = New-Object TsukinoWindowCapture+RECT
    [TsukinoWindowCapture]::GetClientRect($h, [ref]$r) | Out-Null
    $bmp = New-Object System.Drawing.Bitmap $r.R, $r.B
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $dc = $g.GetHdc()
    # 1 = PW_CLIENTONLY, 2 = PW_RENDERFULLCONTENT（GPU で描いた中身も撮る）
    $ok = [TsukinoWindowCapture]::PrintWindow($h, $dc, 3)
    $g.ReleaseHdc($dc); $g.Dispose()
    $bmp.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png); $bmp.Dispose()
    "printwindow=$ok size=$($r.R)x$($r.B) out=$Out"
} finally {
    Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue
}
