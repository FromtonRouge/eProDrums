%% title: Shuffle
%% instructions: The fill has the same long and short notes as the beat: never play straight eighth notes in a shuffle. The variation plays the first two notes of the triplet, and the third one is a hole. Goal: 90 % at 110 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 85
    \repeat volta 4 { \oneVoice \stemUp \tuplet 3/2 { sn8 r sn } \tuplet 3/2 { tomfl8 r sn } \tuplet 3/2 { sn8 sn sn } <sn tomfl>4 \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { \tuplet 3/2 { cymc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } | \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } | \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } | \oneVoice \stemUp \tuplet 3/2 { sn8 r sn } \tuplet 3/2 { tomfl8 r sn } \tuplet 3/2 { sn8 sn sn } <sn tomfl>4 \voiceOne | } \break
    \repeat volta 4 { \oneVoice \stemUp \tuplet 3/2 { sn8 sn r } \tuplet 3/2 { tomfl8 sn r } \tuplet 3/2 { sn8 r tomfl } <sn tomfl>4 \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { \tuplet 3/2 { cymc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } | \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } | \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } | \oneVoice \stemUp \tuplet 3/2 { sn8 sn r } \tuplet 3/2 { tomfl8 sn r } \tuplet 3/2 { sn8 r tomfl } <sn tomfl>4 \voiceOne | } cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 4 { s1 | }
    \repeat volta 2 { bd4 s bd s | bd4 s bd s | bd4 s bd s | s1 | }
    \repeat volta 4 { s1 | }
    \repeat volta 2 { bd4 s bd s | bd4 s bd s | bd4 s bd s | s1 | } bd1 |
    }
  >>
  \layout { }
}
