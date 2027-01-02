%% title: Five stroke roll
%% instructions: Follow the hands: R is the right one, L the left one. Two doubles and one single hit. It begins with the right hand, then with the left one. Goal: 90 % at 60 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 50 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4_"R" sn4_"L" sn16:32_"R" sn:32_"L" sn8_"R" sn16:32_"L" sn:32_"R" sn8_"L" | sn16:32_"R" sn:32_"L" sn8_"R" sn16:32_"L" sn:32_"R" sn8_"L" sn8_"R" sn_"L" sn8_"R" sn_"L" | \break
    sn8_"R" sn_"L" sn16:32_"R" sn:32_"L" sn8_"R" sn4_"L" sn8_"R" sn_"L" | sn4_"R" sn16:32_"L" sn:32_"R" sn8_"L" sn16:32_"R" sn:32_"L" sn8_"R" sn4_"L" | \break
    sn16:32_"R" sn:32_"L" sn8_"R" sn4_"L" sn8_"R" sn_"L" sn16:32_"R" sn:32_"L" sn8_"R" | sn16:32_"L" sn:32_"R" sn8_"L" sn8_"R" sn_"L" sn4_"R" sn16:32_"L" sn:32_"R" sn8_"L" | \break
    sn16:32_"R" sn:32_"L" sn8_"R" sn8_"L" sn_"R" sn16:32_"L" sn:32_"R" sn8_"L" sn16:32_"R" sn:32_"L" sn8_"R" | sn8_"L" sn_"R" sn16:32_"L" sn:32_"R" sn8_"L" sn16:32_"R" sn:32_"L" sn8_"R" sn4_"L" |
    \bar "|."
  }
  \layout { }
}
