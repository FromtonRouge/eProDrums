%% title: Triplets with rests
%% instructions: One of the three hits is silent. The hands alternate, the right one begins. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 80 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    \tuplet 3/2 { sn8^"1" sn^"&" sn^"a" } \tuplet 3/2 { r8^"2" sn^"&" sn^"a" } \tuplet 3/2 { r8^"3" sn^"&" sn^"a" } sn4^"4" | sn4^"1" \tuplet 3/2 { sn8^"2" r sn^"a" } \tuplet 3/2 { sn8^"3" sn^"&" sn^"a" } \tuplet 3/2 { sn8^"4" r sn^"a" } | \tuplet 3/2 { sn8 r sn } \tuplet 3/2 { sn8 r sn } sn4 \tuplet 3/2 { r8 sn sn } | sn4 \tuplet 3/2 { sn8 sn r } \tuplet 3/2 { sn8 sn r } \tuplet 3/2 { sn8 r sn } | \break
    \tuplet 3/2 { sn8 sn r } sn4 \tuplet 3/2 { sn8 r sn } \tuplet 3/2 { sn8 sn r } | sn4 \tuplet 3/2 { r8 sn sn } \tuplet 3/2 { sn8 r sn } \tuplet 3/2 { r8 sn sn } | \tuplet 3/2 { r8 sn sn } \tuplet 3/2 { sn8 sn r } \tuplet 3/2 { r8 sn sn } sn4 | \tuplet 3/2 { sn8 sn r } \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn8 sn r } sn4 |
    \bar "|."
  }
  \layout { }
}
