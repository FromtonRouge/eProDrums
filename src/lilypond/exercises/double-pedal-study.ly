%% title: Study: double pedal
%% instructions: All the list in one song: walk of the feet, gallop, double bass, holes, triplets and a last fill with the four limbs. Learn it four measures at a time. When you can play it at the goal, most of the metal songs are open to you. Goal: 90 % at 105 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 75
    cymc4 cymr cymr cymr | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymc4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymc4 <cymc sn> cymc <cymc sn> | cymc4 <cymc sn> cymc <cymc sn> | \break
    cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | \break
    cymr4 cymr <cymr sn> cymr | cymr4 cymr <cymr sn> cymr | \break
    cymr4 cymr <cymr sn> cymr | cymr4 cymr <cymr sn> cymr | \break
    cymc4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    sn16 sn s8 sn16 sn s8 sn16 sn s8 sn16 sn s8 | sn16 sn s8 tomh16 tomh s8 tomml16 tomml s8 tomfl16 tomfl s8 | cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd8 bda bd bda bd bda bd bda | bd8 bda bd bda bd bda bd bda |
    bd8 bda bd bda bd bda bd bda | bd8 bda bd bda bd bda bd bda |
    bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda | bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda |
    bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda | bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda |
    bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda | bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda |
    bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda | bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda |
    bd16 bda bd s bd16 bda bd s bd16 bda bd s bd16 bda bd s | bd16 bda bd s bd16 bda bd s bd16 bda bd s bd16 bda bd s |
    bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda | bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda |
    \tuplet 3/2 { bd8 bda bd } \tuplet 3/2 { bda8 bd bda } \tuplet 3/2 { bd8 bda bd } \tuplet 3/2 { bda8 bd bda } | \tuplet 3/2 { bd8 bda bd } \tuplet 3/2 { bda8 bd bda } \tuplet 3/2 { bd8 bda bd } \tuplet 3/2 { bda8 bd bda } |
    s8 bd16 bda s8 bd16 bda s8 bd16 bda s8 bd16 bda | s8 bd16 bda s8 bd16 bda s8 bd16 bda s8 bd16 bda | bd1 |
    }
  >>
  \layout { }
}
