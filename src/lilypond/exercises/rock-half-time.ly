%% title: Rock: half-time
%% instructions: Only one snare, on the 3: the song seems twice as slow, but the click does not change. It is often used for a heavy chorus. Leave space, and do not hurry the snare. Goal: 90 % at 110 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 80
    cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \break
    cymc8 hhc hhc hhc <hhc sn> hhc hhc hhc | hhc8 hhc hhc hhc <hhc sn> hhc hhc hhc | hhc8 hhc hhc hhc <hhc sn> hhc hhc hhc | hhc8 hhc hhc hhc <hhc sn> hhc hhc hhc | \break
    cymc8 hhc hhc hhc <hhc sn> hhc hhc hhc | hhc8 hhc hhc hhc <hhc sn> hhc hhc hhc | hhc8 hhc hhc hhc <hhc sn> hhc hhc hhc | hhc8 hhc hhc hhc <hhc sn> hhc hhc hhc | \break
    cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 |
    bd4 s s s8 bd | bd4 s s s8 bd | bd4 s s s8 bd | bd4 s s s8 bd |
    bd8 bd s4 s s8 bd | bd8 bd s4 s s8 bd | bd8 bd s4 s s8 bd | bd8 bd s4 s s8 bd |
    bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 |
    }
  >>
  \layout { }
}
