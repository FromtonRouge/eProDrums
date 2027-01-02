%% title: Review 17: double strokes and rolls
%% instructions: Follow the hands: R is the right one, L the left one. Everything of this chapter. Play this one first if you want: if it is right, go to the next chapter. Goal: 90 % at 60 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 50 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8^"R" sn16^"L" sn:32^"R" sn4^"L" sn8^"R" sn16^"L" sn:32^"R" \tuplet 3/2 { sn8^"L" sn^"R" sn^"L" } | sn8^"R" sn^"L" sn16^"R" sn:32^"L" sn:32^"R" sn^"L" \tuplet 3/2 { sn8^"R" sn^"L" sn^"R" } r8 sn16:32^"L" sn:32^"R" | \break
    r8 sn16:32^"L" sn:32^"R" r4 sn8^"L" sn16:32^"R" sn:32^"L" sn16^"R" sn:32^"L" sn:32^"R" sn^"L" | sn16^"R" sn:32^"L" sn8^"R" sn16:32^"L" sn:32^"R" sn8^"L" sn8^"R" sn^"L" sn16^"R" sn:32^"L" sn8^"R" | \break
    sn4^"L" r16 sn:32^"R" sn:32^"L" sn:32^"R" sn16:32^"L" sn:32^"R" sn:32^"L" sn^"R" sn8^"L" sn16:32^"R" sn:32^"L" | r16 sn:32^"R" sn:32^"L" sn:32^"R" r8 sn16:32^"L" sn:32^"R" sn4^"L" sn16:32^"R" sn:32^"L" sn:32^"R" sn:32^"L" | \break
    sn16:32^"R" sn:32^"L" sn8^"R" sn8^"L" sn16^"R" sn:32^"L" r4 r8 sn16:32^"R" sn:32^"L" | sn8^"R" sn16:32^"L" sn:32^"R" sn16^"L" sn:32^"R" sn8^"L" r16 sn:32^"R" sn:32^"L" sn:32^"R" sn8^"L" sn^"R" | \break
    sn8^"L" sn^"R" sn16:32^"L" sn:32^"R" sn:32^"L" sn^"R" sn16^"L" sn:32^"R" sn:32^"L" sn^"R" sn8^"L" sn16^"R" sn:32^"L" | sn16:32^"R" sn:32^"L" sn:32^"R" sn:32^"L" sn8^"R" sn^"L" sn8^"R" sn16^"L" sn:32^"R" r16 sn:32^"L" sn:32^"R" sn:32^"L" | \break
    sn16^"R" sn:32^"L" sn:32^"R" sn^"L" sn8^"R" sn16:32^"L" sn:32^"R" sn16:32^"L" sn:32^"R" sn:32^"L" sn:32^"R" sn4^"L" | sn8^"R" sn16^"L" sn:32^"R" sn16^"L" sn:32^"R" sn:32^"L" sn^"R" sn16:32^"L" sn:32^"R" sn:32^"L" sn^"R" r4 | \break
    sn16:32^"L" sn:32^"R" sn:32^"L" sn^"R" sn4^"L" r8 sn16:32^"R" sn:32^"L" sn16:32^"R" sn:32^"L" sn:32^"R" sn:32^"L" | r4 sn16:32^"R" sn:32^"L" sn:32^"R" sn:32^"L" sn16:32^"R" sn:32^"L" sn8^"R" sn16:32^"L" sn:32^"R" sn:32^"L" sn^"R" | \break
    r4 r16 sn:32^"L" sn:32^"R" sn:32^"L" sn16^"R" sn:32^"L" sn8^"R" sn16:32^"L" sn:32^"R" sn8^"L" | r16 sn:32^"R" sn:32^"L" sn:32^"R" sn16^"L" sn^"L" sn^"R" sn^"R" sn8^"L" sn16:32^"R" sn:32^"L" sn4^"R" |
    \bar "|."
  }
  \layout { }
}
