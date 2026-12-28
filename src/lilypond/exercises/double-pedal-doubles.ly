%% title: Two hits with each foot
%% instructions: R R L L: the second hit is made by the bounce of the pedal, with a small slide of the foot or a heel which goes down. Both hits must have the same volume. First as eighth notes, then twice as fast. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 60
    cymr4 cymr cymr cymr | cymr4 cymr cymr cymr | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd8 bd bda bda bd bd bda bda | bd8 bd bda bda bd bd bda bda |
    bd8 bd bda bda bd bd bda bda | bd8 bd bda bda bd bd bda bda |
    bd16 bd bda bda bd4 bd16 bd bda bda bd4 | bd16 bd bda bda bd4 bd16 bd bda bda bd4 |
    bd16 bd bda bda bd16 bd bda bda bd16 bd bda bda bd16 bd bda bda | bd16 bd bda bda bd16 bd bda bda bd16 bd bda bda bd16 bd bda bda |
    }
  >>
  \layout { }
}
