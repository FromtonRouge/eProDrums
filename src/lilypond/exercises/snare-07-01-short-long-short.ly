%% title: Short, long, short
%% instructions: A syncopation in one beat: 1 e a. Nothing on the &. The hands alternate, the right one begins. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 70 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8_"1" sn_"&" sn8_"2" sn_"&" sn16_"3" sn8_"e" sn16_"a" sn16_"4" sn8_"e" sn16_"a" | sn16_"1" sn8_"e" sn16_"a" sn16_"2" sn8_"e" sn16_"a" sn4_"3" sn4_"4" | sn8 sn sn4 sn16 sn8 sn16 sn8 sn | sn4 sn16 sn8 sn16 sn16 sn8 sn16 sn4 | \break
    sn16 sn8 sn16 sn8 sn sn4 sn16 sn8 sn16 | sn16 sn8 sn16 sn4 sn8 sn sn16 sn8 sn16 | sn16 sn8 sn16 sn16 sn8 sn16 sn8 sn sn16 sn8 sn16 | sn8 sn sn16 sn8 sn16 sn16 sn8 sn16 sn4 |
    \bar "|."
  }
  \layout { }
}
