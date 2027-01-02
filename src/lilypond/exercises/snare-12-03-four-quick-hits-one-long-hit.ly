%% title: Four quick hits, one long hit
%% instructions: Half of the beat is quick: after an eighth note, or before it. The hands alternate, the right one begins. Goal: 90 % at 60 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 50 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4_"1" sn32_"2" sn sn_"e" sn sn8_"&" sn8_"3" sn32_"&" sn sn_"a" sn sn8_"4" sn_"&" | sn8_"1" sn_"&" sn8_"2" sn32_"&" sn sn_"a" sn sn4_"3" sn32_"4" sn sn_"e" sn sn8_"&" | \break
    sn8 sn32 sn sn sn sn8 sn32 sn sn sn sn32 sn sn sn sn8 sn4 | sn32 sn sn sn sn8 sn32 sn sn sn sn8 sn8 sn sn32 sn sn sn sn8 | \break
    sn8 sn32 sn sn sn sn4 sn8 sn32 sn sn sn sn8 sn32 sn sn sn | sn4 sn8 sn32 sn sn sn sn32 sn sn sn sn8 sn32 sn sn sn sn8 | \break
    sn32 sn sn sn sn8 sn8 sn sn32 sn sn sn sn8 sn8 sn32 sn sn sn | sn8 sn32 sn sn sn sn32 sn sn sn sn8 sn4 sn4 |
    \bar "|."
  }
  \layout { }
}
