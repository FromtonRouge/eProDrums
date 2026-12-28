%% title: Hi-hat and bass drum
%% instructions: The right hand never stops: think of it as a motor, and put the foot under it. If the hand stops when the foot plays, go back to a slower tempo. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 60
    hhc8 hhc hhc hhc hhc hhc hhc hhc | hhc8 hhc hhc hhc hhc hhc hhc hhc | hhc8 hhc hhc hhc hhc hhc hhc hhc | hhc8 hhc hhc hhc hhc hhc hhc hhc | \break
    hhc8 hhc hhc hhc hhc hhc hhc hhc | hhc8 hhc hhc hhc hhc hhc hhc hhc | hhc8 hhc hhc hhc hhc hhc hhc hhc | hhc8 hhc hhc hhc hhc hhc hhc hhc | \break
    hhc8 hhc hhc hhc hhc hhc hhc hhc | hhc8 hhc hhc hhc hhc hhc hhc hhc | hhc8 hhc hhc hhc hhc hhc hhc hhc | hhc8 hhc hhc hhc hhc hhc hhc hhc |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd1 | bd1 | bd1 | bd1 |
    bd2 bd | bd2 bd | bd2 bd | bd2 bd |
    bd4 bd bd bd | bd4 bd bd bd | bd4 bd bd bd | bd4 bd bd bd |
    }
  >>
  \layout { }
}
