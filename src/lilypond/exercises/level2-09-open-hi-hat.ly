%% title: Open the hi-hat
%% instructions: The last hit of the measure is open (o). The left foot goes up with this hit, and closes the hi-hat exactly on the 1, with the bass drum. Lift only the front of the foot. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 70
    hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hho | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hho | \break
    hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hho | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hho | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hho | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hho | \break
    hhc8 hhc <hhc sn> hho hhc hhc <hhc sn> hho | hhc8 hhc <hhc sn> hho hhc hhc <hhc sn> hho | hhc8 hhc <hhc sn> hho hhc hhc <hhc sn> hho | hhc8 hhc <hhc sn> hho hhc hhc <hhc sn> hho |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 |
    bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 |
    bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 |
    }
  >>
  \layout { }
}
