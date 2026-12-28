%% title: Triplets
%% instructions: Three hits for each click: the right foot begins the first beat, the left one begins the second. Listen to the hands, they tell you where the beat is. The last lines have six hits for each click. Goal: 90 % at 85 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 65
    \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | } \repeat volta 4 { cymr4 <cymr sn> cymr <cymr sn> | \textEndMark "x 4" } \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | }
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 2 { \tuplet 3/2 { bd8 bda bd } bda4 \tuplet 3/2 { bd8 bda bd } bda4 | } \repeat volta 4 { \tuplet 3/2 { bd8 bda bd } \tuplet 3/2 { bda8 bd bda } \tuplet 3/2 { bd8 bda bd } \tuplet 3/2 { bda8 bd bda } | } \repeat volta 2 { \tuplet 6/4 { bd16 bda bd bda bd bda } bd4 \tuplet 6/4 { bda16 bd bda bd bda bd } bda4 | }
    }
  >>
  \layout { }
}
