%% title: Find the beat
%% instructions: One hit on each click, right hand then left hand (R and L). Let the stick bounce and keep the wrists loose. Listen to the click before you play: you must not hear it anymore when you are exactly with it. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4_"R" sn_"L" sn_"R" sn_"L" | sn4_"R" sn_"L" sn_"R" sn_"L" | sn4_"R" sn_"L" sn_"R" sn_"L" | sn4_"R" sn_"L" sn_"R" sn_"L" | \break
    sn4_"R" sn_"L" sn_"R" sn_"L" | sn4_"R" sn_"L" sn_"R" sn_"L" | sn4_"R" sn_"L" sn_"R" sn_"L" | sn4_"R" sn_"L" sn_"R" sn_"L" |
    \bar "|."
  }
  \layout { }
}
