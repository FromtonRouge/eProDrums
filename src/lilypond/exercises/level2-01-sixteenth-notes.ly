%% title: Sixteenth notes
%% instructions: Four hits for each click: count 1 e and a. The hands still alternate, and the right hand is always on the click. Small movements: the speed comes from the fingers and the bounce, not from the arms. Goal: 90 % at 85 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn16_"R" sn_"L" sn_"R" sn_"L" sn4_"R" sn_"L" sn_"R" | sn16_"R" sn_"L" sn_"R" sn_"L" sn4_"R" sn_"L" sn_"R" | \break
    sn4_"R" sn_"L" sn16_"R" sn_"L" sn_"R" sn_"L" sn4_"R" | sn4_"R" sn_"L" sn16_"R" sn_"L" sn_"R" sn_"L" sn4_"R" | \break
    sn16_"R" sn_"L" sn_"R" sn_"L" sn4_"R" sn16_"L" sn_"R" sn_"L" sn_"R" sn4_"L" | sn16_"R" sn_"L" sn_"R" sn_"L" sn4_"R" sn16_"L" sn_"R" sn_"L" sn_"R" sn4_"L" | \break
    sn16_"R" sn_"L" sn_"R" sn_"L" sn16_"R" sn_"L" sn_"R" sn_"L" sn16_"R" sn_"L" sn_"R" sn_"L" sn16_"R" sn_"L" sn_"R" sn_"L" | sn16_"R" sn_"L" sn_"R" sn_"L" sn16_"R" sn_"L" sn_"R" sn_"L" sn16_"R" sn_"L" sn_"R" sn_"L" sn16_"R" sn_"L" sn_"R" sn_"L" |
    \bar "|."
  }
  \layout { }
}
