%% title: Four on the floor
%% instructions: The bass drum plays each click, as in the dance music and in many rock songs. The snare and the bass drum are together on 2 and 4: one sound only. Relax the leg, it does not stop. Goal: 90 % at 110 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 80
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | } \break
    \repeat volta 4 { hhc4 <hhc sn> hhc <hhc sn> | \textEndMark "x 4" } cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 2 { bd4 bd bd bd | bd4 bd bd bd | bd4 bd bd bd | bd4 bd bd bd | }
    \repeat volta 4 { bd4 bd bd bd | } bd1 |
    }
  >>
  \layout { }
}
