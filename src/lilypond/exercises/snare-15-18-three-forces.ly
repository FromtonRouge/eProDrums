%% title: Three forces
%% instructions: Loud, normal, soft: three heights of the stick. The hands alternate, the right one begins. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    \ghost sn16 sn sn-> \ghost sn \ghost sn16 sn sn-> \ghost sn sn16-> sn \ghost sn sn sn8 sn | sn16-> sn sn \ghost sn sn16-> sn sn \ghost sn sn8 sn sn16-> sn sn \ghost sn | \break
    sn4 \tuplet 3/2 { \ghost sn8 sn-> sn } \tuplet 3/2 { sn8-> sn \ghost sn } \tuplet 3/2 { sn8-> sn \ghost sn } | \tuplet 3/2 { \ghost sn8 sn-> sn } sn4 sn16 \ghost sn sn-> \ghost sn sn16 \ghost sn sn-> \ghost sn | \break
    sn8 sn \tuplet 3/2 { sn8-> sn \ghost sn } \tuplet 3/2 { sn8 \ghost sn sn-> } \tuplet 3/2 { sn8 \ghost sn sn-> } | sn8 sn sn16-> sn \ghost sn sn \tuplet 3/2 { \ghost sn8 sn-> sn } \tuplet 3/2 { \ghost sn8 sn-> sn } | \break
    sn16-> \ghost sn sn \ghost sn sn16-> \ghost sn sn \ghost sn sn4 sn16 sn-> \ghost sn sn | \tuplet 3/2 { sn8 \ghost sn sn-> } \tuplet 3/2 { sn8 \ghost sn sn-> } \ghost sn16 sn sn-> \ghost sn sn4 | \break
    sn16 sn-> \ghost sn sn sn8 sn sn16-> \ghost sn sn \ghost sn \ghost sn16 sn sn-> \ghost sn | sn16-> sn \ghost sn sn sn16 sn-> \ghost sn sn sn4 sn16-> \ghost sn sn \ghost sn | \break
    \tuplet 3/2 { sn8-> sn \ghost sn } sn16 \ghost sn sn-> \ghost sn sn16-> sn sn \ghost sn sn4 | sn16 \ghost sn sn-> \ghost sn sn8 sn sn16 sn-> \ghost sn sn sn16-> sn \ghost sn sn | \break
    sn4 \ghost sn16 sn sn-> \ghost sn \tuplet 3/2 { sn8 \ghost sn sn-> } \tuplet 3/2 { \ghost sn8 sn-> sn } | \tuplet 3/2 { sn8 \ghost sn sn-> } sn4 \tuplet 3/2 { sn8-> sn \ghost sn } sn16 sn-> \ghost sn sn | \break
    sn16-> sn sn \ghost sn sn16 \ghost sn sn-> \ghost sn \ghost sn16 sn sn-> \ghost sn sn8 sn | sn16 \ghost sn sn-> \ghost sn sn16 sn-> \ghost sn sn sn16 \ghost sn sn-> \ghost sn sn4 |
    \bar "|."
  }
  \layout { }
}
