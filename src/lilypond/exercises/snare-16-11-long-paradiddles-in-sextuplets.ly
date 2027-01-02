%% title: Long paradiddles in sextuplets
%% instructions: Follow the hands: R is the right one, L the left one. Four single hits and a double one, then two single hits and two doubles. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4^"R" sn4^"L" \tuplet 6/4 { sn16^"R" sn^"L" sn^"R" sn^"R" sn^"L" sn^"L" } \tuplet 6/4 { sn16^"R" sn^"L" sn^"R" sn^"R" sn^"L" sn^"L" } | \tuplet 3/2 { sn8^"R" sn^"L" sn^"R" } sn4^"L" \tuplet 6/4 { sn16^"R" sn^"L" sn^"R" sn^"R" sn^"L" sn^"L" } \tuplet 3/2 { sn8^"R" sn^"L" sn^"R" } | \break
    \tuplet 6/4 { sn16^"L" sn^"R" sn^"L" sn^"L" sn^"R" sn^"R" } \tuplet 3/2 { sn8^"L" sn^"R" sn^"L" } \tuplet 6/4 { sn16^"R" sn^"L" sn^"R" sn^"R" sn^"L" sn^"L" } sn4^"R" | sn4^"L" \tuplet 6/4 { sn16^"R" sn^"L" sn^"R" sn^"L" sn^"R" sn^"R" } \tuplet 3/2 { sn8^"L" sn^"R" sn^"L" } \tuplet 6/4 { sn16^"R" sn^"L" sn^"R" sn^"L" sn^"R" sn^"R" } | \break
    \tuplet 6/4 { sn16^"L" sn^"R" sn^"L" sn^"L" sn^"R" sn^"R" } \tuplet 6/4 { sn16^"L" sn^"R" sn^"L" sn^"R" sn^"L" sn^"L" } \tuplet 6/4 { sn16^"R" sn^"L" sn^"R" sn^"L" sn^"R" sn^"R" } sn4^"L" | \tuplet 6/4 { sn16^"R" sn^"L" sn^"R" sn^"L" sn^"R" sn^"R" } \tuplet 6/4 { sn16^"L" sn^"R" sn^"L" sn^"L" sn^"R" sn^"R" } sn4^"L" \tuplet 6/4 { sn16^"R" sn^"L" sn^"R" sn^"L" sn^"R" sn^"R" } | \break
    \tuplet 6/4 { sn16^"L" sn^"R" sn^"L" sn^"R" sn^"L" sn^"L" } \tuplet 6/4 { sn16^"R" sn^"L" sn^"R" sn^"R" sn^"L" sn^"L" } \tuplet 6/4 { sn16^"R" sn^"L" sn^"R" sn^"L" sn^"R" sn^"R" } sn4^"L" | \tuplet 6/4 { sn16^"R" sn^"L" sn^"R" sn^"R" sn^"L" sn^"L" } \tuplet 6/4 { sn16^"R" sn^"L" sn^"R" sn^"R" sn^"L" sn^"L" } \tuplet 6/4 { sn16^"R" sn^"L" sn^"R" sn^"L" sn^"R" sn^"R" } sn4^"L" |
    \bar "|."
  }
  \layout { }
}
