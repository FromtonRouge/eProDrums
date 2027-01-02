%% title: Quarter note triplets
%% instructions: Three equal hits for two beats. Count the triplets, and play one hit of two. The hands alternate, the right one begins. Goal: 90 % at 85 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 75 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8^"1" sn^"&" sn8^"2" sn^"&" \tuplet 3/2 { sn4^"3" sn^"a" sn^"&" } | sn4^"1" \tuplet 3/2 { sn4^"2" sn^"a" sn^"&" } sn4^"4" | \tuplet 3/2 { sn4 sn sn } \tuplet 3/2 { sn8 sn sn } sn8 sn | \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn4 sn sn } sn8 sn | \break
    \tuplet 3/2 { sn4 sn sn } sn8 sn \tuplet 3/2 { sn8 sn sn } | sn8 sn sn4 \tuplet 3/2 { sn4 sn sn } | sn4 \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn4 sn sn } | \tuplet 3/2 { sn4 sn sn } sn4 sn4 |
    \bar "|."
  }
  \layout { }
}
