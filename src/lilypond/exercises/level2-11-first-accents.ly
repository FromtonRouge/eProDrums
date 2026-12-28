%% title: Hands: strong and soft
%% instructions: Hit the notes with the sign > strongly, and the other ones softly: raise the stick only for the strong ones. eProDrums checks the time, not the force: listen to yourself. Goal: 90 % at 85 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8->_"R" sn_"L" sn_"R" sn_"L" sn->_"R" sn_"L" sn_"R" sn_"L" | sn8->_"R" sn_"L" sn_"R" sn_"L" sn->_"R" sn_"L" sn_"R" sn_"L" | \break
    sn8->_"R" sn_"L" sn->_"R" sn_"L" sn->_"R" sn_"L" sn->_"R" sn_"L" | sn8->_"R" sn_"L" sn->_"R" sn_"L" sn->_"R" sn_"L" sn->_"R" sn_"L" | \break
    sn8_"R" sn->_"L" sn_"R" sn->_"L" sn_"R" sn->_"L" sn_"R" sn->_"L" | sn8_"R" sn->_"L" sn_"R" sn->_"L" sn_"R" sn->_"L" sn_"R" sn->_"L" | \break
    sn8->_"R" sn_"L" sn_"R" sn->_"L" sn_"R" sn_"L" sn->_"R" sn_"L" | sn8->_"R" sn_"L" sn_"R" sn->_"L" sn_"R" sn_"L" sn->_"R" sn_"L" |
    \bar "|."
  }
  \layout { }
}
