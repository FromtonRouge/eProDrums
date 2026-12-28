%% title: Open the hi-hat
%% instructions: The last hit of the measure is open (o), and the first one is closed again (+). The left foot goes up with this hit, and closes the hi-hat exactly on the 1, with the bass drum. Lift only the front of the foot. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 70
    \repeat volta 2 { hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hho | } \repeat volta 4 { hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hho | \textEndMark "x 4" } \repeat volta 4 { hhc8 hhc <hhc sn> hho hhc hhc <hhc sn> hho | \textEndMark "x 4" }
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 2 { bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | } \repeat volta 4 { bd4 s bd8 bd s4 | } \repeat volta 4 { bd4 s bd8 bd s4 | }
    }
  >>
  \layout { }
}
