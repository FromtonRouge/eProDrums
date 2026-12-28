%% title: A fill of two beats
%% instructions: The fill begins on the 3, with the right hand. First only the snare, then the floor tom answers to it. Leave the long notes long: the silence is a part of the fill. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 70
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc \oneVoice \stemUp sn16 sn sn sn sn8 sn \voiceOne | } \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc \oneVoice \stemUp sn8 sn16 sn tomfl8 tomfl \voiceOne | } \break
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc \oneVoice \stemUp sn16 sn tomfl8 sn16 sn tomfl8 \voiceOne | } \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc \oneVoice \stemUp sn8 sn tomfl8. sn16 \voiceOne | } cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 2 { bd4 s bd8 bd s4 | bd4 s s2 | } \repeat volta 2 { bd4 s bd8 bd s4 | bd4 s s2 | }
    \repeat volta 2 { bd4 s bd8 bd s4 | bd4 s s2 | } \repeat volta 2 { bd4 s bd8 bd s4 | bd4 s s2 | } bd1 |
    }
  >>
  \layout { }
}
