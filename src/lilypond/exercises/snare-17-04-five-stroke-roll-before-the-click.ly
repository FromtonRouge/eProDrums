%% title: Five stroke roll before the click
%% instructions: Follow the hands: R is the right one, L the left one. The two doubles are after the &, and the last hit is on the next click. Goal: 90 % at 60 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 50 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4_"R" sn8_"L" sn16:32_"R" sn:32_"L" sn8_"R" sn16:32_"L" sn:32_"R" sn8_"L" sn_"R" | sn8_"L" sn_"R" sn8_"L" sn16:32_"R" sn:32_"L" sn8_"R" sn_"L" r8 sn16:32_"R" sn:32_"L" | \break
    r8 sn16:32_"R" sn:32_"L" r8 sn16:32_"R" sn:32_"L" sn8_"R" sn16:32_"L" sn:32_"R" sn4_"L" | sn8_"R" sn16:32_"L" sn:32_"R" r8 sn16:32_"L" sn:32_"R" r8 sn16:32_"L" sn:32_"R" sn8_"L" sn_"R" | \break
    r8 sn16:32_"L" sn:32_"R" sn8_"L" sn_"R" r8 sn16:32_"L" sn:32_"R" sn8_"L" sn16:32_"R" sn:32_"L" | sn8_"R" sn16:32_"L" sn:32_"R" r8 sn16:32_"L" sn:32_"R" sn4_"L" r8 sn16:32_"R" sn:32_"L" | \break
    sn8_"R" sn16:32_"L" sn:32_"R" sn4_"L" r8 sn16:32_"R" sn:32_"L" sn8_"R" sn16:32_"L" sn:32_"R" | sn4_"L" sn8_"R" sn16:32_"L" sn:32_"R" sn8_"L" sn16:32_"R" sn:32_"L" sn4_"R" |
    \bar "|."
  }
  \layout { }
}
