%% title: Three quick hits
%% instructions: An eighth note and three quick hits, or the reverse: half of a sextuplet. The hands alternate, the right one begins. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8^"1" \tuplet 3/2 { sn16^"&" sn sn } sn4^"2" \tuplet 3/2 { sn16^"3" sn sn } sn8^"&" sn4^"4" | sn8^"1" sn^"&" \tuplet 3/2 { sn16^"2" sn sn } sn8^"&" sn4^"3" sn8^"4" \tuplet 3/2 { sn16^"&" sn sn } | \break
    \tuplet 3/2 { sn16 sn sn } sn8 sn8 sn sn8 \tuplet 3/2 { sn16 sn sn } sn8 \tuplet 3/2 { sn16 sn sn } | sn4 sn8 \tuplet 3/2 { sn16 sn sn } \tuplet 3/2 { sn16 sn sn } sn8 \tuplet 3/2 { sn16 sn sn } sn8 | \break
    \tuplet 3/2 { sn16 sn sn } sn8 \tuplet 3/2 { sn16 sn sn } sn8 sn8 sn sn8 \tuplet 3/2 { sn16 sn sn } | sn8 \tuplet 3/2 { sn16 sn sn } \tuplet 3/2 { sn16 sn sn } sn8 sn8 \tuplet 3/2 { sn16 sn sn } sn8 sn | \break
    \tuplet 3/2 { sn16 sn sn } sn8 sn8 \tuplet 3/2 { sn16 sn sn } sn8 sn \tuplet 3/2 { sn16 sn sn } sn8 | sn8 \tuplet 3/2 { sn16 sn sn } sn8 \tuplet 3/2 { sn16 sn sn } sn4 sn4 |
    \bar "|."
  }
  \layout { }
}
