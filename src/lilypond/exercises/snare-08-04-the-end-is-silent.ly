%% title: The end is silent
%% instructions: 1 e, or 1 e &, then silence. Stop at once. The hands alternate, the right one begins. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 70 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8_"1" sn_"&" sn4_"2" sn8_"3" sn_"&" sn16_"4" sn_"e" r8 | sn16_"1" sn_"e" sn_"&" r sn8_"2" sn_"&" sn16_"3" sn_"e" r8 sn4_"4" | sn4 sn16 sn r8 sn16 sn r8 sn16 sn sn r | sn16 sn sn r sn16 sn sn r sn4 sn16 sn sn r | \break
    sn16 sn r8 sn16 sn r8 sn16 sn sn r sn8 sn | sn16 sn sn r sn16 sn sn r sn16 sn r8 sn4 | sn16 sn r8 sn8 sn sn16 sn sn r sn16 sn r8 | sn16 sn r8 sn16 sn sn r sn16 sn sn r sn4 |
    \bar "|."
  }
  \layout { }
}
