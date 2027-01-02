%% title: Two quick hits in the first half
%% instructions: Now on the click, or on the e. The hands alternate, the right one begins. Goal: 90 % at 60 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 50 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn16_"1" sn_"e" sn8_"&" sn16_"2" sn32_"e" sn sn8_"&" sn4_"3" sn8_"4" sn_"&" | sn4_"1" sn32_"2" sn sn16_"e" sn8_"&" sn16_"3" sn_"e" sn8_"&" sn32_"4" sn sn16_"e" sn8_"&" | \break
    sn16 sn32 sn sn8 sn16 sn sn8 sn16 sn32 sn sn8 sn4 | sn32 sn sn16 sn8 sn8 sn sn32 sn sn16 sn8 sn16 sn sn8 | \break
    sn8 sn sn32 sn sn16 sn8 sn32 sn sn16 sn8 sn16 sn32 sn sn8 | sn16 sn32 sn sn8 sn16 sn32 sn sn8 sn8 sn sn16 sn32 sn sn8 | \break
    sn32 sn sn16 sn8 sn4 sn16 sn32 sn sn8 sn32 sn sn16 sn8 | sn16 sn32 sn sn8 sn16 sn32 sn sn8 sn32 sn sn16 sn8 sn4 |
    \bar "|."
  }
  \layout { }
}
