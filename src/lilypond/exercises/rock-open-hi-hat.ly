%% title: Rock: open hi-hat
%% instructions: Verse with the hi-hat closed, chorus with the hi-hat open. For the open part, the cymbals still touch each other a little on a real hi-hat; here open the pedal clearly, and close it exactly on the 1 of the next part. Goal: 90 % at 120 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 90
    \repeat volta 3 { hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \textEndMark "x 3" } hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hho | \repeat volta 4 { hho4 <hho sn> hho <hho sn> | \textEndMark "x 4" } \repeat volta 3 { hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \textEndMark "x 3" } \break
    hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hho | \repeat volta 4 { hho4 <hho sn> hho <hho sn> | \textEndMark "x 4" }
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 3 { bd4 s bd8 bd s4 | } bd4 s bd8 bd s4 | \repeat volta 4 { bd4 s bd8 bd s4 | } \repeat volta 3 { bd4 s bd8 bd s4 | }
    bd4 s bd8 bd s4 | \repeat volta 4 { bd4 s8 bd bd4 s | }
    }
  >>
  \layout { }
}
