# Runs tests/reaper.lua inside REAPER on Windows: reaper.ps1 make|open
param($mode)
Add-Type @'
using System; using System.Text; using System.Runtime.InteropServices;
public static class W {
  delegate bool F(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] static extern bool EnumWindows(F f, IntPtr l); [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr p, F f, IntPtr l);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetWindowText(IntPtr h, StringBuilder s, int n); [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h); [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint p);
  [DllImport("user32.dll")] static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
  static string Text(IntPtr h) { var s = new StringBuilder(300); GetWindowText(h, s, 300); return s.ToString(); }
  // answers No to REAPER's question about an audio device
  public static void No(int id) { EnumWindows((h, l) => { uint p; GetWindowThreadProcessId(h, out p); if (p == id && IsWindowVisible(h)) EnumChildWindows(h, (c, m) => { if (Text(c).Replace("&", "") == "No") PostMessage(c, 0xF5, IntPtr.Zero, IntPtr.Zero); return true; }, IntPtr.Zero); return true; }, IntPtr.Zero); }
}
'@
"[REAPER]`r`nverchk=0`r`naudiodriver=5`r`n" | Set-Content "$env:APPDATA\REAPER\reaper.ini"
$env:KLAVISH_MODE = $mode; $env:KLAVISH_DIR = "$pwd\r" -replace '\\', '/'; $env:KLAVISH_FX = 'VST3i:Klavish'; $f = "r/$mode.txt"
$p = Start-Process 'C:\Program Files\REAPER (x64)\reaper.exe' '-nosplash' -PassThru
foreach ($i in 1..60) { Start-Sleep 1; [W]::No($p.Id); if ((Test-Path $f) -and (Select-String '^done|FAIL' $f)) { break } }
Start-Sleep 1; Stop-Process $p; Get-Content $f
if (!(Select-String '^done' $f) -or (Select-String FAIL $f)) { exit 1 }; exit 0
