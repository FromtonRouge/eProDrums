%% title: One foot, one hand
%% instructions: Bass drum on 1 and 3, snare on 2 and 4: this is the skeleton of nearly all the rock songs. On the last two lines they sometimes play together: you must hear only one sound. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60
    \repeat volta 4 { bd4 sn bd sn | \textEndMark "x 4" } \repeat volta 4 { bd4 <bd sn> bd <bd sn> | \textEndMark "x 4" } \repeat volta 2 { bd8 bd sn4 bd sn | bd4 sn bd8 bd sn4 | }
  }
  \layout { }
}
