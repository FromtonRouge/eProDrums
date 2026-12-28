%% title: The signs of the hi-hat
%% instructions: No sign: the left foot keeps the hi-hat closed. A small o above the note: the foot goes up, the hi-hat is open. A + tells to close it again. The other notes are closed until the next o. Goal: 90 % at 60 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60
    hhc4 hhc hhc hhc | hho4 hho hho hho | hhc4 hhc hhc hhc | hho4 hho hho hho | \break
    hhc4 hhc hhc hho | hhc4 hhc hhc hho | hhc4 hho hhc hho | hhc4 hhc hhc hhc |
    \bar "|."
  }
  \layout { }
}
