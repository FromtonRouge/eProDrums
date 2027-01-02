%% title: Between the clicks
%% instructions: The rest is on the click, your hit is on the &. Say the number, play the &. The hands alternate, the right one begins. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 80 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4_"1" sn4_"2" r8_"3" sn_"&" sn4_"4" | r8_"1" sn_"&" r8_"2" sn_"&" sn4_"3" sn4_"4" | sn4 r8 sn r8 sn r8 sn | r8 sn sn4 sn4 r8 sn | \break
    r8 sn r8 sn r8 sn sn4 | r8 sn r8 sn sn4 r8 sn | r8 sn sn4 r8 sn r8 sn | sn4 r8 sn r8 sn sn4 |
    \bar "|."
  }
  \layout { }
}
