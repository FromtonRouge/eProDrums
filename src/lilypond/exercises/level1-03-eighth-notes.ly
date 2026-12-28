%% title: Eighth notes
%% instructions: Two hits for each click: count 1 and 2 and 3 and 4 and. The second one is exactly in the middle, and the right hand is always on the click. The tempo does not change, only the number of hits. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    \repeat volta 2 { sn4_"R" sn_"L" sn_"R" sn_"L" | sn4_"R" sn_"L" sn_"R" sn_"L" | } \repeat volta 2 { sn8_"R" sn_"L" sn_"R" sn_"L" sn_"R" sn_"L" sn_"R" sn_"L" | sn8_"R" sn_"L" sn_"R" sn_"L" sn_"R" sn_"L" sn_"R" sn_"L" | } \break
    \repeat volta 2 { sn4_"R" sn_"L" sn_"R" sn_"L" | sn8_"R" sn_"L" sn_"R" sn_"L" sn_"R" sn_"L" sn_"R" sn_"L" | }
  }
  \layout { }
}
