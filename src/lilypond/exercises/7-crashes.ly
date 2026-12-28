%% title: Crashes together
%% instructions: Hit the two pads exactly at the same time. If you use the chameleon cymbals, this exercise shows if their time window is long enough.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \numericTimeSignature \time 4/4 \tempo 4 = 80
    \repeat unfold 4 { <cymca cymcb>2 <cymca cymcb> } \break
    \repeat unfold 4 { <cymcb sn>2 <cymca sn> } \break
    \repeat unfold 4 { <cymcb cymr>2 <cymca hhc> } \break
    \bar "|."
  }
  \layout { }
}
