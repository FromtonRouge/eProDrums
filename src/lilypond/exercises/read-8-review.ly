%% title: You can read
%% instructions: Four measures with everything that you have learnt: quarter notes, eighth notes, rests, notes together, an open hi-hat and a repeat. Read them once with your eyes, count, then play. The other signs are explained in the lessons where you need them. Goal: 90 % at 60 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60
    \repeat volta 2 { hhc4 hhc <hhc sn> hhc | hhc4 hhc <hhc sn> hho | sn8 sn sn sn r4 sn | sn4 sn sn r | }
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 2 { bd1 | bd1 | s2 bd4 s | s1 | }
    }
  >>
  \layout { }
}
