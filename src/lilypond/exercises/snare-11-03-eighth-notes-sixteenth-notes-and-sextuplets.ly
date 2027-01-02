%% title: Eighth notes, sixteenth notes and sextuplets
%% instructions: Two, four, six. From four to six is the hard change. The hands alternate, the right one begins. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4 sn4 \tuplet 6/4 { sn16 sn sn sn sn sn } \tuplet 6/4 { sn16 sn sn sn sn sn } | sn8 sn \tuplet 6/4 { sn16 sn sn sn sn sn } sn8 sn sn16 sn sn sn | \break
    sn4 \tuplet 6/4 { sn16 sn sn sn sn sn } sn16 sn sn sn sn4 | sn16 sn sn sn sn8 sn \tuplet 6/4 { sn16 sn sn sn sn sn } \tuplet 6/4 { sn16 sn sn sn sn sn } | \break
    \tuplet 6/4 { sn16 sn sn sn sn sn } sn16 sn sn sn \tuplet 6/4 { sn16 sn sn sn sn sn } sn8 sn | \tuplet 6/4 { sn16 sn sn sn sn sn } sn4 sn16 sn sn sn \tuplet 6/4 { sn16 sn sn sn sn sn } | \break
    \tuplet 6/4 { sn16 sn sn sn sn sn } \tuplet 6/4 { sn16 sn sn sn sn sn } sn4 \tuplet 6/4 { sn16 sn sn sn sn sn } | \tuplet 6/4 { sn16 sn sn sn sn sn } sn8 sn sn8 sn sn4 |
    \bar "|."
  }
  \layout { }
}
