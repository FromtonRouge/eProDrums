%% title: Three accents, one ghost note
%% instructions: The soft hit moves. The hands alternate, the right one begins. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4 sn16-> sn-> \ghost sn sn-> sn16-> sn-> sn-> \ghost sn sn16-> sn-> sn-> \ghost sn | sn16-> \ghost sn sn-> sn-> \ghost sn16 sn-> sn-> sn-> \ghost sn16 sn-> sn-> sn-> sn4 | \break
    sn4 \ghost sn16 sn-> sn-> sn-> sn16-> sn-> \ghost sn sn-> sn16-> \ghost sn sn-> sn-> | sn16-> \ghost sn sn-> sn-> sn16-> sn-> sn-> \ghost sn sn4 sn16-> sn-> sn-> \ghost sn | \break
    sn16-> sn-> \ghost sn sn-> sn4 sn16-> \ghost sn sn-> sn-> sn16-> sn-> \ghost sn sn-> | sn16-> sn-> sn-> \ghost sn sn16-> sn-> \ghost sn sn-> \ghost sn16 sn-> sn-> sn-> sn4 | \break
    \ghost sn16 sn-> sn-> sn-> sn16-> \ghost sn sn-> sn-> sn4 \ghost sn16 sn-> sn-> sn-> | \ghost sn16 sn-> sn-> sn-> sn16-> sn-> sn-> \ghost sn sn16-> \ghost sn sn-> sn-> sn4 |
    \bar "|."
  }
  \layout { }
}
