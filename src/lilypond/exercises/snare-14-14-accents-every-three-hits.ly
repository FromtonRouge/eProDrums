%% title: Accents every three hits
%% instructions: The accents go across the clicks: three and three and three. Keep the click in your ear. The hands alternate, the right one begins. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn16-> sn sn sn-> sn16 sn sn-> sn sn16-> sn sn sn-> sn16 sn sn-> sn | sn16-> sn sn sn-> sn16 sn sn-> sn sn16-> sn sn sn-> sn16 sn sn-> sn | \break
    sn16-> sn sn sn-> sn16 sn sn-> sn sn16 sn-> sn sn sn16-> sn sn sn | sn16-> sn sn sn-> sn16 sn sn-> sn sn16 sn-> sn sn sn16-> sn sn-> sn | \break
    sn16-> sn sn-> sn sn16 sn-> sn sn sn16-> sn sn-> sn sn16 sn-> sn sn | sn16-> sn sn sn-> sn16 sn-> sn sn sn16-> sn sn sn-> sn16 sn-> sn sn | \break
    sn16-> sn sn sn sn16 sn-> sn sn sn16 sn sn-> sn sn16 sn sn sn | sn16-> sn sn sn sn16 sn-> sn sn sn16-> sn sn sn sn16 sn-> sn sn |
    \bar "|."
  }
  \layout { }
}
