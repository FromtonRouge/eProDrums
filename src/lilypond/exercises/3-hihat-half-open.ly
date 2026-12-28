%% title: Hi-hat: closed, half-open, open
%% instructions: Four closed hits, four half-open hits (the cymbals touch each other), then four open hits. Keep the foot still during each measure.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \numericTimeSignature \time 4/4 \tempo 4 = 80
    \repeat unfold 2 { hhc4 hhc hhc hhc } \break
    \repeat unfold 2 { hhho4 hhho hhho hhho } \break
    \repeat unfold 2 { hho4 hho hho hho } \break
    \repeat unfold 2 { hhc4 hhc hhho hhho } \break
    \repeat unfold 2 { hhho4 hhho hho hho } \break
    \bar "|."
  }
  \layout { }
}
