%% title: Accents on eighth notes
%% instructions: On the click, then between the clicks. The other hits do not become louder. The hands alternate, the right one begins. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4_"1" sn8_"2" sn_"&"-> sn4_"3" sn8_"4"-> sn_"&" | sn8_"1" sn_"&" sn4_"2" sn8_"3"-> sn_"&" sn8_"4" sn_"&"-> | \break
    sn8 sn-> sn8 sn sn8 sn-> sn8 sn-> | sn8-> sn sn8-> sn sn8 sn sn8-> sn | \break
    sn8 sn-> sn4 sn8 sn-> sn8 sn-> | sn8-> sn sn8 sn-> sn8-> sn sn4 | \break
    sn8 sn-> sn8-> sn sn8 sn-> sn8 sn | sn8 sn sn8-> sn sn8-> sn sn4 |
    \bar "|."
  }
  \layout { }
}
