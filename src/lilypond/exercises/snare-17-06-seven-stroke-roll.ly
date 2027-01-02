%% title: Seven stroke roll
%% instructions: Follow the hands: R is the right one, L the left one. Three doubles and a single hit. The roll can also begin just after the click, and end on the next one. Goal: 90 % at 60 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 50 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4_"R" r16 sn:32_"L" sn:32_"R" sn:32_"L" sn16:32_"R" sn:32_"L" sn:32_"R" sn_"L" sn8_"R" sn_"L" | r16 sn:32_"R" sn:32_"L" sn:32_"R" sn8_"L" sn_"R" sn4_"L" sn16:32_"R" sn:32_"L" sn:32_"R" sn_"L" | \break
    sn8_"R" sn_"L" sn16:32_"R" sn:32_"L" sn:32_"R" sn_"L" r16 sn:32_"R" sn:32_"L" sn:32_"R" r16 sn:32_"L" sn:32_"R" sn:32_"L" | sn16:32_"R" sn:32_"L" sn:32_"R" sn_"L" sn4_"R" sn16:32_"L" sn:32_"R" sn:32_"L" sn_"R" sn16:32_"L" sn:32_"R" sn:32_"L" sn_"R" | \break
    r16 sn:32_"L" sn:32_"R" sn:32_"L" r16 sn:32_"R" sn:32_"L" sn:32_"R" sn8_"L" sn_"R" r16 sn:32_"L" sn:32_"R" sn:32_"L" | sn16:32_"R" sn:32_"L" sn:32_"R" sn_"L" sn16:32_"R" sn:32_"L" sn:32_"R" sn_"L" r16 sn:32_"R" sn:32_"L" sn:32_"R" sn4_"L" | \break
    sn16:32_"R" sn:32_"L" sn:32_"R" sn_"L" sn8_"R" sn_"L" r16 sn:32_"R" sn:32_"L" sn:32_"R" sn16:32_"L" sn:32_"R" sn:32_"L" sn_"R" | r16 sn:32_"L" sn:32_"R" sn:32_"L" r16 sn:32_"R" sn:32_"L" sn:32_"R" sn16:32_"L" sn:32_"R" sn:32_"L" sn_"R" sn4_"L" |
    \bar "|."
  }
  \layout { }
}
