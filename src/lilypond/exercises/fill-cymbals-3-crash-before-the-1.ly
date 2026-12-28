%% title: The crash comes before the 1
%% instructions: The fill prepares a crash on the 4 and: half a beat before everybody expects it. Then nothing on the 1: this hole is the difficult part. Count it aloud. Goal: 90 % at 95 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 75
    \repeat volta 4 { \oneVoice \stemUp sn8 sn16 sn tomfl8 sn sn16 sn sn sn tomfl8 <cymc bd> \voiceOne | \textEndMark "x 4" } cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \break
    \oneVoice \stemUp sn8 sn16 sn tomfl8 sn sn16 sn sn sn tomfl8 <cymc bd> \voiceOne | \break
    \repeat volta 2 { r8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \oneVoice \stemUp sn8 sn r16 sn sn sn tomfl8 tomfl sn8 <cymc bd> \voiceOne | }
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 4 { s1 | } bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 |
    s1 |
    \repeat volta 2 { s4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | s1 | }
    }
  >>
  \layout { }
}
