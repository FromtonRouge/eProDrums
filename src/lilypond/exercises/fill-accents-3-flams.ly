%% title: Fills with flams
%% instructions: The small note just before the big one is a flam: the two hands play almost together, the soft one a little before. Only one hit, but large. Put it where the fill must speak. Goal: 90 % at 95 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 75
    \repeat volta 4 { \oneVoice \stemUp \acciaccatura sn8 sn8 sn sn16 sn tomfl8 \acciaccatura sn8 sn8 sn sn16 sn <sn tomfl>8 \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \oneVoice \stemUp \acciaccatura sn8 sn8 sn sn16 sn tomfl8 \acciaccatura sn8 sn8 sn sn16 sn <sn tomfl>8 \voiceOne | } \break
    \repeat volta 4 { \oneVoice \stemUp \acciaccatura sn8 sn4 tomfl8 tomfl \acciaccatura sn8 sn4 <sn tomfl> \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \oneVoice \stemUp \acciaccatura sn8 sn4 tomfl8 tomfl \acciaccatura sn8 sn4 <sn tomfl> \voiceOne | } cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 4 { \grace s8 s1 | }
    \repeat volta 2 { bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | \grace s8 s1 | }
    \repeat volta 4 { \grace s8 s1 | }
    \repeat volta 2 { bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | \grace s8 s1 | } bd1 |
    }
  >>
  \layout { }
}
