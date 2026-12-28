%% title: Paradiddle on the drums
%% instructions: R L R R, L R L L: two hits of the same hand let the other one travel. The accents go to the toms, the soft notes stay on the snare. In the variation the bass drum plays with the accents. Goal: 90 % at 85 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 70 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    \repeat volta 4 { \oneVoice \stemUp tomfl16->_"R" sn_"L" sn_"R" sn_"R" tomh->_"L" sn_"R" sn_"L" sn_"L" tomfl16->_"R" sn_"L" sn_"R" sn_"R" tomh->_"L" sn_"R" sn_"L" sn_"L" \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \oneVoice \stemUp tomfl16->_"R" sn_"L" sn_"R" sn_"R" tomh->_"L" sn_"R" sn_"L" sn_"L" tomfl16->_"R" sn_"L" sn_"R" sn_"R" tomh->_"L" sn_"R" sn_"L" sn_"L" \voiceOne | } \break
    \repeat volta 4 { \oneVoice \stemUp <tomfl bd>16->_"R" sn_"L" sn_"R" sn_"R" <tomh bd>->_"L" sn_"R" sn_"L" sn_"L" <tomfl bd>16->_"R" sn_"L" sn_"R" sn_"R" <sn tomfl>4 \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \oneVoice \stemUp <tomfl bd>16->_"R" sn_"L" sn_"R" sn_"R" <tomh bd>->_"L" sn_"R" sn_"L" sn_"L" <tomfl bd>16->_"R" sn_"L" sn_"R" sn_"R" <sn tomfl>4 \voiceOne | } cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 4 { s1 | }
    \repeat volta 2 { bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | s1 | }
    \repeat volta 4 { s1 | }
    \repeat volta 2 { bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | s1 | } bd1 |
    }
  >>
  \layout { }
}
