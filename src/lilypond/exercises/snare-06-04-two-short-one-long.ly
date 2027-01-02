%% title: Two short, one long
%% instructions: Two sixteenth notes, then an eighth note: 1 e &. The hands alternate, the right one begins. Goal: 90 % at 85 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 75 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4_"1" sn8_"2" sn_"&" sn8_"3" sn_"&" sn16_"4" sn_"e" sn8_"&" | sn16_"1" sn_"e" sn8_"&" sn16_"2" sn_"e" sn8_"&" sn4_"3" sn4_"4" | sn8 sn sn16 sn sn8 sn16 sn sn8 sn8 sn | sn8 sn sn16 sn sn8 sn16 sn sn8 sn4 | \break
    sn16 sn sn8 sn8 sn sn4 sn16 sn sn8 | sn16 sn sn8 sn4 sn16 sn sn8 sn8 sn | sn16 sn sn8 sn4 sn16 sn sn8 sn16 sn sn8 | sn4 sn16 sn sn8 sn8 sn sn4 |
    \bar "|."
  }
  \layout { }
}
