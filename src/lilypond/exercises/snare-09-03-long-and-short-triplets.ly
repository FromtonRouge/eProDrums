%% title: Long and short triplets
%% instructions: A quarter note and an eighth note in one triplet: this is the shuffle. Then the reverse. The hands alternate, the right one begins. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 80 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    \tuplet 3/2 { sn4^"1" sn8^"a" } \tuplet 3/2 { sn4^"2" sn8^"a" } sn4^"3" \tuplet 3/2 { sn8^"4" sn^"&" sn^"a" } | \tuplet 3/2 { sn4^"1" sn8^"a" } \tuplet 3/2 { sn8^"2" sn^"&" sn^"a" } \tuplet 3/2 { sn4^"3" sn8^"a" } sn4^"4" | sn4 \tuplet 3/2 { sn8 sn4 } \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn8 sn4 } | \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn4 sn8 } \tuplet 3/2 { sn8 sn4 } sn4 | \break
    sn4 \tuplet 3/2 { sn4 sn8 } \tuplet 3/2 { sn4 sn8 } \tuplet 3/2 { sn8 sn4 } | \tuplet 3/2 { sn8 sn4 } \tuplet 3/2 { sn8 sn4 } sn4 \tuplet 3/2 { sn4 sn8 } | \tuplet 3/2 { sn8 sn4 } sn4 \tuplet 3/2 { sn8 sn4 } \tuplet 3/2 { sn4 sn8 } | \tuplet 3/2 { sn8 sn4 } \tuplet 3/2 { sn8 sn4 } \tuplet 3/2 { sn4 sn8 } sn4 |
    \bar "|."
  }
  \layout { }
}
