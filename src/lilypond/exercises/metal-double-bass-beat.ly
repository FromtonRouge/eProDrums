%% title: Metal: double bass beat
%% instructions: The feet play all the sixteenth notes under a simple beat. The right hand is with the right foot: use it as a guide. If the snare moves away from the feet, play the feet and the snare only. Double pedal needed. Goal: 90 % at 110 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 70
    \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | } \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | } \break
    \repeat volta 4 { cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | \textEndMark "x 4" } \repeat volta 2 { cymc4 <cymc sn> cymc <cymc sn> | } cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 2 { bd16 bda bd bda bd4 bd16 bda bd bda bd4 | } \repeat volta 2 { bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda | }
    \repeat volta 4 { bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda | } \repeat volta 2 { bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda | } bd1 |
    }
  >>
  \layout { }
}
