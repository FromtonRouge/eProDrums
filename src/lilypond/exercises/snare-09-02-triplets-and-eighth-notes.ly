%% title: Triplets and eighth notes
%% instructions: Three hits, then two: the hard part is the change. Keep the click in your ear. The hands alternate, the right one begins. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 80 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4^"1" \tuplet 3/2 { sn8^"2" sn^"&" sn^"a" } sn4^"3" sn4^"4" | sn8 sn \tuplet 3/2 { sn8 sn sn } sn8 sn sn4 | \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn8 sn sn } sn4 sn8 sn | sn4 sn8 sn \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn8 sn sn } | \break
    \tuplet 3/2 { sn8 sn sn } sn8 sn sn8 sn \tuplet 3/2 { sn8 sn sn } | \tuplet 3/2 { sn8 sn sn } sn4 \tuplet 3/2 { sn8 sn sn } sn8 sn | \tuplet 3/2 { sn8 sn sn } sn4 \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn8 sn sn } | sn8 sn \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn8 sn sn } sn4 |
    \bar "|."
  }
  \layout { }
}
