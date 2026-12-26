# Plays a hit history (CSV saved from Settings > Triggers) into a MIDI output port, in real time.
# Example with a loopMIDI port:
#   powershell -ExecutionPolicy Bypass -File play-hits.ps1 -Port "loopMIDI Port"
# Without -Port, the available ports are listed.
param([string]$Port, [string]$File = (Join-Path $PSScriptRoot 'simulated-hits.csv'))
$ErrorActionPreference = 'Stop'

Add-Type -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Threading;

public static class HitPlayer
{
	[StructLayout(LayoutKind.Sequential, CharSet=CharSet.Unicode)]
	struct Caps
	{
		public ushort mid, pid;
		public uint version;
		[MarshalAs(UnmanagedType.ByValTStr, SizeConst=32)] public string name;
		public ushort technology, voices, notes, channelMask;
		public uint support;
	}

	[DllImport("winmm.dll")] static extern uint midiOutGetNumDevs();
	[DllImport("winmm.dll", CharSet=CharSet.Unicode)] static extern uint midiOutGetDevCapsW(UIntPtr id, out Caps caps, uint size);
	[DllImport("winmm.dll")] static extern uint midiOutOpen(out IntPtr handle, uint id, IntPtr callback, IntPtr instance, uint flags);
	[DllImport("winmm.dll")] static extern uint midiOutShortMsg(IntPtr handle, uint msg);
	[DllImport("winmm.dll")] static extern uint midiOutClose(IntPtr handle);
	[DllImport("winmm.dll")] static extern uint timeBeginPeriod(uint ms);
	[DllImport("winmm.dll")] static extern uint timeEndPeriod(uint ms);

	public static string[] Ports()
	{
		var names = new List<string>();
		for (uint i=0; i<midiOutGetNumDevs(); ++i)
		{
			Caps caps;
			names.Add(midiOutGetDevCapsW(new UIntPtr(i), out caps, (uint)Marshal.SizeOf(typeof(Caps)))==0 ? caps.name : "");
		}
		return names.ToArray();
	}

	// Returns the worst delay in ms
	public static double Play(int port, int[] times, uint[] messages)
	{
		IntPtr handle;
		uint error = midiOutOpen(out handle, (uint)port, IntPtr.Zero, IntPtr.Zero, 0);
		if (error!=0) throw new Exception("Cannot open the MIDI port (error "+error+")");
		timeBeginPeriod(1);
		double worst = 0;
		try
		{
			var clock = Stopwatch.StartNew();
			for (int i=0; i<times.Length; ++i)
			{
				while (times[i]-clock.Elapsed.TotalMilliseconds>2) Thread.Sleep(1);
				while (clock.Elapsed.TotalMilliseconds<times[i]) Thread.SpinWait(50);
				error = midiOutShortMsg(handle, messages[i]);
				if (error!=0) throw new Exception("Cannot send the hit (error "+error+")");
				worst = Math.Max(worst, clock.Elapsed.TotalMilliseconds-times[i]);
				// Note off, as a drum module does
				midiOutShortMsg(handle, (messages[i] & 0xFFFF) - 0x10);
			}
		}
		finally
		{
			timeEndPeriod(1);
			midiOutClose(handle);
		}
		return worst;
	}
}
'@

$ports = @([HitPlayer]::Ports())
$index = -1
if ($Port)
{
	$index = [array]::IndexOf($ports, $Port)
	if ($index -lt 0) { Write-Host "MIDI output port not found: $Port" }
}
if ($index -lt 0)
{
	Write-Host 'Available MIDI output ports:'
	$ports | ForEach-Object { Write-Host "  $_" }
	exit 1
}

$hits = @(Import-Csv $File | Sort-Object { [int]$_.time_ms })
if (-not $hits) { Write-Host "No hit in $File"; exit 1 }
$first = [int]$hits[0].time_ms
$times = [int[]]($hits | ForEach-Object { [int]$_.time_ms - $first })
$messages = [uint32[]]($hits | ForEach-Object { (0x90 + [int]$_.channel - 1) -bor ([int]$_.note -shl 8) -bor ([int]$_.velocity -shl 16) })
Write-Host "Playing $($hits.Count) hits into `"$Port`" ($([math]::Round($times[-1]/1000)) s)..."
$worst = [HitPlayer]::Play($index, $times, $messages)
Write-Host "Done, worst delay $([math]::Round($worst, 1)) ms"
