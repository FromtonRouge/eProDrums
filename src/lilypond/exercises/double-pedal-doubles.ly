%% title: Two hits with each foot
%% instructions: R R L L: the second hit is made by the bounce of the pedal, with a small slide of the foot or a heel which goes down. Both hits must have the same volume. First as eighth notes, then twice as fast. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60
    \repeat volta 2 { cymr4 cymr cymr cymr | } \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | } \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | } \break
    \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | }
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 2 { bd8 bd bda bda bd bd bda bda | } \repeat volta 2 { bd8 bd bda bda bd bd bda bda | } \repeat volta 2 { bd16 bd bda bda bd4 bd16 bd bda bda bd4 | }
    \repeat volta 2 { bd16 bd bda bda bd16 bd bda bda bd16 bd bda bda bd16 bd bda bda | }
    }
  >>
  \layout { }
}
