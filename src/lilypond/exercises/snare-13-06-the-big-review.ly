%% title: The big review
%% instructions: All the rhythms that you know, in one long exercise. Congratulations if you are here. The hands alternate, the right one begins. Goal: 90 % at 65 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 55 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8 sn sn8 sn4 sn8 sn8 \tuplet 3/2 { sn16 sn sn } | sn4. sn8 r16 sn8 sn16 sn8 sn | \break
    \tuplet 3/2 { sn4 sn sn } sn8 sn sn8 sn16 sn32 sn | sn16 sn8 sn16 sn4 sn8 sn4 sn8 | \break
    r8 sn \tuplet 3/2 { sn4 sn sn } r4 | r4 sn16 sn sn sn sn4. sn8 | \break
    \tuplet 6/4 { sn16 sn sn sn sn sn } sn16. sn32 sn16. sn32 r4 r16 sn sn sn | sn8 sn \tuplet 6/4 { sn8 sn16 sn sn sn } \tuplet 3/2 { sn8 sn sn } sn16 sn32 sn sn8 | \break
    sn8 sn16 sn32 sn \tuplet 6/4 { sn16 sn sn sn sn8 } sn8 sn r8 sn16 sn | sn4 r8 sn32 sn sn sn \tuplet 3/2 { sn4 sn8 } sn16 sn sn8 | \break
    sn8. sn16 \tuplet 3/2 { sn8 sn4 } sn4 \tuplet 3/2 { sn8 r sn } | \tuplet 3/2 { sn8 r sn } sn8. sn16 \tuplet 3/2 { sn8 r sn } r4 | \break
    sn8 sn32 sn sn sn sn4 r8 \tuplet 3/2 { sn16 sn sn } r8 sn32 sn sn sn | sn8 \tuplet 3/2 { sn16 sn sn } sn32 sn sn sn sn8 \tuplet 3/2 { r8 sn sn } sn4 | \break
    \tuplet 3/2 { sn8 sn4 } sn8 sn16 sn sn8 sn16 sn32 sn sn8 sn | sn4 sn8 sn16 sn32 sn sn16. sn32 sn16. sn32 \tuplet 6/4 { sn16 sn sn sn sn sn } | \break
    sn16 sn32 sn sn8 sn32 sn sn sn sn sn sn sn r4 r8 sn | sn16 sn sn sn sn8 sn32 sn sn sn sn8. sn16 sn4 | \break
    r8 \tuplet 3/2 { sn16 sn sn } sn4 sn32 sn sn sn sn sn sn sn sn32 sn sn sn sn8 | sn32 sn sn sn sn8 r4 sn16 sn8 sn16 r16 sn8 sn16 | \break
    \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn8 r sn } sn8 sn sn8 sn16 sn | sn16. sn32 sn16. sn32 sn8 sn r8 sn32 sn sn sn sn16 sn8 sn16 | \break
    sn32 sn sn sn sn sn sn sn sn16 sn32 sn sn8 \tuplet 6/4 { sn8 sn16 sn sn sn } sn8 sn | \tuplet 6/4 { sn16 sn sn sn sn8 } r16 sn sn sn sn4 \tuplet 3/2 { r8 sn sn } | \break
    sn4 r8 sn sn32 sn sn sn sn8 \tuplet 3/2 { sn4 sn8 } | sn8 sn16 sn \tuplet 3/2 { sn8 sn sn } r8 sn16 sn r4 | \break
    r8 sn16 sn sn8 sn r8 sn sn8. sn16 | r16 sn sn sn r4 sn16 sn sn8 sn16 sn sn sn | \break
    r4 r16 sn8 sn16 \tuplet 3/2 { sn8 sn4 } r8 \tuplet 3/2 { sn16 sn sn } | r4 r8 \tuplet 3/2 { sn16 sn sn } sn16 sn32 sn sn8 \tuplet 3/2 { sn8 sn sn } | \break
    r16 sn8 sn16 \tuplet 6/4 { sn16 sn sn sn sn sn } r4 \tuplet 6/4 { sn8 sn16 sn sn sn } | sn16 sn sn8 sn16 sn8 sn16 sn8 sn32 sn sn sn sn4 |
    \bar "|."
  }
  \layout { }
}
