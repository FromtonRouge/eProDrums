%% title: Paradiddles with ghost notes
%% instructions: Follow the hands: R is the right one, L the left one. One accent, three ghost notes. Then two accents. Goal: 90 % at 60 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 50 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn16_"R"-> \ghost sn_"L" \ghost sn_"R" \ghost sn_"R" sn16_"L"-> \ghost sn_"R" \ghost sn_"L" \ghost sn_"L" sn16_"R"-> \ghost sn_"L" \ghost sn_"R" \ghost sn_"R" sn16_"L"-> \ghost sn_"R" \ghost sn_"L" \ghost sn_"L" | \ghost sn16_"R" \ghost sn_"R" sn_"L"-> \ghost sn_"R" \ghost sn16_"L" \ghost sn_"L" sn_"R"-> \ghost sn_"L" sn4_"R" sn16_"L"-> \ghost sn_"R" \ghost sn_"R" \ghost sn_"L" | \break
    sn16_"R"-> \ghost sn_"L" \ghost sn_"R" \ghost sn_"R" sn4_"L" sn16_"R"-> \ghost sn_"L" \ghost sn_"R" \ghost sn_"R" \ghost sn16_"L" \ghost sn_"L" sn_"R"-> \ghost sn_"L" | sn16_"R"-> \ghost sn_"L" sn_"R"-> \ghost sn_"R" sn16_"L"-> \ghost sn_"R" \ghost sn_"L" \ghost sn_"L" sn16_"R"-> \ghost sn_"L" sn_"R"-> \ghost sn_"R" sn4_"L" | \break
    sn4_"R" sn16_"L"-> \ghost sn_"R" sn_"L"-> \ghost sn_"L" sn16_"R"-> \ghost sn_"L" \ghost sn_"L" \ghost sn_"R" sn16_"L"-> \ghost sn_"R" \ghost sn_"L" \ghost sn_"L" | sn16_"R"-> \ghost sn_"L" \ghost sn_"L" \ghost sn_"R" sn4_"L" \ghost sn16_"R" \ghost sn_"R" sn_"L"-> \ghost sn_"R" sn16_"L"-> \ghost sn_"R" sn_"L"-> \ghost sn_"L" | \break
    sn16_"R"-> \ghost sn_"L" \ghost sn_"R" \ghost sn_"R" sn16_"L"-> \ghost sn_"R" \ghost sn_"R" \ghost sn_"L" \ghost sn16_"R" \ghost sn_"R" sn_"L"-> \ghost sn_"R" sn4_"L" | \ghost sn16_"R" \ghost sn_"R" sn_"L"-> \ghost sn_"R" sn16_"L"-> \ghost sn_"R" \ghost sn_"R" \ghost sn_"L" sn16_"R"-> \ghost sn_"L" \ghost sn_"L" \ghost sn_"R" sn4_"L" |
    \bar "|."
  }
  \layout { }
}
