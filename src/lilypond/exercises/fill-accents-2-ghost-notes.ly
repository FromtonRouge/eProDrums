%% title: Accents and ghost notes
%% instructions: The notes with a small line are ghost notes: the stick only falls from a few centimetres. They are more felt than heard, and they carry the accents. Too loud, and the fill becomes a machine gun. Goal: 90 % at 85 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 70
    \repeat volta 4 { \oneVoice \stemUp sn16-> \ghost sn \ghost sn sn-> \ghost sn \ghost sn sn-> \ghost sn tomfl8 tomfl16 sn-> r8 <sn tomfl> \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \oneVoice \stemUp sn16-> \ghost sn \ghost sn sn-> \ghost sn \ghost sn sn-> \ghost sn tomfl8 tomfl16 sn-> r8 <sn tomfl> \voiceOne | } \break
    \repeat volta 4 { \oneVoice \stemUp sn16-> \ghost sn \ghost sn \ghost sn tomfl8-> sn16-> \ghost sn \ghost sn \ghost sn sn-> \ghost sn <sn tomfl>4 \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \oneVoice \stemUp sn16-> \ghost sn \ghost sn \ghost sn tomfl8-> sn16-> \ghost sn \ghost sn \ghost sn sn-> \ghost sn <sn tomfl>4 \voiceOne | } cymc1 |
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
