%% title: The bass drum
%% instructions: Only the right foot. Keep the same distance on the stool and push from the ankle or from the whole leg, but always in the same way. The eighth notes of the last line are the first difficulty: begin slowly. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60
    \repeat volta 2 { bd2 bd | } \repeat volta 2 { bd4 r bd r | } \repeat volta 4 { bd4 bd bd bd | \textEndMark "x 4" } \repeat volta 4 { bd4 bd bd8 bd r4 | \textEndMark "x 4" }
  }
  \layout { }
}
