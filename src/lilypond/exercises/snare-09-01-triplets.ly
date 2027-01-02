%% title: Triplets
%% instructions: Three equal hits for one beat: count 1 & a, in three equal parts. The hand on the click changes each time. The hands alternate, the right one begins. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 80 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4^"1" sn4^"2" \tuplet 3/2 { sn8^"3" sn^"&" sn^"a" } \tuplet 3/2 { sn8^"4" sn^"&" sn^"a" } | sn4^"1" \tuplet 3/2 { sn8^"2" sn^"&" sn^"a" } \tuplet 3/2 { sn8^"3" sn^"&" sn^"a" } sn4^"4" | \tuplet 3/2 { sn8 sn sn } sn4 sn4 \tuplet 3/2 { sn8 sn sn } | \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn8 sn sn } sn4 | \break
    sn4 \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn8 sn sn } | \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn8 sn sn } sn4 \tuplet 3/2 { sn8 sn sn } | \tuplet 3/2 { sn8 sn sn } sn4 \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn8 sn sn } | \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn8 sn sn } sn4 sn4 |
    \bar "|."
  }
  \layout { }
}
