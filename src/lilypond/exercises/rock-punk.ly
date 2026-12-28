%% title: Punk: fast beat
%% instructions: The bass drum pushes the snare all the time. At a high tempo the hands stay low and near the drums. If the arm becomes hard, stop, shake it and go back 10 bpm. Goal: 90 % at 170 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 120
    cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \break
    cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \break
    hhc4 <hhc sn> hhc <hhc sn> | hhc4 <hhc sn> hhc <hhc sn> | hhc4 <hhc sn> hhc <hhc sn> | hhc4 <hhc sn> hhc <hhc sn> | \break
    cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd4 s8 bd s bd s4 | bd4 s8 bd s bd s4 | bd4 s8 bd s bd s4 | bd4 s8 bd s bd s4 |
    bd4 s8 bd s bd s4 | bd4 s8 bd s bd s4 | bd4 s8 bd s bd s4 | bd4 s8 bd s bd s4 |
    bd4 s8 bd s bd s4 | bd4 s8 bd s bd s4 | bd4 s8 bd s bd s4 | bd4 s8 bd s bd s4 |
    bd4 s8 bd s bd s4 | bd4 s8 bd s bd s4 | bd4 s8 bd s bd s4 | bd4 s8 bd s bd s4 | bd1 |
    }
  >>
  \layout { }
}
