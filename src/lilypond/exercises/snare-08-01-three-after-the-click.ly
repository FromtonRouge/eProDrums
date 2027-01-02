%% title: Three after the click
%% instructions: The rest is on the click, then three hits: e & a. The hands alternate, the right one begins. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 70 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8_"1" sn_"&" r16_"2" sn_"e" sn_"&" sn_"a" sn8_"3" sn_"&" sn8_"4" sn_"&" | r16_"1" sn_"e" sn_"&" sn_"a" r16_"2" sn_"e" sn_"&" sn_"a" sn4_"3" sn4_"4" | sn4 sn8 sn r16 sn sn sn r16 sn sn sn | sn4 r16 sn sn sn r16 sn sn sn sn8 sn | \break
    r16 sn sn sn sn8 sn sn4 r16 sn sn sn | r16 sn sn sn sn4 r16 sn sn sn r16 sn sn sn | r16 sn sn sn r16 sn sn sn sn8 sn r16 sn sn sn | sn8 sn sn4 r16 sn sn sn sn4 |
    \bar "|."
  }
  \layout { }
}
