%% title: Rock: open hi-hat
%% instructions: Verse with the hi-hat closed, chorus with the hi-hat open. For the open part, the cymbals still touch each other a little on a real hi-hat; here open the pedal clearly, and close it exactly on the 1 of the next part. Goal: 90 % at 120 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 90
    hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hho | \break
    hho4 <hho sn> hho <hho sn> | hho4 <hho sn> hho <hho sn> | hho4 <hho sn> hho <hho sn> | hho4 <hho sn> hho <hho sn> | \break
    hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hho | \break
    hho4 <hho sn> hho <hho sn> | hho4 <hho sn> hho <hho sn> | hho4 <hho sn> hho <hho sn> | hho4 <hho sn> hho <hho sn> |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 |
    bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 |
    bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 |
    bd4 s8 bd bd4 s | bd4 s8 bd bd4 s | bd4 s8 bd bd4 s | bd4 s8 bd bd4 s |
    }
  >>
  \layout { }
}
