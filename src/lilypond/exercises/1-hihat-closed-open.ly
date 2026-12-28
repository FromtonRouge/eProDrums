%% title: Hi-hat: closed and open
%% instructions: The notes with an o are open, all the other ones are closed. A + reminds you to close the hi-hat again. Play it as in your songs, do not try to be perfect: this exercise shows if the settings of the pedal follow your foot.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \numericTimeSignature \time 4/4 \tempo 4 = 90
    \repeat unfold 4 { hhc8 hhc hhc hhc hhc hhc hhc hhc } \break
    \repeat unfold 4 { hho4 hho hho hho } \break
    \repeat unfold 4 { hhc4 hhc hhc hho } \break
    \repeat unfold 4 { hhc8 hhc hhc hhc hhc hhc hhc hho } \break
    \repeat unfold 4 { hhc8 hho hhc hho hhc hho hhc hho } \break
    \bar "|."
  }
  \layout { }
}
