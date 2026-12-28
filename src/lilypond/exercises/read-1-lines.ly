%% title: Where are the drums?
%% instructions: A score is read from left to right. Its height tells which drum to hit: the bass drum is the lowest one, the snare is in the middle, the toms are around it. The cymbals are at the top, with a cross. The small staff above gives all the names. Goal: 90 % at 60 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60
    bd4 bd bd bd | sn4 sn sn sn | hhc4 hhc hhc hhc | cymr4 cymr cymr cymr | \break
    tomh4 tomh tomh tomh | tomfl4 tomfl tomfl tomfl | bd4 bd sn sn | hhc4 hhc cymc cymc |
    \bar "|."
  }
  \layout { }
}
