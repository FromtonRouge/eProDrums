%% title: Double strokes in triplets
%% instructions: Follow the hands: R is the right one, L the left one. One and two, or two and one. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    \tuplet 3/2 { sn8^"R" sn^"L" sn^"R" } \tuplet 3/2 { sn8^"L" sn^"R" sn^"L" } \tuplet 3/2 { sn8^"R" sn^"L" sn^"L" } sn4^"R" | \tuplet 3/2 { sn8^"L" sn^"R" sn^"R" } \tuplet 3/2 { sn8^"L" sn^"L" sn^"R" } \tuplet 3/2 { sn8^"L" sn^"R" sn^"L" } sn4^"R" | \break
    sn4^"L" \tuplet 3/2 { sn8^"R" sn^"L" sn^"L" } \tuplet 3/2 { sn8^"R" sn^"L" sn^"R" } \tuplet 3/2 { sn8^"L" sn^"L" sn^"R" } | \tuplet 3/2 { sn8^"L" sn^"L" sn^"R" } \tuplet 3/2 { sn8^"L" sn^"R" sn^"R" } sn4^"L" \tuplet 3/2 { sn8^"R" sn^"L" sn^"R" } | \break
    \tuplet 3/2 { sn8^"L" sn^"R" sn^"R" } sn4^"L" \tuplet 3/2 { sn8^"R" sn^"R" sn^"L" } \tuplet 3/2 { sn8^"R" sn^"R" sn^"L" } | \tuplet 3/2 { sn8^"R" sn^"R" sn^"L" } sn4^"R" \tuplet 3/2 { sn8^"L" sn^"R" sn^"R" } \tuplet 3/2 { sn8^"L" sn^"R" sn^"R" } | \break
    sn4^"L" \tuplet 3/2 { sn8^"R" sn^"R" sn^"L" } \tuplet 3/2 { sn8^"R" sn^"R" sn^"L" } \tuplet 3/2 { sn8^"R" sn^"L" sn^"L" } | \tuplet 3/2 { sn8^"R" sn^"L" sn^"L" } \tuplet 3/2 { sn8^"R" sn^"L" sn^"L" } \tuplet 3/2 { sn8^"R" sn^"R" sn^"L" } sn4^"R" |
    \bar "|."
  }
  \layout { }
}
