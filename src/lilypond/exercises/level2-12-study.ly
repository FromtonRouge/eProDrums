%% title: Study: verse and chorus
%% instructions: A complete song: introduction, verse with a small opening of the hi-hat, chorus on the ride with another bass drum, and a fill before each change. Learn each line alone, then put them together. Goal: 90 % at 90 bpm, then you are ready for your first rock songs.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 80
    hhc4 hhc hhc hhc | hhc4 hhc hhc hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc sn16 sn sn sn | \break
    cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hho | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hho | \break
    hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hho | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc sn16 sn tomh tomh tomml tomml tomfl tomfl | \break
    cymc8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | \break
    cymc8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr sn16 sn sn sn tomfl tomfl tomfl tomfl | \break
    cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hho | \break
    hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | sn16 sn sn sn tomh tomh tomh tomh tomml tomml tomml tomml tomfl tomfl tomfl tomfl | cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    s1 | s1 | bd4 s bd8 bd s4 | bd4 s bd s |
    bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 |
    bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s s2 |
    bd4 s8 bd bd4 s | bd4 s8 bd bd4 s | bd4 s8 bd bd4 s | bd4 s8 bd bd4 s |
    bd4 s8 bd bd4 s | bd4 s8 bd bd4 s | bd4 s8 bd bd4 s | bd4 s s2 |
    bd4 s bd8 bd s4 | bd4 s bd8 bd s4 |
    bd4 s bd8 bd s4 | s1 | bd1 |
    }
  >>
  \layout { }
}
