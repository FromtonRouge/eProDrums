%% title: Triplets
%% instructions: Three hits for each click: the right foot begins the first beat, the left one begins the second. Listen to the hands, they tell you where the beat is. The last lines have six hits for each click. Goal: 90 % at 85 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 65
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \tuplet 3/2 { bd8 bda bd } bda4 \tuplet 3/2 { bd8 bda bd } bda4 | \tuplet 3/2 { bd8 bda bd } bda4 \tuplet 3/2 { bd8 bda bd } bda4 |
    \tuplet 3/2 { bd8 bda bd } \tuplet 3/2 { bda8 bd bda } \tuplet 3/2 { bd8 bda bd } \tuplet 3/2 { bda8 bd bda } | \tuplet 3/2 { bd8 bda bd } \tuplet 3/2 { bda8 bd bda } \tuplet 3/2 { bd8 bda bd } \tuplet 3/2 { bda8 bd bda } |
    \tuplet 3/2 { bd8 bda bd } \tuplet 3/2 { bda8 bd bda } \tuplet 3/2 { bd8 bda bd } \tuplet 3/2 { bda8 bd bda } | \tuplet 3/2 { bd8 bda bd } \tuplet 3/2 { bda8 bd bda } \tuplet 3/2 { bd8 bda bd } \tuplet 3/2 { bda8 bd bda } |
    \tuplet 6/4 { bd16 bda bd bda bd bda } bd4 \tuplet 6/4 { bda16 bd bda bd bda bd } bda4 | \tuplet 6/4 { bd16 bda bd bda bd bda } bd4 \tuplet 6/4 { bda16 bd bda bd bda bd } bda4 |
    }
  >>
  \layout { }
}
