%% title: Rests
%% instructions: A rest is played too: count 1, 2, 3, 4 aloud and do not hurry the next hit. Each part is the same thing several times: listen to its rhythm. The hand which should have played stays in the air. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60
    \repeat volta 4 { sn4 r sn r | \textEndMark "x 4" } \repeat volta 4 { sn4 sn sn r | \textEndMark "x 4" } \repeat volta 4 { sn4 r r r | \textEndMark "x 4" } \repeat volta 4 { r4 sn r sn | \textEndMark "x 4" }
  }
  \layout { }
}
