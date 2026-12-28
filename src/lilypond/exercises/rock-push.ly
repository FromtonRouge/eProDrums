%% title: Rock: push the beat
%% instructions: Two bass drum hits at the beginning, and one which pushes the last snare. Do not put a bass drum on the 3: the hole makes the beat move forward. Goal: 90 % at 120 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 90
    cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \break
    cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \break
    cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd8 bd s4 s8 bd s4 | bd8 bd s4 s8 bd s4 | bd8 bd s4 s8 bd s4 | bd8 bd s4 s8 bd s4 |
    bd4 s8 bd s bd s4 | bd4 s8 bd s bd s4 | bd4 s8 bd s bd s4 | bd4 s8 bd s bd s4 |
    bd8 bd s4 s8 bd s4 | bd4 s8 bd s bd s4 | bd8 bd s4 s8 bd s4 | bd4 s8 bd s bd s4 | bd1 |
    }
  >>
  \layout { }
}
