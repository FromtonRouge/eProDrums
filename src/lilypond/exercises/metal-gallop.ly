%% title: Metal: the gallop
%% instructions: One long and two short bass drum hits: the rhythm of the guitars of the heavy metal. With a double pedal the last short one is for the left foot, as it is written. With a single one keep it slower. The hands stay on the clicks. Goal: 90 % at 120 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 80
    \repeat volta 4 { cymr4 <cymr sn> cymr <cymr sn> | \textEndMark "x 4" } \repeat volta 4 { cymr4 <cymr sn> cymr <cymr sn> | \textEndMark "x 4" } cymc4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | } cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 4 { bd8 bd16 bda s4 bd8 bd16 bda s4 | } \repeat volta 4 { bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda | } bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda |
    bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda | \repeat volta 2 { bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda | } bd1 |
    }
  >>
  \layout { }
}
