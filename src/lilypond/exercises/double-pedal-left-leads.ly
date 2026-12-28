%% title: The left foot leads
%% instructions: The same walk, but the left foot is on the click. It is strange at first, and it repairs most of the irregular double basses. Change the leading foot without a hole on the last lines. Goal: 90 % at 110 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60
    \repeat volta 4 { cymr4 cymr cymr cymr | \textEndMark "x 4" } \repeat volta 4 { cymr4 <cymr sn> cymr <cymr sn> | \textEndMark "x 4" } \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | } \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | }
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 4 { bda8 bd bda bd bda bd bda bd | } \repeat volta 4 { bda8 bd bda bd bda bd bda bd | } \repeat volta 2 { bd8 bda bd bda bd bda bd bda | } \repeat volta 2 { bda8 bd bda bd bda bd bda bd | }
    }
  >>
  \layout { }
}
