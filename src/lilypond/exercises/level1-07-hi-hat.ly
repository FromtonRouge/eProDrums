%% title: The hi-hat
%% instructions: The left foot keeps the hi-hat closed, only the right hand plays (the left one if you are left-handed). First quarter notes, then eighth notes. All the hits have the same sound. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60
    \repeat volta 4 { hhc4 hhc hhc hhc | \textEndMark "x 4" } \repeat volta 4 { hhc8 hhc hhc hhc hhc hhc hhc hhc | \textEndMark "x 4" } \repeat volta 2 { hhc4 hhc hhc8 hhc hhc hhc | } \repeat volta 2 { hhc8 hhc hhc hhc hhc hhc hhc hhc | }
  }
  \layout { }
}
