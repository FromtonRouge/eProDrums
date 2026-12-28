%% title: The bass drum
%% instructions: Only the right foot. Keep the same distance on the stool and push from the ankle or from the whole leg, but always in the same way. The eighth notes of the last line are the first difficulty: begin slowly. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    bd2 bd | bd2 bd | bd4 r bd r | bd4 r bd r | \break
    bd4 bd bd bd | bd4 bd bd bd | bd4 bd bd bd | bd4 bd bd bd | \break
    bd4 bd bd8 bd r4 | bd4 bd bd8 bd r4 | bd4 bd bd8 bd r4 | bd4 bd bd8 bd r4 |
    \bar "|."
  }
  \layout { }
}
