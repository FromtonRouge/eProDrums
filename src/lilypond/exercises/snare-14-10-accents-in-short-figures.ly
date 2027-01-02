%% title: Accents in short figures
%% instructions: One long hit and two short ones. The hands alternate, the right one begins. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8 sn16-> sn sn4 sn16 sn sn8-> sn16-> sn sn8 | sn8 sn16 sn-> sn8 sn sn8 sn16-> sn sn8 sn16 sn-> | \break
    sn8 sn sn8 sn16 sn-> sn16-> sn sn8 sn16 sn-> sn8 | sn16-> sn sn8 sn16 sn sn8-> sn16 sn-> sn8 sn8 sn | \break
    sn16 sn-> sn8 sn8-> sn16 sn sn4 sn8-> sn16 sn | sn8-> sn16 sn sn8 sn16-> sn sn8 sn sn16 sn sn8-> | \break
    sn4 sn16 sn-> sn8 sn8 sn16 sn-> sn8 sn16-> sn | sn16 sn sn8-> sn16-> sn sn8 sn8-> sn16 sn sn4 |
    \bar "|."
  }
  \layout { }
}
