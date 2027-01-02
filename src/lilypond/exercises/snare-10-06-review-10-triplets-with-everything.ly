%% title: Review 10: triplets with everything
%% instructions: Everything of this chapter. Play this one first if you want: if it is right, go to the next chapter. Goal: 90 % at 85 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 75 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4 \tuplet 3/2 { sn4 sn sn } \tuplet 3/2 { sn8 sn4 } | \tuplet 3/2 { sn4 sn sn } \tuplet 3/2 { sn8 r sn } sn8 sn | \tuplet 3/2 { sn4 sn8 } \tuplet 3/2 { sn4 sn8 } \tuplet 3/2 { sn8 sn sn } r4 | sn8. sn16 sn8 sn sn16 sn sn8 sn16 sn8 sn16 | \break
    sn8 sn sn8 sn16 sn \tuplet 3/2 { sn8 sn4 } sn8. sn16 | \tuplet 3/2 { sn8 sn4 } sn16 sn sn8 sn8 sn \tuplet 3/2 { sn4 sn8 } | sn16 sn sn sn \tuplet 3/2 { sn8 r sn } r4 \tuplet 3/2 { sn8 r sn } | sn8 sn16 sn \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn4 sn8 } sn4 | \break
    \tuplet 3/2 { sn8 r sn } sn16 sn8 sn16 sn16 sn sn sn r4 | \tuplet 3/2 { sn8 sn sn } sn4 sn16 sn8 sn16 sn16 sn sn8 | sn16 sn8 sn16 \tuplet 3/2 { r8 sn sn } r4 sn8 sn16 sn | sn16 sn sn8 sn8. sn16 sn8 sn16 sn r4 | \break
    sn4 \tuplet 3/2 { sn4 sn8 } sn8. sn16 \tuplet 3/2 { r8 sn sn } | \tuplet 3/2 { r8 sn sn } sn16 sn sn sn sn4 sn16 sn sn sn | r4 \tuplet 3/2 { sn8 sn4 } \tuplet 3/2 { r8 sn sn } \tuplet 3/2 { sn8 sn sn } | r8 sn \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn8 sn4 } sn4 |
    \bar "|."
  }
  \layout { }
}
