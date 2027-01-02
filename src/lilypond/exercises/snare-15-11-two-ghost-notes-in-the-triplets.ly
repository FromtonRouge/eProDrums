%% title: Two ghost notes in the triplets
%% instructions: Only one normal hit in each triplet. The hands alternate, the right one begins. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    \tuplet 3/2 { \ghost sn8^"1" sn^"&" \ghost sn^"a" } \tuplet 3/2 { sn8^"2" sn^"&" sn^"a" } \tuplet 3/2 { sn8^"3" \ghost sn^"&" \ghost sn^"a" } sn4^"4" | sn4^"1" \tuplet 3/2 { sn8^"2" \ghost sn^"&" \ghost sn^"a" } \tuplet 3/2 { sn8^"3" sn^"&" sn^"a" } \tuplet 3/2 { \ghost sn8^"4" \ghost sn^"&" sn^"a" } | \break
    \tuplet 3/2 { \ghost sn8 \ghost sn sn } \tuplet 3/2 { \ghost sn8 \ghost sn sn } sn4 \tuplet 3/2 { \ghost sn8 \ghost sn sn } | sn4 \tuplet 3/2 { sn8 \ghost sn \ghost sn } \tuplet 3/2 { \ghost sn8 sn \ghost sn } \tuplet 3/2 { \ghost sn8 sn \ghost sn } | \break
    sn4 \tuplet 3/2 { \ghost sn8 sn \ghost sn } \tuplet 3/2 { sn8 \ghost sn \ghost sn } \tuplet 3/2 { sn8 \ghost sn \ghost sn } | sn4 \tuplet 3/2 { \ghost sn8 sn \ghost sn } \tuplet 3/2 { \ghost sn8 \ghost sn sn } \tuplet 3/2 { sn8 \ghost sn \ghost sn } | \break
    \tuplet 3/2 { sn8 \ghost sn \ghost sn } \tuplet 3/2 { \ghost sn8 \ghost sn sn } \tuplet 3/2 { \ghost sn8 sn \ghost sn } sn4 | \tuplet 3/2 { \ghost sn8 \ghost sn sn } \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { \ghost sn8 sn \ghost sn } sn4 |
    \bar "|."
  }
  \layout { }
}
