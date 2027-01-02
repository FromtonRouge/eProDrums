%% title: Double strokes in sextuplets
%% instructions: Follow the hands: R is the right one, L the left one. Three doubles for one beat: the first hand changes on each click. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    \tuplet 6/4 { sn16^"R" sn^"R" sn^"L" sn^"L" sn^"R" sn^"R" } \tuplet 6/4 { sn16^"L" sn^"L" sn^"R" sn^"R" sn^"L" sn^"L" } \tuplet 3/2 { sn8^"R" sn^"L" sn^"R" } \tuplet 3/2 { sn8^"L" sn^"R" sn^"L" } | sn4^"R" sn4^"L" \tuplet 6/4 { sn16^"R" sn^"R" sn^"L" sn^"L" sn^"R" sn^"R" } \tuplet 6/4 { sn16^"L" sn^"L" sn^"R" sn^"R" sn^"L" sn^"L" } | \break
    \tuplet 3/2 { sn8^"R" sn^"L" sn^"R" } \tuplet 6/4 { sn16^"L" sn^"L" sn^"R" sn^"R" sn^"L" sn^"L" } sn4^"R" \tuplet 3/2 { sn8^"L" sn^"R" sn^"L" } | sn4^"R" \tuplet 6/4 { sn16^"L" sn^"L" sn^"R" sn^"R" sn^"L" sn^"L" } \tuplet 6/4 { sn16^"R" sn^"R" sn^"L" sn^"L" sn^"R" sn^"R" } sn4^"L" | \break
    \tuplet 6/4 { sn16^"R" sn^"R" sn^"L" sn^"L" sn^"R" sn^"R" } sn4^"L" \tuplet 3/2 { sn8^"R" sn^"L" sn^"R" } \tuplet 6/4 { sn16^"L" sn^"L" sn^"R" sn^"R" sn^"L" sn^"L" } | \tuplet 6/4 { sn16^"R" sn^"R" sn^"L" sn^"L" sn^"R" sn^"R" } \tuplet 3/2 { sn8^"L" sn^"R" sn^"L" } sn4^"R" \tuplet 6/4 { sn16^"L" sn^"L" sn^"R" sn^"R" sn^"L" sn^"L" } | \break
    \tuplet 6/4 { sn16^"R" sn^"R" sn^"L" sn^"L" sn^"R" sn^"R" } \tuplet 3/2 { sn8^"L" sn^"R" sn^"L" } \tuplet 6/4 { sn16^"R" sn^"R" sn^"L" sn^"L" sn^"R" sn^"R" } \tuplet 6/4 { sn16^"L" sn^"L" sn^"R" sn^"R" sn^"L" sn^"L" } | \tuplet 3/2 { sn8^"R" sn^"L" sn^"R" } \tuplet 6/4 { sn16^"L" sn^"L" sn^"R" sn^"R" sn^"L" sn^"L" } \tuplet 6/4 { sn16^"R" sn^"R" sn^"L" sn^"L" sn^"R" sn^"R" } sn4^"L" |
    \bar "|."
  }
  \layout { }
}
