# Starts the built calculator like a user would and checks the window: first start, close, restart.
param([string]$Exe)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName UIAutomationClient, UIAutomationTypes, System.Windows.Forms
Add-Type -Namespace W -Name U -MemberDefinition @'
[DllImport("user32.dll")] public static extern bool MoveWindow(IntPtr h, int x, int y, int w, int hh, bool r);
[DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
'@
$A = [Windows.Automation.AutomationElement]
$script:bad = 0

function Test-That($what, $ok) {
	if ($ok) { "ok      $what" } else { "FAILED  $what"; $script:bad++ }
}
function Find-Calculator($process) {
	foreach ($i in 1..60) {
		$byProcess = New-Object Windows.Automation.PropertyCondition($A::ProcessIdProperty, $process.Id)
		foreach ($w in $A::RootElement.FindAll('Children', $byProcess)) {
			if ($w.Current.ClassName -eq 'QalculateWindow') { Start-Sleep -Seconds 2; return $w }
		}
		Start-Sleep -Milliseconds 500
	}
	throw 'calculator window did not appear'
}
function Find-Keypad($window) {
	foreach ($e in $window.FindAll('Descendants', [Windows.Automation.Condition]::TrueCondition)) {
		if ($e.Current.ClassName -eq 'QalculateDockWidget' -and $e.Current.Name -like 'Keypad*' -and -not $e.Current.IsOffscreen) { return $e }
	}
}
function Start-Calculator { Start-Process -FilePath $Exe -PassThru }
function Close-Calculator($window, $process) {
	# The X button, then an abrupt end, as when the computer is switched off.
	[void][W.U]::PostMessage([IntPtr]$window.Current.NativeWindowHandle, 0x10, [IntPtr]::Zero, [IntPtr]::Zero)
	Start-Sleep -Seconds 2
	Test-That 'X hides, the program keeps running' (-not $process.HasExited)
	Stop-Process -Id $process.Id -Force
	$process.WaitForExit()
}

$area = [Windows.Forms.Screen]::PrimaryScreen.WorkingArea
$p = Start-Calculator; $w = Find-Calculator $p; $r = $w.Current.BoundingRectangle
"first start: $r, work area: $area"
Test-That 'first start: keypad is shown' ($null -ne (Find-Keypad $w))
Test-That 'first start: compact' ($r.Width -le 520 -and $r.Height -le 460)
Test-That 'first start: above the taskbar' ($r.Bottom -le $area.Bottom -and $r.Right -le $area.Right)
[void][W.U]::MoveWindow([IntPtr]$w.Current.NativeWindowHandle, 60, 40, 560, 520, $true)
Start-Sleep -Seconds 1
$moved = $w.Current.BoundingRectangle
Close-Calculator $w $p

$p = Start-Calculator; $w = Find-Calculator $p; $r = $w.Current.BoundingRectangle
"moved to: $moved, after restart: $r"
Test-That 'restart: keypad is still shown' ($null -ne (Find-Keypad $w))
Test-That 'restart: same place and size' ([Math]::Abs($r.X - $moved.X) -le 2 -and [Math]::Abs($r.Y - $moved.Y) -le 2 -and [Math]::Abs($r.Width - $moved.Width) -le 2 -and [Math]::Abs($r.Height - $moved.Height) -le 2)
$close = (Find-Keypad $w).FindFirst('Descendants', (New-Object Windows.Automation.PropertyCondition($A::NameProperty, 'Close')))
$close.GetCurrentPattern([Windows.Automation.InvokePattern]::Pattern).Invoke()
Start-Sleep -Seconds 1
Test-That 'keypad can be closed' ($null -eq (Find-Keypad $w))
Close-Calculator $w $p

$p = Start-Calculator; $w = Find-Calculator $p
Test-That 'restart: keypad closed by the user stays closed' ($null -eq (Find-Keypad $w))
Stop-Process -Id $p.Id -Force
if ($script:bad) { throw "$($script:bad) check(s) failed" }
