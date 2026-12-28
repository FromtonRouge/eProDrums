%% title: The left foot leads
%% instructions: The same walk, but the left foot is on the click. It is strange at first, and it repairs most of the irregular double basses. Change the leading foot without a hole on the last lines. Goal: 90 % at 110 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 60
    cymr4 cymr cymr cymr | cymr4 cymr cymr cymr | \break
    cymr4 cymr cymr cymr | cymr4 cymr cymr cymr | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bda8 bd bda bd bda bd bda bd | bda8 bd bda bd bda bd bda bd |
    bda8 bd bda bd bda bd bda bd | bda8 bd bda bd bda bd bda bd |
    bda8 bd bda bd bda bd bda bd | bda8 bd bda bd bda bd bda bd |
    bda8 bd bda bd bda bd bda bd | bda8 bd bda bd bda bd bda bd |
    bd8 bda bd bda bd bda bd bda | bd8 bda bd bda bd bda bd bda |
    bda8 bd bda bd bda bd bda bd | bda8 bd bda bd bda bd bda bd |
    }
  >>
  \layout { }
}
