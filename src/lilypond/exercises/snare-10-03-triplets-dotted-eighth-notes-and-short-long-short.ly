%% title: Triplets, dotted eighth notes and short, long, short
%% instructions: 1 . . a is later than the last hit of a triplet. Hear the difference. The hands alternate, the right one begins. Goal: 90 % at 85 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 75 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    \tuplet 3/2 { sn8 sn sn } sn8. sn16 sn4 \tuplet 3/2 { sn4 sn8 } | \tuplet 3/2 { sn4 sn8 } \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn4 sn8 } sn8 sn | sn4 sn16 sn8 sn16 sn8. sn16 sn8. sn16 | sn16 sn8 sn16 sn8 sn sn16 sn8 sn16 sn16 sn8 sn16 | \break
    sn8 sn sn8. sn16 \tuplet 3/2 { sn4 sn8 } \tuplet 3/2 { sn4 sn8 } | sn8. sn16 \tuplet 3/2 { sn4 sn8 } sn16 sn8 sn16 sn4 | \tuplet 3/2 { sn4 sn8 } sn4 sn8. sn16 sn16 sn8 sn16 | sn16 sn8. \tuplet 3/2 { sn4 sn8 } sn16 sn8. sn4 |
    \bar "|."
  }
  \layout { }
}
