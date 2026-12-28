%% title: Swing
%% instructions: The ride sings ding, ding-a-ding, and the left foot closes the hi-hat on 2 and 4 (the cross under the staff). The fills are light: a few notes between the beats, as if you were talking with the band. Goal: 90 % at 140 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 110
    \repeat volta 4 { \oneVoice \stemUp \tuplet 3/2 { sn8 r sn } \tuplet 3/2 { r8 r tomfl } \tuplet 3/2 { r8 r sn } tomfl4 \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { cymr4 \tuplet 3/2 { cymr8 r cymr } cymr4 \tuplet 3/2 { cymr8 r cymr } | cymr4 \tuplet 3/2 { cymr8 r cymr } cymr4 \tuplet 3/2 { cymr8 r cymr } | cymr4 \tuplet 3/2 { cymr8 r cymr } cymr4 \tuplet 3/2 { cymr8 r cymr } | \oneVoice \stemUp \tuplet 3/2 { sn8 r sn } \tuplet 3/2 { r8 r tomfl } \tuplet 3/2 { r8 r sn } tomfl4 \voiceOne | } \break
    \repeat volta 4 { \oneVoice \stemUp \tuplet 3/2 { r8 sn sn } \tuplet 3/2 { tomfl8 r sn } \tuplet 3/2 { r8 sn sn } tomfl4 \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { cymr4 \tuplet 3/2 { cymr8 r cymr } cymr4 \tuplet 3/2 { cymr8 r cymr } | cymr4 \tuplet 3/2 { cymr8 r cymr } cymr4 \tuplet 3/2 { cymr8 r cymr } | cymr4 \tuplet 3/2 { cymr8 r cymr } cymr4 \tuplet 3/2 { cymr8 r cymr } | \oneVoice \stemUp \tuplet 3/2 { r8 sn sn } \tuplet 3/2 { tomfl8 r sn } \tuplet 3/2 { r8 sn sn } tomfl4 \voiceOne | } cymr1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 4 { s1 | }
    \repeat volta 2 { s4 hhp s hhp | s4 hhp s hhp | s4 hhp s hhp | s1 | }
    \repeat volta 4 { s1 | }
    \repeat volta 2 { s4 hhp s hhp | s4 hhp s hhp | s4 hhp s hhp | s1 | } bd1 |
    }
  >>
  \layout { }
}
