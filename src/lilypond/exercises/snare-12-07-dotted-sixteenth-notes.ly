%% title: Dotted sixteenth notes
%% instructions: Long, very short: the short one is just before the next one. The hands alternate, the right one begins. Goal: 90 % at 60 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 50 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8_"1" sn_"&" sn8_"2" sn_"&" sn16._"3" sn32 sn16._"&" sn32 sn4_"4" | sn4_"1" sn16_"2" sn_"e" sn_"&" sn_"a" sn8_"3" sn_"&" sn16._"4" sn32 sn16._"&" sn32 | \break
    sn16 sn sn sn sn16. sn32 sn16. sn32 sn16. sn32 sn16. sn32 sn16 sn sn sn | sn16. sn32 sn16. sn32 sn16. sn32 sn16. sn32 sn4 sn8 sn | \break
    sn16. sn32 sn16. sn32 sn4 sn16. sn32 sn16. sn32 sn8 sn | sn16. sn32 sn16. sn32 sn8 sn sn4 sn16. sn32 sn16. sn32 | \break
    sn16. sn32 sn16. sn32 sn16. sn32 sn16. sn32 sn16 sn sn sn sn16. sn32 sn16. sn32 | sn16. sn32 sn16. sn32 sn16 sn sn sn sn16 sn sn sn sn4 |
    \bar "|."
  }
  \layout { }
}
