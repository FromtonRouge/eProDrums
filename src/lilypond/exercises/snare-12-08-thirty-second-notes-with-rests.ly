%% title: Thirty-second notes with rests
%% instructions: Quick hits after a silence. The hands alternate, the right one begins. Goal: 90 % at 60 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 50 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn16_"1" sn_"e" sn_"&" sn_"a" r8. sn32_"a" sn r8. sn32_"a" sn sn8_"4" sn_"&" | sn8_"1" sn_"&" r16 sn32_"e" sn sn8_"&" r16 sn32_"e" sn sn8_"&" sn16_"4" sn_"e" sn_"&" sn_"a" | \break
    r8 sn32 sn sn sn r16 sn32 sn sn8 r8 sn32 sn sn sn sn4 | r16 sn32 sn sn8 sn8 sn r8. sn32 sn r16 sn32 sn sn8 | \break
    r8. sn32 sn r8 sn32 sn sn sn sn8 sn r8 sn32 sn sn sn | sn4 r8. sn32 sn r16 sn32 sn sn8 r8. sn32 sn | \break
    r16 sn32 sn sn8 sn4 r8 sn32 sn sn sn r8. sn32 sn | r8 sn32 sn sn sn r8 sn32 sn sn sn sn16 sn sn sn sn4 |
    \bar "|."
  }
  \layout { }
}
