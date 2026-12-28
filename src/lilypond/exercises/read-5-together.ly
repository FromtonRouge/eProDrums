%% title: Two notes together
%% instructions: Notes on the same vertical line are played at the same time. First line: a hand and the foot, with the same stem. Second line: the same music, as in most of the scores: the stems of the hands go up, the ones of the feet go down. Goal: 90 % at 60 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60
    \oneVoice \stemUp <hhc bd>4 hhc hhc hhc | <hhc bd>4 hhc hhc hhc | <hhc bd>4 hhc <hhc sn> hhc | <hhc bd>4 hhc <hhc sn> hhc \voiceOne | \break
    hhc4 hhc hhc hhc | hhc4 hhc hhc hhc | hhc4 hhc <hhc sn> hhc | hhc4 hhc <hhc sn> hhc |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    s1 | s1 | s1 | s1 |
    bd1 | bd1 | bd1 | bd1 |
    }
  >>
  \layout { }
}
