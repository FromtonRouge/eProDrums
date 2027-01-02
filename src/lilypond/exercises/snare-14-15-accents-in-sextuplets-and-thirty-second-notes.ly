%% title: Accents in sextuplets and thirty-second notes
%% instructions: One accent on the click, then two for each beat. The hands alternate, the right one begins. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn32-> sn sn sn sn sn sn sn \tuplet 6/4 { sn16-> sn sn-> sn sn-> sn } \tuplet 6/4 { sn16-> sn sn-> sn sn-> sn } sn4 | \tuplet 6/4 { sn16-> sn sn-> sn sn-> sn } sn32-> sn sn sn sn sn sn sn sn32-> sn sn sn sn sn sn sn sn4 | \break
    \tuplet 6/4 { sn16-> sn sn sn-> sn sn } sn4 sn32-> sn sn sn sn sn sn sn \tuplet 6/4 { sn16-> sn sn sn sn sn } | sn4 \tuplet 6/4 { sn16-> sn sn sn sn sn } \tuplet 6/4 { sn16-> sn sn sn-> sn sn } sn32-> sn sn sn sn-> sn sn sn | \break
    \tuplet 6/4 { sn16-> sn sn sn sn sn } sn32-> sn sn sn sn-> sn sn sn sn4 \tuplet 6/4 { sn16-> sn sn-> sn sn-> sn } | sn4 \tuplet 6/4 { sn16-> sn sn sn-> sn sn } \tuplet 6/4 { sn16-> sn sn sn sn sn } sn32-> sn sn sn sn sn sn sn | \break
    sn32-> sn sn sn sn-> sn sn sn sn4 sn32-> sn sn sn sn-> sn sn sn \tuplet 6/4 { sn16-> sn sn sn-> sn sn } | \tuplet 6/4 { sn16 sn sn sn sn sn } sn32-> sn sn sn sn-> sn sn sn \tuplet 6/4 { sn16-> sn sn sn sn sn } sn4 |
    \bar "|."
  }
  \layout { }
}
