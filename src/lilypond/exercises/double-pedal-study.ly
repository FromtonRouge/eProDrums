%% title: Study: double pedal
%% instructions: All the list in one song: walk of the feet, gallop, double bass, holes, triplets and a last fill with the four limbs. Learn it four measures at a time. When you can play it at the goal, most of the metal songs are open to you. Goal: 90 % at 105 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 75
    cymc4 cymr cymr cymr | \repeat volta 3 { cymr4 <cymr sn> cymr <cymr sn> | \textEndMark "x 3" } cymc4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | } \repeat volta 2 { cymc4 <cymc sn> cymc <cymc sn> | } \break
    \repeat volta 2 { cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | } \repeat volta 2 { cymr4 cymr <cymr sn> cymr | } \break
    \repeat volta 2 { cymr4 cymr <cymr sn> cymr | } cymc4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    sn16 sn s8 sn16 sn s8 sn16 sn s8 sn16 sn s8 | sn16 tomfl s8 sn16 tomfl s8 tomh16 tomfl s8 sn16 sn s8 | cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd8 bda bd bda bd bda bd bda | \repeat volta 3 { bd8 bda bd bda bd bda bd bda | } bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda | bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda |
    \repeat volta 2 { bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda | } \repeat volta 2 { bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda | }
    \repeat volta 2 { bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda | } \repeat volta 2 { bd16 bda bd s bd16 bda bd s bd16 bda bd s bd16 bda bd s | }
    \repeat volta 2 { bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda | } \tuplet 3/2 { bd8 bda bd } \tuplet 3/2 { bda8 bd bda } \tuplet 3/2 { bd8 bda bd } \tuplet 3/2 { bda8 bd bda } | \tuplet 3/2 { bd8 bda bd } \tuplet 3/2 { bda8 bd bda } \tuplet 3/2 { bd8 bda bd } \tuplet 3/2 { bda8 bd bda } |
    s8 bd16 bda s8 bd16 bda s8 bd16 bda s8 bd16 bda | s8 bd16 bda s8 bd16 bda s8 bd16 bda s8 bd16 bda | bd1 |
    }
  >>
  \layout { }
}
