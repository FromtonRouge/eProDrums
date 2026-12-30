set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS
    Widgets
    OpenGL
    OpenGLWidgets
    Svg
    PrintSupport
    Concurrent
    Network
)

find_package(Boost REQUIRED COMPONENTS
    filesystem
    serialization
    thread
    chrono
    program_options
    iostreams
)

find_package(PortMidi CONFIG REQUIRED)
find_package(unofficial-qwt CONFIG REQUIRED)
find_package(unofficial-sqlite3 CONFIG REQUIRED)
find_package(Ogg CONFIG REQUIRED)
find_package(Opus CONFIG REQUIRED)

set(EPRODRUMS_HEADERS
    AbstractItemModel.h
    AddMidiNote.h
    ApplicationTools.h
    AnyProperty.h
    AudioOutput.h
    BeatCurve.h
    ChartView.h
    CmdInsertRows.h
    CmdRemoveRows.h
    CmdMoveSlot.h
    CmdRemoveSlots.h
    CmdSetData.h
    CommandLine.h
    DialogAbout.h
    DialogFunction.h
    DoubleHitLearner.h
    DoubleHitLearnDlg.h
    ExerciseList.h
    ExercisePlayer.h
    CenteredText.h
    ExerciseReport.h
    ExerciseStats.h
    ExerciseStatsWidget.h
    FieldFilter.h
    ExerciseReportView.h
    ReportActions.h
    CommandPadsDlg.h
    ConFile.h
    Exercises.h
    ExercisesWidget.h
    ExerciseTree.h
    Export.h
    ExportDlg.h
    YargExport.h
    ExportVisit.h
    ZipReader.h
    FlamLearner.h
    ForceLearner.h
    SoundDelayLearner.h
    HiHatLearnDlg.h
    HiHatLearner.h
    LearnMetronome.h
    LearnScore.h
    Lilypond.h
    LilypondDlg.h
    MarkdownView.h
    ProposalBanner.h
    McpServer.h
    PadLabel.h
    FlamLearnDlg.h
    ForceLearnDlg.h
    SoundDelayLearnDlg.h
    GlobalShortcuts.h
    DrumKitItemDelegate.h
    DrumKitItemModel.h
    DrumKitItemEditor.h
    DrumNoteItemModel.h
    DrumNoteItemDelegate.h
    DrumNoteItemEditor.h
    DrumKitMidiMap.h
    EProPlot.h
    EProPlotCurve.h
    EProPlotData.h
    EProPlotIntervalData.h
    IntervalLayer.h
    Score.h
    ScoreCache.h
    ScoreMatcher.h
    ScoreView.h
    ScoreWindow.h
    SettingsProposal.h
    SessionReplay.h
    SessionAdvisor.h
    SongEstimate.h
    AnalysisWidget.h
    PadHistory.h
    WeekReport.h
    WeekWidget.h
    SlotParameter.h
    Statistics.h
    TimeIndex.h
    EProPlotMarker.h
    EProPlotZoomer.h
    GraphSubWindow.h
    GroupData.h
    HiHatDiagram.h
    HiHatPedalCurve.h
    HitFilter.h
    HitGraphWidget.h
    HitHistory.h
    HitText.h
    HitHistoryItemModel.h
    Icons.h
    HiHatPedalElement.h
    HiHatPositionCurve.h
    LaneScaleDraw.h
    MainWindow.h
    ClickPattern.h
    ClickPatternWidget.h
    MeasureMuting.h
    Metronome.h
    MetronomeSounds.h
    MetronomeSoundsDlg.h
    MetronomeWidget.h
    DrumSamples.h
    OpusFile.h
    PatternsWidget.h
    PatternTraining.h
    PatternView.h
    SongAnalysis.h
    SongCards.h
    SongChart.h
    SongComparison.h
    SongBarStrip.h
    SongHardSpots.h
    SongCovers.h
    SongHistory.h
    SongInfo.h
    SongPassage.h
    SongPattern.h
    SongTags.h
    SongTechniques.h
    SongPreview.h
    SongPlay.h
    SongReport.h
    SongResult.h
    Songs.h
    SongScore.h
    SongsWidget.h
    SongTempo.h
    SongWidget.h
    TapTempo.h
    SvgText.h
    TimingStats.h
    TimingWidget.h
    Theme.h
    MidiClock.h
    MidiClockInput.h
    MidiDevicesWidget.h
    MidiEngine.h
    MidiMessage.h
    MidiSession.h
    MinimumVelocityLearnDlg.h
    MinimumVelocityLearner.h
    ModelIndex.h
    PortMidiLibrary.h
    Pad.h
    PadHandler.h
    PadMonitor.h
    PadNotesWidget.h
    ParameterData.h
    ParamItemDelegate.h
    ParamItemEditor.h
    ParamItemModel.h
    ParamItemProxyModel.h
    Property.h
    Settings.h
    SettingsDlg.h
    Slot.h
    SlotItemModel.h
    SlotListView.h
    SlotOverlay.h
    SlotTemplate.h
    TimeBar.h
    ToggleSwitch.h
    TimeSlider.h
    TimeSpinBox.h
    TreeNode.h
    TreeNodeData.h
    TreeNodeItemModel.h
    TreeViewParameters.h
    Trigger.h
    TriggerItemDelegate.h
    TriggerConfig.h
    TriggerItemModel.h
    TriggerTableView.h
    UndoCommand.h
    UniqueName.h
    UserSettings.h
    YargListener.h
    TrainingSong.h
    TrainingSongDlg.h
    YargPlaylist.h
    YargReplay.h
    ZipWriter.h
)

