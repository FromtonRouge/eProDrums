%% title: Triplets and sextuplets
%% instructions: Three hits, then six: the hands go two times faster, the count is the same. The hands alternate, the right one begins. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    \tuplet 3/2 { sn8^"1" sn^"&" sn^"a" } \tuplet 3/2 { sn8^"2" sn^"&" sn^"a" } \tuplet 6/4 { sn16^"3" sn sn^"&" sn sn^"a" sn } sn4^"4" | \tuplet 3/2 { sn8^"1" sn^"&" sn^"a" } sn4^"2" sn4^"3" \tuplet 6/4 { sn16^"4" sn sn^"&" sn sn^"a" sn } | \break
    sn4 \tuplet 3/2 { sn8 sn sn } \tuplet 6/4 { sn16 sn sn sn sn sn } \tuplet 6/4 { sn16 sn sn sn sn sn } | sn4 \tuplet 6/4 { sn16 sn sn sn sn sn } \tuplet 6/4 { sn16 sn sn sn sn sn } \tuplet 3/2 { sn8 sn sn } | \break
    \tuplet 6/4 { sn16 sn sn sn sn sn } sn4 \tuplet 6/4 { sn16 sn sn sn sn sn } \tuplet 3/2 { sn8 sn sn } | \tuplet 6/4 { sn16 sn sn sn sn sn } \tuplet 6/4 { sn16 sn sn sn sn sn } \tuplet 3/2 { sn8 sn sn } \tuplet 6/4 { sn16 sn sn sn sn sn } | \break
    \tuplet 6/4 { sn16 sn sn sn sn sn } \tuplet 6/4 { sn16 sn sn sn sn sn } sn4 \tuplet 6/4 { sn16 sn sn sn sn sn } | \tuplet 6/4 { sn16 sn sn sn sn sn } \tuplet 6/4 { sn16 sn sn sn sn sn } \tuplet 3/2 { sn8 sn sn } sn4 |
    \bar "|."
  }
  \layout { }
}
