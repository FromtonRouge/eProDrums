%% title: Everything, with rests
%% instructions: Every kind of silence. Count without stopping. The hands alternate, the right one begins. Goal: 90 % at 65 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 55 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8 sn \tuplet 6/4 { r8 sn16 sn sn sn } \tuplet 3/2 { r8 sn sn } r16 sn32 sn sn8 | \tuplet 3/2 { sn8 r sn } r8. sn16 \tuplet 6/4 { r8 sn16 sn sn sn } r4 | \break
    \tuplet 6/4 { r8 sn16 sn sn sn } sn8 sn r16 sn sn sn \tuplet 6/4 { r8 sn16 sn sn sn } | r8 sn32 sn sn sn r4 r8 sn r16 sn8 sn16 | \break
    r16 sn32 sn sn8 r8 \tuplet 3/2 { sn16 sn sn } r8 sn32 sn sn sn sn8 sn | sn4 r16 sn sn sn r16 sn8 sn16 \tuplet 3/2 { sn8 r sn } | \break
    r8 \tuplet 3/2 { sn16 sn sn } r8 sn r8. sn16 sn4 | r16 sn8 sn16 r16 sn32 sn sn8 sn8 sn r8 sn16 sn | \break
    \tuplet 3/2 { r8 sn sn } r8 sn16 sn sn4 \tuplet 3/2 { r8 sn sn } | r4 \tuplet 3/2 { r8 sn sn } r8 \tuplet 3/2 { sn16 sn sn } r16 sn sn sn | \break
    r8. sn16 r16 sn8 sn16 r4 r8 \tuplet 3/2 { sn16 sn sn } | r8 sn \tuplet 3/2 { sn8 r sn } r16 sn32 sn sn8 sn4 | \break
    r8 sn16 sn r8 sn32 sn sn sn \tuplet 3/2 { sn8 r sn } sn8 sn | r16 sn sn sn sn8 sn r8 sn16 sn r8. sn16 | \break
    r16 sn8 sn16 sn4 r16 sn32 sn sn8 r8 sn | r8 sn r8 sn32 sn sn sn r16 sn sn sn sn4 |
    \bar "|."
  }
  \layout { }
}
