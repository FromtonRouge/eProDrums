%% title: Three gallops
%% instructions: Three hits for each beat, but the long one moves: at the beginning, at the end, then in the middle. Sing the rhythm of the guitar before you play it. Each gallop always begins with the right foot. Goal: 90 % at 110 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 65
    \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | } \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | } \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | } \break
    \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | }
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 2 { bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda | } \repeat volta 2 { bd16 bda bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda bd8 | } \repeat volta 2 { bd16 bda8 bd16 bd16 bda8 bd16 bd16 bda8 bd16 bd16 bda8 bd16 | }
    \repeat volta 2 { bd8 bd16 bda bd16 bda bd8 bd8 bd16 bda bd16 bda bd8 | }
    }
  >>
  \layout { }
}
