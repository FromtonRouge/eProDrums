%% title: The hi-hat
%% instructions: The left foot keeps the hi-hat closed, only the right hand plays (the left one if you are left-handed). First quarter notes, then eighth notes. All the hits have the same sound. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    hhc4 hhc hhc hhc | hhc4 hhc hhc hhc | hhc4 hhc hhc hhc | hhc4 hhc hhc hhc | \break
    hhc8 hhc hhc hhc hhc hhc hhc hhc | hhc8 hhc hhc hhc hhc hhc hhc hhc | hhc8 hhc hhc hhc hhc hhc hhc hhc | hhc8 hhc hhc hhc hhc hhc hhc hhc | \break
    hhc4 hhc hhc8 hhc hhc hhc | hhc4 hhc hhc8 hhc hhc hhc | hhc8 hhc hhc hhc hhc hhc hhc hhc | hhc8 hhc hhc hhc hhc hhc hhc hhc |
    \bar "|."
  }
  \layout { }
}
