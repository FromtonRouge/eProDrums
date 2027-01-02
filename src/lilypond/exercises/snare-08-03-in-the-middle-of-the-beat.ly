%% title: In the middle of the beat
%% instructions: e &, then e a: nothing on the click. The hands alternate, the right one begins. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 70 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4_"1" r16_"2" sn_"e" sn8_"&" sn8_"3" sn_"&" r16_"4" sn8_"e" sn16_"a" | sn8_"1" sn_"&" r16_"2" sn8_"e" sn16_"a" r16_"3" sn8_"e" sn16_"a" r16_"4" sn_"e" sn8_"&" | sn8 sn r16 sn sn8 r16 sn sn8 r16 sn8 sn16 | r16 sn sn8 sn4 r16 sn8 sn16 sn4 | \break
    r16 sn sn8 r16 sn sn8 sn4 r16 sn sn8 | r16 sn8 sn16 r16 sn8 sn16 r16 sn sn8 sn8 sn | r16 sn8 sn16 sn8 sn r16 sn sn8 r16 sn8 sn16 | r16 sn sn8 r16 sn8 sn16 r16 sn8 sn16 sn4 |
    \bar "|."
  }
  \layout { }
}