set(EPRODRUMS_SOURCES
    AbstractItemModel.cpp
    AddMidiNote.cpp
    ApplicationSongTools.cpp
    ApplicationTools.cpp
    AudioOutput.cpp
    BeatCurve.cpp
    ChartView.cpp
    CmdInsertRows.cpp
    CmdRemoveRows.cpp
    CmdMoveSlot.cpp
    CmdRemoveSlots.cpp
    CmdSetData.cpp
    CommandLine.cpp
    DialogAbout.cpp
    DialogFunction.cpp
    DoubleHitLearner.cpp
    DoubleHitLearnDlg.cpp
    ExerciseList.cpp
    ExercisePlayer.cpp
    ExerciseReport.cpp
    ExerciseStats.cpp
    ExerciseStatsWidget.cpp
    FieldFilter.cpp
    ExerciseReportView.cpp
    ReportActions.cpp
    CommandPadsDlg.cpp
    ConFile.cpp
    Exercises.cpp
    ExercisesWidget.cpp
    ExerciseTree.cpp
    Export.cpp
    ExportDlg.cpp
    YargExport.cpp
    ExportVisit.cpp
    ZipReader.cpp
    FlamLearner.cpp
    ForceLearner.cpp
    SoundDelayLearner.cpp
    HiHatLearnDlg.cpp
    HiHatLearner.cpp
    LearnMetronome.cpp
    LearnScore.cpp
    FlamLearnDlg.cpp
    ForceLearnDlg.cpp
    SoundDelayLearnDlg.cpp
    GlobalShortcuts.cpp
    DrumNoteItemEditor.cpp
    EProPlot.cpp
    EProPlotCurve.cpp
    EProPlotData.cpp
    EProPlotIntervalData.cpp
    IntervalLayer.cpp
    Lilypond.cpp
    LilypondDlg.cpp
    MarkdownView.cpp
    ProposalBanner.cpp
    McpServer.cpp
    Score.cpp
    ScoreCache.cpp
    ScoreMatcher.cpp
    ScoreView.cpp
    ScoreWindow.cpp
    SettingsProposal.cpp
    SessionReplay.cpp
    SessionAdvisor.cpp
    SongEstimate.cpp
    AnalysisWidget.cpp
    MainWindowAnalysis.cpp
    PadHistory.cpp
    MainWindowWeek.cpp
    WeekReport.cpp
    WeekWidget.cpp
    SlotParameter.cpp
    Statistics.cpp
    TimeIndex.cpp
    EProPlotMarker.cpp
    EProPlotZoomer.cpp
    GraphSubWindow.cpp
    HiHatDiagram.cpp
    HiHatPedalCurve.cpp
    HitFilter.cpp
    HitGraphWidget.cpp
    HitHistory.cpp
    HitText.cpp
    HitHistoryItemModel.cpp
    Icons.cpp
    HiHatPedalElement.cpp
    HiHatPositionCurve.cpp
    LaneScaleDraw.cpp
    LinearFunction.cpp
    main.cpp
    MainWindow.cpp
    ClickPattern.cpp
    ClickPatternWidget.cpp
    MeasureMuting.cpp
    Metronome.cpp
    MetronomeSounds.cpp
    MetronomeSoundsDlg.cpp
    MetronomeWidget.cpp
    SvgText.cpp
    TimingStats.cpp
    TimingWidget.cpp
    MidiClock.cpp
    MidiClockInput.cpp
    MidiDevicesWidget.cpp
    MidiEngine.cpp
    MidiMessage.cpp
    MidiSession.cpp
    MinimumVelocityLearnDlg.cpp
    MinimumVelocityLearner.cpp
    Pad.cpp
    PadMonitor.cpp
    PadNotesWidget.cpp
    Parameter.cpp
    ParameterData.cpp
    ParamItemDelegate.cpp
    ParamItemEditor.cpp
    ParamItemModel.cpp
    ParamItemProxyModel.cpp
    Settings.cpp
    SettingsDlg.cpp
    Slot.cpp
    SlotItemModel.cpp
    SlotListView.cpp
    SlotOverlay.cpp
    SlotTemplate.cpp
    DrumSamples.cpp
    OpusFile.cpp
    PatternsWidget.cpp
    PatternTraining.cpp
    PatternView.cpp
    SongAnalysis.cpp
    SongCards.cpp
    SongChart.cpp
    SongComparison.cpp
    SongBarStrip.cpp
    SongHardSpots.cpp
    SongCovers.cpp
    SongHistory.cpp
    SongInfo.cpp
    SongPassage.cpp
    SongPattern.cpp
    SongTags.cpp
    SongTechniques.cpp
    SongPreview.cpp
    SongPlay.cpp
    SongReport.cpp
    SongResult.cpp
    Songs.cpp
    SongScore.cpp
    SongsWidget.cpp
    SongTempo.cpp
    SongWidget.cpp
    Theme.cpp
    TimeBar.cpp
    ToggleSwitch.cpp
    TimeSlider.cpp
    TimeSpinBox.cpp
    TreeNode.cpp
    TreeNodeItemModel.cpp
    TreeViewParameters.cpp
    TriggerItemDelegate.cpp
    TriggerConfig.cpp
    TriggerItemModel.cpp
    TriggerTableView.cpp
    UniqueName.cpp
    UserSettings.cpp
    YargListener.cpp
    TrainingSong.cpp
    TrainingSongDlg.cpp
    YargPlaylist.cpp
    YargReplay.cpp
    ZipWriter.cpp
)

