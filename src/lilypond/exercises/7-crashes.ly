%% title: Crashes together
%% instructions: Hit the two pads exactly at the same time. If you use the chameleon cymbals, this exercise shows if their time window is long enough.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \numericTimeSignature \time 4/4 \tempo 4 = 80
    \repeat unfold 4 { <cymca cymc>4 r <cymca cymc> r } \break
    \repeat unfold 4 { <cymc sn>4 r <cymca sn> r } \break
    \repeat unfold 4 { <cymc cymr>4 r <cymca hhc> r } \break
    \bar "|."
  }
  \layout { }
}
