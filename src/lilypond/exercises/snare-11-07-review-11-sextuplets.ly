%% title: Review 11: sextuplets
%% instructions: Everything of this chapter. Play this one first if you want: if it is right, go to the next chapter. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    \tuplet 6/4 { sn8 sn16 sn sn sn } sn16 sn sn sn r8 \tuplet 3/2 { sn16 sn sn } sn8 sn | \tuplet 3/2 { sn16 sn sn } sn8 sn8 sn \tuplet 6/4 { r16 sn sn sn sn sn } sn16 sn sn sn | \break
    \tuplet 6/4 { r8 sn16 sn sn sn } \tuplet 6/4 { r8 sn16 sn sn sn } r4 \tuplet 6/4 { sn8 sn16 sn sn sn } | \tuplet 6/4 { r16 sn sn sn sn sn } \tuplet 3/2 { sn16 sn sn } sn8 \tuplet 3/2 { sn16 sn sn } sn8 sn4 | \break
    r4 \tuplet 6/4 { r8 sn16 sn sn sn } sn8 sn16 sn \tuplet 6/4 { sn8 sn16 sn sn sn } | r8 \tuplet 3/2 { sn16 sn sn } \tuplet 6/4 { r16 sn sn sn sn sn } sn8 sn sn8 \tuplet 3/2 { sn16 sn sn } | \break
    sn8 \tuplet 3/2 { sn16 sn sn } \tuplet 6/4 { sn8 sn16 sn sn sn } \tuplet 6/4 { sn16 sn sn sn sn sn } r4 | \tuplet 6/4 { sn8 sn16 sn sn sn } sn8 sn r8 \tuplet 3/2 { sn16 sn sn } \tuplet 6/4 { sn16 sn sn8 sn16 sn } | \break
    \tuplet 6/4 { sn16 sn sn sn sn8 } sn8 \tuplet 3/2 { sn16 sn sn } sn4 \tuplet 6/4 { r16 sn sn sn sn sn } | \tuplet 3/2 { sn16 sn sn } sn8 r4 \tuplet 6/4 { sn16 sn sn sn sn8 } \tuplet 6/4 { sn16 sn sn sn sn sn } | \break
    sn4 \tuplet 6/4 { sn16 sn sn sn sn sn } \tuplet 6/4 { sn8 sn16 sn sn sn } \tuplet 3/2 { sn16 sn sn } sn8 | \tuplet 6/4 { sn16 sn sn8 sn16 sn } sn4 sn8 \tuplet 3/2 { sn16 sn sn } \tuplet 6/4 { r8 sn16 sn sn sn } | \break
    sn8 sn \tuplet 6/4 { sn16 sn sn sn sn8 } \tuplet 6/4 { r8 sn16 sn sn sn } r8 \tuplet 3/2 { sn16 sn sn } | \tuplet 6/4 { sn16 sn sn sn sn sn } r8 \tuplet 3/2 { sn16 sn sn } \tuplet 6/4 { sn16 sn sn8 sn16 sn } sn8 sn | \break
    r4 \tuplet 6/4 { sn16 sn sn8 sn16 sn } \tuplet 6/4 { r16 sn sn sn sn sn } \tuplet 6/4 { sn16 sn sn sn sn8 } | sn16 sn sn sn \tuplet 3/2 { sn16 sn sn } sn8 \tuplet 6/4 { sn8 sn16 sn sn sn } sn4 |
    \bar "|."
  }
  \layout { }
}
