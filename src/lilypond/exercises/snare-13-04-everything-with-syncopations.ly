%% title: Everything, with syncopations
%% instructions: Long notes between the clicks, and quick figures around them. The hands alternate, the right one begins. Goal: 90 % at 65 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 55 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4 sn4. sn8 r8 sn | r8 sn \tuplet 3/2 { sn4 sn sn } sn8 sn | \break
    sn8 sn32 sn sn sn sn4 sn8 sn4. | sn8 sn4 sn8 sn8 sn \tuplet 3/2 { sn8 sn sn } | \break
    sn4. sn8 \tuplet 3/2 { sn8 sn sn } sn4 | sn8 sn4. sn4 sn16 sn sn sn | \break
    sn8 sn sn8 sn4 sn8 sn8 sn32 sn sn sn | sn16 sn sn sn sn16 sn sn sn sn8 sn16 sn32 sn sn4 | \break
    \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn8 sn sn } sn8 sn sn8 sn32 sn sn sn | sn4 sn8 sn32 sn sn sn sn8 sn32 sn sn sn sn8 sn16 sn32 sn | \break
    sn8 sn32 sn sn sn sn8 sn \tuplet 6/4 { sn16 sn sn sn sn sn } \tuplet 6/4 { sn16 sn sn sn sn sn } | \tuplet 3/2 { sn8 sn sn } sn8 sn16 sn32 sn sn8 sn16 sn32 sn sn8 sn | \break
    sn8 sn16 sn32 sn \tuplet 6/4 { sn16 sn sn sn sn sn } sn4 \tuplet 6/4 { sn16 sn sn sn sn sn } | sn8 sn sn8 sn16 sn32 sn \tuplet 3/2 { sn8 sn sn } sn16 sn sn sn | \break
    \tuplet 6/4 { sn16 sn sn sn sn sn } sn8 sn sn16 sn sn sn \tuplet 3/2 { sn8 sn sn } | \tuplet 3/2 { sn4 sn sn } sn16 sn sn sn sn4 |
    \bar "|."
  }
  \layout { }
}
