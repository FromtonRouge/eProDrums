%% title: Hi-hat and snare
%% instructions: The right hand plays the hi-hat, the left hand plays the snare on 2 and 4. Lift the right hand a little higher if the two sticks touch each other. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60
    \repeat volta 2 { hhc8 hhc hhc hhc hhc hhc hhc hhc | } \repeat volta 2 { hhc8 hhc hhc hhc hhc hhc <hhc sn> hhc | } \repeat volta 4 { hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \textEndMark "x 4" }
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 2 { s1 | } \repeat volta 2 { s1 | } \repeat volta 4 { s1 | s1 | }
    }
  >>
  \layout { }
}
