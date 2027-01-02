%% title: Dotted eighth note, then sixteenth note
%% instructions: The second hit is just before the next click: 1, then a. The hands alternate, the right one begins. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 70 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4_"1" sn8._"2" sn16_"a" sn4_"3" sn4_"4" | sn8._"1" sn16_"a" sn8_"2" sn_"&" sn8_"3" sn_"&" sn4_"4" | sn8 sn sn8. sn16 sn8. sn16 sn8 sn | sn8. sn16 sn4 sn8 sn sn8. sn16 | \break
    sn8. sn16 sn8 sn sn8. sn16 sn8. sn16 | sn8. sn16 sn4 sn8. sn16 sn8. sn16 | sn8. sn16 sn8. sn16 sn4 sn8. sn16 | sn8 sn sn8. sn16 sn8. sn16 sn4 |
    \bar "|."
  }
  \layout { }
}
