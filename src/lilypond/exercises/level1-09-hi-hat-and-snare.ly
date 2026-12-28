%% title: Hi-hat and snare
%% instructions: The right hand plays the hi-hat, the left hand plays the snare on 2 and 4. Lift the right hand a little higher if the two sticks touch each other. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 60
    hhc8 hhc hhc hhc hhc hhc hhc hhc | hhc8 hhc hhc hhc hhc hhc hhc hhc | hhc8 hhc hhc hhc hhc hhc <hhc sn> hhc | hhc8 hhc hhc hhc hhc hhc <hhc sn> hhc | \break
    hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \break
    hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    s1 | s1 | s1 | s1 |
    s1 | s1 | s1 | s1 |
    s1 | s1 | s1 | s1 |
    }
  >>
  \layout { }
}
