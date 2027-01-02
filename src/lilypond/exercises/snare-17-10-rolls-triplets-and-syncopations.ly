%% title: Rolls, triplets and syncopations
%% instructions: Follow the hands: R is the right one, L the left one. The roll is only one more figure: read it like the other ones. Goal: 90 % at 60 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 50 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4^"R" sn16:32^"L" sn:32^"R" sn:32^"L" sn^"R" \tuplet 3/2 { sn4^"L" sn8^"R" } r8 sn16:32^"L" sn:32^"R" | r8 sn16:32^"L" sn:32^"R" \tuplet 3/2 { sn4^"L" sn8^"R" } sn16:32^"L" sn:32^"R" sn:32^"L" sn^"R" sn4^"L" | \break
    sn16:32^"R" sn:32^"L" sn:32^"R" sn^"L" sn16:32^"R" sn:32^"L" sn8^"R" sn16:32^"L" sn:32^"R" sn8^"L" sn4^"R" | sn4^"L" sn16:32^"R" sn:32^"L" sn:32^"R" sn:32^"L" sn16:32^"R" sn:32^"L" sn:32^"R" sn^"L" sn16:32^"R" sn:32^"L" sn:32^"R" sn^"L" | \break
    sn16:32^"R" sn:32^"L" sn:32^"R" sn:32^"L" r8 sn16:32^"R" sn:32^"L" sn4^"R" sn16:32^"L" sn:32^"R" sn8^"L" | r8 sn16:32^"R" sn:32^"L" sn16:32^"R" sn:32^"L" sn:32^"R" sn^"L" sn16:32^"R" sn:32^"L" sn:32^"R" sn:32^"L" sn4^"R" | \break
    sn16:32^"L" sn:32^"R" sn8^"L" sn4^"R" r8 sn16:32^"L" sn:32^"R" sn16:32^"L" sn:32^"R" sn:32^"L" sn:32^"R" | sn16:32^"L" sn:32^"R" sn8^"L" \tuplet 6/4 { sn16^"R" sn^"R" sn^"L" sn^"L" sn^"R" sn^"R" } r8 sn16:32^"L" sn:32^"R" sn4^"L" |
    \bar "|."
  }
  \layout { }
}
