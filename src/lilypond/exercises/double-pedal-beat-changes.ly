%% title: From a beat to the double bass
%% instructions: A rock beat with the right foot, then the double bass, without any change of the tempo. The left foot must already be on its pedal: put it there one beat before. Play the change alone until nobody hears it. Goal: 90 % at 115 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 80
    \repeat volta 2 { cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymc4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | } \repeat volta 2 { cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr4 <cymr sn> cymr <cymr sn> | } cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 2 { bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda |
    bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda | } \repeat volta 2 { bd4 s bd8 bd s4 | bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda | } bd1 |
    }
  >>
  \layout { }
}