set(EPRODRUMS_FORMS
    AddMidiNote.ui
    DialogAbout.ui
    DialogFunction.ui
    MainWindow.ui
    PadNotesWidget.ui
    SettingsDlg.ui
)

# The tests compile the same files, see tests/CMakeLists.txt
set(EPRODRUMS_TESTED_FILES ${EPRODRUMS_SOURCES} ${EPRODRUMS_HEADERS} ${EPRODRUMS_FORMS} EProDrums.qrc)
list(REMOVE_ITEM EPRODRUMS_TESTED_FILES main.cpp)
list(TRANSFORM EPRODRUMS_TESTED_FILES PREPEND "${CMAKE_CURRENT_SOURCE_DIR}/")
set(EPRODRUMS_TESTED_FILES ${EPRODRUMS_TESTED_FILES} PARENT_SCOPE)

qt_add_executable(eProDrums WIN32
    ${EPRODRUMS_SOURCES}
    ${EPRODRUMS_HEADERS}
    ${EPRODRUMS_FORMS}
    EProDrums.qrc
)

if(MSVC)
    target_compile_options(eProDrums PRIVATE /wd4503 /FI"${CMAKE_SOURCE_DIR}/cmake/boost_bind_compat.h")
    target_compile_definitions(eProDrums PRIVATE _SCL_SECURE_NO_WARNINGS)
else()
    target_compile_options(eProDrums PRIVATE -include "${CMAKE_SOURCE_DIR}/cmake/boost_bind_compat.h")
endif()

target_compile_definitions(eProDrums PRIVATE EPRODRUMS_VERSION="${PROJECT_VERSION}")

if(WIN32)
    target_sources(eProDrums PRIVATE EProDrums.rc)
endif()

target_include_directories(eProDrums PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# vcpkg installs Qwt headers under include/qwt/; sources use #include <qwt_*.h>
if(DEFINED VCPKG_INSTALLED_DIR AND DEFINED VCPKG_TARGET_TRIPLET)
    target_include_directories(eProDrums PRIVATE
        "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/include/qwt")
endif()

target_link_libraries(eProDrums PRIVATE
    Qt6::Widgets
    Qt6::OpenGL
    Qt6::OpenGLWidgets
    Qt6::Svg
    Qt6::PrintSupport
    Qt6::Concurrent
    Qt6::Network
    Boost::filesystem
    Boost::serialization
    Boost::thread
    Boost::chrono
    Boost::program_options
    Boost::iostreams
    PortMidi::portmidi
    unofficial::qwt::qwt
    unofficial::sqlite3::sqlite3
    Ogg::ogg
    Opus::opus
    eProDrumsAudio
)

eprodrums_copy_jpeg(eProDrums)

install(TARGETS eProDrums RUNTIME DESTINATION bin)
