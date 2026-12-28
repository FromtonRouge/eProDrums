%% title: Hands: strong and soft
%% instructions: The sign > above a note is an accent: hit these notes strongly, and the other ones softly: raise the stick only for the strong ones. eProDrums checks the time, not the force: listen to yourself. Goal: 90 % at 85 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    \repeat volta 2 { sn8->_"R" sn_"L" sn_"R" sn_"L" sn->_"R" sn_"L" sn_"R" sn_"L" | } \repeat volta 2 { sn8->_"R" sn_"L" sn->_"R" sn_"L" sn->_"R" sn_"L" sn->_"R" sn_"L" | } \repeat volta 2 { sn8_"R" sn->_"L" sn_"R" sn->_"L" sn_"R" sn->_"L" sn_"R" sn->_"L" | } \repeat volta 2 { sn8->_"R" sn_"L" sn_"R" sn->_"L" sn_"R" sn_"L" sn->_"R" sn_"L" | }
  }
  \layout { }
}
