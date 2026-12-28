%% title: Rolls
%% instructions: Fast single strokes on the snare and the toms. A missing hit can be removed by the settings against the double hits.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \numericTimeSignature \time 4/4 \tempo 4 = 90
    \repeat unfold 2 { sn8 sn sn sn sn sn sn sn } \break
    \repeat unfold 2 { \repeat unfold 16 { sn16 } } \break
    \repeat unfold 2 { sn16 sn sn sn tomh tomh tomh tomh tomml tomml tomml tomml tomfl tomfl tomfl tomfl } \break
    \bar "|."
  }
  \layout { }
}
