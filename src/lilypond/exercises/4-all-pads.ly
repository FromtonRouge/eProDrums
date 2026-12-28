%% title: All the pads
%% instructions: One pad at a time: four strong hits, then four soft ones. The soft hits must not be removed, and a strong hit must not trigger another pad.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \numericTimeSignature \time 4/4 \tempo 4 = 80
    \repeat unfold 1 { sn4-> sn-> sn-> sn-> | sn sn sn sn | tomh4-> tomh-> tomh-> tomh-> | tomh tomh tomh tomh } \break
    \repeat unfold 1 { tomml4-> tomml-> tomml-> tomml-> | tomml tomml tomml tomml | tomfl4-> tomfl-> tomfl-> tomfl-> | tomfl tomfl tomfl tomfl } \break
    \repeat unfold 1 { hhc4-> hhc-> hhc-> hhc-> | hhc hhc hhc hhc | cymr4-> cymr-> cymr-> cymr-> | cymr cymr cymr cymr } \break
    \repeat unfold 1 { cymca2-> cymca | cymcb2-> cymcb | bd4-> bd-> bd-> bd-> | bd bd bd bd } \break
    \bar "|."
  }
  \layout { }
}
