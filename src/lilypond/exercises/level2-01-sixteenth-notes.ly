%% title: Sixteenth notes
%% instructions: Two lines between the notes: sixteenth notes, four for each click. Count 1 e and a. The hands still alternate, and the right hand is always on the click. Small movements: the speed comes from the fingers and the bounce, not from the arms. Goal: 90 % at 85 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    \repeat volta 2 { sn16_"1" sn_"e" sn_"&" sn_"a" sn4_"2" sn_"3" sn_"4" | } \repeat volta 2 { sn16_"R" sn_"L" sn_"R" sn_"L" sn4_"R" sn_"L" sn_"R" | } \repeat volta 2 { sn4_"R" sn_"L" sn16_"R" sn_"L" sn_"R" sn_"L" sn4_"R" | } \repeat volta 2 { sn16_"R" sn_"L" sn_"R" sn_"L" sn4_"R" sn16_"L" sn_"R" sn_"L" sn_"R" sn4_"L" | } \break
    \repeat volta 2 { sn16_"R" sn_"L" sn_"R" sn_"L" sn16_"R" sn_"L" sn_"R" sn_"L" sn16_"R" sn_"L" sn_"R" sn_"L" sn16_"R" sn_"L" sn_"R" sn_"L" | }
  }
  \layout { }
}
