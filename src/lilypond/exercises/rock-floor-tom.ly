%% title: Rock: the floor tom beat
%% instructions: The right hand leaves the hi-hat for the floor tom: the sound becomes dark, for a verse or an introduction. A tom gives less help to the stick than a cymbal, so the wrist works more. Goal: 90 % at 115 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 85
    \repeat volta 4 { tomfl8 tomfl <tomfl sn> tomfl tomfl tomfl <tomfl sn> tomfl | \textEndMark "x 4" } \repeat volta 4 { hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \textEndMark "x 4" } \repeat volta 3 { tomfl8 tomfl <tomfl sn> tomfl tomfl tomfl <tomfl sn> tomfl | \textEndMark "x 3" } tomfl8 tomfl <tomfl sn> tomfl \oneVoice \stemUp sn8 sn16 sn tomfl8 <sn tomfl> \voiceOne | \break
    cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \repeat volta 2 { hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | }
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 4 { bd4 s bd s | } \repeat volta 4 { bd4 s bd8 bd s4 | } \repeat volta 3 { bd4 s bd s | } bd4 s s2 |
    bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | \repeat volta 2 { bd4 s bd8 bd s4 | }
    }
  >>
  \layout { }
}
