%% title: Hi-hat and bass drum
%% instructions: The right hand never stops: think of it as a motor, and put the foot under it. If the hand stops when the foot plays, go back to a slower tempo. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60
    \repeat volta 4 { hhc8 hhc hhc hhc hhc hhc hhc hhc | \textEndMark "x 4" } \repeat volta 4 { hhc8 hhc hhc hhc hhc hhc hhc hhc | \textEndMark "x 4" } \repeat volta 4 { hhc8 hhc hhc hhc hhc hhc hhc hhc | \textEndMark "x 4" }
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 4 { bd1 | } \repeat volta 4 { bd2 bd | } \repeat volta 4 { bd4 bd bd bd | }
    }
  >>
  \layout { }
}
