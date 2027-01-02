%% title: Eighth note, then dotted quarter note
%% instructions: The two hits are close, then a long wait. The hands alternate, the right one begins. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 80 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8_"1" sn_"&" sn8_"2" sn_"&" sn8_"3" sn4._"&" | sn8_"1" sn4._"&" sn8_"3" sn_"&" sn8_"4" sn_"&" | sn8 sn4. sn4 sn4 | sn8 sn4. sn8 sn4. | \break
    sn4 sn8 sn4. sn4 | sn8 sn sn4 sn8 sn4. | sn8 sn sn8 sn4. sn8 sn | sn8 sn sn8 sn4. sn4 |
    \bar "|."
  }
  \layout { }
}
