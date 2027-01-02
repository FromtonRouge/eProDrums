%% title: Accents and dotted figures
%% instructions: The accent is on the long note, or on the short one. The hands alternate, the right one begins. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8 sn sn16-> sn8 sn16 sn8. sn16-> sn8. sn16-> | sn16 sn8-> sn16 sn16 sn8-> sn16 sn16-> sn8 sn16 sn8 sn | \break
    sn16-> sn8. sn16-> sn8. sn8 sn sn16 sn8.-> | sn16 sn8 sn16-> sn8. sn16-> sn4 sn16-> sn8 sn16 | \break
    sn4 sn16 sn8 sn16-> sn16 sn8.-> sn8.-> sn16 | sn8. sn16-> sn8.-> sn16 sn16-> sn8. sn4 | \break
    sn16-> sn8 sn16 sn4 sn16 sn8-> sn16 sn16 sn8 sn16-> | sn8.-> sn16 sn16 sn8.-> sn16 sn8 sn16-> sn4 |
    \bar "|."
  }
  \layout { }
}
