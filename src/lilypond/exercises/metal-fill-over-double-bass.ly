%% title: Fills: over the double bass
%% instructions: The feet do not stop: the hands play the fill above them. The right hand is with the right foot, so the eighth notes help you. Learn the hands alone, then the feet, then only the first beat of both. Double pedal needed. Goal: 90 % at 110 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 70
    \repeat volta 2 { sn8 tomfl sn tomfl sn16 sn tomfl tomfl <sn tomfl>4 | } \break
    \repeat volta 2 { cymc4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | sn8 tomfl sn tomfl sn16 sn tomfl tomfl <sn tomfl>4 | } \break
    \repeat volta 2 { <sn tomfl>4 sn8 sn <sn tomfl>4 sn8 tomfl | } \break
    \repeat volta 2 { cymc4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | <sn tomfl>4 sn8 sn <sn tomfl>4 sn8 tomfl | } cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 2 { bd16 bda bd bda bd bda bd bda bd bda bd bda bd bda bd bda | }
    \repeat volta 2 { bd16 bda bd bda bd bda bd bda bd bda bd bda bd bda bd bda | bd16 bda bd bda bd bda bd bda bd bda bd bda bd bda bd bda |
    bd16 bda bd bda bd bda bd bda bd bda bd bda bd bda bd bda | bd16 bda bd bda bd bda bd bda bd bda bd bda bd bda bd bda | }
    \repeat volta 2 { bd16 bda bd bda bd bda bd bda bd bda bd bda bd bda bd bda | }
    \repeat volta 2 { bd16 bda bd bda bd bda bd bda bd bda bd bda bd bda bd bda | bd16 bda bd bda bd bda bd bda bd bda bd bda bd bda bd bda |
    bd16 bda bd bda bd bda bd bda bd bda bd bda bd bda bd bda | bd16 bda bd bda bd bda bd bda bd bda bd bda bd bda bd bda | } bd1 |
    }
  >>
  \layout { }
}
