%% title: Around the drums
%% instructions: The same hits, but the arms move. Look at the next drum before you leave the current one, and hit the middle of each head. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4_"R" sn_"L" sn_"R" sn_"L" | tomh4_"R" tomh_"L" tomh_"R" tomh_"L" | tomml4_"R" tomml_"L" tomml_"R" tomml_"L" | tomfl4_"R" tomfl_"L" tomfl_"R" tomfl_"L" | \break
    sn4_"R" sn_"L" tomh_"R" tomh_"L" | tomml4_"R" tomml_"L" tomfl_"R" tomfl_"L" | sn4_"R" sn_"L" tomh_"R" tomh_"L" | tomml4_"R" tomml_"L" tomfl_"R" tomfl_"L" | \break
    sn8_"R" sn_"L" sn_"R" sn_"L" tomh_"R" tomh_"L" tomh_"R" tomh_"L" | tomml8_"R" tomml_"L" tomml_"R" tomml_"L" tomfl_"R" tomfl_"L" tomfl_"R" tomfl_"L" | sn8_"R" sn_"L" sn_"R" sn_"L" tomh_"R" tomh_"L" tomh_"R" tomh_"L" | tomml8_"R" tomml_"L" tomml_"R" tomml_"L" tomfl_"R" tomfl_"L" tomfl_"R" tomfl_"L" |
    \bar "|."
  }
  \layout { }
}
