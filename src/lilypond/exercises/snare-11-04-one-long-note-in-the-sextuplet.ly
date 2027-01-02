%% title: One long note in the sextuplet
%% instructions: The long note can be first, in the middle, or last. The hands alternate, the right one begins. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4^"1" \tuplet 6/4 { sn8^"2" sn16^"&" sn sn^"a" sn } \tuplet 3/2 { sn8^"3" sn^"&" sn^"a" } \tuplet 6/4 { sn16^"4" sn sn^"&" sn sn8^"a" } | sn4^"1" \tuplet 6/4 { sn8^"2" sn16^"&" sn sn^"a" sn } \tuplet 6/4 { sn16^"3" sn sn^"&" sn sn8^"a" } \tuplet 6/4 { sn16^"4" sn sn^"&" sn sn^"a" sn } | \break
    \tuplet 6/4 { sn16 sn sn8 sn16 sn } \tuplet 6/4 { sn16 sn sn sn sn sn } \tuplet 6/4 { sn8 sn16 sn sn sn } sn4 | \tuplet 6/4 { sn16 sn sn8 sn16 sn } \tuplet 6/4 { sn16 sn sn8 sn16 sn } \tuplet 6/4 { sn16 sn sn sn sn8 } sn4 | \break
    \tuplet 6/4 { sn16 sn sn sn sn8 } \tuplet 6/4 { sn16 sn sn sn sn8 } \tuplet 6/4 { sn16 sn sn8 sn16 sn } sn4 | \tuplet 6/4 { sn8 sn16 sn sn sn } sn4 \tuplet 6/4 { sn16 sn sn8 sn16 sn } \tuplet 6/4 { sn8 sn16 sn sn sn } | \break
    sn4 \tuplet 6/4 { sn16 sn sn sn sn8 } \tuplet 6/4 { sn8 sn16 sn sn sn } \tuplet 6/4 { sn16 sn sn8 sn16 sn } | \tuplet 6/4 { sn8 sn16 sn sn sn } \tuplet 6/4 { sn8 sn16 sn sn sn } \tuplet 6/4 { sn16 sn sn sn sn sn } sn4 |
    \bar "|."
  }
  \layout { }
}
