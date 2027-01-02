%% title: Review 9: triplets
%% instructions: Everything of this chapter. Play this one first if you want: if it is right, go to the next chapter. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 80 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8 sn \tuplet 3/2 { sn4 sn8 } \tuplet 3/2 { sn8 sn4 } \tuplet 3/2 { sn8 sn4 } | sn4 \tuplet 3/2 { sn8 r sn } \tuplet 3/2 { sn8 r sn } \tuplet 3/2 { sn4 sn8 } | \tuplet 3/2 { sn8 sn4 } \tuplet 3/2 { sn4 sn8 } \tuplet 3/2 { sn4 sn8 } sn8 sn | \tuplet 3/2 { sn8 sn4 } \tuplet 3/2 { sn8 r sn } \tuplet 3/2 { sn8 sn sn } r4 | \break
    \tuplet 3/2 { sn8 r sn } sn8 sn \tuplet 3/2 { r8 sn sn } \tuplet 3/2 { sn8 sn r } | \tuplet 3/2 { sn8 sn r } r4 \tuplet 3/2 { sn4 sn8 } \tuplet 3/2 { r8 sn sn } | \tuplet 3/2 { sn4 sn8 } \tuplet 3/2 { sn8 sn r } sn4 \tuplet 3/2 { sn4 sn8 } | \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { r8 sn sn } \tuplet 3/2 { sn8 r sn } sn4 | \break
    \tuplet 3/2 { r8 sn sn } sn4 \tuplet 3/2 { sn8 sn r } \tuplet 3/2 { sn8 sn r } | \tuplet 3/2 { sn8 r sn } \tuplet 3/2 { sn8 sn4 } r4 \tuplet 3/2 { r8 sn sn } | sn8 sn \tuplet 3/2 { sn8 sn r } \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn8 r sn } | \tuplet 3/2 { sn4 sn8 } sn4 \tuplet 3/2 { sn8 sn4 } \tuplet 3/2 { sn8 sn sn } | \break
    \tuplet 3/2 { sn8 sn r } \tuplet 3/2 { r8 sn sn } sn8 sn \tuplet 3/2 { sn8 sn4 } | r4 \tuplet 3/2 { sn8 sn4 } \tuplet 3/2 { sn8 sn r } \tuplet 3/2 { sn8 r sn } | \tuplet 3/2 { r8 sn sn } \tuplet 3/2 { sn8 sn sn } sn8 sn \tuplet 3/2 { sn8 sn sn } | \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn8 sn4 } sn4 |
    \bar "|."
  }
  \layout { }
}
