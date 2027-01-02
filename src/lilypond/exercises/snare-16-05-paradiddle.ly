%% title: Paradiddle
%% instructions: Follow the hands: R is the right one, L the left one. Two single hits and a double one: right left right right, left right left left. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn16_"R" sn_"L" sn_"R" sn_"R" sn16_"L" sn_"R" sn_"L" sn_"L" sn16_"R" sn_"L" sn_"R" sn_"R" sn16_"L" sn_"R" sn_"L" sn_"L" | sn4_"R" sn4_"L" sn16_"R" sn_"L" sn_"R" sn_"R" sn16_"L" sn_"R" sn_"L" sn_"L" | \break
    sn16_"R" sn_"L" sn_"R" sn_"R" sn4_"L" sn8_"R" sn_"L" sn4_"R" | sn8_"L" sn_"R" sn16_"L" sn_"R" sn_"L" sn_"L" sn16_"R" sn_"L" sn_"R" sn_"R" sn8_"L" sn_"R" | \break
    sn4_"L" sn8_"R" sn_"L" sn16_"R" sn_"L" sn_"R" sn_"R" sn16_"L" sn_"R" sn_"L" sn_"L" | sn16_"R" sn_"L" sn_"R" sn_"R" sn8_"L" sn_"R" sn8_"L" sn_"R" sn16_"L" sn_"R" sn_"L" sn_"L" | \break
    sn16_"R" sn_"L" sn_"R" sn_"R" sn16_"L" sn_"R" sn_"L" sn_"L" sn4_"R" sn16_"L" sn_"R" sn_"L" sn_"L" | sn8_"R" sn_"L" sn16_"R" sn_"L" sn_"R" sn_"R" sn16_"L" sn_"R" sn_"L" sn_"L" sn4_"R" |
    \bar "|."
  }
  \layout { }
}
