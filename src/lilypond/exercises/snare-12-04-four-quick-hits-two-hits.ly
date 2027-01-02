%% title: Four quick hits, two hits
%% instructions: The same with two sixteenth notes in the other half. The hands alternate, the right one begins. Goal: 90 % at 60 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 50 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4_"1" sn8_"2" sn32_"&" sn sn_"a" sn sn32_"3" sn sn_"e" sn sn16_"&" sn_"a" sn32_"4" sn sn_"e" sn sn8_"&" | sn4_"1" sn32_"2" sn sn_"e" sn sn8_"&" sn16_"3" sn_"e" sn32_"&" sn sn_"a" sn sn8_"4" sn32_"&" sn sn_"a" sn | \break
    sn4 sn32 sn sn sn sn16 sn sn16 sn sn sn sn16 sn sn32 sn sn sn | sn4 sn16 sn sn32 sn sn sn sn32 sn sn sn sn8 sn32 sn sn sn sn16 sn | \break
    sn16 sn sn32 sn sn sn sn16 sn sn sn sn4 sn16 sn sn32 sn sn sn | sn32 sn sn sn sn16 sn sn32 sn sn sn sn16 sn sn16 sn sn32 sn sn sn sn4 | \break
    sn16 sn sn32 sn sn sn sn16 sn sn32 sn sn sn sn32 sn sn sn sn16 sn sn4 | sn16 sn sn sn sn32 sn sn sn sn16 sn sn8 sn32 sn sn sn sn4 |
    \bar "|."
  }
  \layout { }
}
