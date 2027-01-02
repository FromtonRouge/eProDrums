%% title: Two hits for each hand
%% instructions: Follow the hands: R is the right one, L the left one. Right right, left left. The second hit is as loud as the first one: listen to it. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8_"R" sn_"R" sn8_"L" sn_"L" sn8_"R" sn_"R" sn8_"L" sn_"L" | sn8_"R" sn_"R" sn8_"L" sn_"L" sn4_"R" sn4_"L" | \break
    sn4_"R" sn4_"L" sn8_"R" sn_"R" sn8_"L" sn_"L" | sn4_"R" sn8_"L" sn_"L" sn8_"R" sn_"R" sn4_"L" | \break
    sn8_"R" sn_"R" sn8_"L" sn_"L" sn8_"R" sn_"R" sn4_"L" | sn8_"R" sn_"R" sn8_"L" sn_"L" sn4_"R" sn8_"L" sn_"L" | \break
    sn8_"R" sn_"R" sn4_"L" sn8_"R" sn_"R" sn8_"L" sn_"L" | sn8_"R" sn_"R" sn4_"L" sn8_"R" sn_"R" sn4_"L" |
    \bar "|."
  }
  \layout { }
}
