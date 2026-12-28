%% title: Repeat bars
%% instructions: A thick bar with two dots on its left: go back to the bar with the dots on its right, and play this part again. One time only, except if a number is written: x 3 means three times in all. The cursor shows you the way. Goal: 90 % at 60 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60
    \repeat volta 2 { bd4 sn bd sn | bd4 sn sn sn | } \repeat volta 3 { hhc4 hhc hhc hhc | \textEndMark "x 3" } \repeat volta 2 { sn4 r sn r | bd4 bd bd r | }
  }
  \layout { }
}
