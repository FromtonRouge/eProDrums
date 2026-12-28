%% title: Metal: double bass beat
%% instructions: The feet play all the sixteenth notes under a simple beat. The right hand is with the right foot: use it as a guide. If the snare moves away from the feet, play the feet and the snare only. Double pedal needed. Goal: 90 % at 110 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 70
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | \break
    cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | \break
    cymc4 <cymc sn> cymc <cymc sn> | cymc4 <cymc sn> cymc <cymc sn> | cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd16 bda bd bda bd4 bd16 bda bd bda bd4 | bd16 bda bd bda bd4 bd16 bda bd bda bd4 |
    bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda  | bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda  |
    bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda  | bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda  |
    bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda  | bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda  |
    bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda  | bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda  | bd1 |
    }
  >>
  \layout { }
}
