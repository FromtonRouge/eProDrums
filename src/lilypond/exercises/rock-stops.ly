%% title: Hard rock: stops with the band
%% instructions: The whole band stops, and hits together. During the rests keep the beat with the left foot or with your head, and stop the cymbal with the hand if you can. The return on the 1 must be sure. Goal: 90 % at 115 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 85
    cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \break
    cymc4 r cymc8 cymc r4 | \break
    cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \break
    cymc4 r8 cymc r4 cymc | \break
    cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \break
    r8 cymc r cymc r4 sn16 sn sn sn | cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 |
    bd4 s bd8 bd s4 |
    bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 |
    bd4 s8 bd s4 bd |
    bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 |
    s8 bd s bd s2 | bd1 |
    }
  >>
  \layout { }
}
