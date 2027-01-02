%% title: Sixteenth and thirty-second notes
%% instructions: Four hits, then eight: two times faster. The hands alternate, the right one begins. Goal: 90 % at 60 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 50 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4 sn4 sn32 sn sn sn sn sn sn sn sn16 sn sn sn | sn16 sn sn sn sn16 sn sn sn sn32 sn sn sn sn sn sn sn sn32 sn sn sn sn sn sn sn | \break
    sn16 sn sn sn sn4 sn32 sn sn sn sn sn sn sn sn4 | sn4 sn32 sn sn sn sn sn sn sn sn4 sn16 sn sn sn | \break
    sn32 sn sn sn sn sn sn sn sn32 sn sn sn sn sn sn sn sn16 sn sn sn sn32 sn sn sn sn sn sn sn | sn32 sn sn sn sn sn sn sn sn16 sn sn sn sn32 sn sn sn sn sn sn sn sn32 sn sn sn sn sn sn sn | \break
    sn32 sn sn sn sn sn sn sn sn32 sn sn sn sn sn sn sn sn4 sn32 sn sn sn sn sn sn sn | sn32 sn sn sn sn sn sn sn sn32 sn sn sn sn sn sn sn sn16 sn sn sn sn4 |
    \bar "|."
  }
  \layout { }
}
