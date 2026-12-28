%% title: Eighth notes
%% instructions: Two hits for each click: count 1 and 2 and 3 and 4 and. The second one is exactly in the middle. The tempo does not change between the lines, only the number of hits. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4_"R" sn_"L" sn_"R" sn_"L" | sn4_"R" sn_"L" sn_"R" sn_"L" | \break
    sn8_"R" sn_"L" sn_"R" sn_"L" sn_"R" sn_"L" sn_"R" sn_"L" | sn8_"R" sn_"L" sn_"R" sn_"L" sn_"R" sn_"L" sn_"R" sn_"L" | \break
    sn4_"R" sn_"L" sn8_"R" sn_"L" sn_"R" sn_"L" | sn4_"R" sn_"L" sn8_"R" sn_"L" sn_"R" sn_"L" | \break
    sn8_"R" sn_"L" sn4_"R" sn8_"L" sn_"R" sn4_"L" | sn8_"R" sn_"L" sn4_"R" sn8_"L" sn_"R" sn4_"L" | \break
    sn4_"R" sn8_"L" sn_"R" sn4_"L" sn8_"R" sn_"L" | sn4_"R" sn8_"L" sn_"R" sn4_"L" sn8_"R" sn_"L" | \break
    sn8_"R" sn_"L" sn_"R" sn_"L" sn_"R" sn_"L" sn_"R" sn_"L" | sn8_"R" sn_"L" sn_"R" sn_"L" sn_"R" sn_"L" sn_"R" sn_"L" |
    \bar "|."
  }
  \layout { }
}
