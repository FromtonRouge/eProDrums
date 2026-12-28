%% title: Three, three, two
%% instructions: Eight eighth notes can be 4 + 4, or 3 + 3 + 2: the accents of the toms walk away from the click, and meet it again. The bass drum plays with them. Count the click with the voice. Goal: 90 % at 95 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 75
    \repeat volta 4 { \oneVoice \stemUp <tomh bd>8. tomh <tomfl bd>8 sn16 sn sn sn <sn tomfl>8 <sn tomfl> \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \oneVoice \stemUp <tomh bd>8. tomh <tomfl bd>8 sn16 sn sn sn <sn tomfl>8 <sn tomfl> \voiceOne | } \break
    \repeat volta 4 { \oneVoice \stemUp <tomfl bd>8 sn16 sn sn8 <tomfl bd>8 sn16 sn sn8 <tomfl bd>8 <sn tomfl> \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \oneVoice \stemUp <tomfl bd>8 sn16 sn sn8 <tomfl bd>8 sn16 sn sn8 <tomfl bd>8 <sn tomfl> \voiceOne | } cymc1 |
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
