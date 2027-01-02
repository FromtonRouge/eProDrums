%% title: Eighth notes and quarter notes
%% instructions: The quarter notes seem slow after the eighth notes: keep counting the &. The hands alternate, the right one begins. Goal: 90 % at 100 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 90 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4_"1" sn4_"2" sn8_"3" sn_"&" sn8_"4" sn_"&" | sn4_"1" sn8_"2" sn_"&" sn8_"3" sn_"&" sn4_"4" | sn8 sn sn4 sn4 sn8 sn | sn8 sn sn8 sn sn8 sn sn4 | \break
    sn4 sn8 sn sn8 sn sn8 sn | sn8 sn sn8 sn sn4 sn8 sn | sn8 sn sn4 sn8 sn sn8 sn | sn8 sn sn8 sn sn4 sn4 |
    \bar "|."
  }
  \layout { }
}
