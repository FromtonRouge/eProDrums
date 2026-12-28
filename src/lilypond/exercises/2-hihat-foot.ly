%% title: Hi-hat: foot
%% instructions: First the foot alone, then an open hit closed by the foot. An extra hi-hat hit is a hit of the foot that the game would receive as a hit of the stick.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \numericTimeSignature \time 4/4 \tempo 4 = 90
    \repeat unfold 4 { hhp4 hhp hhp hhp } \break
    \repeat unfold 4 { hho4 hhp hho hhp } \break
    \repeat unfold 4 { hhc4 hhp hhc hhp } \break
    \bar "|."
  }
  \layout { }
}
