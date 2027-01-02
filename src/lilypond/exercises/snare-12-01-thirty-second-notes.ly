%% title: Thirty-second notes
%% instructions: Three lines: eight hits for one beat. Slow click, small movements, relaxed hands. The hands alternate, the right one begins. Goal: 90 % at 60 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 50 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4_"1" sn4_"2" sn32_"3" sn sn_"e" sn sn_"&" sn sn_"a" sn sn8_"4" sn_"&" | sn8_"1" sn_"&" sn8_"2" sn_"&" sn32_"3" sn sn_"e" sn sn_"&" sn sn_"a" sn sn32_"4" sn sn_"e" sn sn_"&" sn sn_"a" sn | \break
    sn4 sn32 sn sn sn sn sn sn sn sn4 sn8 sn | sn8 sn sn4 sn32 sn sn sn sn sn sn sn sn4 | \break
    sn32 sn sn sn sn sn sn sn sn8 sn sn32 sn sn sn sn sn sn sn sn32 sn sn sn sn sn sn sn | sn32 sn sn sn sn sn sn sn sn32 sn sn sn sn sn sn sn sn8 sn sn32 sn sn sn sn sn sn sn | \break
    sn32 sn sn sn sn sn sn sn sn32 sn sn sn sn sn sn sn sn4 sn32 sn sn sn sn sn sn sn | sn32 sn sn sn sn sn sn sn sn32 sn sn sn sn sn sn sn sn8 sn sn4 |
    \bar "|."
  }
  \layout { }
}
