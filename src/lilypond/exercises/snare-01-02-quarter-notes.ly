%% title: Quarter notes
%% instructions: One hit on each beat. Listen: your hit and the click are only one sound. The hands alternate, the right one begins. Goal: 90 % at 100 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 90 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4_"1" sn4_"2" sn4_"3" sn4_"4" | sn4 sn4 sn4 sn4 | sn4 sn4 sn4 sn4 | sn4 sn4 sn4 sn4 | \break
    sn4 sn4 sn4 sn4 | sn4 sn4 sn4 sn4 | sn4 sn4 sn4 sn4 | sn4 sn4 sn4 sn4 |
    \bar "|."
  }
  \layout { }
}
