%% title: Review 16: double strokes
%% instructions: Follow the hands: R is the right one, L the left one. Everything of this chapter. Play this one first if you want: if it is right, go to the next chapter. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn16^"R" sn^"R" sn^"L" sn^"L" sn8^"R" sn^"L" \tuplet 3/2 { sn8^"R" sn^"R" sn^"L" } \tuplet 3/2 { sn8^"R" sn^"R" sn^"L" } | sn16^"R" sn^"L" sn^"R" sn^"R" sn4^"L" sn16^"R" sn^"R" sn8^"L" sn16^"R" sn^"R" sn8^"L" | \break
    sn8^"R" sn^"L" sn16^"R" sn^"R" sn8^"L" sn8^"R" sn^"R" \tuplet 6/4 { sn16^"L" sn^"R" sn^"L" sn^"L" sn^"R" sn^"R" } | \tuplet 6/4 { sn16^"L" sn^"L" sn^"R" sn^"R" sn^"L" sn^"L" } sn16^"R" sn^"L" sn^"L" sn^"R" sn8^"L" sn^"R" \tuplet 6/4 { sn16^"L" sn^"R" sn^"L" sn^"R" sn^"L" sn^"L" } | \break
    sn8^"R" sn^"R" \tuplet 6/4 { sn16^"L" sn^"L" sn^"R" sn^"R" sn^"L" sn^"L" } \tuplet 6/4 { sn16^"R" sn^"L" sn^"R" sn^"L" sn^"R" sn^"R" } sn8^"L" sn^"R" | sn16^"L" sn^"L" sn^"R" sn^"L" sn4^"R" \tuplet 6/4 { sn16^"L" sn^"R" sn^"L" sn^"L" sn^"R" sn^"R" } sn16^"L" sn^"R" sn^"R" sn^"L" | \break
    sn4^"R" \tuplet 3/2 { sn8^"L" sn^"R" sn^"R" } sn16^"L" sn^"R" sn^"L" sn^"L" sn8^"R" sn16^"L" sn^"L" | sn8^"R" sn16^"L" sn^"L" \tuplet 6/4 { sn16^"R" sn^"L" sn^"R" sn^"R" sn^"L" sn^"L" } sn4^"R" \tuplet 6/4 { sn16^"L" sn^"L" sn^"R" sn^"R" sn^"L" sn^"L" } | \break
    \tuplet 6/4 { sn16^"R" sn^"L" sn^"R" sn^"L" sn^"R" sn^"R" } \tuplet 3/2 { sn8^"L" sn^"L" sn^"R" } sn16^"L" sn^"L" sn^"R" sn^"R" sn4^"L" | \tuplet 3/2 { sn8^"R" sn^"R" sn^"L" } sn8^"R" sn16^"L" sn^"L" sn8^"R" sn^"L" sn8^"R" sn^"R" | \break
    sn4^"L" sn16^"R" sn^"R" sn^"L" sn^"R" sn8^"L" sn16^"R" sn^"R" sn16^"L" sn^"R" sn^"L" sn^"L" | sn16^"R" sn^"R" sn8^"L" sn16^"R" sn^"R" sn^"L" sn^"L" \tuplet 6/4 { sn16^"R" sn^"R" sn^"L" sn^"L" sn^"R" sn^"R" } sn8^"L" sn^"R" | \break
    \tuplet 3/2 { sn8^"L" sn^"R" sn^"R" } sn8^"L" sn^"R" sn16^"L" sn^"R" sn^"R" sn^"L" sn16^"R" sn^"R" sn^"L" sn^"L" | sn8^"R" sn^"L" \tuplet 6/4 { sn16^"R" sn^"L" sn^"R" sn^"L" sn^"R" sn^"R" } sn16^"L" sn^"L" sn^"R" sn^"L" \tuplet 3/2 { sn8^"R" sn^"L" sn^"L" } | \break
    sn16^"R" sn^"L" sn^"L" sn^"R" sn8^"L" sn^"L" sn4^"R" sn16^"L" sn^"L" sn^"R" sn^"L" | sn16^"R" sn^"R" sn^"L" sn^"R" sn16^"L" sn^"R" sn^"L" sn^"L" \tuplet 3/2 { sn8^"R" sn^"L" sn^"L" } sn4^"R" |
    \bar "|."
  }
  \layout { }
}
