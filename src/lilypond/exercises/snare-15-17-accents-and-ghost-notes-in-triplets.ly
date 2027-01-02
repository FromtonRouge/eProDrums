%% title: Accents and ghost notes in triplets
%% instructions: One or two accents, the other hits are soft. The hands alternate, the right one begins. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    \tuplet 3/2 { \ghost sn8 \ghost sn sn-> } sn4 \tuplet 3/2 { \ghost sn8 \ghost sn sn-> } \tuplet 3/2 { \ghost sn8 \ghost sn sn-> } | \tuplet 3/2 { \ghost sn8 sn-> sn-> } sn4 \tuplet 3/2 { sn8-> sn-> \ghost sn } \tuplet 3/2 { \ghost sn8 sn-> sn-> } | \break
    sn4 \tuplet 3/2 { \ghost sn8 sn-> sn-> } \tuplet 3/2 { sn8-> \ghost sn sn-> } \tuplet 3/2 { sn8-> \ghost sn \ghost sn } | \tuplet 3/2 { sn8-> \ghost sn \ghost sn } \tuplet 3/2 { \ghost sn8 \ghost sn sn-> } \tuplet 3/2 { sn8-> \ghost sn \ghost sn } sn4 | \break
    \tuplet 3/2 { sn8-> \ghost sn sn-> } \tuplet 3/2 { sn8-> sn-> \ghost sn } sn4 \tuplet 3/2 { sn8-> \ghost sn sn-> } | sn4 \tuplet 3/2 { sn8-> \ghost sn \ghost sn } \tuplet 3/2 { \ghost sn8 sn-> \ghost sn } \tuplet 3/2 { sn8-> sn-> \ghost sn } | \break
    \tuplet 3/2 { \ghost sn8 sn-> \ghost sn } \tuplet 3/2 { sn8-> \ghost sn sn-> } sn4 \tuplet 3/2 { \ghost sn8 sn-> \ghost sn } | \tuplet 3/2 { sn8-> sn-> \ghost sn } \tuplet 3/2 { \ghost sn8 sn-> \ghost sn } \tuplet 3/2 { \ghost sn8 sn-> sn-> } sn4 |
    \bar "|."
  }
  \layout { }
}
