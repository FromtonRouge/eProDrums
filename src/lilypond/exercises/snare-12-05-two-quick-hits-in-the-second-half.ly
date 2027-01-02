%% title: Two quick hits in the second half
%% instructions: Only two thirty-second notes: on the &, or on the a. The hands alternate, the right one begins. Goal: 90 % at 60 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 50 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8_"1" sn16_"&" sn_"a" sn8_"2" sn16_"&" sn32_"a" sn sn4_"3" sn4_"4" | sn8_"1" sn32_"&" sn sn16_"a" sn8_"2" sn16_"&" sn_"a" sn8_"3" sn32_"&" sn sn16_"a" sn8_"4" sn_"&" | \break
    sn8 sn32 sn sn16 sn4 sn8 sn16 sn32 sn sn8 sn16 sn | sn8 sn sn8 sn32 sn sn16 sn8 sn16 sn sn8 sn16 sn32 sn | \break
    sn8 sn16 sn32 sn sn8 sn16 sn32 sn sn8 sn sn8 sn16 sn32 sn | sn8 sn16 sn32 sn sn8 sn sn8 sn32 sn sn16 sn8 sn32 sn sn16 | \break
    sn4 sn8 sn32 sn sn16 sn8 sn16 sn32 sn sn8 sn32 sn sn16 | sn8 sn16 sn32 sn sn8 sn32 sn sn16 sn8 sn16 sn32 sn sn4 |
    \bar "|."
  }
  \layout { }
}
