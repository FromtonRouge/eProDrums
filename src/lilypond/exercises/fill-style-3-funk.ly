%% title: Funk
%% instructions: The ghost notes of the beat continue in the fill, and the accents are where nobody waits for them. Relaxed hands, a dry sound, and a very strong 1 after the fill. Goal: 90 % at 95 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 75
    \repeat volta 4 { \oneVoice \stemUp sn16-> \ghost sn bd sn-> \ghost sn bd sn-> \ghost sn r8 sn16 sn tomfl8 bd \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { cymc8 hhc <hhc sn>8 hhc16 \ghost sn hhc16 \ghost sn hhc8 <hhc sn>8 hhc | hhc8 hhc <hhc sn>8 hhc16 \ghost sn hhc16 \ghost sn hhc8 <hhc sn>8 hhc | hhc8 hhc <hhc sn>8 hhc16 \ghost sn hhc16 \ghost sn hhc8 <hhc sn>8 hhc | \oneVoice \stemUp sn16-> \ghost sn bd sn-> \ghost sn bd sn-> \ghost sn r8 sn16 sn tomfl8 bd \voiceOne | } \break
    \repeat volta 4 { \oneVoice \stemUp <hho bd>8 <hhc sn>16 \ghost sn r16 bd sn8-> <hho bd>8 <hhc sn>16 bd sn8 tomfl \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { cymc8 hhc <hhc sn>8 hhc16 \ghost sn hhc16 \ghost sn hhc8 <hhc sn>8 hhc | hhc8 hhc <hhc sn>8 hhc16 \ghost sn hhc16 \ghost sn hhc8 <hhc sn>8 hhc | hhc8 hhc <hhc sn>8 hhc16 \ghost sn hhc16 \ghost sn hhc8 <hhc sn>8 hhc | \oneVoice \stemUp <hho bd>8 <hhc sn>16 \ghost sn r16 bd sn8-> <hho bd>8 <hhc sn>16 bd sn8 tomfl \voiceOne | } cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 4 { s1 | }
    \repeat volta 2 { bd8 bd s4 s8 bd s4 | bd8 bd s4 s8 bd s4 | bd8 bd s4 s8 bd s4 | s1 | }
    \repeat volta 4 { s1 | }
    \repeat volta 2 { bd8 bd s4 s8 bd s4 | bd8 bd s4 s8 bd s4 | bd8 bd s4 s8 bd s4 | s1 | } bd1 |
    }
  >>
  \layout { }
}
