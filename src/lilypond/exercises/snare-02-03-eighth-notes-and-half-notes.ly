%% title: Eighth notes and half notes
%% instructions: Count the two beats of the half notes with their &. The hands alternate, the right one begins. Goal: 90 % at 100 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 90 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8 sn sn8 sn sn2 | sn8 sn sn8 sn sn8 sn sn8 sn | sn8 sn sn8 sn sn2 | sn8 sn sn2 sn8 sn | \break
    sn2 sn8 sn sn8 sn | sn8 sn sn8 sn sn8 sn sn8 sn | sn8 sn sn2 sn8 sn | sn2 sn8 sn sn8 sn |
    \bar "|."
  }
  \layout { }
}
