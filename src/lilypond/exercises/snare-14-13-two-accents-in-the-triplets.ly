%% title: Two accents in the triplets
%% instructions: The low hit moves. The hands alternate, the right one begins. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn8-> sn sn-> } \tuplet 3/2 { sn8 sn sn } sn4 | \tuplet 3/2 { sn8 sn-> sn-> } \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn8 sn-> sn-> } sn4 | \break
    sn4 \tuplet 3/2 { sn8-> sn sn-> } \tuplet 3/2 { sn8-> sn-> sn } \tuplet 3/2 { sn8 sn sn } | \tuplet 3/2 { sn8-> sn-> sn } \tuplet 3/2 { sn8-> sn-> sn } sn4 \tuplet 3/2 { sn8-> sn-> sn } | \break
    \tuplet 3/2 { sn8 sn-> sn-> } \tuplet 3/2 { sn8-> sn sn-> } \tuplet 3/2 { sn8-> sn sn-> } sn4 | \tuplet 3/2 { sn8-> sn sn-> } sn4 \tuplet 3/2 { sn8 sn-> sn-> } \tuplet 3/2 { sn8 sn-> sn-> } | \break
    sn4 \tuplet 3/2 { sn8 sn-> sn-> } \tuplet 3/2 { sn8-> sn-> sn } \tuplet 3/2 { sn8-> sn sn-> } | \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn8-> sn-> sn } \tuplet 3/2 { sn8 sn-> sn-> } sn4 |
    \bar "|."
  }
  \layout { }
}
