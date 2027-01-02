%% title: One long, two short
%% instructions: An eighth note, then two sixteenth notes: 1 & a. The hands alternate, the right one begins. Goal: 90 % at 85 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 75 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4_"1" sn8_"2" sn16_"&" sn_"a" sn4_"3" sn4_"4" | sn8_"1" sn_"&" sn8_"2" sn_"&" sn8_"3" sn16_"&" sn_"a" sn8_"4" sn16_"&" sn_"a" | sn8 sn16 sn sn4 sn8 sn sn4 | sn8 sn16 sn sn4 sn8 sn16 sn sn8 sn | \break
    sn8 sn16 sn sn8 sn16 sn sn8 sn sn8 sn16 sn | sn8 sn16 sn sn8 sn sn8 sn16 sn sn8 sn16 sn | sn8 sn16 sn sn8 sn16 sn sn4 sn8 sn16 sn | sn8 sn sn8 sn16 sn sn8 sn16 sn sn4 |
    \bar "|."
  }
  \layout { }
}
