%% title: Study: verse and chorus
%% instructions: A complete song: introduction, verse with a small opening of the hi-hat, chorus on the ride with another bass drum. Each change has its own fill. Learn each line alone, then put them together. Goal: 90 % at 90 bpm, then you are ready for your first rock songs, and for the folder Fills.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 80
    hhc4 hhc hhc hhc | hhc4 hhc hhc hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc \oneVoice \stemUp sn8 sn16 sn \voiceOne | \break
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hho | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \break
    \alternative { \volta 1 { hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | } \volta 2 { hhc8 hhc <hhc sn> hhc \oneVoice \stemUp sn8 sn16 sn tomfl8 <sn tomfl> \voiceOne | } } } \break
    \repeat volta 2 { cymc8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | \break
    \alternative { \volta 1 { cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | } \volta 2 { cymr8 cymr <cymr sn> cymr \oneVoice \stemUp sn16 sn sn sn tomfl8 sn16 sn \voiceOne | } } } cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hho | \break
    hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \oneVoice \stemUp sn8 bd sn sn16 sn tomfl8 bd <sn tomfl>4 \voiceOne | cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    s1 | s1 | bd4 s bd8 bd s4 | bd4 s bd s |
    \repeat volta 2 { bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 |
    \alternative { \volta 1 { bd4 s bd8 bd s4 | } \volta 2 { bd4 s s2 | } } }
    \repeat volta 2 { bd4 s8 bd bd4 s | bd4 s8 bd bd4 s | bd4 s8 bd bd4 s |
    \alternative { \volta 1 { bd4 s8 bd bd4 s | } \volta 2 { bd4 s8 bd s2 | } } } bd4 s bd8 bd s4 | bd4 s bd8 bd s4 |
    bd4 s bd8 bd s4 | s1 | bd1 |
    }
  >>
  \layout { }
}
