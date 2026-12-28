%% title: The speed pyramid
%% instructions: Two, three, four, then six hits for each click, and back. The click is the boss: when the feet are faster, the hands stay on it. It shows at once which speed is not regular. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 60
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd8 bda bd bda bd bda bd bda | \tuplet 3/2 { bd8 bda bd } \tuplet 3/2 { bda8 bd bda } \tuplet 3/2 { bd8 bda bd } \tuplet 3/2 { bda8 bd bda } |
    bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda | \tuplet 6/4 { bd16 bda bd bda bd bda } \tuplet 6/4 { bd16 bda bd bda bd bda } \tuplet 6/4 { bd16 bda bd bda bd bda } \tuplet 6/4 { bd16 bda bd bda bd bda } |
    \tuplet 6/4 { bd16 bda bd bda bd bda } \tuplet 6/4 { bd16 bda bd bda bd bda } \tuplet 6/4 { bd16 bda bd bda bd bda } \tuplet 6/4 { bd16 bda bd bda bd bda } | bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda |
    \tuplet 3/2 { bd8 bda bd } \tuplet 3/2 { bda8 bd bda } \tuplet 3/2 { bd8 bda bd } \tuplet 3/2 { bda8 bd bda } | bd8 bda bd bda bd bda bd bda |
    }
  >>
  \layout { }
}
