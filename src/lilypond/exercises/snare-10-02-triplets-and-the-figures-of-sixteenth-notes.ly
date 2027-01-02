%% title: Triplets and the figures of sixteenth notes
%% instructions: The hits are not in the same places: change your count on the click, not before. The hands alternate, the right one begins. Goal: 90 % at 85 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 75 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4 \tuplet 3/2 { sn8 sn sn } sn16 sn sn sn \tuplet 3/2 { sn8 sn sn } | sn8 sn16 sn sn16 sn sn sn sn8 sn16 sn sn4 | sn8 sn16 sn sn8 sn16 sn \tuplet 3/2 { sn8 sn sn } sn8 sn | sn16 sn sn8 sn16 sn sn8 sn4 sn8 sn16 sn | \break
    sn8 sn \tuplet 3/2 { sn8 sn sn } sn8 sn16 sn sn16 sn sn8 | \tuplet 3/2 { sn8 sn sn } sn4 sn16 sn sn8 \tuplet 3/2 { sn8 sn sn } | sn16 sn sn8 sn8 sn16 sn sn8 sn sn8 sn16 sn | \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn8 sn sn } sn16 sn sn8 sn4 |
    \bar "|."
  }
  \layout { }
}
